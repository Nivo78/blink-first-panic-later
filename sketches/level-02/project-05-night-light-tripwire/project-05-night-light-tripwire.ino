// =============================================================================
// Blink First, Panic Later — Project 05: Night-Light Tripwire
// Board: Arduino Uno R4 WiFi (5V Logic)
// Repo:  sketches/level-02/project-05-night-light-tripwire/project-05-night-light-tripwire.ino
// =============================================================================

// =============================================================================
// SECTION: Pin Assignments
// =============================================================================
const int BUZZER_PIN = 7;                  // Passive piezo buzzer via 1k-ohm resistor (Project 3)
const int LDR_PIN = A1;                    // Junction of photoresistor and 10k-ohm resistor
const int NIGHT_LED_PIN = 10;              // Green LED from Project 2 = the night light

// =============================================================================
// SECTION: Tuning Constants
// =============================================================================
const int DARK_OFF_LEVEL = 400;            // Light rises above this: night light OFF
const int DARK_ON_LEVEL = 300;             // Light falls below this: night light ON
const unsigned long SAMPLE_MS = 50;        // Read the sensor 20 times per second
const int TRIP_DROP = 150;                 // Sudden drop this far below average = tripwire
const unsigned long TRIP_COOLDOWN_MS = 1000; // Minimum time between tripwire alarms
const unsigned int TRIP_HZ = 1500;         // Tripwire beep pitch
const unsigned long TRIP_BEEP_MS = 150;    // Tripwire beep length

// =============================================================================
// SECTION: State Variables
// =============================================================================
long averageLevel = -1;                    // Slow-moving average; -1 = not started
unsigned long lastSampleMs = 0;            // millis() of the last sample
unsigned long lastTripMs = 0;              // millis() of the last tripwire alarm
bool nightLightOn = false;                 // Current night-light state

// =============================================================================
// SECTION: Arduino Entry Points
// =============================================================================

// -----------------------------------------------------------------------------
// setup()
// Prepares the night-light LED, buzzer, and serial link.
// Called once by the Arduino core at power-up or reset.
// -----------------------------------------------------------------------------
void setup() {
  pinMode(NIGHT_LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  Serial.begin(115200);
}

// -----------------------------------------------------------------------------
// loop()
// Every SAMPLE_MS: reads light level, runs the night light and the tripwire.
// Called repeatedly by the Arduino core; never blocks.
// -----------------------------------------------------------------------------
void loop() {
  unsigned long now = millis();
  if (now - lastSampleMs >= SAMPLE_MS) {
    lastSampleMs = now;
    int level = analogRead(LDR_PIN);       // Bright = high number, dark = low number
    updateNightLight(level);
    checkTripwire(level);
    printPlotLine(level);
  }
}

// =============================================================================
// SECTION: Helper Functions (alphabetical)
// =============================================================================

// -----------------------------------------------------------------------------
// checkTripwire()
// Beeps when the light drops suddenly (a shadow) compared to the recent average.
// Called from loop() once per SAMPLE_MS; alarms at most once per TRIP_COOLDOWN_MS.
// -----------------------------------------------------------------------------
void checkTripwire(int level) {
  unsigned long now = millis();
  if (averageLevel < 0) {
    averageLevel = level;                  // First sample seeds the average
  }
  if ((averageLevel - level) > TRIP_DROP && (now - lastTripMs) >= TRIP_COOLDOWN_MS) {
    lastTripMs = now;
    tone(BUZZER_PIN, TRIP_HZ, TRIP_BEEP_MS);
  }
  averageLevel = averageLevel + (level - averageLevel) / 16; // Follows slow changes only
}

// -----------------------------------------------------------------------------
// printPlotLine()
// Prints the light level and both thresholds for the Serial Plotter.
// Called from loop() once per SAMPLE_MS.
// -----------------------------------------------------------------------------
void printPlotLine(int level) {
  Serial.print("light:");
  Serial.print(level);
  Serial.print(",average:");
  Serial.print(averageLevel);
  Serial.print(",on_below:");
  Serial.print(DARK_ON_LEVEL);
  Serial.print(",off_above:");
  Serial.println(DARK_OFF_LEVEL);
}

// -----------------------------------------------------------------------------
// updateNightLight()
// Two thresholds (hysteresis): on below DARK_ON_LEVEL, off above DARK_OFF_LEVEL.
// Called from loop() once per SAMPLE_MS.
// -----------------------------------------------------------------------------
void updateNightLight(int level) {
  if (!nightLightOn && level < DARK_ON_LEVEL) {
    nightLightOn = true;
  } else if (nightLightOn && level > DARK_OFF_LEVEL) {
    nightLightOn = false;
  }
  digitalWrite(NIGHT_LED_PIN, nightLightOn ? HIGH : LOW);
}
