// =============================================================================
// Blink First, Panic Later — Project 06: Bench Temperature Alarm
// Board: Arduino Uno R4 WiFi (5V Logic)
// Repo:  sketches/level-02/project-06-bench-temperature-alarm/project-06-bench-temperature-alarm.ino
// =============================================================================

// =============================================================================
// SECTION: Pin Assignments
// =============================================================================
const int BLUE_PIN = 6;                    // RGB LED blue leg via 560-ohm resistor (PWM ~)
const int BUZZER_PIN = 7;                  // Passive piezo buzzer via 1k-ohm resistor
const int GREEN_PIN = 5;                   // RGB LED green leg via 560-ohm resistor (PWM ~)
const int RED_PIN = 3;                     // RGB LED red leg via 560-ohm resistor (PWM ~)
const int THERMISTOR_PIN = A2;             // Junction of 10k fixed resistor and thermistor

// =============================================================================
// SECTION: Thermistor Constants (10k NTC, Beta 3950 — check your part's datasheet)
// =============================================================================
const float BETA = 3950.0;                 // Thermistor Beta value
const float FIXED_OHMS = 10000.0;          // Fixed resistor from 5V to A2
const float NOMINAL_OHMS = 10000.0;        // Thermistor resistance at 25 C
const float NOMINAL_KELVIN = 298.15;       // 25 C in kelvin

// =============================================================================
// SECTION: Alarm and Timing Constants
// =============================================================================
const bool COMMON_ANODE = false;           // Set true if your RGB LED's long leg goes to 5V
const float COLD_F = 65.0;                 // Below this: blue
const float HOT_F = 90.0;                  // Above this: red + alarm beeps
const unsigned long ALARM_BEEP_MS = 120;   // Alarm beep length
const unsigned long ALARM_PERIOD_MS = 1000; // One alarm beep per second
const unsigned long SAMPLE_MS = 500;       // Read temperature twice per second
const int SAMPLES_TO_AVERAGE = 8;          // Readings averaged per sample (noise filter)
const float WARM_F = 80.0;                 // Above this: yellow

// =============================================================================
// SECTION: State Variables
// =============================================================================
unsigned long lastAlarmBeepMs = 0;         // millis() of the last alarm beep
unsigned long lastSampleMs = 0;            // millis() of the last temperature sample

// =============================================================================
// SECTION: Arduino Entry Points
// =============================================================================

// -----------------------------------------------------------------------------
// setup()
// Prepares the RGB LED pins, buzzer, and serial link.
// Called once by the Arduino core at power-up or reset.
// -----------------------------------------------------------------------------
void setup() {
  pinMode(RED_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  Serial.begin(115200);
}

// -----------------------------------------------------------------------------
// loop()
// Every SAMPLE_MS: reads temperature, sets the LED color, runs the alarm.
// Called repeatedly by the Arduino core; never blocks.
// -----------------------------------------------------------------------------
void loop() {
  unsigned long now = millis();
  if (now - lastSampleMs >= SAMPLE_MS) {
    lastSampleMs = now;
    float tempC = readTemperatureC();
    float tempF = celsiusToFahrenheit(tempC);
    updateColor(tempF);
    updateAlarm(tempF);
    Serial.print("tempC:");
    Serial.print(tempC, 1);
    Serial.print(",tempF:");
    Serial.println(tempF, 1);
  }
}

// =============================================================================
// SECTION: Helper Functions (alphabetical)
// =============================================================================

// -----------------------------------------------------------------------------
// celsiusToFahrenheit()
// Converts degrees C to degrees F.
// Called from loop() once per SAMPLE_MS.
// -----------------------------------------------------------------------------
float celsiusToFahrenheit(float tempC) {
  return tempC * 9.0 / 5.0 + 32.0;
}

// -----------------------------------------------------------------------------
// readTemperatureC()
// Averages SAMPLES_TO_AVERAGE readings, finds thermistor ohms, applies the Beta formula.
// Called from loop() once per SAMPLE_MS; takes well under 1 ms.
// -----------------------------------------------------------------------------
float readTemperatureC() {
  long total = 0;
  for (int i = 0; i < SAMPLES_TO_AVERAGE; i++) {
    total += analogRead(THERMISTOR_PIN);
  }
  float reading = (float)total / SAMPLES_TO_AVERAGE;  // 0..1023
  if (reading < 1.0) {
    reading = 1.0;                         // Avoid divide-by-zero on a shorted sensor
  }
  if (reading > 1022.0) {
    reading = 1022.0;                      // Avoid divide-by-zero on an open sensor
  }
  float thermistorOhms = FIXED_OHMS * reading / (1023.0 - reading); // Divider equation
  float kelvin = 1.0 / (1.0 / NOMINAL_KELVIN + log(thermistorOhms / NOMINAL_OHMS) / BETA);
  return kelvin - 273.15;
}

// -----------------------------------------------------------------------------
// setRgb()
// Writes 0..255 brightness to each color, inverting for common-anode LEDs.
// Called from updateColor() once per SAMPLE_MS.
// -----------------------------------------------------------------------------
void setRgb(int red, int green, int blue) {
  if (COMMON_ANODE) {
    red = 255 - red;
    green = 255 - green;
    blue = 255 - blue;
  }
  analogWrite(RED_PIN, red);
  analogWrite(GREEN_PIN, green);
  analogWrite(BLUE_PIN, blue);
}

// -----------------------------------------------------------------------------
// updateAlarm()
// Beeps once per ALARM_PERIOD_MS while the temperature is above HOT_F.
// Called from loop() once per SAMPLE_MS.
// -----------------------------------------------------------------------------
void updateAlarm(float tempF) {
  unsigned long now = millis();
  if (tempF > HOT_F && (now - lastAlarmBeepMs) >= ALARM_PERIOD_MS) {
    lastAlarmBeepMs = now;
    tone(BUZZER_PIN, 2500, ALARM_BEEP_MS);
  }
}

// -----------------------------------------------------------------------------
// updateColor()
// Blue = cold, green = comfortable, yellow = warm, red = hot.
// Called from loop() once per SAMPLE_MS.
// -----------------------------------------------------------------------------
void updateColor(float tempF) {
  if (tempF < COLD_F) {
    setRgb(0, 0, 255);
  } else if (tempF < WARM_F) {
    setRgb(0, 255, 0);
  } else if (tempF < HOT_F) {
    setRgb(255, 120, 0);                   // Red + some green looks yellow-orange
  } else {
    setRgb(255, 0, 0);
  }
}
