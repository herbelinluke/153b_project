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
#include "LED.h"
#include "DMA.h"
#include "UART.h"
#include "motor.h"
#include "SPI.h"
#include "I2C.h"
#include "accelerometer.h"
#include <stdio.h>
#include "string.h"
#include "math.h"


#define TC74_ADDR (0x48 << 1)
#define DIR_OPEN    1      // setDire value that opens the door (guess, swap later if wrong)
#define DIR_CLOSE   2
#define T_HIGH      30    // open above this (a few °C above room temp)
#define T_LOW       29    // close below this (a bit under T_HIGH)
#define AXIS_THRESH 0.9    // |Y| > this means closed, |Z| > this means open


static char buffer[IO_SIZE];
static uint8_t by_console;
typedef enum { CLOSED, OPENING, OPEN, CLOSING } DoorState;
static volatile DoorState state;
static volatile uint8_t cmd_request = 0;   // 0 = none, 1 = open, 2 = close

void enterState(DoorState new_state) {
	state = new_state;
	switch (state) {
		case (OPENING):
			setDire(DIR_OPEN);
			setBlinking(1);
			break;
		case (OPEN):
			setDire(0);
			setBlinking(0);
			if (by_console) { startHold(4000); by_console = 0; }
			break;
		case (CLOSING):
			setDire(DIR_CLOSE);
			setBlinking(1);
			break;
		case (CLOSED):
			setDire(0);
			setBlinking(0);
			if (by_console) { startHold(4000); by_console = 0; }
			break;
	}
}

void UART_onInput(char* inputs, uint32_t size) {
	char msg[64];
	
	for (uint32_t i = 0; i < (size); i++) {
		if (inputs[i] == '\r' || inputs[i] == '\n') {
			inputs[i] = '\0';
			break;
		}
	}
	if (strcmp(inputs, "open") == 0) {
		cmd_request = 1;
		sprintf(msg, "Console: Open Requested \r\n");
	}    
	else if (strcmp(inputs, "close") == 0)   {
		cmd_request = 2;
		sprintf(msg, "Console: Close Requested \r\n");
	}         
	else {
		sprintf(msg, "Unknown command: %s\r\n", inputs);
	}          
	UART_print(msg);	
}

int main(void) {
	// Switch System Clock = 80 MHz
	System_Clock_Init(); 
	Motor_Init();
	SysTick_Init();
	UART1_Init();
	LED_Init();	
	SPI1_GPIO_Init();
	SPI1_Init();
	initAcc();
	I2C_GPIO_Init();
	I2C_Initialization();
	double x, y, z;
	uint8_t cmd = 0x00, temp;
	
	
	sprintf(buffer, "Program Starts.\r\n");
	UART_print(buffer);
	
	I2C_ReceiveData(I2C1, TC74_ADDR, &temp, 1);
	readValues(&x, &y, &z);
	
	
	int8_t old_t = (int8_t)temp;
	
	
	if (fabs(y) > AXIS_THRESH) enterState(CLOSED);
	else {
		sprintf(buffer, "Calibrating: Closing Door \r\n");
		UART_print(buffer);
		enterState(CLOSING);
	}
	
	while(1) {
		// Temperature (I2C): send the read-temperature command, then read 1 byte
		if (I2C_SendData(I2C1, TC74_ADDR, &cmd, 1) < 0) {
			UART_print("I2C: no ACK from TC74\r\n");
			delay(200);
			continue;                      // skip the read so it can't hang
		}
		
		
		
		I2C_ReceiveData(I2C1, TC74_ADDR, &temp, 1);
		
		int8_t t = (int8_t) temp;
		readValues(&x, &y, &z);
		
		if (old_t != t) {
			sprintf(buffer, "Temp: %d C \r\n", t);
			UART_print(buffer);
			old_t = t;
		}
		
		if (cmd_request == 1 && (state == CLOSED || state == CLOSING)) {
			by_console = 1;
			enterState(OPENING);
		}
		if (cmd_request == 2 && (state == OPEN || state == OPENING)) {
			by_console = 1;
			enterState(CLOSING);
		}
		cmd_request = 0;
		
		
		switch (state) {
			case (OPENING):
				if (fabs(z) > AXIS_THRESH) {
					enterState(OPEN); 
					sprintf(buffer, "Door opened \r\n");
					UART_print(buffer);
				}
				break;
			case (CLOSING):
				if (fabs(y) > AXIS_THRESH) {
					enterState(CLOSED);
					sprintf(buffer, "Door closed \r\n");
					UART_print(buffer);
				}
				break;
			case (OPEN):
				if (!holdActive() && (t < T_LOW)) {
					sprintf(buffer, "Temperature too low, closing door \r\n");
					UART_print(buffer);
					enterState(CLOSING);
				}
				break;
			case (CLOSED):
				if (!holdActive() && (t > T_HIGH)) {
					sprintf(buffer, "Temperature too high, opening door \r\n");
					UART_print(buffer);
					enterState(OPENING);
				}
				break;
		}
		delay(200);
		
		
	}
}


