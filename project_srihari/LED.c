/*
 * ECE 153B
 *
 * Name(s):
 * Section:
 * Lab: 6B
 */

#include "LED.h"


#define LED_PIN 5

void LED_Init(void){
	RCC->AHB2ENR |= (1UL<<0);
	
	// Initialize Green LED
	//set gpio a to output mode
    GPIOA->MODER |= (1UL<<10);
    GPIOA->MODER &=~ (1UL<<11);
    //set output type to push pull
    GPIOA->OTYPER &= ~(1UL<<5);

    //set pull up pull down setting to no pull up pull down
    GPIOA->PUPDR &=~ (1UL<<10);
    GPIOA->PUPDR &=~ (1UL<<11);
}

void LED_On(void){
	GPIOA->ODR |= (1UL<<5);
}

void LED_Off(void){
	GPIOA->ODR &= ~(1UL<<5);
}

void LED_Toggle(void){
	GPIOA->ODR ^= (1UL<<5);
}
