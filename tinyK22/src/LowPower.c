/*
 * Copyright (c) 2024-2026, Erich Styger
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "platform.h"
#include "LowPower.h"
#include "leds.h"
#include "McuWait.h"
#include "McuLED.h"
#include "clock_config.h"
#include "fsl_smc.h"
#if LP_CONFIG_USE_LP_TIMER
  #include "fsl_lptmr.h"
#endif
#if LP_CONFIG_MARKER_WAIT
  #include "fsl_pit.h"
  #if PL_CONFIG_CLOCK==PL_CLOCK_HSRUN_120_MHZ
    #error "aus HSRUN ist WAIT nicht erlaubt (B9): PL_CONFIG_CLOCK auf RUN stellen oder LP_CONFIG_MARKER_WAIT 0"
  #endif
#endif

#if LP_CONFIG_USE_LP_TIMER
  #if PL_CONFIG_CLOCK==PL_CLOCK_HSRUN_120_MHZ
    #error "aus HSRUN sind keine Low-Power-Modi erreichbar: PL_CONFIG_CLOCK auf RUN oder VLPR stellen"
  #endif
  #if LP_LOW_POWER_MODE!=LP_WAIT_MODE && LP_LOW_POWER_MODE!=LP_VLPS_MODE
    #error "LP_SleepMs ist bisher nur fuer WAIT und VLPS umgesetzt"
  #endif
#endif

#if LP_LOW_POWER_MODE==LP_WAIT_MODE
void LP_EnterWaitMode(void) {
  SCB->SCR &= ~SCB_SCR_SLEEPDEEP_Msk; /* WFI -> WAIT (Sleep), nicht STOP (Deep Sleep) */
  __asm volatile("dsb");
  __asm volatile("wfi");
  __asm volatile("isb");
}
#endif

#if LP_LOW_POWER_MODE==LP_STOP_MODE
void LP_EnterStopMode(void) {
  status_t status;

  SMC_PreEnterStopModes();
  status = SMC_SetPowerModeStop(SMC, kSMC_PartialStop);
  SMC_PostExitStopModes();
  if (status!=kStatus_Success) {
    for(;;) {}
  }
}
#endif

#if LP_LOW_POWER_MODE==LP_VLPS_MODE
/* Nach STOP/VLPS aus PEE steht der MCG in PBE (Core laeuft mit dem 8-MHz-Quarz),
 * die PLL startet wieder: warten bis sie eingerastet ist, dann zurueck auf PEE (80 MHz). */
static void LP_RestorePllAfterStop(void) {
  if (CLOCK_GetMode()==kMCG_ModePBE) {
    while ((CLOCK_GetStatusFlags() & kMCG_Pll0LockFlag)==0U) {}
    (void)CLOCK_SetPeeMode();
  }
}

#if LP_CONFIG_DISABLE_DEBUG_PINS_IN_STOP
  #define LP_NOF_DEBUG_PINS  (5U) /* PTA0 SWD_CLK, PTA1 TDI, PTA2 TDO/SWO, PTA3 SWD_DIO, PTA4 NMI */
#endif

void LP_EnterVlpsMode(void) {
#if LP_CONFIG_DISABLE_DEBUG_PINS_IN_STOP
  uint32_t pcr[LP_NOF_DEBUG_PINS];

  for (uint32_t i=0; i<LP_NOF_DEBUG_PINS; i++) {
    pcr[i] = PORTA->PCR[i];
    PORTA->PCR[i] = 0U; /* MUX=0: Pin abgeschaltet, kein Pull-up/-down */
  }
#endif
  SMC_PreEnterStopModes(); /* Interrupts sperren: ISR laeuft erst nach dem Aufwachen */
  (void)SMC_SetPowerModeVlps(SMC); /* kStatus_SMC_StopAbort: Interrupt war schon haengig, kein Fehler */
  LP_RestorePllAfterStop(); /* vor der ISR, damit diese schon wieder mit 80 MHz laeuft */
#if LP_CONFIG_DISABLE_DEBUG_PINS_IN_STOP
  for (uint32_t i=0; i<LP_NOF_DEBUG_PINS; i++) {
    PORTA->PCR[i] = pcr[i]; /* SWD wieder herstellen */
  }
#endif
  SMC_PostExitStopModes();
}
#endif

void LP_EnterLowPowerMode(void) {
#if LP_LOW_POWER_MODE==LP_RUN_MODE
	/* nothing needed */
#elif LP_LOW_POWER_MODE==LP_WAIT_MODE
  LP_EnterWaitMode();
#elif LP_LOW_POWER_MODE==LP_STOP_MODE
  LP_EnterStopMode();
#elif LP_LOW_POWER_MODE==LP_VLPS_MODE
  LP_EnterVlpsMode();
#endif
}

#if LP_CONFIG_USE_LP_TIMER
#if LP_CONFIG_LPTMR_CLK==LP_LPTMR_CLK_LPO
/* LPTMR0 laeuft direkt mit dem LPO (1 kHz, auch in VLPS/VLLS aktiv, Genauigkeit laut Datenblatt grob) */
#define LP_TIMER_CLOCK_HZ    (1000U)         /* ein Tick = 1 ms */
#define LP_TIMER_MAX_MS      (2000U)
#elif LP_CONFIG_LPTMR_CLK==LP_LPTMR_CLK_IRC32K
/* LPTMR0 laeuft direkt mit MCGIRCLK = Slow IRC (IRCLKEN + IREFSTEN, laeuft auch in VLPS) */
#define LP_TIMER_CLOCK_HZ    (32768U)        /* ein Tick = 30.5 us */
#define LP_TIMER_MAX_MS      (1900U)         /* 16-Bit-Vergleichsregister: max. 65535 Ticks = 2.0 s */
#else
/* LPTMR0 laeuft mit OSCERCLK (8-MHz-Quarz) durch 256; fuer VLPS bleibt OSCERCLK per EREFSTEN an */
#define LP_TIMER_CLOCK_HZ    (8000000U/256U) /* 31250 Hz, ein Tick = 32 us */
#define LP_TIMER_MAX_MS      (2000U)         /* 16-Bit-Vergleichsregister: max. 65535 Ticks = 2.09 s */
#endif

static volatile bool lpTimerExpired;

void LPTMR0_IRQHandler(void) {
  LPTMR_ClearStatusFlags(LPTMR0, kLPTMR_TimerCompareFlag);
  lpTimerExpired = true;
  __DSB(); /* Flag geloescht, bevor der Handler zurueckkehrt */
}

void LP_SleepMs(uint32_t ms) {
  while (ms>0) {
    uint32_t chunk = (ms>LP_TIMER_MAX_MS) ? LP_TIMER_MAX_MS : ms;

    LPTMR_SetTimerPeriod(LPTMR0, chunk*LP_TIMER_CLOCK_HZ/1000U);
    lpTimerExpired = false;
    LPTMR_StartTimer(LPTMR0);
    while (!lpTimerExpired) { /* auch andere Interrupts wecken: weiterschlafen */
      LP_EnterLowPowerMode();
    }
    LPTMR_StopTimer(LPTMR0);
    ms -= chunk;
  }
}

static void LP_InitTimer(void) {
  lptmr_config_t config;

#if LP_CONFIG_LPTMR_CLK==LP_LPTMR_CLK_LPO
  /* LPO laeuft immer, nichts freizugeben; Quarz-Ausgang bleibt nur im RUN an (Board-Konfiguration) */
#elif LP_CONFIG_LPTMR_CLK==LP_LPTMR_CLK_IRC32K
  /* Slow IRC als MCGIRCLK freigeben, auch im STOP/VLPS; Quarz-Ausgang nur im RUN */
  CLOCK_SetInternalRefClkConfig(kMCG_IrclkEnable | kMCG_IrclkEnableInStop, kMCG_IrcSlow, 0U);
#elif LP_LOW_POWER_MODE==LP_VLPS_MODE
  /* Quarz-Takt OSCERCLK auch im STOP/VLPS weiterlaufen lassen (sonst steht der LPTMR) */
  const oscer_config_t oscerConfig = {
    .enableMode = kOSC_ErClkEnable | kOSC_ErClkEnableInStop,
    .erclkDiv = 0U, /* OSCERCLK = 8 MHz */
  };
  OSC_SetExtRefClkConfig(OSC, &oscerConfig);
#endif
#if LP_LOW_POWER_MODE==LP_VLPS_MODE
  /* PMPROT ist nach Reset nur einmal beschreibbar; ohne Freigabe bricht VLPS ab */
  SMC_SetPowerModeProtection(SMC, kSMC_AllowPowerModeAll);
  #if LP_CONFIG_DISABLE_DEBUG_PINS_IN_STOP
  CLOCK_EnableClock(kCLOCK_PortA); /* fuer Zugriff auf PORTA->PCR, sonst HardFault */
  #endif
#endif
  LPTMR_GetDefaultConfig(&config);
#if LP_CONFIG_LPTMR_CLK==LP_LPTMR_CLK_LPO
  config.prescalerClockSource = kLPTMR_PrescalerClock_1; /* K22: Takt 1 = LPO */
  config.bypassPrescaler = true;                         /* 1 kHz direkt */
#elif LP_CONFIG_LPTMR_CLK==LP_LPTMR_CLK_IRC32K
  config.prescalerClockSource = kLPTMR_PrescalerClock_0; /* K22: Takt 0 = MCGIRCLK */
  config.bypassPrescaler = true;                         /* 32768 Hz direkt */
#else
  config.prescalerClockSource = kLPTMR_PrescalerClock_3; /* K22: Takt 3 = OSCERCLK */
  config.bypassPrescaler = false;
  config.value = kLPTMR_Prescale_Glitch_7; /* durch 256 */
#endif
  LPTMR_Init(LPTMR0, &config);
  LPTMR_EnableInterrupts(LPTMR0, kLPTMR_TimerInterruptEnable);
  EnableIRQ(LPTMR0_IRQn);
}
#endif

#if LP_CONFIG_MARKER_WAIT
static volatile bool pitExpired;
static uint32_t pitTicksPerMs; /* Bustakt / 1000, einmal nach der Taktumschaltung bestimmt */

void PIT0_IRQHandler(void) {
  PIT_ClearStatusFlags(PIT, kPIT_Chnl_0, kPIT_TimerFlag);
  pitExpired = true;
  __DSB(); /* Flag geloescht, bevor der Handler zurueckkehrt */
}

void LP_WaitMs(uint32_t ms) {
  PIT_SetTimerPeriod(PIT, kPIT_Chnl_0, ms*pitTicksPerMs);
  pitExpired = false;
  SCB->SCR &= ~SCB_SCR_SLEEPDEEP_Msk; /* WFI -> WAIT (Sleep), nicht STOP/VLPS */
  __disable_irq(); /* Pruefen und Einschlafen ohne Luecke: ein haengiger Interrupt weckt WFI trotz PRIMASK */
  PIT_StartTimer(PIT, kPIT_Chnl_0);
  while (!pitExpired) {
    __DSB();
    __WFI();
    __enable_irq(); /* ISR laeuft hier und setzt pitExpired */
    __ISB();
    __disable_irq();
  }
  __enable_irq();
  PIT_StopTimer(PIT, kPIT_Chnl_0);
}

static void LP_InitPit(void) {
  pit_config_t config;

  PIT_GetDefaultConfig(&config); /* Timer stehen im Debug-Halt */
  PIT_Init(PIT, &config);        /* Takt-Gate SIM_SCGC6 an, Modul freigeben */
  pitTicksPerMs = CLOCK_GetFreq(kCLOCK_BusClk)/1000U;
  PIT_EnableInterrupts(PIT, kPIT_Chnl_0, kPIT_TimerInterruptEnable);
  EnableIRQ(PIT0_IRQn);
}
#endif

void LP_Init(void) {
#if LP_LOW_POWER_MODE==LP_VLPS_MODE && !LP_CONFIG_USE_LP_TIMER
  /* PMPROT ist nach Reset nur einmal beschreibbar; ohne Freigabe bricht VLPS ab (sonst in LP_InitTimer) */
  SMC_SetPowerModeProtection(SMC, kSMC_AllowPowerModeAll);
#endif
#if LP_CONFIG_USE_LP_TIMER
  LP_InitTimer();
#endif
#if LP_CONFIG_MARKER_WAIT
  LP_InitPit();
#endif
  /* safety belt */
  for(int i= 0; i<5; i++) {
    #if LEDS_CONFIG_HAS_BLUE_LED
      LEDS_Neg(LEDS_BLUE);
    #endif
    McuWait_Waitms(1000);
  }
  #if LEDS_CONFIG_HAS_BLUE_LED
    LEDS_Off(LEDS_BLUE);
  #endif
#if LP_CONFIG_DIAG_VLLS0
  { /* Diagnose: K22 in VLLS0, Aufwachen nur per Reset/Power-On */
    const smc_power_mode_vlls_config_t vllsConfig = {
      .subMode = kSMC_StopSub0,
      .enablePorDetectInVlls0 = false,
    };
    SMC_SetPowerModeProtection(SMC, kSMC_AllowPowerModeAll); /* falls noch nicht geschehen (write-once) */
    SMC_PreEnterStopModes();
    (void)SMC_SetPowerModeVlls(SMC, &vllsConfig);
    for(;;) {} /* nicht erreicht */
  }
#endif
}
