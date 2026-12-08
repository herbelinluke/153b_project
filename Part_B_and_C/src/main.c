/*
 * ECE 153B
 *
 * Name(s):
 * Section:
 * Project — Part C (developed on USART2 USB; switch to USART1 for HC-05 later)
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
#include <string.h>

static double absd(double v) {
	return (v < 0.0) ? -v : v;
}

/* 0 = ST-Link USART2 (USB Termite) — use this while bringing up Part C
 * 1 = HC-05 USART1 (PB6/PB7) — flip when Bluetooth is ready
 */
#define USE_BLUETOOTH 0

/* ---- Tunables (adjust on the bench) ---- */
#define TEMP_OPEN_C      28		/* open when temp goes above this */
#define TEMP_CLOSE_C     25		/* close when temp goes below this (Schmitt) */
#define ACC_POS_THRESH   0.75	/* |axis| near 1 g counts as at target */
#define DIR_OPEN         0		/* setDire() while opening — flip if motor is backwards */
#define DIR_CLOSE        1		/* setDire() while closing */
#define SAMPLE_MS        200
#define LED_BLINK_MS     500
#define CONSOLE_HOLD_MS  4000

typedef enum {
	DOOR_CLOSED = 0,
	DOOR_OPENING,
	DOOR_OPEN,
	DOOR_CLOSING
} door_state_t;

static char buffer[IO_SIZE];
static door_state_t door = DOOR_CLOSED;
static uint8_t temp_is_hot = 0;			/* Schmitt latch */
static uint32_t hold_until_ms = 0;		/* console override deadline */
static uint32_t last_sample_ms = 0;
static uint32_t last_led_ms = 0;
static int8_t last_printed_temp = -128;
static uint8_t moving = 0;

static void Init_USARTx(int x) {
	if (x == 1) {
		UART1_GPIO_Init();
		UART1_Init();
		USART_Init(USART1);
	} else {
		UART2_GPIO_Init();
		UART2_Init();
		USART_Init(USART2);
	}
}

static int8_t read_temperature(void) {
	uint8_t addr = (uint8_t)(0b1001000 << 1);
	uint8_t cmd = 0x00;
	uint8_t raw = 0;

	if (I2C_SendData(I2C1, addr, &cmd, 1) != 0) {
		return last_printed_temp;
	}
	if (I2C_ReceiveData(I2C1, addr, &raw, 1) != 0) {
		return last_printed_temp;
	}
	return (int8_t)raw;
}

static int door_is_closed(double y) {
	return (absd(y) >= ACC_POS_THRESH);
}

static int door_is_open(double z) {
	return (absd(z) >= ACC_POS_THRESH);
}

static void stop_motion(void) {
	setDire(2);
	moving = 0;
	LED_Off();
}

static void begin_open(const char *reason) {
	UART_print((char *)reason);
	door = DOOR_OPENING;
	moving = 1;
	last_led_ms = GetTick();
	LED_On();
	setDire(DIR_OPEN);
}

static void begin_close(const char *reason) {
	UART_print((char *)reason);
	door = DOOR_CLOSING;
	moving = 1;
	last_led_ms = GetTick();
	LED_On();
	setDire(DIR_CLOSE);
}

static void start_console_hold(void) {
	hold_until_ms = GetTick() + CONSOLE_HOLD_MS;
}

static int console_hold_active(void) {
	return ((int32_t)(GetTick() - hold_until_ms) < 0);
}

void UART_onInput(char* inputs, uint32_t size) {
	(void)size;
	if (inputs == NULL || inputs[0] == '\0') {
		return;
	}

	/* Console door commands (Part C). Also accept single-letter shortcuts. */
	if (inputs[0] == 'o' || inputs[0] == 'O' || strcmp(inputs, "open") == 0) {
		start_console_hold();
		if (door != DOOR_OPEN && door != DOOR_OPENING) {
			begin_open("Console: door opening.\r\n");
		} else {
			UART_print("Console: already open/opening — hold 4s.\r\n");
		}
		return;
	}

	if (inputs[0] == 'c' || inputs[0] == 'C' || strcmp(inputs, "close") == 0) {
		start_console_hold();
		if (door != DOOR_CLOSED && door != DOOR_CLOSING) {
			begin_close("Console: door closing.\r\n");
		} else {
			UART_print("Console: already closed/closing — hold 4s.\r\n");
		}
		return;
	}

	/* Optional Part A-style motor debug still available */
	if (inputs[0] == '0') {
		setDire(0);
		UART_print("debug: CW\r\n");
	} else if (inputs[0] == '1') {
		setDire(1);
		UART_print("debug: CCW\r\n");
	} else if (inputs[0] == '2') {
		stop_motion();
		UART_print("debug: stop\r\n");
	}
}

int main(void) {
	double x, y, z;
	int8_t temp;

	System_Clock_Init();
	Motor_Init();
	stop_motion();
	SysTick_Init();

#if USE_BLUETOOTH
	Init_USARTx(1);
#else
	Init_USARTx(2);
#endif

	LED_Init();
	LED_Off();
	SPI1_GPIO_Init();
	SPI1_Init();
	initAcc();
	I2C_GPIO_Init();
	I2C_Initialization();

	UART_print("Part C garage door (USART2 USB). Commands: open/o, close/c\r\n");
	UART_print("Homing to closed (Y ~ +/-1 g)...\r\n");

	/* Default position = closed; drive until accel says closed */
	readValues(&x, &y, &z);
	if (!door_is_closed(y)) {
		begin_close("Startup: door closing to home.\r\n");
	} else {
		door = DOOR_CLOSED;
		UART_print("Startup: door already closed.\r\n");
	}

	last_sample_ms = GetTick();

	while (1) {
		uint32_t now = GetTick();

		/* LED blinks every 0.5 s only while the door is moving */
		if (moving) {
			if ((now - last_led_ms) >= LED_BLINK_MS) {
				last_led_ms = now;
				LED_Toggle();
			}
		}

		/* 0.2 s sample period — non-blocking so UART/motor keep running */
		if ((now - last_sample_ms) < SAMPLE_MS) {
			continue;
		}
		last_sample_ms = now;

		temp = read_temperature();
		readValues(&x, &y, &z);

		if (temp != last_printed_temp) {
			last_printed_temp = temp;
			sprintf(buffer, "Temperature: %d C\r\n", (int)temp);
			UART_print(buffer);
		}

		/* Finish motion when accel reaches target */
		if (door == DOOR_OPENING && door_is_open(z)) {
			stop_motion();
			door = DOOR_OPEN;
			UART_print("Door opened.\r\n");
		} else if (door == DOOR_CLOSING && door_is_closed(y)) {
			stop_motion();
			door = DOOR_CLOSED;
			UART_print("Door closed.\r\n");
		}

		/* During console hold: keep sampling, but no temp-triggered motion */
		if (console_hold_active()) {
			continue;
		}

		/* Temperature Schmitt trigger (only when idle, not already moving) */
		if (door == DOOR_CLOSED || door == DOOR_OPEN) {
			if (!temp_is_hot && temp >= TEMP_OPEN_C) {
				temp_is_hot = 1;
				if (door == DOOR_CLOSED) {
					begin_open("Temperature too high. Door opening.\r\n");
				}
			} else if (temp_is_hot && temp <= TEMP_CLOSE_C) {
				temp_is_hot = 0;
				if (door == DOOR_OPEN) {
					begin_close("Temperature dropped. Door closing.\r\n");
				}
			}
		}
	}
}
