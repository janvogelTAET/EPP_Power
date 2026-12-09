/*
 * Copyright (c) 2022-2026, Erich Styger
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef PLATFORM_H_
#define PLATFORM_H_

#define PL_CONFIG_USE_LOW_POWER  (1) /* LowPower Module */

/* core clock configuration (see board/clock_config.c), enable only one: */
#define PL_CLOCK_HSRUN_120_MHZ   (0) /* HSRUN, PEE 120 MHz: SDK default, baseline measurement */
#define PL_CLOCK_RUN_80_MHZ      (1) /* RUN,   PEE  80 MHz */
#define PL_CLOCK_VLPR_4_MHZ      (2) /* VLPR,  BLPI  4 MHz */

#define PL_CONFIG_CLOCK          PL_CLOCK_HSRUN_120_MHZ /* select clock configuration */

void PL_Init(void);

#endif /* PLATFORM_H_ */
