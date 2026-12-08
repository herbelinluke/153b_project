#include "UART.h"

void UART1_Init(void) {
	RCC->APB2ENR |= RCC_APB2ENR_USART1EN;
	RCC->CCIPR &= ~RCC_CCIPR_USART1SEL;
	RCC->CCIPR |= RCC_CCIPR_USART1SEL_0;
}

void UART2_Init(void) {
	RCC->APB1ENR1 |= RCC_APB1ENR1_USART2EN;
	RCC->CCIPR &= ~RCC_CCIPR_USART2SEL;
	RCC->CCIPR |= RCC_CCIPR_USART2SEL_0;
}

void UART1_GPIO_Init(void) {
	RCC->AHB2ENR |= RCC_AHB2ENR_GPIOBEN;
	
	GPIOB->OSPEEDR |= GPIO_OSPEEDR_OSPEED6;
	GPIOB->OSPEEDR |= GPIO_OSPEEDR_OSPEED7; //part a finished
	GPIOB->OTYPER  &= ~GPIO_OTYPER_IDR_6;
	GPIOB->OTYPER  &= ~GPIO_OTYPER_IDR_7; //part b finished
	GPIOB->MODER &= ~GPIO_MODER_MODE6;
	GPIOB->MODER |= GPIO_MODER_MODE6_1;
	GPIOB->MODER &= ~GPIO_MODER_MODE7;
	GPIOB->MODER |= GPIO_MODER_MODE7_1; //set to alternative function
	
	GPIOB->AFR[0] |= GPIO_AFRL_AFSEL6;
	GPIOB->AFR[0] &= ~GPIO_AFRL_AFSEL6_3;
	GPIOB->AFR[0] |= GPIO_AFRL_AFSEL7;
	GPIOB->AFR[0] &= ~GPIO_AFRL_AFSEL7_3;
	
	GPIOB->PUPDR  &= ~GPIO_PUPDR_PUPD6;
	GPIOB->PUPDR  &= ~GPIO_PUPDR_PUPD7;//clear pupdr to no pullup no pulldown
	GPIOB->PUPDR  |= GPIO_PUPDR_PUPD6_0;
	GPIOB->PUPDR  |= GPIO_PUPDR_PUPD7_0; //set both pa 2 and pa 3 to pull up]
}

void UART2_GPIO_Init(void) {
	RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN;
	
	GPIOA->OSPEEDR |= GPIO_OSPEEDR_OSPEED2;
	GPIOA->OSPEEDR |= GPIO_OSPEEDR_OSPEED3; //part a finished
	GPIOA->OTYPER  &= ~GPIO_OTYPER_IDR_2;
	GPIOA->OTYPER  &= ~GPIO_OTYPER_IDR_3; //part b finished
	GPIOA->MODER &= ~GPIO_MODER_MODE2;
	GPIOA->MODER |= GPIO_MODER_MODE2_1;
	GPIOA->MODER &= ~GPIO_MODER_MODE3;
	GPIOA->MODER |= GPIO_MODER_MODE3_1; //set to alternative function
	
	GPIOA->AFR[0] |= GPIO_AFRL_AFSEL2;
	GPIOA->AFR[0] &= ~GPIO_AFRL_AFSEL2_3;
	GPIOA->AFR[0] |= GPIO_AFRL_AFSEL3;
	GPIOA->AFR[0] &= ~GPIO_AFRL_AFSEL3_3;
	
	GPIOA->PUPDR  &= ~GPIO_PUPDR_PUPD2;
	GPIOA->PUPDR  &= ~GPIO_PUPDR_PUPD3;//clear pupdr to no pullup no pulldown
	GPIOA->PUPDR  |= GPIO_PUPDR_PUPD2_0;
	GPIOA->PUPDR  |= GPIO_PUPDR_PUPD3_0; //set both pa 2 and pa 3 to pull up
}

void USART_Init(USART_TypeDef* USARTx) {
	USARTx->CR1 &= ~USART_CR1_UE; //disable USART to change settings
	
	USARTx->CR1 &= ~USART_CR1_M; //set bit width to 8 bits
	USARTx->CR1 &= ~USART_CR1_OVER8; //oversampling mode by 16
	USARTx->CR2 &= ~USART_CR2_STOP; //stop bit is 1 stop bit
	USARTx->BRR = 8333; //set the baud rate, flooring it from (80*10^6)/9600
	USARTx->CR1 |= USART_CR1_TE;
	USARTx->CR1 |= USART_CR1_RE;//part c, enable transmitter and receiver
	
	USARTx->CR1 |= USART_CR1_UE; //reenable USART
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
		USART_Delay(300);
	}
	while (!(USARTx->ISR & USART_ISR_TC));   		  // wait until TC bit is set
	USARTx->ISR &= ~USART_ISR_TC;
}   

void USART_Delay(uint32_t us) {
	uint32_t time = 100*us/7;    
	while(--time);   
}
