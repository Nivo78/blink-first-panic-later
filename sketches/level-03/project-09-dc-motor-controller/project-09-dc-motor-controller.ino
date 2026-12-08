// =============================================================================
// Blink First, Panic Later — Project 09: DC Motor Speed & Direction Controller
// Board: Arduino Uno R4 WiFi (5V Logic)
// Repo:  sketches/level-03/project-09-dc-motor-controller/project-09-dc-motor-controller.ino
// =============================================================================

// =============================================================================
// SECTION: Pin Assignments
// =============================================================================
const int BUTTON_PIN = 2;                  // Pushbutton (to GND, internal pull-up) = STOP toggle
const int ENABLE_PIN = 3;                  // L293D pin 1 (EN1,2) — PWM sets speed
const int IN1_PIN = 5;                     // L293D pin 2 (1A) — direction
const int IN2_PIN = 6;                     // L293D pin 7 (2A) — direction
const int POT_PIN = A0;                    // Potentiometer: center = stop, ends = full speed
const int STOP_LED_PIN = 8;                // Red LED lights while stopped

// =============================================================================
// SECTION: Tuning Constants
// =============================================================================
const int DEADBAND = 60;                   // Counts around center treated as "stop"
const unsigned long DEBOUNCE_MS = 30;      // Button must hold steady this long
const unsigned long RAMP_MS = 10;          // Speed changes by at most RAMP_STEP per 10 ms
const int RAMP_STEP = 5;                   // Max speed change per ramp tick (0..255 scale)

// =============================================================================
// SECTION: State Variables
// =============================================================================
int currentSpeed = 0;                      // Signed speed now: -255 (reverse) .. +255 (forward)
int lastRawButton = HIGH;                  // Raw button reading for debounce
unsigned long lastButtonChangeMs = 0;      // millis() when the raw reading last changed
unsigned long lastRampMs = 0;              // millis() of the last ramp tick
int stableButton = HIGH;                   // Debounced button state
bool stopped = true;                       // Start stopped: press the button to run

// =============================================================================
// SECTION: Arduino Entry Points
// =============================================================================

// -----------------------------------------------------------------------------
// setup()
// Configures the driver pins and starts with the motor stopped.
// Called once by the Arduino core at power-up or reset.
// -----------------------------------------------------------------------------
void setup() {
  pinMode(ENABLE_PIN, OUTPUT);
  pinMode(IN1_PIN, OUTPUT);
  pinMode(IN2_PIN, OUTPUT);
  pinMode(STOP_LED_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  applyMotor(0);
  Serial.begin(115200);
}

// -----------------------------------------------------------------------------
// loop()
// Button toggles STOP; otherwise the motor ramps toward the dial's setting.
// Called repeatedly by the Arduino core; never blocks.
// -----------------------------------------------------------------------------
void loop() {
  if (readButtonPressed()) {
    stopped = !stopped;
    Serial.println(stopped ? "STOPPED" : "RUNNING");
  }
  digitalWrite(STOP_LED_PIN, stopped ? HIGH : LOW);
  int target = stopped ? 0 : targetFromPot();
  updateRamp(target);
}

// =============================================================================
// SECTION: Helper Functions (alphabetical)
// =============================================================================

// -----------------------------------------------------------------------------
// applyMotor()
// Sets direction pins from the sign and PWM speed from the size of signedSpeed.
// Called from setup() and updateRamp().
// -----------------------------------------------------------------------------
void applyMotor(int signedSpeed) {
  if (signedSpeed > 0) {
    digitalWrite(IN1_PIN, HIGH);           // Forward
    digitalWrite(IN2_PIN, LOW);
  } else if (signedSpeed < 0) {
    digitalWrite(IN1_PIN, LOW);            // Reverse
    digitalWrite(IN2_PIN, HIGH);
  } else {
    digitalWrite(IN1_PIN, LOW);            // Both LOW = coast
    digitalWrite(IN2_PIN, LOW);
  }
  analogWrite(ENABLE_PIN, abs(signedSpeed));
}

// -----------------------------------------------------------------------------
// readButtonPressed()
// Returns true once per debounced press.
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
// targetFromPot()
// Center of the dial = 0; turning either way gives -255..+255 outside the deadband.
// Called from loop() every pass while running.
// -----------------------------------------------------------------------------
int targetFromPot() {
  int offset = analogRead(POT_PIN) - 512;  // -512 .. +511
  if (abs(offset) < DEADBAND) {
    return 0;
  }
  if (offset > 0) {
    return map(offset, DEADBAND, 511, 0, 255);
  }
  return -map(-offset, DEADBAND, 512, 0, 255);
}

// -----------------------------------------------------------------------------
// updateRamp()
// Moves currentSpeed toward target by at most RAMP_STEP every RAMP_MS.
// Called from loop() every pass; acts once per RAMP_MS.
// -----------------------------------------------------------------------------
void updateRamp(int target) {
  unsigned long now = millis();
  if (now - lastRampMs < RAMP_MS) {
    return;
  }
  lastRampMs = now;
  if (currentSpeed < target) {
    currentSpeed = min(currentSpeed + RAMP_STEP, target);
  } else if (currentSpeed > target) {
    currentSpeed = max(currentSpeed - RAMP_STEP, target);
  }
  applyMotor(currentSpeed);
}
