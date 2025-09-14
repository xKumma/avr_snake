#ifndef INPUT_H
#define INPUT_H

#include <stdint.h>
#include <stdbool.h>

void initADC();

void enableSwitch(volatile uint8_t* ddr, volatile uint8_t* port, uint8_t bit);
void enableSwitchInterrupt(volatile uint8_t* ddr, volatile uint8_t* port, uint8_t bit);

uint8_t readSwitch(volatile uint8_t* pin, uint8_t bit);
uint16_t readADC(uint8_t channel);

#endif