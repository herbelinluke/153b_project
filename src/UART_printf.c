#include "UART.h"
#include <stdio.h>

// Implement a dummy __FILE struct, which is called with the FILE structure.
struct _FILE {
	int dummy;
};

// We have to define FILE if prinf is used
FILE __stdout;
FILE __stdin;

// Must match "config" in main.c:
//   Termite (USB)  -> config = 2, use the USART2 lines
//   Bluetooth      -> config = 1, use the USART1 lines

// Retarget printf() to USART1/USART2
int fputc(int ch, FILE *f) {
	uint8_t c;
	c = ch & 0x00FF;
	USART_Write(USART1, (uint8_t *)&c, 1); // Comment out for part 1 (Termite)
	//USART_Write(USART2, (uint8_t *)&c, 1); // Comment out for part 2 (Bluetooth)
	return(ch);
}

// Retarget scanf() to USART1/USART2
int fgetc(FILE *f) {
	uint8_t rxByte;
	rxByte = USART_Read(USART1); // Comment out for part 1 (Termite)
	//rxByte = USART_Read(USART2); // Comment out for part 2 (Bluetooth)
	return rxByte;
}
