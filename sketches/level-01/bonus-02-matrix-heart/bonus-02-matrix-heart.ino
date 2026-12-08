// =============================================================================
// Blink First, Panic Later — Chapter 2 Bonus: Beating Heart on the LED Matrix
// Board: Arduino Uno R4 WiFi (5V Logic) — uses the 12x8 LED matrix built into the board
// Repo:  sketches/level-01/bonus-02-matrix-heart/bonus-02-matrix-heart.ino
// No wiring needed. The Arduino_LED_Matrix library comes with the UNO R4 board package.
// =============================================================================

#include "Arduino_LED_Matrix.h"

// =============================================================================
// SECTION: Heart Pictures (8 rows x 12 columns; 1 = LED on)
// =============================================================================
uint8_t bigHeart[8][12] = {
  {0, 0, 0, 1, 1, 0, 0, 0, 1, 1, 0, 0},
  {0, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0},
  {0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0},
  {0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0},
  {0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 0, 0},
  {0, 0, 0, 0, 1, 1, 1, 1, 1, 0, 0, 0},
  {0, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0},
  {0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0}
};

uint8_t smallHeart[8][12] = {
  {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
  {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
  {0, 0, 0, 0, 1, 1, 0, 1, 1, 0, 0, 0},
  {0, 0, 0, 0, 1, 1, 1, 1, 1, 0, 0, 0},
  {0, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0},
  {0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0},
  {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
  {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}
};

// =============================================================================
// SECTION: Beat Timing (one "lub-dub" per second = 60 beats per minute)
// =============================================================================
const int BEAT_STEPS = 4;                  // big, small, big, small (rest)
const unsigned long STEP_MS[BEAT_STEPS] = {120, 120, 120, 640}; // Adds up to 1000 ms

// =============================================================================
// SECTION: State Variables
// =============================================================================
int beatStep = 0;                          // Which step of the beat is showing
unsigned long lastStepMs = 0;              // millis() when the current step started

// =============================================================================
// SECTION: Objects
// =============================================================================
ArduinoLEDMatrix matrix;                   // The 12x8 LED matrix on the board

// =============================================================================
// SECTION: Arduino Entry Points
// =============================================================================

// -----------------------------------------------------------------------------
// setup()
// Starts the LED matrix and shows the big heart.
// Called once by the Arduino core at power-up or reset.
// -----------------------------------------------------------------------------
void setup() {
  matrix.begin();
  showStep(0);
  lastStepMs = millis();
}

// -----------------------------------------------------------------------------
// loop()
// Advances the heartbeat animation without ever blocking.
// Called repeatedly by the Arduino core.
// -----------------------------------------------------------------------------
void loop() {
  updateHeartbeat();
}

// =============================================================================
// SECTION: Helper Functions (alphabetical)
// =============================================================================

// -----------------------------------------------------------------------------
// showStep()
// Even steps show the big heart; odd steps show the small heart.
// Called from setup() once and from updateHeartbeat() at each step change.
// -----------------------------------------------------------------------------
void showStep(int step) {
  if (step % 2 == 0) {
    matrix.loadPixels(&bigHeart[0][0], 8 * 12);
  } else {
    matrix.loadPixels(&smallHeart[0][0], 8 * 12);
  }
}

// -----------------------------------------------------------------------------
// updateHeartbeat()
// Moves to the next picture when the current step's time is up (Chapter 2 timing).
// Called from loop() every pass; acts only when the step has expired.
// -----------------------------------------------------------------------------
void updateHeartbeat() {
  unsigned long now = millis();
  if (now - lastStepMs >= STEP_MS[beatStep]) {
    lastStepMs = now;
    beatStep = (beatStep + 1) % BEAT_STEPS;
    showStep(beatStep);
  }
}
