#include "UART.h"

void UART2_Init(void) {
	// For USART2 - TX pin = PA2, RX pin = PA3
	RCC->APB1ENR1 |= RCC_APB1ENR1_USART2EN;	// enable USART2 clock in peripehral clock reg
	
	RCC->CCIPR &= ~RCC_CCIPR_USART2SEL; 		// select sys clock as USART2 clock source in peripheral indep. clock config reg
	RCC->CCIPR |= RCC_CCIPR_USART2SEL_0;		// bits (01) uses sys clock
}

void UART2_GPIO_Init(void) {
	RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN;	  	// enable GPIOA clock for PA2 and PA3
	
	GPIOA->MODER &= ~GPIO_MODER_MODE2;
	GPIOA->MODER |= GPIO_MODER_MODE2_1;     	// set PA2 to alternate function mode (10)
	GPIOA->AFR[0] |= (GPIO_AFRL_AFSEL2);
	GPIOA->AFR[0] &= ~(GPIO_AFRL_AFSEL2_3);		// set to AF7 (0111)

	GPIOA->MODER &= ~GPIO_MODER_MODE3;     
	GPIOA->MODER |= GPIO_MODER_MODE3_1;     	// set PA3 to alternate function mode (10)
	GPIOA->AFR[0] |= (GPIO_AFRL_AFSEL3);
	GPIOA->AFR[0] &= ~(GPIO_AFRL_AFSEL3_3);		// set to AF7 (0111)
	
	GPIOA->OSPEEDR |= GPIO_OSPEEDR_OSPEED2;		// set PA2 to operate at high speed
	GPIOA->OSPEEDR |= GPIO_OSPEEDR_OSPEED3;		// set PA3 to operate at high speed
	
	GPIOA->OTYPER &= ~GPIO_OTYPER_OT2;	    	// set PA2 to push-pull
	GPIOA->OTYPER &= ~GPIO_OTYPER_OT3;				// set PA3 to push-pull
	
	GPIOA->PUPDR &= ~GPIO_PUPDR_PUPD2;	
	GPIOA->PUPDR |= GPIO_PUPDR_PUPD2_0;				// set PA2 to pull-up

	GPIOA->PUPDR &= ~GPIO_PUPDR_PUPD3;
	GPIOA->PUPDR |= GPIO_PUPDR_PUPD3_0;				// set PA3 to pull-up
}

void USART_Init(USART_TypeDef* USARTx) {
  // 1. Ensure USART is disabled before configuring
  USARTx->CR1 &= ~USART_CR1_UE;  		// Clear the UE bit in CR1 to disable USART

  // 2. Configure word length to 8 bits, oversampling mode to 16, and 1 stop bit
  USARTx->CR1 &= ~USART_CR1_M;   		// Set word length to 8 bits
  USARTx->CR1 &= ~USART_CR1_OVER8;  // Set oversampling to 16 (OVER8 = 0)
  USARTx->CR2 &= ~USART_CR2_STOP;   // Set 1 stop bit (STOP = 00)

  // 3. Set the baud rate to 9600 (assuming a typical clock frequency, adjust as necessary)
  USARTx->BRR = 8333;    // USARTDIV = f_clk / Baud Rate --> (80 * 10^6) / (9600)

  // 4. Enable USART, TX (transmitter), RX (receiver)
  USARTx->CR1 |= USART_CR1_UE | USART_CR1_TE | USART_CR1_RE;  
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
	for (uint32_t i = 0; i < nBytes; i++) {
		while (!(USARTx->ISR & USART_ISR_TXE));   	// wait until TXE (TX empty) bit is set
		// Writing USART_DR automatically clears the TXE flag 	
		USARTx->TDR = buffer[i] & 0xFF;
		USART_Delay(300);
	}
	while (!(USARTx->ISR & USART_ISR_TC));   		  // wait until TC bit is set
	USARTx->ISR = USART_ICR_TCCF;
}   

void USART_Delay(uint32_t us) {
	uint32_t time = 100*us/7;    
	while(--time);   
}
