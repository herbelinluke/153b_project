#include "I2C.h"

// Inter-integrated Circuit Interface (I2C)
// up to 100 Kbit/s in the standard mode, 
// up to 400 Kbit/s in the fast mode, and 
// up to 3.4 Mbit/s in the high-speed mode.

// Recommended external pull-up resistance is 
// 4.7 kOmh for low speed, 
// 3.0 kOmh for the standard mode, and 
// 1.0 kOmh for the fast mode
	
//===============================================================================
//                        I2C GPIO Initialization
//===============================================================================
void I2C_GPIO_Init(void) {
	// PB8 = I2C1_SCL, PB9 = I2C1_SDA (AF4) — avoid PB6/PB7 (Bluetooth USART1)
	RCC->AHB2ENR |= RCC_AHB2ENR_GPIOBEN;

	GPIOB->OSPEEDR |= GPIO_OSPEEDR_OSPEED8 | GPIO_OSPEEDR_OSPEED9;

	// Open-drain for I2C
	GPIOB->OTYPER |= GPIO_OTYPER_OT8 | GPIO_OTYPER_OT9;

	GPIOB->MODER &= ~(GPIO_MODER_MODE8 | GPIO_MODER_MODE9);
	GPIOB->MODER |= GPIO_MODER_MODE8_1 | GPIO_MODER_MODE9_1;

	// AFRH: pin8 bits[3:0], pin9 bits[7:4] = AF4
	GPIOB->AFR[1] &= ~(GPIO_AFRH_AFSEL8 | GPIO_AFRH_AFSEL9);
	GPIOB->AFR[1] |= GPIO_AFRH_AFSEL8_2 | GPIO_AFRH_AFSEL9_2;

	GPIOB->PUPDR &= ~(GPIO_PUPDR_PUPD8 | GPIO_PUPDR_PUPD9);
	GPIOB->PUPDR |= GPIO_PUPDR_PUPD8_0 | GPIO_PUPDR_PUPD9_0;
}
	
#define I2C_TIMINGR_PRESC_POS	28
#define I2C_TIMINGR_SCLDEL_POS	20
#define I2C_TIMINGR_SDADEL_POS	16
#define I2C_TIMINGR_SCLH_POS	8
#define I2C_TIMINGR_SCLL_POS	0

//===============================================================================
//                          I2C Initialization
//===============================================================================
void I2C_Initialization(void){
	uint32_t OwnAddr = 0x90; // Lab 4 value

	RCC->APB1ENR1 |= RCC_APB1ENR1_I2C1EN;
	RCC->CCIPR &= ~RCC_CCIPR_I2C1SEL;
	RCC->CCIPR |= RCC_CCIPR_I2C1SEL_0;	// SYSCLK

	RCC->APB1RSTR1 |= RCC_APB1RSTR1_I2C1RST;
	RCC->APB1RSTR1 &= ~RCC_APB1RSTR1_I2C1RST;

	I2C1->CR1 &= ~I2C_CR1_PE;
	I2C1->CR1 &= ~I2C_CR1_ANFOFF;
	I2C1->CR1 &= ~I2C_CR1_DNF;
	I2C1->CR2 &= ~I2C_CR2_ADD10;
	I2C1->CR2 |= I2C_CR2_AUTOEND;
	I2C1->CR2 |= I2C_CR2_NACK;

	I2C1->TIMINGR =
		(7U << I2C_TIMINGR_PRESC_POS) |
		(10U << I2C_TIMINGR_SCLDEL_POS) |
		(12U << I2C_TIMINGR_SDADEL_POS) |
		(40U << I2C_TIMINGR_SCLH_POS) |
		(46U << I2C_TIMINGR_SCLL_POS);

	I2C1->OAR1 &= ~I2C_OAR1_OA1EN;
	I2C1->OAR1 &= ~I2C_OAR1_OA1MODE;
	I2C1->OAR1 &= ~I2C_OAR1_OA1;
	I2C1->OAR1 |= OwnAddr;
	I2C1->OAR1 |= I2C_OAR1_OA1EN;
	I2C1->CR1 |= I2C_CR1_PE;
}

//===============================================================================
//                           I2C Start
//=============================================================================== 
int8_t I2C_Start(I2C_TypeDef * I2Cx, uint32_t DevAddress, uint8_t Size, uint8_t Direction) {	
	uint32_t tmpreg = 0;

	tmpreg = I2Cx->CR2;
	
	tmpreg &= (uint32_t)~((uint32_t)(I2C_CR2_SADD | I2C_CR2_NBYTES | I2C_CR2_RELOAD | I2C_CR2_AUTOEND | I2C_CR2_RD_WRN | I2C_CR2_START | I2C_CR2_STOP));
	
	if (Direction == READ_FROM_SLAVE)
		tmpreg |= I2C_CR2_RD_WRN;
	else
		tmpreg &= ~I2C_CR2_RD_WRN;
		
	tmpreg |= (uint32_t)(((uint32_t)DevAddress & I2C_CR2_SADD) | (((uint32_t)Size << 16 ) & I2C_CR2_NBYTES));
	
	tmpreg |= I2C_CR2_START;
	
	I2Cx->CR2 = tmpreg; 
	
   	return 0;
}

//===============================================================================
//                           I2C Stop
//=============================================================================== 
void I2C_Stop(I2C_TypeDef * I2Cx){
	I2Cx->CR2 |= I2C_CR2_STOP;
	while( (I2Cx->ISR & I2C_ISR_STOPF) == 0 );
	I2Cx->ICR |= I2C_ICR_STOPCF;	// clear STOPF so the next transaction can start
}

//===============================================================================
//                           Wait for the bus is ready
//=============================================================================== 
void I2C_WaitLineIdle(I2C_TypeDef * I2Cx){
	while( (I2Cx->ISR & I2C_ISR_BUSY) == I2C_ISR_BUSY );
}

//===============================================================================
//                           I2C Send Data
//=============================================================================== 
int8_t I2C_SendData(I2C_TypeDef * I2Cx, uint8_t DeviceAddress, uint8_t *pData, uint8_t Size) {
	int i;
	
	if (Size <= 0 || pData == NULL) return -1;
	
	I2C_WaitLineIdle(I2Cx);
	
	if (I2C_Start(I2Cx, DeviceAddress, Size, WRITE_TO_SLAVE) < 0 ) return -1;

	for (i = 0; i < Size; i++) {
		// Must also exit on NACK — otherwise a missing sensor hangs forever (no LED, no UART)
		while ((I2Cx->ISR & I2C_ISR_TXIS) == 0 && (I2Cx->ISR & I2C_ISR_NACKF) == 0);
		if (I2Cx->ISR & I2C_ISR_NACKF) {
			I2Cx->ICR |= I2C_ICR_NACKCF;
			I2C_Stop(I2Cx);
			return -1;
		}
		I2Cx->TXDR = pData[i] & I2C_TXDR_TXDATA;
	}
	
	while((I2Cx->ISR & I2C_ISR_TC) == 0 && (I2Cx->ISR & I2C_ISR_NACKF) == 0);
	
	if( (I2Cx->ISR & I2C_ISR_NACKF) != 0 ) {
		I2Cx->ICR |= I2C_ICR_NACKCF;
		I2C_Stop(I2Cx);
		return -1;
	}

	I2C_Stop(I2Cx);
	return 0;
}


//===============================================================================
//                           I2C Receive Data
//=============================================================================== 
int8_t I2C_ReceiveData(I2C_TypeDef * I2Cx, uint8_t DeviceAddress, uint8_t *pData, uint8_t Size) {
	int i;
	
	if(Size <= 0 || pData == NULL) return -1;

	I2C_WaitLineIdle(I2Cx);

	I2C_Start(I2Cx, DeviceAddress, Size, READ_FROM_SLAVE);
						  	
	for (i = 0; i < Size; i++) {
		while ((I2Cx->ISR & I2C_ISR_RXNE) == 0 && (I2Cx->ISR & I2C_ISR_NACKF) == 0);
		if (I2Cx->ISR & I2C_ISR_NACKF) {
			I2Cx->ICR |= I2C_ICR_NACKCF;
			I2C_Stop(I2Cx);
			return -1;
		}
		pData[i] = I2Cx->RXDR & I2C_RXDR_RXDATA;
	}
	
	while((I2Cx->ISR & I2C_ISR_TC) == 0 && (I2Cx->ISR & I2C_ISR_NACKF) == 0);
	if (I2Cx->ISR & I2C_ISR_NACKF) {
		I2Cx->ICR |= I2C_ICR_NACKCF;
		I2C_Stop(I2Cx);
		return -1;
	}
	
	I2C_Stop(I2Cx);
	
	return 0;
}
