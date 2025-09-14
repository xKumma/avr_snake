#ifndef AVR_HELPER_H
#define AVR_HELPER_H

/*
  AVR Helper
  This library provides a way to map Arduino pins to AVR pins.
  It allows to set pin modes and resolve pin structures for direct AVR manipulation while using Arduino Pin numbers upstream.
*/

#include <stdint.h>
#include <stdbool.h>

#define NULL ((void*)0)
#define HIGH 0b11111111
#define LOW  0b00000000

#define BYTE_TO_BINARY_PATTERN "%c%c%c%c%c%c%c%c"
#define BYTE_TO_BINARY(byte)  \
  ((byte) & 0x80 ? '1' : '0'), \
  ((byte) & 0x40 ? '1' : '0'), \
  ((byte) & 0x20 ? '1' : '0'), \
  ((byte) & 0x10 ? '1' : '0'), \
  ((byte) & 0x08 ? '1' : '0'), \
  ((byte) & 0x04 ? '1' : '0'), \
  ((byte) & 0x02 ? '1' : '0'), \
  ((byte) & 0x01 ? '1' : '0') 

typedef struct {
    volatile uint8_t* ddr;
    volatile uint8_t* port;
    volatile uint8_t* pin;
    uint8_t bit;
} AvrPin;


extern volatile uint32_t millisCounter; // Global variable to keep track of milliseconds

uint32_t millis();

AvrPin resolvePin(uint8_t arduinoPin, bool isAnalog);
void setAvrPinOutput(AvrPin pin);
void setAvrPinInput(AvrPin pin);
void writeToAvrPin(AvrPin pin, uint8_t value);

/*
  For use with Arduino pin numbers straight
  Not good for use in loops as it resolves the pin internally every time, using more resources
  Cache the resolved pin in a variable if you need to use it frequintly
*/
void setPinOutput(uint8_t arduinoPin, bool isAnalog);
void setPinInput(uint8_t arduinoPin, bool isAnalog);
void writeToPin(uint8_t arduinoPin, uint8_t value, bool isAnalog);


#endif