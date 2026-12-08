/*
 * ECE 153B
 *
 * Name(s):
 * Section:
 * Project
 */
 
#include "SysTimer.h"
#include "motor.h"
#include "LED.h"

static uint32_t volatile step;
static uint32_t volatile motor_ticks;
static uint32_t volatile hold;
static uint8_t volatile blinking;
static uint32_t const MAX_COUNT = 500;
static uint32_t volatile count = 0;


void SysTick_Init(void) {
	// SysTick Control & Status Register
	SysTick->CTRL = 0; // Disable SysTick IRQ and SysTick Counter

	SysTick->LOAD = 79999;
	SysTick->VAL = 0;
	
	// Enables SysTick exception request
	// 1 = counting down to zero asserts the SysTick exception request
	// 0 = counting down to zero does not assert the SysTick exception request
	SysTick->CTRL |= SysTick_CTRL_TICKINT_Msk;
	
	SysTick->CTRL |= SysTick_CTRL_ENABLE_Msk; 
	// Select clock source
	// If CLKSOURCE = 0, the external clock is used. The frequency of SysTick clock is the frequency of the AHB clock divided by 8.
	// If CLKSOURCE = 1, the processor clock is used.
	SysTick->CTRL |= SysTick_CTRL_CLKSOURCE_Msk;		
	
	// Enable SysTick IRQ and SysTick Timer
	// Configure and Enable SysTick interrupt in NVIC
	NVIC_EnableIRQ(SysTick_IRQn);
	NVIC_SetPriority(SysTick_IRQn, 1); // Set Priority to 1
}

void startHold(uint32_t ms) {
	hold = ms;
}   
uint8_t holdActive(void) {
	return hold > 0;
}
void setBlinking(uint8_t on) {
	if (on == 1) {
		count = 0;
		blinking = 1;
	}
	else {
		blinking = 0;
		LED_Off();
	}
}

void SysTick_Handler(void) {
	++step;
	motor_ticks++;

	if(motor_ticks >= 2){
		motor_ticks = 0;
		rotate();
	}
	if (hold > 0) hold -= 1;
	if (blinking) {
		count += 1;
		if (count >= MAX_COUNT) {
			LED_Toggle();
			count = 0;
		}
	}
}

void delay(uint32_t ms) {
	uint32_t start = step;
	while((step - start) < ms){}
}