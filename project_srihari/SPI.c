#include "SPI.h"
#include "SysTimer.h"
#include "stm32l476xx.h"

void SPI1_GPIO_Init(void) {
	// Enable the GPIO Clock
	// Set PA4, PB3, PB4, and PB5 to Alternative Functions, and configure their AFR to SPI1
	// Set GPIO Pins to: Very High Output speed, Output Type Push-Pull, and No Pull-Up/Down

	//Enable clock
	RCC->AHB2ENR |= (3UL<<0);

	//Set PA4, PB3, PB4, and PB5 mode to Alternative Function mode

	//PA4
	GPIOA->MODER &=~ (3UL<<8);
	GPIOA->MODER |= (1UL<<9);

	//PB3,4,5
	GPIOB->MODER &=~ (63UL<<6);
	GPIOB->MODER |= (42UL<<6);

	//Configure AFR to SPI1
	GPIOA->AFR[0] |= (5UL<<16);
	GPIOB->AFR[0] |= (5UL<<12);
	GPIOB->AFR[0] |= (5UL<<16);
	GPIOB->AFR[0] |= (5UL<<20);

	//Configure speed to very high output speed
	GPIOA->OSPEEDR |= (3UL<<8);
	GPIOB->OSPEEDR |= (63UL<<6);

	//Set output type to push pull
	GPIOA->OTYPER &=~ (1UL<<4);
	GPIOB->OTYPER &=~ (7UL<<3);

	//Set pupdr to no pull up down
	GPIOA->PUPDR &=~ (3UL<<8);
	GPIOB->PUPDR &=~ (63UL<<6);


}


void SPI1_Init(void){
	// Enable SPI clock and Reset SPI
	RCC->APB2ENR |= (1UL<<12); //enable clock
	RCC->APB2RSTR |= (1UL<<12); //reset spi
	RCC->APB2RSTR &=~ (1UL<<12); 
	// Disable SPI
	SPI1->CR1 &=~ (1UL<<6);
	// Configure for Full Duplex Communication
	SPI1->CR1 &=~ (1UL<<10);
	// Configure for 2-line Unidirectional Data Mode
	SPI1->CR1 &=~ (1UL<<15);
	// Disable Output in Bidirectional Mode
	SPI1->CR1 &=~ (1UL<<14);
	// Set Frame Format: MSB First, 16-bit, Motorola Mode
	SPI1->CR1 &=~ (1UL<<7); //msb first
	SPI1->CR2 |= (15UL<<8); //16 bit
	SPI1->CR2 &=~ (1UL<<4); //motorola mode
	// Configure Clock. Read DataSheet for required value
	SPI1->CR1 |= (3UL<<0); //set CPOL and CPHA to 1
	// Set Baud Rate Prescaler to 16
	SPI1->CR1 |= (3UL<<3); //set clock (80 Mhz) to be prescaled by 16
	// Disable Hardware CRC Calculation
	SPI1->CR1 &=~ (1UL<<13);
	// Set as Master
	SPI1->CR1 |= (1UL<<2);
	// Disable Software Slave Management
	SPI1->CR1 &=~ (1UL<<9);
	// Enable NSS Pulse Management
	SPI1->CR2 |= (1UL<<3);
	// Enable Output
	SPI1->CR2 |= (1UL<<2);
	// Set FIFO Reception Threshold to 1/2
	SPI1->CR2 &=~ (1UL<<12);
	// Enable SPI
	SPI1->CR1 |= (1UL<<6);
}

uint16_t SPI_Transfer_Data(uint16_t write_data){
	// Wait for TXE (Transmit buffer empty)
	while((SPI1->SR & SPI_SR_TXE) == 0){}
	// Write data
	SPI1->DR = write_data;
	// Wait for not busy
	while((SPI1->SR  & SPI_SR_BSY) != 0){}
	// Wait for RXNE (Receive buffer not empty)
	while((SPI1->SR & SPI_SR_RXNE) == 0){}

	// Read data
	return (uint16_t)SPI1->DR; // TODO
}