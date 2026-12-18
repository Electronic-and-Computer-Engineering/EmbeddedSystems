/*
 * halFreeRTOSHooks.c
 *
 *  Created on: 27.09.2026
 *      Author: mayerflo
 *
 *  Tick-Timer und Hook-Funktionen fuer FreeRTOS (Port CCS/MSP430X)
 */

#include <msp430.h>
#include "FreeRTOS.h"
#include "task.h"
#include "halUCS.h"

/*  Tick-Timer: Timer A2, CCR0, 1 ms
    Wird von vTaskStartScheduler() aufgerufen, nicht selbst aufrufen.
    Die Tick-ISR liegt im Port und haengt an configTICK_VECTOR.   */
void vApplicationSetupTimerInterrupt(void)
{
    TA2CCR0  = (SMCLK_FREQU / configTICK_RATE_HZ) - 1;      // 2499 -> 1 ms
    TA2CCTL0 = CCIE;                                        // Interrupt bei CCR0
    TA2CTL   = TASSEL__SMCLK | MC__UP | TACLR;              // SMCLK, Up-Mode, starten
}

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;
    (void)pcTaskName;

    taskDISABLE_INTERRUPTS();
    for (;;);                       // Breakpoint hierher setzen
}

void vApplicationMallocFailedHook(void)
{
    taskDISABLE_INTERRUPTS();
    for (;;);                       // Heap zu klein: configTOTAL_HEAP_SIZE erhoehen
}
