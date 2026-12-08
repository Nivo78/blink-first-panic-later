// =============================================================================
// Blink First, Panic Later — Project 07: Servo Sweep & Angle Pointer
// Board: Arduino Uno R4 WiFi (5V Logic)
// Repo:  sketches/level-03/project-07-servo-sweep-pointer/project-07-servo-sweep-pointer.ino
// =============================================================================

#include <Servo.h>

// =============================================================================
// SECTION: Pin Assignments
// =============================================================================
const int BUTTON_PIN = 2;                  // Pushbutton from Project 3 (to GND, internal pull-up)
const int POT_PIN = A0;                    // Potentiometer from Project 4
const int SERVO_PIN = 11;                  // Servo signal wire (orange or yellow)

// =============================================================================
// SECTION: Tuning Constants
// =============================================================================
const unsigned long DEBOUNCE_MS = 30;      // Button must hold steady this long
const int JITTER_DEGREES = 2;              // Ignore pot changes smaller than this
const unsigned long SWEEP_STEP_MS = 15;    // Move 1 degree every 15 ms in sweep mode

// =============================================================================
// SECTION: State Variables
// =============================================================================
int currentAngle = 90;                     // Last angle sent to the servo
int lastRawButton = HIGH;                  // Raw button reading for debounce
unsigned long lastButtonChangeMs = 0;      // millis() when the raw reading last changed
unsigned long lastSweepMs = 0;             // millis() of the last sweep step
int stableButton = HIGH;                   // Debounced button state
int sweepDirection = 1;                    // +1 = toward 180, -1 = toward 0
bool sweepMode = false;                    // false = pointer (dial) mode, true = sweep mode

// =============================================================================
// SECTION: Objects
// =============================================================================
Servo pointer;                             // The SG90 micro servo

// =============================================================================
// SECTION: Arduino Entry Points
// =============================================================================

// -----------------------------------------------------------------------------
// setup()
// Attaches the servo, centers it, and turns on the button's pull-up.
// Called once by the Arduino core at power-up or reset.
// -----------------------------------------------------------------------------
void setup() {
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pointer.attach(SERVO_PIN);
  pointer.write(currentAngle);             // Start pointing straight up (90 degrees)
  Serial.begin(115200);
}

// -----------------------------------------------------------------------------
// loop()
// Button switches modes; the active mode moves the servo.
// Called repeatedly by the Arduino core; never blocks.
// -----------------------------------------------------------------------------
void loop() {
  if (readButtonPressed()) {
    sweepMode = !sweepMode;
    Serial.println(sweepMode ? "mode: SWEEP" : "mode: POINTER");
  }
  if (sweepMode) {
    updateSweep();
  } else {
    updatePointer();
  }
}

// =============================================================================
// SECTION: Helper Functions (alphabetical)
// =============================================================================

// -----------------------------------------------------------------------------
// readButtonPressed()
// Returns true once per debounced press (same method as Project 3).
// Called from loop() every pass.
// -----------------------------------------------------------------------------
bool readButtonPressed() {
  unsigned long now = millis();
  int raw = digitalRead(BUTTON_PIN);
  bool pressed = false;
  if (raw != lastRawButton) {
    lastRawButton = raw;
    lastButtonChangeMs = now;
  }
  if ((now - lastButtonChangeMs) >= DEBOUNCE_MS && raw != stableButton) {
    stableButton = raw;
    pressed = (stableButton == LOW);
  }
  return pressed;
}

// -----------------------------------------------------------------------------
// updatePointer()
// Maps the dial (0..1023) to an angle (0..180) and moves the servo there.
// Called from loop() every pass in pointer mode; writes only on real changes.
// -----------------------------------------------------------------------------
void updatePointer() {
  int target = map(analogRead(POT_PIN), 0, 1023, 0, 180);
  if (abs(target - currentAngle) >= JITTER_DEGREES) {
    currentAngle = target;
    pointer.write(currentAngle);
  }
}

// -----------------------------------------------------------------------------
// updateSweep()
// Steps the servo 1 degree every SWEEP_STEP_MS, reversing at 0 and 180.
// Called from loop() every pass in sweep mode; acts once per SWEEP_STEP_MS.
// -----------------------------------------------------------------------------
void updateSweep() {
  unsigned long now = millis();
  if (now - lastSweepMs >= SWEEP_STEP_MS) {
    lastSweepMs = now;
    currentAngle += sweepDirection;
    if (currentAngle >= 180) {
      currentAngle = 180;
      sweepDirection = -1;
    } else if (currentAngle <= 0) {
      currentAngle = 0;
      sweepDirection = 1;
    }
    pointer.write(currentAngle);
  }
}
