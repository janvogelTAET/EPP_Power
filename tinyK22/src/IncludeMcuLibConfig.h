/*
 * Copyright (c) 2016-2024, Erich Styger
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef INCLUDEMCULIBCONFIG_H_
#define INCLUDEMCULIBCONFIG_H_

/* ------------------- SDK/Library ---------------------------*/
#define McuLib_CONFIG_SDK_VERSION_USED  McuLib_CONFIG_SDK_MCUXPRESSO_2_0
/* set the CPU. See McuLibConfig.h for all supported CPUs */
#if 0 /* example configuration for LPC845 */
  #define McuLib_CONFIG_CPU_IS_LPC        (1)  /* LPC family */
  #define McuLib_CONFIG_CORTEX_M          (0)    /*!< 0: Cortex-M0, 3: M3, 4: M4, 7: M7, 33: M33, -1 otherwise */
  #define McuLib_CONFIG_CPU_VARIANT       (McuLib_CONFIG_CPU_VARIANT_NXP_LPC845) /* for LPC need to specify the actual device */
#elif 1 /* example configuration for Kinetis K22 */
  #define McuLib_CONFIG_CPU_IS_KINETIS    (1)  /* NXP Kinetis family */
  #define McuLib_CONFIG_CORTEX_M          (4)  /*!< 0: Cortex-M0, 3: M3, 4: M4, 7: M7, 33: M33, -1 otherwise */
  #define McuLib_CONFIG_CPU_VARIANT       McuLib_CONFIG_CPU_VARIANT_NXP_K22FN
#endif
/* ------------------- RTOS ---------------------------*/
/* Standard: bare-metal, bester Stand (T01..T20). FreeRTOS nur fuer die RTOS-Messreihe T21..T24
 * (gemessen 2.30 mJ gegen 1.99 mJ bare-metal T12): wird gebaut, wenn CMake RTOS_LP_MODE setzt
 * (cmake --preset release -B build/rtos-N -DEPP_RTOS_LP=N, siehe rtos_messreihe.ps1). */
#ifdef RTOS_LP_MODE
  #define McuLib_CONFIG_SDK_USE_FREERTOS     (1)
#else
  #define McuLib_CONFIG_SDK_USE_FREERTOS     (0)
#endif

/* RTOS-Messreihe, Folien Teil 6: wie schlaeft der Idle Task? Nur eine Stufe waehlen.
 * Ueberschreibbar beim Konfigurieren: cmake --preset release -B build/rtos-2 -DEPP_RTOS_LP=2 */
#define RTOS_LP_NONE           (0) /* Idle Task dreht leer, Core laeuft immer (T21) */
#define RTOS_LP_IDLE_HOOK      (1) /* Idle Hook mit WFI (WAIT), SysTick weckt jede 1 ms (T22) */
#define RTOS_LP_TICKLESS       (2) /* Tickless Idle mit SysTick, WFI (WAIT), max. ca. 200 ms am Stueck (T23) */
#define RTOS_LP_TICKLESS_VLPS  (3) /* Tickless Idle, Tick vom LPTMR (LPO 1 kHz), Schlaf in VLPS (T24) */
#ifndef RTOS_LP_MODE
  #define RTOS_LP_MODE         RTOS_LP_TICKLESS_VLPS
#endif
#define configTOTAL_HEAP_SIZE                (24*1024)
#define configUSE_HEAP_SECTION_NAME          (1)
#define configHEAP_SECTION_NAME_STRING       ".bss.$SRAM_LOWER.FreeRTOS"
/* ------------------- McuShellUart ---------------------------*/
#define McuShellUart_CONFIG_IS_ENABLED        (1)
#define McuShellUart_CONFIG_UART              McuShellUart_CONFIG_UART_K22FN512_LPUART0_C3_C4

#define configUSE_TICKLESS_IDLE              (RTOS_LP_MODE>=RTOS_LP_TICKLESS)
#define configTICK_RATE_HZ                   (1000)

#define configUSE_IDLE_HOOK                   (1)
#define configUSE_TICK_HOOK                   (1)
#define configGENERATE_RUN_TIME_STATS         (1)

#define configUSE_TRACE_FACILITY              (1)
#define configGENERATE_RUN_TIME_STATS         (1)
#define configCHECK_FOR_STACK_OVERFLOW        (2)
//#define configASSERT(x)                   /* empty */
#define configUSE_TIMERS                      (1)
#define INCLUDE_xTimerPendFunctionCall        (1)

#define configSYSTICK_USE_LOW_POWER_TIMER     (RTOS_LP_MODE==RTOS_LP_TICKLESS_VLPS) /* LPTMR0 statt SysTick, laeuft in VLPS weiter */
#define configSYSTICK_LOW_POWER_TIMER_CLOCK_HZ (1000) /* LPTMR0 am LPO 1 kHz (SDK-Default von LPTMR_GetDefaultConfig) */
#define config_USE_STOP_MODE                  (0  && configSYSTICK_USE_LOW_POWER_TIMER)
/* ---------------------------------------------------------------------------------------*/
/* Unity */
#if ENABLE_UNIT_TESTS
    #if !__ASSEMBLER__ /* set if file is included by GNU as (assembler). Do not include normal C header files if running the assembler for example to assemble the pico startup code */
    #include "McuUnity.h"
    #define UNITY_OUTPUT_CHAR(a)                        McuUnity_putc(a)
    #define UNITY_OUTPUT_FLUSH()                        McuUnity_flush()
    #define UNITY_OUTPUT_START()                        McuUnity_start()
    #define UNITY_OUTPUT_COMPLETE()                     McuUnity_complete()
    #define UNITY_OUTPUT_COLOR                          /* use colored output */
    #endif
#endif
/* ---------------------------------------------------------------------------------------*/
/* RTT */
#define McuRTT_CONFIG_RTT_BUFFER_SIZE_UP       (32)
#define McuRTT_CONFIG_RTT_BUFFER_SIZE_DOWN     (8)
#define McuRTT_CONFIG_RTT_MAX_NUM_UP_BUFFERS   (3)
#define McuRTT_CONFIG_RTT_MAX_NUM_DOWN_BUFFERS (3)
/* ---------------------------------------------------------------------------------------*/
/* SystemView */
#define configUSE_SEGGER_SYSTEM_VIEWER_HOOKS  (0) /* aus: kein SystemView-Host beim Messen, die Hooks kosten nur Rechenzeit in jeder ISR */
#define McuSystemView_CONFIG_RTT_BUFFER_SIZE  (256)
/* ------------------- FatFS ---------------------------*/
#define McuLib_CONFIG_USE_FAT_FS             (0)

#endif /* INCLUDEMCULIBCONFIG_H_ */
