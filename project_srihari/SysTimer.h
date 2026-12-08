/*
 * ECE 153B
 *
 * Name(s):
 * Section:
 * Project
 */

#ifndef __STM32L476G_NUCLEO_SYSTICK_H
#define __STM32L476G_NUCLEO_SYSTICK_H

#include "stm32l476xx.h"

void SysTick_Init(void);
void SysTick_Handler(void);
void delay(uint32_t ms);
void startHold(uint32_t ms);    // begin a hold of ms milliseconds
uint8_t holdActive(void);       // 1 while the hold is still counting down
void setBlinking(uint8_t on);   // 1 = start blinking, 0 = stop and turn LED off

#endif
