#include "UART.h"
#include "stm32l476xx.h"

void UART1_Init(void) {
	// Enable clock for USART1
	RCC->APB2ENR |= (1UL<<14);

	// Select system clock as USART1 clock source (USART1SEL[1:0] = 01)
	RCC->CCIPR &= ~(3UL<<0);   // clear bits
	RCC->CCIPR |=  (1UL<<0);   // 01 = SYSCLK
}

void UART2_Init(void) {
	// Enable clock for USART2
	RCC->APB1ENR1 |= (1UL<<17);

	// Select system clock as USART2 clock source (USART2SEL[1:0] = 01)
	RCC->CCIPR &= ~(3UL<<2);   // clear bits
	RCC->CCIPR |=  (1UL<<2);   // 01 = SYSCLK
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

uint8_t USART_Read (USART_TypeDef * USARTx) {
	// SR_RXNE (Read data register not empty) bit is set by hardware
	while (!(USARTx->ISR & USART_ISR_RXNE));  // Wait until RXNE (RX not empty) bit is set
	// USART resets the RXNE flag automatically after reading DR
	return ((uint8_t)(USARTx->RDR & 0xFF));
	// Reading USART_DR automatically clears the RXNE flag
}

void USART_Write(USART_TypeDef * USARTx, uint8_t *buffer, uint32_t nBytes) {
	int i;
	// TXE is cleared by a write to the USART_DR register.
	// TXE is set by hardware when the content of the TDR
	// register has been transferred into the shift register.
	for (i = 0; i < nBytes; i++) {
		while (!(USARTx->ISR & USART_ISR_TXE));   	// wait until TXE (TX empty) bit is set
		// Writing USART_DR automatically clears the TXE flag
		USARTx->TDR = buffer[i] & 0xFF;
		USART_Delay(40000);   // increased from 300 for Bluetooth (lab step 3.3.4)
	}
	while (!(USARTx->ISR & USART_ISR_TC));   		  // wait until TC bit is set
	USARTx->ISR &= ~USART_ISR_TC;
}

void USART_Delay(uint32_t us) {
	uint32_t time = 100*us/7;
	while(--time);
}
