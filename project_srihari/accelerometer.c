#include "SPI.h"
#include "SysTimer.h"
#include "accelerometer.h"

void accWrite(uint8_t addr, uint8_t val){
	//0x3f selects for lower 6 bits since first two bits need to be 0 
	// for write (0) and multiple-byte (always 0)
	uint16_t frame = ((uint16_t)(addr & 0x3F) << 8) | val;
	SPI_Transfer_Data(frame);
}

uint8_t accRead(uint8_t addr){
	// access SPI_Transfer_Data
	uint16_t frame = (uint16_t)((addr & 0x3F) | 0x80) << 8;
	uint16_t received = SPI_Transfer_Data(frame);
	return (uint8_t)received;
}

void initAcc(void){
	// set full range mode
	accWrite(0x2C, 0x0A); //100 Hz rate

	accWrite(0x31, 0x08); //full resolution mode
	// enable measurement
	accWrite(0x2D, 0x08);
}

void readValues(double* x, double* y, double* z){
	// TODO
	// find scaler from data sheet
	double scale = 0.004;
	// read values into x,y,z using accRead
	    uint8_t lo, hi;

		lo = accRead(0x32);
		hi = accRead(0x33);
		*x = (int16_t)(((uint16_t)hi << 8) | lo) * scale;

		lo = accRead(0x34);
		hi = accRead(0x35);
		*y = (int16_t)(((uint16_t)hi << 8) | lo) * scale;

		lo = accRead(0x36);
		hi = accRead(0x37);
		*z = (int16_t)(((uint16_t)hi << 8) | lo) * scale;

		
}