/*
 * Copyright (c) 2016-2024, Erich Styger
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/* header file is included with -include compiler option */

#ifndef INCLUDEMCULIBCONFIG_H_
#define INCLUDEMCULIBCONFIG_H_

/* ------------------- SDK/Library ---------------------------*/
#define McuLib_CONFIG_SDK_VERSION_USED  McuLib_CONFIG_SDK_MCUXPRESSO_2_0
/* set the CPU. See McuLibConfig.h for all supported CPUs */
#if 1 /* example configuration for LPC845 */
  #define McuLib_CONFIG_CPU_IS_LPC        (1)  /* LPC family */
  #define McuLib_CONFIG_CORTEX_M          (0)    /*!< 0: Cortex-M0, 3: M3, 4: M4, 7: M7, 33: M33, -1 otherwise */
  #define McuLib_CONFIG_CPU_VARIANT       McuLib_CONFIG_CPU_VARIANT_NXP_LPC804
#endif

/* ------------------- RTOS ---------------------------*/
#define McuLib_CONFIG_SDK_USE_FREERTOS       (0)
#define configUSE_HEAP_SCHEME                (4)
#define configTOTAL_HEAP_SIZE                (1800)
#define configSUPPORT_STATIC_ALLOCATION      (0)
#define configCHECK_FOR_STACK_OVERFLOW       (0)
#define configUSE_TIMERS                     (0)
#define INCLUDE_xTimerPendFunctionCall       (0)

#define configUSE_TICKLESS_IDLE               (1)
#define configEXPECTED_IDLE_TIME_BEFORE_SLEEP (2) /* must be 2 or larger? */
#define configSTOPPED_TIMER_COMPENSATION      45UL

#define configTICK_RATE_HZ                    (100)

#define configSYSTICK_USE_LOW_POWER_TIMER       (1) /* WKT Timer for LPC804 */
#define configSYSTICK_LOW_POWER_TIMER_CLOCK_HZ  (1000000) /* runs with a fixed frequency of 1 MHz using the LP Oscillator */

#if configUSE_TICKLESS_IDLE && configSYSTICK_USE_LOW_POWER_TIMER
  /* custom implementation for LPC804 and WKT */
  void LP_vApplicationSleep(unsigned int xExpectedIdleTime);
  #define portSUPPRESS_TICKS_AND_SLEEP(xIdleTime) LP_vApplicationSleep(xIdleTime)
#endif

#define configUSE_IDLE_HOOK           		(1)
#define configUSE_TICK_HOOK           		(0)
#define configGENERATE_RUN_TIME_STATS 		(0)
#define configASSERT(x) /* nothing */
/* ---------------------------------------------------------------------------------------*/
/* RTT */
#define McuRTT_CONFIG_RTT_BUFFER_SIZE_UP       (32)
#define McuRTT_CONFIG_RTT_BUFFER_SIZE_DOWN     (8)
#define McuRTT_CONFIG_RTT_MAX_NUM_UP_BUFFERS   (3)
#define McuRTT_CONFIG_RTT_MAX_NUM_DOWN_BUFFERS (3)
/* ---------------------------------------------------------------------------------------*/
/* SystemView */
#define configUSE_SEGGER_SYSTEM_VIEWER_HOOKS  (0)
#define McuSystemView_CONFIG_RTT_BUFFER_SIZE  (256)
/* ------------------- FatFS ---------------------------*/
#define McuLib_CONFIG_USE_FAT_FS             (0)
/* -----------------------------------------------------*/
/* Shell */
#define McuShellUart_CONFIG_UART              McuShellUart_CONFIG_UART_NONE
#define McuShell_CONFIG_PROJECT_NAME_STRING  "LPC804"
#define McuShell_CONFIG_PROMPT_STRING        "lpc> "
#define McuShell_CONFIG_ECHO_ENABLED         (1)
#define McuShell_CONFIG_HISTORY_ENABLED      (1)
#define McuShell_CONFIG_HISTORY_NOF_ITEMS    (3)
/* -----------------------------------------------------*/
/* McuWait */
/* LPC804 is not able to execute a NOP in a single CPU cycle by default */
/* 1: Korrektur an (ohne: Faktor 1.575 zu lang, Messprotokoll B1). 6/10 (Vorlage) gemessen: 0.948 zu kurz (L03).
 * 7/11 = 1/1.571, abgeglichen an der 3-s-Pause von L01 (L03b). */
#if 1
  #define McuWait_CONFIG_NOF_CYCLES_FOR_NOP_MUL   (7)
  #define McuWait_CONFIG_NOF_CYCLES_FOR_NOP_DIV   (11)
#endif
/* -----------------------------------------------------*/
/* McuRdiMon */
#define McuRdimon_CONFIG_IS_ENABLED     (1)

#endif /* INCLUDEMCULIBCONFIG_H_ */
