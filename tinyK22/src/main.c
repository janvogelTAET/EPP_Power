/*
 * Copyright (c) 2022-2026, Erich Styger
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "platform.h"
#include "board.h"
#include "peripherals.h"
#include "pin_mux.h"
#include "clock_config.h"
#include "application.h"

int main(void) {
  /* Init board hardware. */
  BOARD_InitBootPins();
#if PL_CONFIG_CLOCK==PL_CLOCK_HSRUN_120_MHZ
  BOARD_InitBootClocks(); /* generated default: BOARD_BootClockHSRUN() */
#elif PL_CONFIG_CLOCK==PL_CLOCK_RUN_80_MHZ
  BOARD_BootClockRUN();
#elif PL_CONFIG_CLOCK==PL_CLOCK_VLPR_4_MHZ
  BOARD_BootClockVLPR();
#else
  #error "unknown PL_CONFIG_CLOCK"
#endif
  BOARD_InitBootPeripherals();

  APP_Run();
  return 0 ;
}
