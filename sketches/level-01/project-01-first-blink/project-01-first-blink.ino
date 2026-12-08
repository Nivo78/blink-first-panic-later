// =============================================================================
// Blink First, Panic Later — Project 01: First Blink
// Board: Arduino Uno R4 WiFi (5V Logic)
// Repo:  sketches/level-01/project-01-first-blink/project-01-first-blink.ino
// =============================================================================

// =============================================================================
// SECTION: Pin Assignments & Timing Constants
// =============================================================================
const int LED_PIN = 8;              // Digital pin connected to LED anode (+) via 560-ohm resistor
const unsigned long BLINK_MS = 500; // Half-period in milliseconds (500 ms ON, 500 ms OFF)

// =============================================================================
// SECTION: Arduino Entry Points
// =============================================================================

// -----------------------------------------------------------------------------
// setup()
// Configures the LED pin as a digital output.
// Called once by the Arduino core at power-up or reset.
// -----------------------------------------------------------------------------
void setup() {
  pinMode(LED_PIN, OUTPUT);     // Configure pin 8 as a 5V digital output
}

// -----------------------------------------------------------------------------
// loop()
// Turns the LED on, waits, turns it off, waits.
// Called repeatedly by the Arduino core; each pass blocks for 2 x BLINK_MS
// (1000 ms total) because delay() halts the processor.
// -----------------------------------------------------------------------------
void loop() {
  digitalWrite(LED_PIN, HIGH);  // Drive pin 8 to 5V (LED turns ON)
  delay(BLINK_MS);              // Wait 500 milliseconds
  digitalWrite(LED_PIN, LOW);   // Drive pin 8 to 0V / GND (LED turns OFF)
  delay(BLINK_MS);              // Wait 500 milliseconds
}
