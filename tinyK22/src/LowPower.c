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

void LP_EnterVlpsMode(void) {
  SMC_PreEnterStopModes(); /* Interrupts sperren: ISR laeuft erst nach dem Aufwachen */
  (void)SMC_SetPowerModeVlps(SMC); /* kStatus_SMC_StopAbort: Interrupt war schon haengig, kein Fehler */
  LP_RestorePllAfterStop(); /* vor der ISR, damit diese schon wieder mit 80 MHz laeuft */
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
/* LPTMR0 laeuft mit OSCERCLK (8-MHz-Quarz) durch 256; fuer VLPS bleibt OSCERCLK per EREFSTEN an */
#define LP_TIMER_CLOCK_HZ    (8000000U/256U) /* 31250 Hz, ein Tick = 32 us */
#define LP_TIMER_MAX_MS      (2000U)         /* 16-Bit-Vergleichsregister: max. 65535 Ticks = 2.09 s */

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

#if LP_LOW_POWER_MODE==LP_VLPS_MODE
  /* Quarz-Takt OSCERCLK auch im STOP/VLPS weiterlaufen lassen (sonst steht der LPTMR) */
  const oscer_config_t oscerConfig = {
    .enableMode = kOSC_ErClkEnable | kOSC_ErClkEnableInStop,
    .erclkDiv = 0U, /* OSCERCLK = 8 MHz */
  };
  OSC_SetExtRefClkConfig(OSC, &oscerConfig);
  /* PMPROT ist nach Reset nur einmal beschreibbar; ohne Freigabe bricht VLPS ab */
  SMC_SetPowerModeProtection(SMC, kSMC_AllowPowerModeAll);
#endif
  LPTMR_GetDefaultConfig(&config);
  config.prescalerClockSource = kLPTMR_PrescalerClock_3; /* K22: Takt 3 = OSCERCLK */
  config.bypassPrescaler = false;
  config.value = kLPTMR_Prescale_Glitch_7; /* durch 256 */
  LPTMR_Init(LPTMR0, &config);
  LPTMR_EnableInterrupts(LPTMR0, kLPTMR_TimerInterruptEnable);
  EnableIRQ(LPTMR0_IRQn);
}
#endif

void LP_Init(void) {
#if LP_CONFIG_USE_LP_TIMER
  LP_InitTimer();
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
}
