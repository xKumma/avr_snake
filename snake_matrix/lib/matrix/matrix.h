#ifndef MATRIX_H
#define MATRIX_H

/*
  Matrix
  This library is used to control a A-1588AS 8x8 LED matrix with one 74HC595 shift register.
  The register controls the column pins of the matrix.
*/

#include <stdint.h>

typedef struct {
    int dataPin;
    int latchPin;
    int clockPin;
    int columnPins[8];
    int rowBits[8];
} MatrixConfig;


void configureMatrix(MatrixConfig* config);
void initMatrix();
void drawMatrix(const uint8_t framebuffer[8]);
void clearMatrix();

#endif