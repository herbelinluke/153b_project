/*
 * ECE 153B
 *
 * Name(s):
 * Section:
 * Lab: 4A
 */


#include "stm32l476xx.h"
#include "LED.h"
#include "SysClock.h"
#include "UART.h"
#include <string.h>
#include <stdio.h>

// Initializes USARTx
// USART2: UART Communication with Termite
// USART1: Bluetooth Communication with Phone
void Init_USARTx(int x) {
	if(x == 1) {
		UART1_Init();
		UART1_GPIO_Init();
		USART_Init(USART1);
	} else if(x == 2) {
		UART2_Init();
		UART2_GPIO_Init();
		USART_Init(USART2);
	} else {
		// Do nothing...
	}
}

char rxByte;

int main(void) {
	System_Clock_Init(); // Switch System Clock = 80 MHz
	LED_Init();
	

	// 1 = Bluetooth (USART1), 2 = Termite (USART2)
	// Must match the lines enabled in UART_printf.c
	int config = 1;

	// Initialize UART -- change the argument depending on the part you are working on
	Init_USARTx(config);

	while(1) {
		printf("Enter Y/y to turn LED on, N/n to turn it off:\r\n");

		// Leading space skips whitespace, so CR/LF sent by the terminal is ignored
		if(scanf(" %c", &rxByte) == 1) {
			if(rxByte == 'Y' || rxByte == 'y') {
				Green_LED_On();
				printf("Green LED turned on\r\n");
			}
			else if(rxByte == 'N' || rxByte == 'n') {
				Green_LED_Off();
				printf("Green LED turned off\r\n");
			}
			else {
				printf("Invalid command '%c'. Please try again with Y, y, N, or n.\r\n", rxByte);
			}
		}

		// Re-initialize UART after every transaction to clear any overrun
		// from extra bytes sent by the HC-05 (lab step 3.3.5)
		Init_USARTx(config);
	}
}
