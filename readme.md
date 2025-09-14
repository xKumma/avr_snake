# Concept 
An interpretation of the classic snake game played on a 8x8 LED matrix display using a joystick on the Arduino UNO, but without the use of the Arduino framework, making use of bare metal programming straight to the AtMega328p processor.

---
## Components:
- Arduino Uno R3
- Breadboard
- [HW-504 Joystick Module](https://components101.com/modules/joystick-module)
- [SN74HC595 8-Bit Shift Register](https://www.ti.com/lit/ds/symlink/sn74hc595.pdf)
- [A-1588AS 8x8 LED Matrix](http://www.toplightusa.com/product/pdf/A-1588AS.pdf)
- Passive Piezo Buzzer
- [B10K Potentiometer](https://components101.com/resistors/potentiometer)
- 220 Ohm Resistor (x8)
- Wires/cables
---
## Minimal Requirements:
- **Control of at least 1 LED**
	- I'll be using a 8x8 LED Matrix as a display for the game.
	  
- **Detection of a button press on at least one of the buttons**
	- The joystick module I'm using has a built in switch. This will be used for confirming options like starting the game. 
	  
- **Use of the buzzer**
	- Used for game sounds and tune.
	  
- **Control of the 8-segment display (use of the KdG libraries is allowed)**
	- Not used, for displaying information to the user, I'll use the LED Matrix (mostly for the game), and Serial communication (mostly for the menu).
	  
- **Use of the ADC**
	- A Potentiometer will used to set a seed at the start of the game.
	- The joystick's 2 axis well be read using ADC.
	  
- **Your own, self-written library/libraries**
	- I'll be using libraries I've made/collected(from provided example code) during the course extended by functionality required for working with my additional components.
	  
- **Use of pointers and dynamic memory allocation**
	- I'll be using a pointer to pass around array values.
	  
- **Parameter “by value” and “by reference”**
	- Will be used in game logic, mainly for working with the snake itself.
	  
- **Use of interrupts**
	- Will be used for detecting the joystick switch being pressed for confirming options.
	- Flags will be trigger by interrupts to control runtime functionality.
	  
- **Use of timers**
	- The runtime loop will be running on a timer.
	  
- **Use of the serial communication with the connected computer
	- Most of the game will be viewed in the Serial Monitor.
- **Use of arrays,  structs and macros**
	- Will be used in the game logic and possibly libraries.
---
## Wiring:
- VCC and Ground are connected from the Arduino board to the breadboard's busses.
  
- The pins of the LED Matrix are rerouted on the breadboard
	- 8 of them (Columns) are connected to the 8-Bit Shift register's Qx pins trough the 
	  8 Resistors
	- The remaining 8 (Rows) are connected to the Arduino's digital pins (D6-D13)
	  
- The Shift Register is connected to the Ground and VCC busses. 
	- The ~SRCLR(10) pin is also connected to the VCC bus.
	- The ~EO(13) pin is connected to the Ground bus
	- The SER(14), RCLK(12) and SRCLK(11) pins are connected to the Arduino's digital 
	  pins (D3, D4, and D5)
	  
- The Joystick module is connected to the VCC and Ground busses
	- The 2 axis pins (VRx & VRy) are rerouted and connected to the Arduino's analog 
	  pins (A1, A2)
	- The SW pin is rerouted and connected to the Arduino's D2 pin
	  
- The Buzzer is connected straight to the Arduino's A0 and GROUND pins
  
- The Potentiometer is connected to the VCC and GROUND busses, and the middle pin is 
  connected to the Arduino's A3 pin

## Wiring Diagram:
### Display rerouting:
![Display Wiring](documentation/display_wiring.png)
### Whole diagram:
![Wiring Diagram](documentation/wiring.png)

---
## Display logic

Due to how the display is wired, pins are rotated 90deg. This means that even though the ROW pins are connected straight to the Arduino board, they'll actually be driving the columns. The COL pins are connected to the shift register.

To control which LEDs should light up I use a framebuffer. This is just an array of 8bytes, where logic-wise each element is a columns, and the bits are rows. Which also rotates the image 90deg. This rotation is part of the logic.

| Frame                                                                                                                               | Actually is (Physical)                                                                                                                                               |
| ----------------------------------------------------------------------------------------------------------------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `0b00000001,`<br>`0b00000011,`<br>`0b00000111,`<br>`0b00001111,`<br>`0b00011111,`<br>`0b00111111,`<br>`0b01111111,`<br>`0b11111111` | `+ + + + + + + +`<br>`- + + + + + + +`<br>`- - + + + + + +`<br>`- - - + + + + +`<br>`- - - - + + + +`<br>`- - - - - + + +`<br>`- - - - - - + +`<br>`- - - - - - - +` |

To handle the rotation from wiring the display rotated, the program knows where to send the data for each row and column based on a config object that I give to the library during initialization. In the custom struct I just give it a "pinmap" so that it knows where on the Arduino (avr translation internally) it should send the different signals.

```c
typedef struct {
	int dataPin;
	int latchPin;
	int clockPin;
	int columnPins[8];
	int rowBits[8];
} MatrixConfig;
```


Because we are actually only displaying one row at a time, we need to switch through them very quickly to trick the eye into seeing multiple rows. To achieve this we need a high refresh rate. The display gets updated based on a flag (like most things in this project). The flag is set by a 1kHz timer. In the actual runtime loops, I just call `drawMatrix()` when the flag is set. This gives me a display that does not flicker, and the brightness difference between the 1st to be updated and last to be updated rows is not too big.

---
## Game Logic

### Snake Data Structure
The snake's body is stored in a fixed-size circular buffer of segments (Vector2).
```c
typedef struct {
	uint8_t x; // X position
	uint8_t y; // Y position
} Vector2; // Segment
```

By keeping track of which segment is the head (`headIndex`) and the length of the snake, we can easily and efficiently get to each segment of the snake. To "add" new segments I just increment the `headIndex` and set the correct position, only updating one element of the array each move. If the snake does not grow with a move, the tail segment does not get modified, just ignored. It only gets modified once the `headIndex` has wrapped around the buffer and lands on this old "tail".

This avoids costly operations where I would have to modify each segment, leading to an increasingly worse performance the longer the snake gets.


### Updates
As mentioned above, I use 1kHz **Timer0** to refresh the display. I also use a timer to control the update rate of the game.

Due to OCR limitations being an 8bit value on **Timer2**, I could not get the desired 60Hz, but I was able to get 120Hz, which I use as a tick counter, and based on the amount of tick i trigger different flags.

I want a 60Hz update rate for the joystick and 30Hz for the game. I'm giving the joystick a higher refresh rate to prevent edge cases, where the game might update before the joystick input is properly handled.

To achieve this rates, I set the joystick flag every 2nd tick (120/2 = 60Hz) and the game flag every 4th tick (120/4 = 30Hz).
```c
ISR(TIMER2_COMPA_vect) {
	tickCount++;
	if (tickCount % 2 == 0) {
		joystickUpdate = true; // Every second tick is a joystick update
	}
	
	if (tickCount >= 4) { // 4 ticks = 2 joystick reads, 1 game update
		gameUpdate = true; // Every 4 ticks is a game update
		tickCount = 0;
	}
}
```

This timer-controlled approach allows everything to run smooth with pretty precise timings and with the different parts of the code influencing each other minimally.

---
## Libraries
For this project I had to make a few libraries to control the different components. I tried to make them as generic as I could, meaning they should be pretty "plug-and-play" with other projects too, with none or minimal changes.

The most specific one would be the matrix one, but only because people usually use 2 shift registers to control matrices in this way. If I were to do a different project with the same config (8x8 matrix and 1 register), i should be able to just drop this lib in and use it. That was my goal for all the libraries.

### AVR_Helper.h
To make pin manipulation more flexible and cleaner, I use a lightweight helper library built around a simple `AvrPin` struct.

Each `AvrPin` stores pointers to the relevant `PORTx`, `PINx`, and `DDRx` registers, along with the bit index of the pin. 
```c
typedef struct {
    volatile uint8_t* port;
    volatile uint8_t* pin;
    volatile uint8_t* ddr;
    uint8_t bit;
} AvrPin;
```
These values get automatically filled by a `resolvePin()` function based on a provided Arduino pin number.
This allows me to write generic functions that can read from, write to, or configure any pin on the AVR without hardcoding register names or even having to think about them, making work a lot more efficient, as i just need to know which physical pin something is connected to, and more pleasant.

It also adds a few things to help with debugging.

I use this library as part of other libraries, but that's just for convenience. I can easily make all the functions that accept an `AvrPin` param require the actual 8bit values and only use this helper lib in the "middle man", that being main.c in this project. I actually did that with the input library.

### Input.h
This is a very simple library that just writes (enables) and read digital or analog inputs. 
It uses the `PCINTx` vectors for switch detection which allows the connection of a switch to every digital pin on the board. Because of how `PCINTx` works we have to check which pin exactly was changed (pressed), but that's not complicated.
```c
ISR(PCINT2_vect) {
	uint8_t changed = PIND ^ prevPIND;
	prevPIND = PIND;
	
	if (changed & (1 << PD2)) { // Check if the switch pin changed
		switchPressed = readSwitch(PIND, SWITCH_PIN); // 
	}
}
```

You can have different flags for the different pins.

### Buzzer.h
This library handles tone generation using **Timer1** in **CTC mode**. It’s used to play simple square-wave tones through a pin (preferably digital, but works with analog pins).

When `tone()` is called, it calculates the compare value for **Timer1** to toggle the buzzer pin at the given frequency using a prescaler of 8. The output itself is done manually inside the **Timer1** ISR using `writeToAvrPin()` to flip the pin state.

`tone()` is used in `note()`, which plays a tone for a duration, and is used in `playSound()`, which takes a "melody", a 2D array of frequencies with durations and loops through them with the `note()` function.

There is also a `notes.h` header file that just has some predefined "notes" which are just frequencies.
```c
#define NOTE_E6 1319
#define NOTE_F6 1397
#define NOTE_FS6 1480
#define NOTE_G6 1568
#define NOTE_GS6 1661
```

To be honest, this library was the least fun to write and I don't even like the way it works, because it is actually blocking the main execution loop while its playing a sound. This can really mess logic the same way delay functions do. However for this project I deemed the small inconsistencies negligible so I didn't bother trying to make it "run in the background".
```c
void note(unsigned int frequency, unsigned long duration) {
	tone(frequency);
	
	unsigned long start = millis();
	while ((millis() - start) < duration) {
	// let interrupts run to generate tone / because of this line
	}
	
	noTone();
}
```

### Matrix.h
This library handles the LED matrix rendering using a framebuffer and a 74HC595 shift register. It abstracts away the wiring logic and allows me to simply pass an 8-byte framebuffer, where each element represents one column of the display.

To draw a frame the program:
1. Clears the matrix
2. Converts each column of the framebuffer to a `bits` byte, remapped using `rowBits[]`
```c
uint8_t bits = 0;

for (uint8_t row = 0; row < 8; row++) {
	if (framebuffer[col] & (1 << row)) {
		bits |= (1 << rowBits[row]); // match shift register wiring
	}
}
```
3. Shifts that byte out to the 74HC595 manually
```c
// Shift out
writeToAvrPin(shiftRegister.latchPin, LOW);
for (int b = 7; b >= 0; b--) {
	writeToAvrPin(shiftRegister.dataPin, (bits & (1 << b)) ? 1 : 0);
	writeToAvrPin(shiftRegister.clockPin, HIGH);
	writeToAvrPin(shiftRegister.clockPin, LOW);
}

writeToAvrPin(shiftRegister.latchPin, HIGH);
```
4. Activates the current column line by pulling it low

The actual wiring is abstracted away thanks to `avr_helper`, and the bit ordering can be changed without touching the rendering logic.

