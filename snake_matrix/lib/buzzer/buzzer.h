#ifndef BUZZER_H
#define BUZZER_H

#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdbool.h>
#include <stdint.h>

#include "avr_helper.h"

AvrPin tonePin;

void tone(uint16_t frequency);
void noTone();

void note(unsigned int frequency, unsigned long duration);

void playSound(unsigned int melody[][2], uint16_t noteCount);

#endif