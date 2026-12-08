// =============================================================================
// Blink First, Panic Later — Project 08: Ultrasonic Parking Sensor
// Board: Arduino Uno R4 WiFi (5V Logic)
// Repo:  sketches/level-03/project-08-ultrasonic-parking-sensor/project-08-ultrasonic-parking-sensor.ino
// =============================================================================

// =============================================================================
// SECTION: Pin Assignments
// =============================================================================
const int BUZZER_PIN = 7;                  // Passive piezo buzzer via 1k-ohm resistor
const int ECHO_PIN = 12;                   // HC-SR04 Echo output
const int GREEN_PIN = 10;                  // Green LED (Project 2)
const int RED_PIN = 8;                     // Red LED (Project 1)
const int TRIG_PIN = 4;                    // HC-SR04 Trig input
const int YELLOW_PIN = 9;                  // Yellow LED (Project 2)

// =============================================================================
// SECTION: Tuning Constants
// =============================================================================
const unsigned long BEEP_MS = 40;          // Length of each parking beep
const float CAUTION_CM = 100.0;            // Closer than this: yellow + slow beeps
const unsigned long ECHO_TIMEOUT_US = 25000; // Give up after 25 ms (about 4 m round trip)
const unsigned long MEASURE_MS = 60;       // HC-SR04 needs about 60 ms between pings
const float STOP_CM = 10.0;                // Closer than this: solid tone
const float WARNING_CM = 30.0;             // Closer than this: red + fast beeps

// =============================================================================
// SECTION: State Variables
// =============================================================================
float distanceCm = -1.0;                   // Latest distance; -1 = nothing in range
unsigned long lastBeepMs = 0;              // millis() of the last beep
unsigned long lastMeasureMs = 0;           // millis() of the last ping

// =============================================================================
// SECTION: Arduino Entry Points
// =============================================================================

// -----------------------------------------------------------------------------
// setup()
// Configures the sensor pins, LEDs, buzzer, and serial link.
// Called once by the Arduino core at power-up or reset.
// -----------------------------------------------------------------------------
void setup() {
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(RED_PIN, OUTPUT);
  pinMode(YELLOW_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(TRIG_PIN, LOW);
  Serial.begin(115200);
}

// -----------------------------------------------------------------------------
// loop()
// Pings every MEASURE_MS, then updates the LEDs and the beeper every pass.
// Called repeatedly by the Arduino core; each ping waits at most 25 ms for its echo.
// -----------------------------------------------------------------------------
void loop() {
  unsigned long now = millis();
  if (now - lastMeasureMs >= MEASURE_MS) {
    lastMeasureMs = now;
    distanceCm = measureDistanceCm();
    setZoneLeds(distanceCm);
    Serial.print("distance_cm:");
    Serial.println(distanceCm, 1);
  }
  updateBeeper(distanceCm);
}

// =============================================================================
// SECTION: Helper Functions (alphabetical)
// =============================================================================

// -----------------------------------------------------------------------------
// measureDistanceCm()
// Sends a 10 us trigger pulse, times the echo, converts microseconds to cm.
// Called from loop() once per MEASURE_MS; blocks up to ECHO_TIMEOUT_US.
// -----------------------------------------------------------------------------
float measureDistanceCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);                   // HC-SR04 needs a 10 us trigger pulse
  digitalWrite(TRIG_PIN, LOW);
  unsigned long echoUs = pulseIn(ECHO_PIN, HIGH, ECHO_TIMEOUT_US);
  if (echoUs == 0) {
    return -1.0;                           // No echo: nothing in range
  }
  return echoUs * 0.0343 / 2.0;            // Sound: 0.0343 cm/us, out and back
}

// -----------------------------------------------------------------------------
// setZoneLeds()
// Green = clear, yellow = caution, red = warning or stop.
// Called from loop() once per MEASURE_MS.
// -----------------------------------------------------------------------------
void setZoneLeds(float cm) {
  bool inRange = cm > 0;
  digitalWrite(GREEN_PIN, (!inRange || cm >= CAUTION_CM) ? HIGH : LOW);
  digitalWrite(YELLOW_PIN, (inRange && cm < CAUTION_CM && cm >= WARNING_CM) ? HIGH : LOW);
  digitalWrite(RED_PIN, (inRange && cm < WARNING_CM) ? HIGH : LOW);
}

// -----------------------------------------------------------------------------
// updateBeeper()
// Beeps faster as the object gets closer; solid tone inside STOP_CM.
// Called from loop() every pass; starts a new beep only when its interval is up.
// -----------------------------------------------------------------------------
void updateBeeper(float cm) {
  unsigned long now = millis();
  if (cm <= 0 || cm >= CAUTION_CM) {
    noTone(BUZZER_PIN);                    // Clear: silence
    return;
  }
  if (cm < STOP_CM) {
    tone(BUZZER_PIN, 2000);                // Solid tone: stop now
    return;
  }
  unsigned long interval = map((long)cm, (long)STOP_CM, (long)CAUTION_CM, 80, 800);
  if (now - lastBeepMs >= interval) {
    lastBeepMs = now;
    tone(BUZZER_PIN, 2000, BEEP_MS);
  }
}
