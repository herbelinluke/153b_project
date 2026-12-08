#include "SPI.h"
#include "SysTimer.h"
#include "accelerometer.h"

void accWrite(uint8_t addr, uint8_t val){
	uint16_t command = addr & 0x3F;
  uint16_t frame = (command << 8) | val;

  SPI_Transfer_Data(frame);
}

uint8_t accRead(uint8_t addr){
  uint16_t command = (addr & 0x3F) | 0x80;
  uint16_t received = SPI_Transfer_Data(command << 8);

  return (uint8_t)(received & 0xFF);
}

void initAcc(void){
  accWrite(0x2D, 0x00);
	
  accWrite(0x2C, 0x0A);
	
  accWrite(0x31, 0x08);
  accWrite(0x2D, 0x08);
}

void readValues(double* x, double* y, double* z){
    uint8_t xLow  = accRead(0x32);
    uint8_t xHigh = accRead(0x33);
    uint8_t yLow  = accRead(0x34);
    uint8_t yHigh = accRead(0x35);
    uint8_t zLow  = accRead(0x36);
    uint8_t zHigh = accRead(0x37);

    int16_t rawX = (int16_t)(((uint16_t)xHigh << 8) | xLow);
	  int16_t rawZ = (int16_t)(((uint16_t)zHigh << 8) | zLow);
    int16_t rawY = (int16_t)(((uint16_t)yHigh << 8) | yLow);

    const double scale = 0.0039; 

    *x = rawX * scale;
    *y = rawY * scale;
    *z = rawZ * scale;
}
