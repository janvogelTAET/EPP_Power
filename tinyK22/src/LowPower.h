/*
 * Copyright (c) 2024-2026, Erich Styger
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef LOWPOWER_H_
#define LOWPOWER_H_

#include <stdint.h>

/* clock modes, enable only one: */
#define LP_CLOCK_MODE_PLL_120_MHz   (1)
#define LP_CLOCK_MODE_PEE_10_MHz    (0)

/* low power modes */
#define LP_WAIT_MODE  1
#define LP_STOP_MODE  2
#define LP_VLPS_MODE  3 /* very low power stop */

#if 0
  #define LP_LOW_POWER_MODE   LP_RUN_MODE  /* normal run mode, no low power modes */
#elif 0
  #define LP_LOW_POWER_MODE   LP_WAIT_MODE /* wait mode with WFI, interrupt will wake us up (JV-T3) */
#elif 0
  #define LP_LOW_POWER_MODE   LP_STOP_MODE /* stop mode, interrupt will wake us up */
#elif 1
  #define LP_LOW_POWER_MODE   LP_VLPS_MODE /* very low power stop, interrupt will wake us up (JV-T4) */
#endif

/* 1: workerJob schlaeft die 500 ms in LP_LOW_POWER_MODE, LPTMR0 weckt (LP_SleepMs).
 * 0: Originalverhalten, 500 ms aktives Warten (McuWait). */
#if McuLib_CONFIG_SDK_USE_FREERTOS
  #define LP_CONFIG_USE_LP_TIMER       (0) /* RTOS: Warten per vTaskDelay, im Modus 3 gehoert LPTMR0 dem RTOS-Tick */
#else
  #define LP_CONFIG_USE_LP_TIMER       (1) /* if using LPTMR0 as wake-up source, for WAIT or STOP mode */
#endif

/* 1: PTA0..PTA4 (SWD/JTAG/NMI, nach Reset mit Pull-ups, fuehren teils zum stromlosen K20)
 *    waehrend VLPS abschalten und danach wiederherstellen (Versuch JV-T8: kein Effekt). 0: unveraendert. */
#define LP_CONFIG_DISABLE_DEBUG_PINS_IN_STOP  (0)

/* Taktquelle fuer LPTMR0 im Schlaf */
#define LP_LPTMR_CLK_OSCERCLK  (0) /* 8-MHz-Quarz / 256 = 31250 Hz, Quarz laeuft in VLPS weiter (JV-T7/T8) */
#define LP_LPTMR_CLK_IRC32K    (1) /* MCGIRCLK Slow IRC 32.768 kHz, Quarz in VLPS aus (JV-T9: haengt ohne Debugger) */
#define LP_LPTMR_CLK_LPO       (2) /* LPO 1 kHz, laeuft in allen Modi, Quarz in VLPS aus (JV-T10) */
#define LP_CONFIG_LPTMR_CLK    LP_LPTMR_CLK_LPO

/* Nur Diagnose (JV-T11): 1 = nach dem Sicherheitsgurt dauerhaft in VLLS0 (K22 fast stromlos),
 * es laufen keine Jobs mehr. Misst den Grundverbrauch des Boards. 0 = normaler Betrieb. */
#define LP_CONFIG_DIAG_VLLS0   (0)

/* 1: die 3 x 1 ms der LED-Marker (blink() in application.c) in WAIT statt aktivem Warten,
 *    PIT Kanal 0 (Bustakt, laeuft in WAIT weiter) weckt nach genau 1 ms (JV-T14).
 * 0: Originalverhalten, aktives Warten (McuWait). */
#if McuLib_CONFIG_SDK_USE_FREERTOS
  #define LP_CONFIG_MARKER_WAIT  (0) /* RTOS: Marker warten per vTaskDelay, der Idle Task schlaeft */
#else
  #define LP_CONFIG_MARKER_WAIT  (1)
#endif

void LP_EnterLowPowerMode(void);

#if LP_CONFIG_MARKER_WAIT
/* ms in WAIT schlafen (Core-Takt aus, PLL/Bus laufen weiter), PIT Kanal 0 weckt. Nicht aus HSRUN. */
void LP_WaitMs(uint32_t ms);
#endif

#if LP_CONFIG_USE_LP_TIMER
/* ms im Low-Power-Modus schlafen, LPTMR0 weckt (Takt siehe LP_CONFIG_LPTMR_CLK). Nicht aus HSRUN. */
void LP_SleepMs(uint32_t ms);
#endif

void LP_Init(void);

#endif /* LOWPOWER_H_ */
