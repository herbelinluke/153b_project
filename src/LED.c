#include "LED.h"

void LED_Init(void) {
	// Enable GPIO Clocks (GPIOA = bit 0, GPIOC = bit 2)
	RCC->AHB2ENR |= (5UL<<0);

	// Initialize Green LED (PA5)
	// Set PA5 to output mode (01)
	GPIOA->MODER |=  (1UL<<10);
	GPIOA->MODER &= ~(1UL<<11);

	// Set PA5 output type to push-pull
	GPIOA->OTYPER &= ~(1UL<<5);

	// Set PA5 to no pull-up, no pull-down (00)
	GPIOA->PUPDR &= ~(1UL<<10);
	GPIOA->PUPDR &= ~(1UL<<11);
}

void Green_LED_Off(void) {
	GPIOA->ODR &= ~(1UL<<5);
}

void Green_LED_On(void) {
	GPIOA->ODR |= (1UL<<5);
}

void Green_LED_Toggle(void) {
	GPIOA->ODR ^= (1UL<<5);
}
