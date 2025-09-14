#include "matrix.h"

#include <avr/io.h>
#include <stdbool.h>

#include "avr_helper.h"

typedef struct {
  AvrPin dataPin;   // SER
  AvrPin latchPin;  // RCLK
  AvrPin clockPin;  // SRCLK
} ShiftRegister;

static ShiftRegister shiftRegister;

static AvrPin colAvrPins[8];
static int rowBits[8];

void configureMatrix(MatrixConfig* config) {
  for (int col = 0; col < 8; col++) { colAvrPins[col] = resolvePin(config->columnPins[col], false); }

  for (int bit = 0; bit < 8; bit++) { rowBits[bit] = config->rowBits[bit]; }

  shiftRegister.dataPin = resolvePin(config->dataPin, false); 
  shiftRegister.latchPin = resolvePin(config->latchPin, false);
  shiftRegister.clockPin = resolvePin(config->clockPin, false);
}

void initMatrix() {
 // 74HC595 pins
  setAvrPinOutput(shiftRegister.dataPin);
  setAvrPinOutput(shiftRegister.latchPin);
  setAvrPinOutput(shiftRegister.clockPin);

  // Column pins
  for (int i = 0; i < 8; i++) {
    setAvrPinOutput(colAvrPins[i]);
    writeToAvrPin(colAvrPins[i], HIGH);
  }
}

void drawMatrix(const uint8_t framebuffer[8]) {
  // Send each col of the framebuffer
  for (int col = 0; col < 8; col++) {
    clearMatrix();

    uint8_t bits = 0;
    for (uint8_t row = 0; row < 8; row++) {
        if (framebuffer[col] & (1 << row)) {
            bits |= (1 << rowBits[row]);  // match shift register wiring
        }
    }

    // Shift out
    writeToAvrPin(shiftRegister.latchPin, LOW);
    for (int b = 7; b >= 0; b--) {
        writeToAvrPin(shiftRegister.dataPin, (bits & (1 << b)) ? 1 : 0); 
        writeToAvrPin(shiftRegister.clockPin, HIGH);
        writeToAvrPin(shiftRegister.clockPin, LOW);
    }
    writeToAvrPin(shiftRegister.latchPin, HIGH);

    // Activate current row (sink)
    writeToAvrPin(colAvrPins[col], LOW);
  }
  clearMatrix();  // Clear the matrix after drawing
}


void clearMatrix() {
  for (int i = 0; i < 8; i++) {
    writeToAvrPin(colAvrPins[i], HIGH);
  }
}