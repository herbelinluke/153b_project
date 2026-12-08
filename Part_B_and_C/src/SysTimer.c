/*
 * ECE 153B
 *
 * Name(s):
 * Section:
 * Project
 */
 
#include "SysTimer.h"
#include "motor.h"

static uint32_t volatile step;

static uint32_t ticks = 0;
static const uint32_t motor_step = 1;

void SysTick_Init(void) {
	SysTick->CTRL = 0;
	SysTick->LOAD = 79999;
	SysTick->VAL = 0;

	SysTick->CTRL |= SysTick_CTRL_TICKINT_Msk;
	SysTick->CTRL |= SysTick_CTRL_CLKSOURCE_Msk;

	NVIC_SetPriority(SysTick_IRQn, 1);
	SysTick->CTRL |= SysTick_CTRL_CLKSOURCE_Msk;
	SysTick->CTRL |= SysTick_CTRL_ENABLE_Msk;
}

void SysTick_Handler(void) {
	++step;
	++ticks;

	if (ticks >= motor_step) {
		ticks = 0;
		rotate();
	}
}

void delay(uint32_t ms) {
	uint32_t start = step;
	while ((uint32_t)(step - start) < ms) {}
}

uint32_t GetTick(void) {
	return step;
}
