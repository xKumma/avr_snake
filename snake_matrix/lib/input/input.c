#include "input.h"
#include <stdbool.h>
#include <stdint.h>

#include <util/delay.h> 
#include <avr/io.h>
#include <avr/interrupt.h>

void initADC() {
  ADMUX |= (1 << REFS0); // Use AVcc as reference

  ADCSRA |= (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0); // Prescaler 128
  ADCSRA |= (1 << ADEN); // Enable ADC
}

void enableSwitch(volatile uint8_t* ddr, volatile uint8_t* port, uint8_t bit) {
    *ddr &= ~(1 << bit); // Enable input for switch
    *port |= (1 << bit); // Activate pull-up for switch
}

void enableSwitchInterrupt(volatile uint8_t* ddr, volatile uint8_t* port, uint8_t bit) {
  enableSwitch(ddr, port, bit); // Enable the switch

  if (port == &PORTD) {
      PCICR |= (1 << PCIE2);
      PCMSK2 |= (1 << bit);
  } else if (port == &PORTB) {
      PCICR |= (1 << PCIE1);
      PCMSK1 |= (1 << bit);
  } else if (port == &PORTC) {
      PCICR |= (1 << PCIE0);
      PCMSK0 |= (1 << bit);
  }

  sei(); // Enable global interrupts
}

uint8_t readSwitch(volatile uint8_t *pin, uint8_t bit) {
  return !(*pin & (1 << bit));
}

uint16_t readADC(uint8_t channel) {
  if (channel > 5) return 0; // Invalid channel, return 0

  ADMUX = (ADMUX & 0xF0) | (channel & 0x0F); // Ensure REFS bits stay intact
  ADCSRA |= (1 << ADSC); // Start conversion

  loop_until_bit_is_clear(ADCSRA, ADSC); // Wait for conversion to complete

  return ADC;
}
