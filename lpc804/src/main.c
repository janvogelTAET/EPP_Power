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

/* noinline: ResetISR ist naked (sdk/startup/startup_lpc804.c:283) und hat keinen Stack-Rahmen.
 * Mit -flto (Release) wuerde main dort hineinkopiert, lokale Variablen laegen dann ueber dem RAM-Ende -> HardFault (Messprotokoll B16). */
__attribute__((noinline)) int main(void) {
  /* Init board hardware. */
  BOARD_InitBootPins();
  BOARD_InitBootClocks();
  BOARD_InitBootPeripherals();

  APP_Run();
  return 0 ;
}
