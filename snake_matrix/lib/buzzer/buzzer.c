#include "buzzer.h"

#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "avr_helper.h"

static bool toneActive = false;

void tone(uint16_t frequency) {
    if (frequency == 0) return;

    toneActive = true;

    setAvrPinOutput(tonePin);

    uint16_t compareValue = (F_CPU / (2UL * 8 * frequency)) - 1;

    if (compareValue > 65535) {
        printf("Tone too low: %u Hz not supported on Timer1\n", frequency);
        return;
    }

    OCR1A = compareValue;

    TCCR1A = 0; // Normal mode
    TCCR1B = (1 << WGM12) | (1 << CS11); // CTC mode, Prescaler 8

    TIMSK1 |= (1 << OCIE1A); // Enable compare match interrupt

    sei(); // Enable global interrupts
}


void noTone() {
    TIMSK1 &= ~(1 << OCIE1A);
    toneActive = 0;
}


ISR(TIMER1_COMPA_vect) {
    if (toneActive) {
        static uint8_t state = 0;
        state = !state;
        writeToAvrPin(tonePin, state);
    }
}

void note(unsigned int frequency, unsigned long duration) {
  tone(frequency);
  unsigned long start = millis();
  while ((millis() - start) < duration) {
    // let interrupts run to generate tone
  }  
  noTone();
}

void playSound(unsigned int melody[][2], uint16_t noteCount) {
    for (int i = 0; i < noteCount; i++) {
        //printf("Playing note %d: %u Hz for %u ms\n", i, melody[i][0], melody[i][1]);
        note(melody[i][0], melody[i][1]);
    }
}