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

#if 0
  #define LP_LOW_POWER_MODE   LP_RUN_MODE  /* normal run mode, no low power modes */
#elif 1
  #define LP_LOW_POWER_MODE   LP_WAIT_MODE /* wait mode with WFI, interrupt will wake us up */
#elif 0
  #define LP_LOW_POWER_MODE   LP_STOP_MODE /* stop mode, interrupt will wake us up */
#endif

/* 1: workerJob schlaeft die 500 ms in LP_LOW_POWER_MODE, LPTMR0 weckt (LP_SleepMs).
 * 0: Originalverhalten, 500 ms aktives Warten (McuWait). */
#define LP_CONFIG_USE_LP_TIMER    		 (1) /* if using LPTMR0 as wake-up source, for WAIT or STOP mode */

void LP_EnterLowPowerMode(void);

#if LP_CONFIG_USE_LP_TIMER
/* ms im Low-Power-Modus schlafen, LPTMR0 (OSCERCLK 8 MHz / 256) weckt. Nicht aus HSRUN. */
void LP_SleepMs(uint32_t ms);
#endif

void LP_Init(void);

#endif /* LOWPOWER_H_ */
