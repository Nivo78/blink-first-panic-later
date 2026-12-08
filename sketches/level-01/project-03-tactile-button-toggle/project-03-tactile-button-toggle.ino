// =============================================================================
// Blink First, Panic Later — Project 03: Tactile Button & Debounced Toggle
// Board: Arduino Uno R4 WiFi (5V Logic)
// Repo:  sketches/level-01/project-03-tactile-button-toggle/project-03-tactile-button-toggle.ino
// =============================================================================

// =============================================================================
// SECTION: Pin Assignments
// =============================================================================
const int BUTTON_PIN = 2;                  // Pushbutton to GND; internal pull-up holds it HIGH
const int BUZZER_PIN = 7;                  // Passive piezo buzzer via 1k-ohm resistor
const int LED_PIN = 8;                     // Red LED from Project 1

// =============================================================================
// SECTION: Tuning Constants
// =============================================================================
const unsigned long BEEP_MS = 60;          // Length of the click-beep on each press
const unsigned int BEEP_HZ = 2000;         // Beep pitch in hertz
const unsigned long DEBOUNCE_MS = 30;      // Reading must hold steady this long to count
const unsigned long PRINT_MS = 200;        // Serial Monitor update interval

// =============================================================================
// SECTION: State Variables
// =============================================================================
int lastRawReading = HIGH;                 // Most recent raw digitalRead() value
unsigned long lastRawChangeMs = 0;         // millis() when the raw reading last changed
unsigned long lastPrintMs = 0;             // millis() of the last Serial print
bool ledOn = false;                        // Toggled state of the red LED
int stableState = HIGH;                    // Debounced button state (HIGH = released)

// =============================================================================
// SECTION: Arduino Entry Points
// =============================================================================

// -----------------------------------------------------------------------------
// setup()
// Turns on the button pin's internal pull-up and sets up the LED and buzzer.
// Called once by the Arduino core at power-up or reset.
// -----------------------------------------------------------------------------
void setup() {
  pinMode(BUTTON_PIN, INPUT_PULLUP);       // Switch on the built-in pull-up resistor
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  Serial.begin(115200);
}

// -----------------------------------------------------------------------------
// loop()
// Debounces the button, toggles the LED on each press, and reports raw readings.
// Called repeatedly by the Arduino core; never blocks.
// -----------------------------------------------------------------------------
void loop() {
  if (readDebouncedPress()) {
    handlePress();
  }
  printRawState();
}

// =============================================================================
// SECTION: Helper Functions (alphabetical)
// =============================================================================

// -----------------------------------------------------------------------------
// handlePress()
// Flips the LED and plays a short beep so every press is seen and heard.
// Called from loop() once per debounced press.
// -----------------------------------------------------------------------------
void handlePress() {
  ledOn = !ledOn;
  digitalWrite(LED_PIN, ledOn ? HIGH : LOW);
  tone(BUZZER_PIN, BEEP_HZ, BEEP_MS);      // Non-blocking: tone() stops itself
}

// -----------------------------------------------------------------------------
// printRawState()
// Prints the raw (undebounced) pin reading so you can watch it in Serial Monitor.
// Called from loop() every pass; prints once every PRINT_MS.
// -----------------------------------------------------------------------------
void printRawState() {
  unsigned long now = millis();
  if (now - lastPrintMs >= PRINT_MS) {
    lastPrintMs = now;
    Serial.print("raw=");
    Serial.print(digitalRead(BUTTON_PIN) == HIGH ? "HIGH" : "LOW");
    Serial.print("  led=");
    Serial.println(ledOn ? "ON" : "OFF");
  }
}

// -----------------------------------------------------------------------------
// readDebouncedPress()
// Returns true once when the button has been held LOW for DEBOUNCE_MS.
// Called from loop() every pass; ignores contact bounce shorter than DEBOUNCE_MS.
// -----------------------------------------------------------------------------
bool readDebouncedPress() {
  unsigned long now = millis();
  int raw = digitalRead(BUTTON_PIN);
  bool pressed = false;
  if (raw != lastRawReading) {             // Contacts moved (or bounced): restart timer
    lastRawReading = raw;
    lastRawChangeMs = now;
  }
  if ((now - lastRawChangeMs) >= DEBOUNCE_MS && raw != stableState) {
    stableState = raw;
    if (stableState == LOW) {              // LOW means pressed (wired to GND)
      pressed = true;
    }
  }
  return pressed;
}
