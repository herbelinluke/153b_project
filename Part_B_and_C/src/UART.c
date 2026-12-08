/*
 * ECE 153B
 *
 * Name(s):
 * Section:
 * Project
 */


#include "UART.h"
#include "DMA.h"

static volatile DMA_Channel_TypeDef * tx;
static volatile USART_TypeDef * active_uart;
static volatile char inputs[IO_SIZE];
static volatile uint8_t data_t_0[IO_SIZE];
static volatile uint8_t data_t_1[IO_SIZE];
static volatile uint8_t input_size = 0;
static volatile uint32_t pending_size = 0;
static volatile uint8_t * active = data_t_0;
static volatile uint8_t * pending = data_t_1;
static volatile uint8_t tx_busy = 0;

void transfer_data(char ch);
void on_complete_transfer(void);

static uint32_t str_len(char *data) {
	uint32_t len = 0;
	while (data[len] != '\0' && len < IO_SIZE) {
		len++;
	}
	return len;
}

static void copy_to_buf(volatile uint8_t *dst, char *src, uint32_t len) {
	uint32_t i;
	for (i = 0; i < len; i++) {
		dst[i] = (uint8_t)src[i];
	}
}

static void start_dma_transfer(uint32_t len) {
	tx->CCR &= ~DMA_CCR_EN;

	if (tx == DMA1_Channel7) {
		DMA1->IFCR = DMA_IFCR_CGIF7;
	} else if (tx == DMA1_Channel4) {
		DMA1->IFCR = DMA_IFCR_CGIF4;
	}

	tx->CMAR = (uint32_t)active;
	tx->CNDTR = len;

	active_uart->ICR = USART_ICR_TCCF;
	active_uart->CR1 |= USART_CR1_TCIE;

	tx_busy = 1;
	tx->CCR |= DMA_CCR_EN;
}

void UART1_Init(void) {
	RCC->APB2ENR |= RCC_APB2ENR_USART1EN;
	RCC->CCIPR &= ~RCC_CCIPR_USART1SEL;
	RCC->CCIPR |= RCC_CCIPR_USART1SEL_0;

	tx = DMA1_Channel4;
	active_uart = USART1;
	DMA_Init_UARTx(DMA1_Channel4, USART1);
	tx->CMAR = (uint32_t)active;
}

void UART2_Init(void) {
	RCC->APB1ENR1 |= RCC_APB1ENR1_USART2EN;
	RCC->CCIPR &= ~RCC_CCIPR_USART2SEL;
	RCC->CCIPR |= RCC_CCIPR_USART2SEL_0;

	tx = DMA1_Channel7;
	active_uart = USART2;
	DMA_Init_UARTx(DMA1_Channel7, USART2);
	tx->CMAR = (uint32_t)active;
}

void UART1_GPIO_Init(void) {
	RCC->AHB2ENR |= RCC_AHB2ENR_GPIOBEN;

	GPIOB->MODER &= ~(GPIO_MODER_MODE6 | GPIO_MODER_MODE7);
	GPIOB->MODER |= GPIO_MODER_MODE6_1 | GPIO_MODER_MODE7_1;

	GPIOB->AFR[0] &= ~(GPIO_AFRL_AFSEL6 | GPIO_AFRL_AFSEL7);
	GPIOB->AFR[0] |= (7U << 24) | (7U << 28);

	GPIOB->OSPEEDR |= GPIO_OSPEEDR_OSPEED6 | GPIO_OSPEEDR_OSPEED7;
	GPIOB->OTYPER &= ~(GPIO_OTYPER_OT6 | GPIO_OTYPER_OT7);
	GPIOB->PUPDR &= ~(GPIO_PUPDR_PUPD6 | GPIO_PUPDR_PUPD7);
	GPIOB->PUPDR |= GPIO_PUPDR_PUPD6_0 | GPIO_PUPDR_PUPD7_0;
}

void UART2_GPIO_Init(void) {
	RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN;

	GPIOA->MODER &= ~(GPIO_MODER_MODE2 | GPIO_MODER_MODE3);
	GPIOA->MODER |= GPIO_MODER_MODE2_1 | GPIO_MODER_MODE3_1;

	GPIOA->AFR[0] &= ~(GPIO_AFRL_AFSEL2 | GPIO_AFRL_AFSEL3);
	GPIOA->AFR[0] |= (7U << 8) | (7U << 12);

	GPIOA->OSPEEDR |= GPIO_OSPEEDR_OSPEED2 | GPIO_OSPEEDR_OSPEED3;
	GPIOA->OTYPER &= ~(GPIO_OTYPER_OT2 | GPIO_OTYPER_OT3);
	GPIOA->PUPDR &= ~(GPIO_PUPDR_PUPD2 | GPIO_PUPDR_PUPD3);
	GPIOA->PUPDR |= GPIO_PUPDR_PUPD2_0 | GPIO_PUPDR_PUPD3_0;
}

void USART_Init(USART_TypeDef * USARTx) {
	USARTx->CR1 &= ~USART_CR1_UE;

	USARTx->CR1 &= ~USART_CR1_M;
	USARTx->CR1 &= ~USART_CR1_OVER8;
	USARTx->CR2 &= ~USART_CR2_STOP;

	USARTx->BRR = 8333;	// 80 MHz / 9600

	USARTx->CR1 |= USART_CR1_TE | USART_CR1_RE;
	USARTx->CR1 |= USART_CR1_UE;

	while ((USARTx->ISR & USART_ISR_TEACK) == 0);
	while ((USARTx->ISR & USART_ISR_REACK) == 0);

	USARTx->ICR = USART_ICR_TCCF | USART_ICR_ORECF | USART_ICR_FECF | USART_ICR_NCF;

	USARTx->CR1 &= ~USART_CR1_TCIE;
	USARTx->CR1 |= USART_CR1_RXNEIE;

	if (USARTx == USART1) {
		NVIC_ClearPendingIRQ(USART1_IRQn);
		NVIC_SetPriority(USART1_IRQn, 2);
		NVIC_EnableIRQ(USART1_IRQn);
	} else if (USARTx == USART2) {
		NVIC_ClearPendingIRQ(USART2_IRQn);
		NVIC_SetPriority(USART2_IRQn, 2);
		NVIC_EnableIRQ(USART2_IRQn);
	}
}

void UART_print(char* data) {
	uint32_t len = str_len(data);
	if (len == 0) {
		return;
	}

	if (tx_busy) {
		copy_to_buf(pending, data, len);
		pending_size = len;
	} else {
		copy_to_buf(active, data, len);
		start_dma_transfer(len);
	}
}

void transfer_data(char ch) {
	if (ch == '\n' || ch == '\r') {
		if (input_size > 0) {
			inputs[input_size] = '\0';
			UART_onInput((char *)inputs, input_size);
			input_size = 0;
		}
		return;
	}

	if (input_size < IO_SIZE - 1) {
		inputs[input_size++] = ch;
	}
}

void on_complete_transfer(void) {
	tx->CCR &= ~DMA_CCR_EN;

	if (pending_size > 0) {
		volatile uint8_t *tmp = active;
		active = pending;
		pending = tmp;

		uint32_t len = pending_size;
		pending_size = 0;
		start_dma_transfer(len);
	} else {
		tx_busy = 0;
		active_uart->CR1 &= ~USART_CR1_TCIE;
	}
}

static void usart_irq_common(USART_TypeDef * USARTx) {
	if (USARTx->ISR & USART_ISR_RXNE) {
		char ch = (char)(USARTx->RDR & 0xFF);
		transfer_data(ch);
	}

	if ((USARTx->ISR & USART_ISR_TC) && tx_busy) {
		USARTx->ICR = USART_ICR_TCCF;
		on_complete_transfer();
	} else if (USARTx->ISR & USART_ISR_TC) {
		USARTx->ICR = USART_ICR_TCCF;
	}
}

void USART1_IRQHandler(void) {
	usart_irq_common(USART1);
}

void USART2_IRQHandler(void) {
	usart_irq_common(USART2);
}
