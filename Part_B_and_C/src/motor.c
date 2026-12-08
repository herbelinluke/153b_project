/*
 * ECE 153B
 *
 * Name(s):
 * Section:
 * Project
 */

#include "stm32l476xx.h"
#include "motor.h"
//select pin 5,6,8,9
static const uint32_t MASK = (1U << 5) | (1U << 6) | (1U << 8) | (1U << 9);

//msb is gpioa11, 2nd msb is gpioa12, 2ndlsb is gpiob11, lsb is gpiob12

static const uint32_t HalfStep[8] = {0b0110, 0b0100, 0b0101, 0b0001, 0b1001, 0b1000, 0b1010, 0b0010};//TODO



//dire = 0 is clockwise, dire = 1 is counter clockwise, dire = 2 is to stop
static volatile int8_t dire = 2;
static volatile uint8_t step = 0;

void Motor_Init(void) {	
	//enable pin A and B and C
	RCC->AHB2ENR |= RCC_AHB2ENR_GPIOCEN;
	
	//Configure pins to output
	GPIOC->MODER &= ~GPIO_MODER_MODE5;
	GPIOC->MODER |= GPIO_MODER_MODE5_0;
	GPIOC->MODER &= ~GPIO_MODER_MODE6;
	GPIOC->MODER |= GPIO_MODER_MODE6_0;
	GPIOC->MODER &= ~GPIO_MODER_MODE8;
	GPIOC->MODER |= GPIO_MODER_MODE8_0;
	GPIOC->MODER &= ~GPIO_MODER_MODE9;
	GPIOC->MODER |= GPIO_MODER_MODE9_0;
	
	//Set output to fast
	GPIOC->OSPEEDR &= ~GPIO_OSPEEDR_OSPEED5;
	GPIOC->OSPEEDR |= GPIO_OSPEEDR_OSPEED5_1;
	GPIOC->OSPEEDR &= ~GPIO_OSPEEDR_OSPEED6;
	GPIOC->OSPEEDR |= GPIO_OSPEEDR_OSPEED6_1;
	GPIOC->OSPEEDR &= ~GPIO_OSPEEDR_OSPEED8;
	GPIOC->OSPEEDR |= GPIO_OSPEEDR_OSPEED8_1;
	GPIOC->OSPEEDR &= ~GPIO_OSPEEDR_OSPEED9;
	GPIOC->OSPEEDR |= GPIO_OSPEEDR_OSPEED9_1;
	
	//Set output pins to push pull
	GPIOC->OTYPER &= ~MASK;
	
	//Set pins to no pull up no pulldown
	GPIOC->PUPDR &= ~GPIO_PUPDR_PUPDR5;
	GPIOC->PUPDR &= ~GPIO_PUPDR_PUPDR6;
	GPIOC->PUPDR &= ~GPIO_PUPDR_PUPDR8;
	GPIOC->PUPDR &= ~GPIO_PUPDR_PUPDR9;
}

void rotate(void) {
	uint32_t current_step = HalfStep[step];
	//conditional to help wrap integers around to not exceed 0 and 7
	if (dire == 2) {
		return;
	}
	if(dire == 1) {
		if(step != 0) {
			step--;
		} else { 
			step = 7;
		}
	} 
	else if (dire == 0){
		if(step != 7) {
			step++;
		} else {
			step = 0;
		}
	}
	
	//pc5 A'
	if (current_step & 0b1000U) {
			GPIOC->ODR |= GPIO_ODR_OD5;
	} else {
			GPIOC->ODR &= ~GPIO_ODR_OD5;
	}

	//pc6 A
	if (current_step & 0b0100U) {
			GPIOC->ODR |= GPIO_ODR_OD6;
	}else {
			GPIOC->ODR &= ~GPIO_ODR_OD6;
	}

	//pc8 B'
	if (current_step & 0b0010U) {
			GPIOC->ODR |= GPIO_ODR_OD8;
	} else{
			GPIOC->ODR &= ~GPIO_ODR_OD8;
	}

	// pc9 B
	if (current_step & 0b0001U) {
			GPIOC->ODR |= GPIO_ODR_OD9;
	} else {
			GPIOC->ODR &= ~GPIO_ODR_OD9;
	}
	
}

void setDire(int8_t direction) {
	//direction = 0 | clockwise
	//direction = 1 | counterclockwise
	//direction = 2 | stop
	if (direction == 0){
		dire = 0;
	} else if (direction == 1) {
		dire = 1;
	}	else if (direction == 2){
		dire = 2;
	}
}
	


