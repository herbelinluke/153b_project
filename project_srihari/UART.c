/*
 * ECE 153B
 *
 * Name(s):
 * Section:
 * Project
 */


#include "UART.h"
#include "DMA.h"
#include "string.h"

static volatile DMA_Channel_TypeDef * tx;
static IRQn_Type uart_irq;
static volatile char inputs[IO_SIZE];
static volatile uint8_t data_t_0[IO_SIZE];
static volatile uint8_t data_t_1[IO_SIZE];
static volatile uint32_t input_size = 0;
static volatile uint32_t pending_size = 0;
static volatile uint8_t * active = data_t_0;
static volatile uint8_t * pending = data_t_1;

#define SEL_0 1
#define BUF_0_EMPTY 2
#define BUF_1_EMPTY 4
#define BUF_0_PENDING 8
#define BUF_1_PENDING 16

void transfer_data(char ch);
void on_complete_transfer(void);


void UART1_Init(void) {
	// Enable clock for USART1
	RCC->APB2ENR |= (1UL<<14);

	// Select system clock as USART1 clock source (USART1SEL[1:0] = 01)
	RCC->CCIPR &= ~(3UL<<0);   // clear bits
	RCC->CCIPR |=  (1UL<<0);   // 01 = SYSCLK
	
	UART1_GPIO_Init();
	tx = DMA1_Channel4;
	uart_irq = USART1_IRQn;
	DMA_Init_UARTx(DMA1_Channel4, USART1);
	tx->CMAR = (uint32_t)active;
	USART_Init(USART1);
	USART1->CR3 |= (1UL << 7);
	USART1->CR1 |= (1UL << 5);
	USART1->CR1 |= (1UL << 6);
	NVIC_SetPriority(USART1_IRQn, 2);
	NVIC_EnableIRQ(USART1_IRQn);
}

void UART2_Init(void) {
	// Enable clock for USART2
	RCC->APB1ENR1 |= (1UL<<17);

	// Select system clock as USART2 clock source (USART2SEL[1:0] = 01)
	RCC->CCIPR &= ~(3UL<<2);   // clear bits
	RCC->CCIPR |=  (1UL<<2);   // 01 = SYSCLK
	
	UART2_GPIO_Init();
	tx = DMA1_Channel7;
	uart_irq = USART2_IRQn;
	DMA_Init_UARTx(DMA1_Channel7, USART2);
	DMA1_Channel7->CMAR = (uint32_t)active;
	USART_Init(USART2);
	USART2->CR3 |= (1UL << 7);
	USART2->CR1 |= (1UL << 5);
	USART2->CR1 |= (1UL << 6);
	NVIC_SetPriority(USART2_IRQn, 2);
	NVIC_EnableIRQ(USART2_IRQn);
}

void UART1_GPIO_Init(void) {
	// Enable GPIO port B clock for PB6 and PB7
	RCC->AHB2ENR |= (1UL<<1);

	// Set mode of PB6 and PB7 to alternate function (10)
	GPIOB->MODER &= ~(3UL<<12);
	GPIOB->MODER &= ~(3UL<<14);
	GPIOB->MODER |=  (2UL<<12);   // PB6
	GPIOB->MODER |=  (2UL<<14);   // PB7

	// Set alternate function to AF7 (USART1): PB6 = USART1_TX, PB7 = USART1_RX
	GPIOB->AFR[0] &= ~(15UL<<24);
	GPIOB->AFR[0] &= ~(15UL<<28);
	GPIOB->AFR[0] |=  (7UL<<24);  // PB6
	GPIOB->AFR[0] |=  (7UL<<28);  // PB7

	// Set output type to push-pull for PB6, PB7
	GPIOB->OTYPER &= ~(3UL<<6);

	// Set output speed to very high (11) for PB6, PB7
	GPIOB->OSPEEDR |= (15UL<<12);

	// Set PB6 and PB7 to pull-up (01)
	GPIOB->PUPDR &= ~(15UL<<12);
	GPIOB->PUPDR |=  (5UL<<12);
}

void UART2_GPIO_Init(void) {
	// Enable GPIO port A clock for PA2 and PA3
	RCC->AHB2ENR |= (1UL<<0);

	// Set mode of PA2 and PA3 to alternate function (10)
	GPIOA->MODER &= ~(3UL<<4);
	GPIOA->MODER &= ~(3UL<<6);
	GPIOA->MODER |=  (2UL<<4);    // PA2
	GPIOA->MODER |=  (2UL<<6);    // PA3

	// Set alternate function to AF7 (USART2): PA2 = USART2_TX, PA3 = USART2_RX
	GPIOA->AFR[0] &= ~(15UL<<8);
	GPIOA->AFR[0] &= ~(15UL<<12);
	GPIOA->AFR[0] |=  (7UL<<8);   // PA2
	GPIOA->AFR[0] |=  (7UL<<12);  // PA3

	// Set output type to push-pull for PA2, PA3
	GPIOA->OTYPER &= ~(3UL<<2);

	// Set output speed to very high (11) for PA2, PA3
	GPIOA->OSPEEDR |= (15UL<<4);

	// Set PA2 and PA3 to pull-up (01)
	GPIOA->PUPDR &= ~(15UL<<4);
	GPIOA->PUPDR |=  (5UL<<4);
}

void USART_Init(USART_TypeDef* USARTx) {
	// Disable USART before modifying settings (UE = 0)
	USARTx->CR1 &= ~(1UL<<0);

	// Set word length to 8 bits (M1:M0 = 00)
	USARTx->CR1 &= ~(1UL<<12);    // M0
	USARTx->CR1 &= ~(1UL<<28);    // M1

	// Set oversampling to 16 (OVER8 = 0)
	USARTx->CR1 &= ~(1UL<<15);

	// Set number of stop bits to 1 (STOP[13:12] = 00)
	USARTx->CR2 &= ~(3UL<<12);

	// Set baud rate to 9600: USARTDIV = 80 MHz / 9600 = 8333
	USARTx->BRR = 8333UL;

	// Enable transmitter (TE, bit 3) and receiver (RE, bit 2)
	USARTx->CR1 |= (3UL<<2);

	// Enable USART (UE = 1)
	USARTx->CR1 |= (1UL<<0);
}

/**
 * This function accepts a string that should be sent through UART
*/
void UART_print(char* data) {
	//Transfer char array to buffer
	//Check DMA status. If DMA is ready, send data
	//If DMA is not ready, put the data aside
	uint32_t len = strlen(data);
	if (len > IO_SIZE) len = IO_SIZE;
	NVIC_DisableIRQ(uart_irq);
	if ((tx->CCR & (1UL << 0)) == 0) {   
		memcpy((void*)active, data, len);
		tx->CNDTR = len;
		tx->CCR |= (1UL << 0);
	}
	else {
		if (pending_size + len <= IO_SIZE) {
			
			memcpy((void*)(pending + pending_size), data, len);
			pending_size += len;
		}
	}
	NVIC_EnableIRQ(uart_irq);
}

/**
 * This function should be invoked when a character is accepted through UART
*/
void transfer_data(char ch) {
	// Append character to input buffer.
	// If the character is end-of-line, invoke UART_onInput
	if (input_size < IO_SIZE - 1) {      // -1 leaves room for the '\0' below
    inputs[input_size++] = ch;
	}
	if (ch == '\n') {
		inputs[input_size] = '\0';
		UART_onInput((char*)inputs, input_size);
    input_size = 0;
	}
}

/**
 * This function should be invoked when DMA transaction is completed
*/
void on_complete_transfer(void) {
	// If there are pending data to send, switch active and pending buffer, and send data
	tx->CCR &= ~(1UL << 0);
	if (pending_size > 0) {
		volatile uint8_t * temp = active;  
		active = pending;
		pending = temp;
		tx->CMAR = (uint32_t)active;
		tx->CNDTR = (uint32_t)pending_size;
		pending_size = 0;
		tx->CCR |= (1UL << 0);
	}
}

void USART1_IRQHandler(void){
	// When receive a character, invoke transfer_data
	// When complete sending data, invoke on_complete_transfer
	if (USART1->ISR & (1UL << 3)) USART1->ICR = (1UL << 3);
	if (USART1->ISR & (1UL << 6)) {
		USART1->ICR = (1UL << 6);
		on_complete_transfer();
	}
	if (USART1->ISR & (1UL << 5)) {
		transfer_data(USART1->RDR & 0xFF);
	}
}

void USART2_IRQHandler(void){
	// When receive a character, invoke transfer_data
	// When complete sending data, invoke on_complete_transfer
	if (USART2->ISR & (1UL << 3)) USART2->ICR = (1UL << 3);
	if (USART2->ISR & (1UL << 6)) {
		USART2->ICR = (1UL << 6);
		on_complete_transfer();
	}
	if (USART2->ISR & (1UL << 5)) {
		transfer_data(USART2->RDR & 0xFF);
	}
}
