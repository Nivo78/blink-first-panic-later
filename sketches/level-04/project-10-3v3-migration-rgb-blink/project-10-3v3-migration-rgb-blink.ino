// =============================================================================
// Blink First, Panic Later — Project 10: 3.3V Migration & Onboard RGB Blink
// Board: Arduino Nano ESP32 with Headers, ABX00083 (3.3V Logic — pins are NOT 5V tolerant)
// Repo:  sketches/level-04/project-10-3v3-migration-rgb-blink/project-10-3v3-migration-rgb-blink.ino
// =============================================================================

// =============================================================================
// SECTION: Pin Assignments
// =============================================================================
const int EXTERNAL_LED_PIN = 2;            // Red LED (from Project 1) via 330-ohm resistor
// The onboard RGB LED uses the core's names LED_RED, LED_GREEN, LED_BLUE (active LOW).

// =============================================================================
// SECTION: Timing Constants
// =============================================================================
const unsigned long BLINK_MS = 500;        // External LED half-period
const unsigned long COLOR_MS = 700;        // Time on each onboard color
const int COLOR_COUNT = 8;                 // Number of steps in the color cycle

// =============================================================================
// SECTION: State Variables
// =============================================================================
int colorStep = 0;                         // 0..COLOR_COUNT-1
bool externalLedOn = false;                // Current external LED state
unsigned long lastBlinkMs = 0;             // millis() of the last external LED toggle
unsigned long lastColorMs = 0;             // millis() of the last color change

// =============================================================================
// SECTION: Arduino Entry Points
// =============================================================================

// -----------------------------------------------------------------------------
// setup()
// Configures the onboard RGB pins and the external LED, then reports over USB.
// Called once by the Arduino core at power-up or reset.
// -----------------------------------------------------------------------------
void setup() {
  pinMode(LED_RED, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_BLUE, OUTPUT);
  pinMode(EXTERNAL_LED_PIN, OUTPUT);
  setOnboardRgb(false, false, false);      // All colors off
  Serial.begin(115200);
  delay(1000);                             // Give the USB serial port time to appear
  Serial.println("Nano ESP32 running: 3.3V logic. Never feed a pin more than 3.3V.");
}

// -----------------------------------------------------------------------------
// loop()
// Cycles the onboard RGB colors and blinks the external LED, independently.
// Called repeatedly by the Arduino core; never blocks.
// -----------------------------------------------------------------------------
void loop() {
  updateColorCycle();
  updateExternalLed();
}

// =============================================================================
// SECTION: Helper Functions (alphabetical)
// =============================================================================

// -----------------------------------------------------------------------------
// printColorName()
// Prints the name of the current color step so you can check it against the LED.
// Called from updateColorCycle() at each color change.
// -----------------------------------------------------------------------------
void printColorName(int step) {
  const char *names[COLOR_COUNT] = {"red", "green", "blue", "yellow", "cyan", "magenta", "white", "off"};
  Serial.print("color: ");
  Serial.println(names[step]);
}

// -----------------------------------------------------------------------------
// setOnboardRgb()
// Turns each onboard color on (true) or off (false). The RGB LED is active LOW:
// writing LOW turns a color ON.
// Called from setup() and updateColorCycle().
// -----------------------------------------------------------------------------
void setOnboardRgb(bool red, bool green, bool blue) {
  digitalWrite(LED_RED, red ? LOW : HIGH);
  digitalWrite(LED_GREEN, green ? LOW : HIGH);
  digitalWrite(LED_BLUE, blue ? LOW : HIGH);
}

// -----------------------------------------------------------------------------
// updateColorCycle()
// Steps through red, green, blue, yellow, cyan, magenta, white, off.
// Called from loop() every pass; acts once per COLOR_MS.
// -----------------------------------------------------------------------------
void updateColorCycle() {
  unsigned long now = millis();
  if (now - lastColorMs < COLOR_MS) {
    return;
  }
  lastColorMs = now;
  bool red = (colorStep == 0 || colorStep == 3 || colorStep == 5 || colorStep == 6);
  bool green = (colorStep == 1 || colorStep == 3 || colorStep == 4 || colorStep == 6);
  bool blue = (colorStep == 2 || colorStep == 4 || colorStep == 5 || colorStep == 6);
  setOnboardRgb(red, green, blue);
  printColorName(colorStep);
  colorStep = (colorStep + 1) % COLOR_COUNT;
}

// -----------------------------------------------------------------------------
// updateExternalLed()
// Blinks the breadboard LED on pin D2 once per second.
// Called from loop() every pass; acts once per BLINK_MS.
// -----------------------------------------------------------------------------
void updateExternalLed() {
  unsigned long now = millis();
  if (now - lastBlinkMs >= BLINK_MS) {
    lastBlinkMs = now;
    externalLedOn = !externalLedOn;
    digitalWrite(EXTERNAL_LED_PIN, externalLedOn ? HIGH : LOW);
  }
}
