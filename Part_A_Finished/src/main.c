/*
 * ECE 153B
 *
 * Name(s):
 * Section:
 * Project
 */

#include "stm32l476xx.h"
#include "SysClock.h"
#include "SysTimer.h"
#include "UART.h"
#include "motor.h"
#include <stdio.h>

int main(void) {
	char user_input;
	// Switch System Clock = 80 MHz
	System_Clock_Init(); 
	Motor_Init();
	setDire(2);
	SysTick_Init();
	UART2_GPIO_Init();
	UART2_Init();
	USART_Init(USART2);//TODO
	
	printf("0: clockwise, 1: counterclockwise, 2: stop\n");
	
	printf("Program Starts.\r\n");
	while(1) {
		user_input = USART_Read(USART2);
		if (user_input == '0') {
			setDire(0);
			printf("currently clockwise rotation\n");
		} 
		else if (user_input == '1') {
			setDire(1);
			printf("currently counter clockwise rotation\n");
		}
		else if (user_input == '2') {
			setDire(2);
			printf("stopped rotation\n");
		}

	}
}


