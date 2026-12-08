/*
 * ECE 153B
 *
 * Name(s):
 * Section:
 * Project
 */
 
#include "DMA.h"
#include "SysTimer.h"

void DMA_Init_UARTx(DMA_Channel_TypeDef * tx, USART_TypeDef * uart) {
	// Enable DMA1 clock
	RCC->AHB1ENR |= RCC_AHB1ENR_DMA1EN;
	// Wait >= 20 us for DMA clock to settle (SysTick already running)
	delay(1);

	// Disable channel before configuring
	tx->CCR &= ~DMA_CCR_EN;

	// Memory-to-peripheral (UART), not memory-to-memory
	tx->CCR &= ~DMA_CCR_MEM2MEM;

	// Channel priority: high
	tx->CCR &= ~DMA_CCR_PL;
	tx->CCR |= DMA_CCR_PL_1;

	// Peripheral and memory data size: 8-bit (characters)
	tx->CCR &= ~DMA_CCR_PSIZE;
	tx->CCR &= ~DMA_CCR_MSIZE;

	// Peripheral address fixed (TDR); memory address increments
	tx->CCR &= ~DMA_CCR_PINC;
	tx->CCR |= DMA_CCR_MINC;

	// One-shot transfer (not circular)
	tx->CCR &= ~DMA_CCR_CIRC;

	// DIR = 1: read from memory (CMAR), write to peripheral (CPAR)
	tx->CCR |= DMA_CCR_DIR;

	// Peripheral address = USART TDR; CMAR/CNDTR set later in UART_print
	tx->CPAR = (uint32_t)&(uart->TDR);

	// Map DMA request: USART2_TX -> Ch7 req 2; USART1_TX -> Ch4 req 2
	if (tx == DMA1_Channel7) {
		DMA1_CSELR->CSELR &= ~DMA_CSELR_C7S;
		DMA1_CSELR->CSELR |= (2U << 24);	// request 2 = USART2_TX
	} else if (tx == DMA1_Channel4) {
		DMA1_CSELR->CSELR &= ~DMA_CSELR_C4S;
		DMA1_CSELR->CSELR |= (2U << 12);	// request 2 = USART1_TX
	}

	// Completion is handled by USART TC (per project PDF), not DMA TC
	tx->CCR &= ~(DMA_CCR_HTIE | DMA_CCR_TEIE | DMA_CCR_TCIE);

	// Enable USART DMA transmitter requests; leave channel EN=0 until UART_print
	uart->CR3 |= USART_CR3_DMAT;
}

void DMA1_Channel7_IRQHandler(void) {
	NVIC_ClearPendingIRQ(DMA1_Channel7_IRQn);
	DMA1->IFCR = DMA_IFCR_CGIF7;
}

void DMA1_Channel4_IRQHandler(void) {
	NVIC_ClearPendingIRQ(DMA1_Channel4_IRQn);
	DMA1->IFCR = DMA_IFCR_CGIF4;
}
