/*
 * freeRTOSConfig.h
 *
 *  Created on: 27.09.2026
 *      Author: mayerflo
 */

#ifndef EXTLIB_FREERTOS_FREERTOSCONFIG_H_
#define EXTLIB_FREERTOS_FREERTOSCONFIG_H_

#include "halUCS.h"                         // MCLK_FREQU

// ##### Grundeinstellungen #####
#define configUSE_PREEMPTION                    1
#define configUSE_IDLE_HOOK                     0
#define configUSE_TICK_HOOK                     0
#define configCPU_CLOCK_HZ                      ((unsigned long)MCLK_FREQU)     // 20 MHz
#define configTICK_RATE_HZ                      ((TickType_t)1000)              // 1 ms
#define configMAX_PRIORITIES                    5
#define configMINIMAL_STACK_SIZE                ((unsigned short)90)            // in Words (2 Byte)
#define configTOTAL_HEAP_SIZE                   ((size_t)(6 * 1024))            // von 18 kB RAM
#define configMAX_TASK_NAME_LEN                 12
#define configUSE_16_BIT_TICKS                  1                               // 16 Bit passt zum MSP430
#define configIDLE_SHOULD_YIELD                 1

// ##### Funktionsumfang #####
#define configUSE_MUTEXES                       1
#define configUSE_COUNTING_SEMAPHORES           1
#define configUSE_RECURSIVE_MUTEXES             0
#define configQUEUE_REGISTRY_SIZE               0
#define configUSE_CO_ROUTINES                   0
#define configUSE_TIMERS                        1
#define configTIMER_TASK_PRIORITY               (configMAX_PRIORITIES - 1)
#define configTIMER_QUEUE_LENGTH                5
#define configTIMER_TASK_STACK_DEPTH            (configMINIMAL_STACK_SIZE)

// ##### Speicher #####
#define configSUPPORT_DYNAMIC_ALLOCATION        1
#define configSUPPORT_STATIC_ALLOCATION         0

// ##### Fehlersuche (spaeter abschaltbar) #####
#define configCHECK_FOR_STACK_OVERFLOW          2
#define configUSE_MALLOC_FAILED_HOOK            1

// ##### API-Funktionen #####
#define INCLUDE_vTaskPrioritySet                0
#define INCLUDE_uxTaskPriorityGet               0
#define INCLUDE_vTaskDelete                     0
#define INCLUDE_vTaskCleanUpResources           0
#define INCLUDE_vTaskSuspend                    1
#define INCLUDE_vTaskDelayUntil                 1
#define INCLUDE_vTaskDelay                      1
#define INCLUDE_uxTaskGetStackHighWaterMark     1

// ##### Tick-Timer: Timer A2 CCR0 #####
#define configTICK_VECTOR                       TIMER2_A0_VECTOR

// ##### Assertions #####
#define configASSERT(x)     if ((x) == 0) { taskDISABLE_INTERRUPTS(); for (;;); }




#endif /* EXTLIB_FREERTOS_FREERTOSCONFIG_H_ */
