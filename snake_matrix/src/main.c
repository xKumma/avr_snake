#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdio.h>
#include <string.h>


#include "matrix.h"
#include "usart.h"
#include "input.h"
#include "buzzer.h"
#include "notes.h"
#include "avr_helper.h"

#define F_DISPLAY 1000UL // Display update freq
#define F_UPDATE 120UL // Game update freq

#define X_AXIS 1 // ADC channel for x-axis
#define Y_AXIS 2 // ADC channel for y-axis
#define DEADZONE_X 300 // Deadzone for x-axis
#define DEADZONE_Y 300 // Deadzone for y-axis
#define SWITCH_PIN 2 // Arduino Pin for the switch (button)

#define GRID_SIZE 8 // Size of the matrix/game grid (8x8)
#define MAX_SNAKE_LENGTH (GRID_SIZE * GRID_SIZE) // Maximum length of the snake
#define DEFAULT_SPEED 25 // Default speed of the snake in frames per move (30 frames = 1 second)
#define SPEED_INCREMENT 3 // At what length the snake speed is increased
#define MAX_SPEED 10 // Maximum speed of the snake in frames per move (15 frames = 0.5 seconds)

#define BUZZER_PIN 0 // Pin for the buzzer

#define SEPARATOR "====================================================================================================\n"


unsigned int eating_sound[][2] = {
  {NOTE_C5, 50},
  {NOTE_A4, 50},
  {NOTE_F4, 60},
};

unsigned int gameOverSound[][2] = {
  {NOTE_E4, 198},
  {NOTE_C4, 198},
  {NOTE_D3, 264},
  {NOTE_C3, 330}
};

unsigned int moveSound[][2] = {
  {NOTE_C5, 40}
};

/*
  Framebuffer
  This is the framebuffer for the matrix.
  It is a 8x8 matrix of 1s and 0s.
  The 1s are the pixels that are on, the 0s are the pixels that are off.
*/
uint8_t framebuffer[8] = {
  0b00000001,
  0b00000011,
  0b00000111,
  0b00001111,
  0b00011111,
  0b00111111,
  0b01111111,
  0b11111111
};

void clearBuffer() {
  memset(framebuffer, 0, sizeof(framebuffer));
}

uint16_t lastX = 0;
uint16_t lastY = 0;

// At what value the joystick is considered centered
uint16_t anchorX = 0;
uint16_t anchorY = 0;

void setupTimers() {
  // Timer0 for Display updates and time tracking (1kHz)
  TCCR0A = (1 << WGM01); // CTC mode
  TCCR0B = (1 << CS01) | (1 << CS00); // Prescaler 64

  OCR0A = (F_CPU / (64 * F_DISPLAY)) - 1; // 249 for 1000Hz

  TIMSK0 |= (1 << OCIE0A);  // Enable Timer1 compare match interrupt

  // Timer2 for Game updates
  TCCR2A = (1 << WGM21); // CTC mode
  TCCR2B = (1 << CS22) | (1 << CS21) | (1 << CS20); // Prescaler 1024
  OCR2A = (F_CPU / (1024 * F_UPDATE)) - 1; // 129 for 120Hz
  TIMSK2 |= (1 << OCIE2A);  // Enable Timer2 compare match interrupt

  sei();  // Enable global interrupts
}

volatile bool updateDisplay = false;
ISR(TIMER0_COMPA_vect) {
  updateDisplay = true;
  millisCounter++;
}

volatile uint8_t tickCount = 0;
volatile bool gameUpdate = false;
volatile bool joystickUpdate = false;
ISR(TIMER2_COMPA_vect) {
    tickCount++;
    if (tickCount % 2 == 0) {
      joystickUpdate = true; // Every second tick is a joystick update
    }
    if (tickCount >= 4) {  // 4 ticks = 2 joystick reads, 1 game update
      gameUpdate = true; // Every 4 ticks is a game update
      tickCount = 0;
    }
}


volatile uint8_t prevPIND = 0xFF;
volatile bool switchPressed = false;
ISR(PCINT2_vect) {
  uint8_t changed = PIND ^ prevPIND;
  prevPIND = PIND;

  if (changed & (1 << PD2)) { // Check if the switch pin changed
    // If another register is used, the bit will have to be
    // properly translated from the Arduino pin number
    // like in the resolvePin() function
    switchPressed = readSwitch(PIND, SWITCH_PIN);
  }
}

/*
  This is a bit overkill as i only need 10 bits for the ADC value,
  but the code is pretty much the same for all ranges up to 64bit
  and could technically be scaled to any size, if you have a grid big enough
*/
void buildFrameBinary(uint64_t value, uint8_t* framebuffer) {
  clearBuffer();

  for (int i = 0; i < 64; i++) {
    int bitIndex = 63 - i; // Reverse the order of bits
    int col = i % 8;
    int row = i / 8;
    if (value & ((uint64_t)1 << bitIndex)) { // Check if the bit is set
      framebuffer[col] |= (1 << row);
    }
  }
}

void init() {
  MatrixConfig config = {
    // SHIFT REGISTER (Arduino pins)
    .dataPin = 3,
    .latchPin = 4,
    .clockPin = 5,
    // MATRIX
    .columnPins = { // Because of the wiring, the columns are actully the A-1588AS's row pins in reversed order
      // Arduino pin, Matrix (row) pin, game function
      8, // R8 -> C1
      7, // R7 -> C2
      9, // R6 -> C3
      6, // R5 -> C4
      12, // R4 -> C5
      10, // R3 -> C6
      11, // R2 -> C7
      13  // R1 -> C8
    },
    .rowBits = { // Because of the wiring, the rows are actully the A-1588AS's column pins
      // Shift register pin, Matrix (column) pin, game function
      7, // C1 -> R1
      4, // C2 -> R2
      3, // C3 -> R3
      5, // C4 -> R4
      2, // C5 -> R5
      6, // C6 -> R6
      0, // C7 -> R7
      1  // C8 -> R8
    }
  };
  configureMatrix(&config);

  initMatrix();
  initUSART();
  initADC();

  setupTimers();

  AvrPin pin = resolvePin(SWITCH_PIN, false);
  enableSwitchInterrupt(pin.ddr, pin.port, pin.bit);
  tonePin = resolvePin(BUZZER_PIN, true);
  anchorX = readADC(X_AXIS); // Read the initial value of the x-axis
  anchorY = readADC(Y_AXIS); // Read the initial value of the y-axis
  lastX = anchorX;
  lastY = anchorY;
}

void setup() {
  printf("\n                                        Welcome to Snake\n");
  printf("%s", SEPARATOR);
  printf("                                          HOW TO PLAY:\n");
  printf("  - You start at the middle of the matrix.\n");
  printf("  - After you start the game, it will wait for you to move the joystick.\n");
  printf("  - Use the joystick to control the snake.\n");
  printf("  - A random LED will light up, try to eat it.\n");
  printf("  - The snake will grow longer with each LED eaten.\n");
  printf("  - If the snake hits the wall or itself, you lose.\n");
  printf("%s", SEPARATOR);

  printf("                                Use the potentiometer to set a seed.\n");
  printf("  - You can see the binary representation of the seed on last 2 rows of the matrix.\n");
  printf("  - First row shows bits 15-8, second row shows bits 7-0.\n");
  printf("  - Lit LEDs represent 1s, unlit LEDs represent 0s.\n");

  printf("\n                        Press the switch (joystick) to confirm and start.\n");
  uint16_t seed = 0;
  while (!switchPressed) {
    if (updateDisplay) {
      updateDisplay = false;
      seed = readADC(3); // Read the seed from the potentiometer
      buildFrameBinary(seed, framebuffer); // Build the frame from the seed
      drawMatrix(framebuffer); // Draw the matrix
    }
  }
  srand(seed);
  printf("                                        Seed is %d\n", seed);
  printf("%s", SEPARATOR);

  printf("                      Game started! Use the joystick to control the snake.\n");
}

typedef struct {
  uint8_t x; // X position
  uint8_t y; // Y position
} Vector2;


Vector2* snake = NULL; // Pointer to the snake segments
uint8_t headIndex = 0;
uint8_t snakeLength = 1;

Vector2 food; // Food position

int lastXchange = 0;
int lastYchange = 0;
int lastMoveHorizontal = -1; // -1 means no last move, 0 means vertical, 1 means horizontal

void buildFrame(uint8_t* framebuffer) {
  clearBuffer(); // Clear the framebuffer

  for (int i = 0; i < snakeLength; i++) {
    int index = (headIndex - i + MAX_SNAKE_LENGTH) % MAX_SNAKE_LENGTH;
    framebuffer[snake[index].x] |= (1 << snake[index].y);
  }

  framebuffer[food.x] |= (1 << food.y); // Set the pixel at the food's position
}

bool getMovement() {
  uint16_t x_axis = readADC(X_AXIS); // Read ADC channel for x-axis
  uint16_t y_axis = readADC(Y_AXIS); // Read ADC channel for y-axis

  if (x_axis == anchorX && y_axis == anchorY) { return false; } // No movement

  int xAbs = abs((int)(x_axis-anchorX));
  int yAbs = abs((int)(y_axis-anchorY));

  if (xAbs < DEADZONE_X && yAbs < DEADZONE_Y) { return false; } // Movement is too small, ignore

  // Get which axis has the biggest change
  /*
    Ignore if the movement is on the same axis as the last movement
    This is to prevent the snake from moving into itself,
    e. g. if it was moving left and you move right, it will not change direction
  */
  if (xAbs > yAbs) {
    if (xAbs < DEADZONE_X || lastMoveHorizontal == 1) { return false; } // Movement is too small or invalid, ignore
    lastMoveHorizontal = 1;
  } else {
    if (yAbs < DEADZONE_Y || lastMoveHorizontal == 0) { return false; } // Movement is too small or invalid, ignore
    lastMoveHorizontal = 0;
  }

  if (x_axis < anchorX) { lastXchange = -1; } // Moving left
  else { lastXchange = 1; } // Moving right

  if (y_axis < anchorY) { lastYchange = -1; } // Moving down
  else { lastYchange = 1; } // Moving up

  lastX = x_axis;
  lastY = y_axis;

  return true;
}

void generateFood(){
  bool success = false;
  while (!success) {
    food.x = rand() % GRID_SIZE; // Random x position
    food.y = rand() % GRID_SIZE; // Random y position

    // Check if the food position is occupied by the snake
    bool occupied = false;
    for (int i = 0; i < snakeLength; i++) {
      int index = (headIndex - i + MAX_SNAKE_LENGTH) % MAX_SNAKE_LENGTH;
      if (snake[index].x == food.x && snake[index].y == food.y) {
        occupied = true; // Food position is occupied by the snake
        break;
      }
    }

    success = !occupied;
  }
}


void start() {
  bool waiting = true;

  snake = calloc(MAX_SNAKE_LENGTH,sizeof(Vector2)); // Allocate memory for the snake segments
  snakeLength = 1;
  headIndex = 0;

  // Start in the middle of the matrix
  snake[0].x = GRID_SIZE / 2;
  snake[0].y = GRID_SIZE / 2;

  lastMoveHorizontal = -1; // No last move

  generateFood();

  buildFrame(framebuffer);

  while (waiting) {
    if (updateDisplay) {
      updateDisplay = false;
      drawMatrix(framebuffer);
    }

    if (joystickUpdate) {
      joystickUpdate = false;

      if (getMovement()) {
        waiting = false; // Exit on joystick movement
      }
    }
  }
}


bool collided() {
  // Check if the snake collides with the walls
  if (snake[headIndex].x >= GRID_SIZE || snake[headIndex].x < 0 ||
      snake[headIndex].y >= GRID_SIZE || snake[headIndex].y < 0) {
    return true;
  }

  // Check if the snake collides with itself
  for (int i = headIndex-1; i > headIndex - snakeLength; i--) {
    if (snake[i].x == snake[headIndex].x && snake[i].y == snake[headIndex].y) {
      return true;
    }
  }

  return false; // No collision
}

bool moveSnake() {
  int newHead = (headIndex + 1) % MAX_SNAKE_LENGTH;

  snake[newHead].x = snake[headIndex].x;
  snake[newHead].y = snake[headIndex].y;

  if (lastMoveHorizontal) { snake[newHead].x += lastXchange; } // Move the snake in the x direction
  else { snake[newHead].y += lastYchange; } // Move the snake in the y direction

  if (collided()) { return false; }

  headIndex = newHead;
  return true; // Return true if the snake moved successfully
}


long frameCounter; // Frame counter for the game loop
AvrPin buzzPin; // Buzzer pin
uint8_t gameLoop() {
  frameCounter = 0; // Reset the frame counter

  uint8_t framesPerMove = DEFAULT_SPEED;
  bool running = true;

  while (running) {

    if (updateDisplay) {
      updateDisplay = false;
      drawMatrix(framebuffer);
    }

    if (joystickUpdate) {
      joystickUpdate = false;

      getMovement();
    }


    if (gameUpdate) {
      gameUpdate = false;
      frameCounter++;

      if (frameCounter % framesPerMove == 0) {
        //printf("Frame %lu at %ldms\n", frameCounter,  millis());

        if (!moveSnake()) { running = false; } // Game over

        if (snake[headIndex].x == food.x && snake[headIndex].y == food.y) {
          playSound(eating_sound, sizeof(eating_sound)/sizeof(eating_sound[0]));
          if (snakeLength < MAX_SNAKE_LENGTH) { snakeLength++; } // Snake ate, grow
          // Increase speed every x segments
          if (snakeLength % SPEED_INCREMENT == 0 && framesPerMove > MAX_SPEED) { framesPerMove-=3; }
          generateFood(); // Generate new food position
        } else {
          playSound(moveSound, sizeof(moveSound)/sizeof(moveSound[0])); // Play the move sound if not eating
        }

        buildFrame(framebuffer); // Build the frame for the matrix
      }
    }
  }

  return snakeLength - 1; // Score
}

void end(uint8_t score) {
  playSound(gameOverSound, sizeof(gameOverSound)/sizeof(gameOverSound[0])); // Play the game over sound

  buildFrameBinary(score, framebuffer); // Build the frame from the score

  printf("%s", SEPARATOR);
  printf("                                  Game over! Your score is: %d\n", score);
  printf("                                   You played for %ld seconds.\n", frameCounter / (F_UPDATE/4));
  printf("%s", SEPARATOR);
  printf("                                 Press the switch to play again.\n");

  while (!switchPressed) {
    if (updateDisplay) {
      updateDisplay = false;
      drawMatrix(framebuffer); // Draw the final frame
    }
  }
}


int main() {
  init();

  while (true) {
    setup();
    start();
    end(gameLoop());
  }

  return 0;
}