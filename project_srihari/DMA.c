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
	RCC->AHB1ENR |= (1UL << 0);
	tx->CCR &= ~(1UL << 0);
	tx->CCR &= ~(1UL << 14);
	tx->CCR |= (1UL << 4);
	tx->CCR &= ~(3UL << 8);
	tx->CCR &= ~(3UL << 12);
	tx->CCR &= ~(3UL << 10);
	tx->CCR |= (1UL << 7);
	tx->CCR &= ~(1UL << 6);
	tx->CCR &= ~(1UL << 5);
	tx->CCR &= ~(1UL << 3);
	tx->CCR &= ~(1UL << 2);
	tx->CCR &= ~(1UL << 1);
	tx->CPAR = (uint32_t)&(uart->TDR);
	if (uart == USART1) {
		DMA1_CSELR->CSELR &= ~(15UL << 12);
		DMA1_CSELR->CSELR |= (2UL << 12);
	}
	else {
		DMA1_CSELR->CSELR &= ~(15UL << 24);
		DMA1_CSELR->CSELR |= (2UL << 24);
	}
	
	
}
