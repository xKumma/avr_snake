#include "avr_helper.h"
#include <avr/io.h>
#include <stdint.h>
#include <stdbool.h>

volatile uint32_t millisCounter = 0;

uint32_t millis() {
    return millisCounter;
}

AvrPin resolvePin(uint8_t arduinoPin, bool isAnalog) {
    AvrPin p = {NULL, NULL, NULL, 0xFF};

    if (isAnalog && arduinoPin <= 5) {
        p.port = &PORTC;
        p.ddr  = &DDRC;
        p.pin  = &PINC;
        p.bit  = arduinoPin;
    } 
    else {
        if (arduinoPin <= 7) {
            p.port = &PORTD;
            p.ddr  = &DDRD;
            p.pin  = &PIND;
            p.bit  = arduinoPin;
        } else if (arduinoPin <= 13) {
            p.port = &PORTB;
            p.ddr  = &DDRB;
            p.pin  = &PINB;
            p.bit  = arduinoPin - 8;
        }
    }

    return p;
}

void setAvrPinOutput(AvrPin pin) {
    if (pin.ddr) { *pin.ddr |= (1 << pin.bit); }
}

void setAvrPinInput(AvrPin pin) {
    if (pin.ddr) { *pin.ddr &= ~(1 << pin.bit); }
}

void writeToAvrPin(AvrPin pin, uint8_t value) {
    if (pin.port) {
        if (value) { *pin.port |= (1 << pin.bit); } 
        else { *pin.port &= ~(1 << pin.bit); }
    }
}

void setPinOutput(uint8_t arduinoPin, bool isAnalog) { setAvrPinOutput(resolvePin(arduinoPin, isAnalog)); }
void setPinInput(uint8_t arduinoPin, bool isAnalog) { setAvrPinInput(resolvePin(arduinoPin, isAnalog)); }
void writeToPin(uint8_t arduinoPin, uint8_t value, bool isAnalog) { writeToAvrPin(resolvePin(arduinoPin, isAnalog), value); }
