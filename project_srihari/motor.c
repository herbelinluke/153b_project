/*
 * ECE 153B
 *
 * Name(s):
 * Section:
 * Project
 */

#include "stm32l476xx.h"
#include "motor.h"

static const uint32_t MASK = (27UL<<5);//TODO
static const uint32_t HalfStep[8] = {
	(17UL<<5),
	(1UL<<5),
	(3UL<<5),
	(1UL<<6),
	(5UL<<6),
	(1UL<<8),
	(3UL<<8),
	(1UL<<9)};//TODO

static volatile int8_t dire = 0;
static volatile uint8_t step = 0;

void Motor_Init(void)
{
    // Enable clock for GPIOC
    RCC->AHB2ENR |= (1UL << 2);

    // Set PC5, PC6, PC8, and PC9 as outputs 

    // PC5
    GPIOC->MODER |=  (1UL << 10);
    GPIOC->MODER &= ~(1UL << 11);

    // PC6
    GPIOC->MODER |=  (1UL << 12);
    GPIOC->MODER &= ~(1UL << 13);

    // PC8
    GPIOC->MODER |=  (1UL << 16);
    GPIOC->MODER &= ~(1UL << 17);

    // PC9
    GPIOC->MODER |=  (1UL << 18);
    GPIOC->MODER &= ~(1UL << 19);

    // Set output speed to fast 

    // PC5
    GPIOC->OSPEEDR &= ~(1UL << 10);
    GPIOC->OSPEEDR |=  (1UL << 11);

    // PC6
    GPIOC->OSPEEDR &= ~(1UL << 12);
    GPIOC->OSPEEDR |=  (1UL << 13);

    // PC8
    GPIOC->OSPEEDR &= ~(1UL << 16);
    GPIOC->OSPEEDR |=  (1UL << 17);

    // PC9
    GPIOC->OSPEEDR &= ~(1UL << 18);
    GPIOC->OSPEEDR |=  (1UL << 19);

    // Set all four pins to push-pull 
    GPIOC->OTYPER &= ~(1UL << 5);  // PC5
    GPIOC->OTYPER &= ~(1UL << 6);  // PC6
    GPIOC->OTYPER &= ~(1UL << 8);  // PC8
    GPIOC->OTYPER &= ~(1UL << 9);  // PC9

    // Set all four pins to no pull-up or pull-down 

    // PC5
    GPIOC->PUPDR &= ~(1UL << 10);
    GPIOC->PUPDR &= ~(1UL << 11);

    // PC6
    GPIOC->PUPDR &= ~(1UL << 12);
    GPIOC->PUPDR &= ~(1UL << 13);

    // PC8
    GPIOC->PUPDR &= ~(1UL << 16);
    GPIOC->PUPDR &= ~(1UL << 17);

    // PC9
    GPIOC->PUPDR &= ~(1UL << 18);
    GPIOC->PUPDR &= ~(1UL << 19);
}

void rotate(void) {
	if(dire == 1){
		step = (step == 7) ? 0 : (step + 1);
	}
	else if(dire == 2){
		step = (step == 0) ? 7 : (step - 1);
	}
	else{
		return;
	}
	GPIOC->ODR = (GPIOC->ODR & ~MASK) | HalfStep[step];
}

void setDire(int8_t direction) {
	if(direction >= 0 && direction <= 2)
		dire = direction;
}