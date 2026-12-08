// =============================================================================
// Blink First, Panic Later — Project 04: Dial-Controlled Dimmer & Serial Plotter
// Board: Arduino Uno R4 WiFi (5V Logic)
// Repo:  sketches/level-02/project-04-dial-dimmer-plotter/project-04-dial-dimmer-plotter.ino
// =============================================================================

// =============================================================================
// SECTION: Pin Assignments
// =============================================================================
const int LED_PIN = 9;                     // Yellow LED on a PWM-capable pin (marked ~)
const int POT_PIN = A0;                    // Potentiometer wiper (middle leg)

// =============================================================================
// SECTION: Timing Constants
// =============================================================================
const unsigned long UPDATE_MS = 20;        // Read + plot 50 times per second

// =============================================================================
// SECTION: State Variables
// =============================================================================
unsigned long lastUpdateMs = 0;            // millis() of the last read/plot

// =============================================================================
// SECTION: Arduino Entry Points
// =============================================================================

// -----------------------------------------------------------------------------
// setup()
// Sets the LED pin as an output and opens the serial link for the Plotter.
// Called once by the Arduino core at power-up or reset.
// -----------------------------------------------------------------------------
void setup() {
  pinMode(LED_PIN, OUTPUT);
  Serial.begin(115200);
}

// -----------------------------------------------------------------------------
// loop()
// Every UPDATE_MS: reads the dial, sets LED brightness, and plots both numbers.
// Called repeatedly by the Arduino core; never blocks.
// -----------------------------------------------------------------------------
void loop() {
  unsigned long now = millis();
  if (now - lastUpdateMs >= UPDATE_MS) {
    lastUpdateMs = now;
    int potValue = analogRead(POT_PIN);    // 0..1023 (10-bit ADC, 0V..5V)
    int brightness = updateDimmer(potValue);
    printPlotLine(potValue, brightness);
  }
}

// =============================================================================
// SECTION: Helper Functions (alphabetical)
// =============================================================================

// -----------------------------------------------------------------------------
// printPlotLine()
// Prints "pot:<n>,pwm:<n>" — the label:value format the Serial Plotter graphs.
// Called from loop() once per UPDATE_MS.
// -----------------------------------------------------------------------------
void printPlotLine(int potValue, int brightness) {
  Serial.print("pot:");
  Serial.print(potValue);
  Serial.print(",pwm:");
  Serial.println(brightness);
}

// -----------------------------------------------------------------------------
// updateDimmer()
// Scales the 0..1023 reading to 0..255 PWM and writes it; returns the PWM value.
// Called from loop() once per UPDATE_MS.
// -----------------------------------------------------------------------------
int updateDimmer(int potValue) {
  int brightness = map(potValue, 0, 1023, 0, 255);
  analogWrite(LED_PIN, brightness);        // PWM: 0 = off, 255 = fully on
  return brightness;
}
