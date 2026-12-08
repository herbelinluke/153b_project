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
	// SysTick Control & Status Register
	SysTick->CTRL = 0; // Disable SysTick IRQ and SysTick Counter
	SysTick->LOAD = 79999;
	
	SysTick->VAL = 0;
	// Enables SysTick exception request
	// 1 = counting down to zero asserts the SysTick exception request
	// 0 = counting down to zero does not assert the SysTick exception request
	SysTick->CTRL |= SysTick_CTRL_TICKINT_Msk;
	
	// SelSect clock source
	// If CLKSOURCE = 0, the external clock is used. The frequency of SysTick clock is the frequency of the AHB clock divided by 8.
	// If CLKSOURCE = 1, the processor clock is used.
	SysTick->CTRL |= SysTick_CTRL_CLKSOURCE_Msk;
	
	// Configure and Enable SysTick interrupt in NVIC
	NVIC_SetPriority(SysTick_IRQn, 1); // Set Priority to 1
	SysTick->CTRL |= SysTick_CTRL_CLKSOURCE_Msk;
	SysTick->CTRL |= SysTick_CTRL_ENABLE_Msk; 
	
}

void SysTick_Handler(void) {
	++step;
	++ticks;
	//step increments every millisecond
	
	if (ticks >= motor_step) {
		ticks = 0;
		rotate();
	}
}

void delay(uint32_t ms) {
	uint32_t start = step;
	
	while ((uint32_t)(step - start) < ms){}
}

void startTimer(void) {
	step = 0;
	SysTick->VAL = 0;
	SysTick->LOAD = 79999; //set desirable value LOAD for systick
	SysTick->CTRL |= SysTick_CTRL_ENABLE_Msk; //enable systick
}

uint32_t endTimer(void) {
	SysTick->CTRL &= ~SysTick_CTRL_ENABLE_Msk; //disable systtick
	return step * (SysTick->LOAD + 1) + (SysTick->LOAD - SysTick->VAL);
	
}
