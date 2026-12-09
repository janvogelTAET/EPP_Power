/*
 * Copyright (c) 2024, Erich Styger
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef LOWPOWER_H_
#define LOWPOWER_H_

/* low power modes, see data sheet page 33 */
#define LP_MODE_SLEEP             1  /* ARM SLEEP, core not clocked: ISR wake-up, WAIT/WFI with clock on FRO18M */
#define LP_MODE_DEEP_SLEEP        2  /* plus peripheral clocks off, except FRO or low power oscillator, analog blocks off, flash in standby. ISR wakeup, disables debug block, wake-up with WKT */
#define LP_MODE_POWER_DOWN        3  /* disables debug block, wake-up with WKT */
#define LP_MODE_DEEP_POWER_DOWN   4  /* not supported yet, wake-up with pin interrupt */

/* select low power mode: */
#if 0 /* Sleep: L04 */
  #define LP_LOW_POWER_MODE   LP_MODE_SLEEP
#elif 1 /* Deep-sleep: L05 */
  #define LP_LOW_POWER_MODE   LP_MODE_DEEP_SLEEP
#else
  #define LP_LOW_POWER_MODE   LP_MODE_POWER_DOWN
#endif

/* 1: workerJob schlaeft die 500 ms in LP_LOW_POWER_MODE, WKT (LPOsc 1 MHz, +-3 %) weckt (LP_SleepMs, L04).
 * 0: Originalverhalten, 500 ms aktives Warten (McuWait, Faktor ~1.58 zu lang, B1). */
#define LP_CONFIG_SLEEP_IN_JOB  (1)

#if LP_CONFIG_SLEEP_IN_JOB
#include <stdint.h>
/* ms im Low-Power-Modus schlafen, WKT weckt. */
void LP_SleepMs(uint32_t ms);
#endif

/* hook below get called from FreeRTOS Idle and Tickless Idle */
void LP_EnterLowPowerMode(void);

void LP_Init(void);

#endif /* LOWPOWER_H_ */
