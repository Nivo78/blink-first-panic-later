// =============================================================================
// Blink First, Panic Later — Project 02: Non-Blocking Heartbeat & Traffic Pattern
// Board: Arduino Uno R4 WiFi (5V Logic)
// Repo:  sketches/level-01/project-02-non-blocking-heartbeat/project-02-non-blocking-heartbeat.ino
// =============================================================================

// =============================================================================
// SECTION: Pin Assignments
// =============================================================================
const int RED_PIN = 8;                     // Red LED anode via 560-ohm resistor
const int YELLOW_PIN = 9;                  // Yellow LED anode via 560-ohm resistor
const int GREEN_PIN = 10;                  // Green LED anode via 560-ohm resistor
const int HEARTBEAT_PIN = LED_BUILTIN;     // Onboard "L" LED (pin 13)

// =============================================================================
// SECTION: Timing Constants (milliseconds)
// =============================================================================
const unsigned long GREEN_MS = 4000;       // How long green stays on
const unsigned long HEARTBEAT_MS = 500;    // Heartbeat half-period (1 blink per second)
const unsigned long RED_MS = 3000;         // How long red stays on
const unsigned long YELLOW_MS = 1500;      // How long yellow stays on

// =============================================================================
// SECTION: State Variables
// =============================================================================
bool heartbeatOn = false;                  // Current heartbeat LED state
int trafficStep = 0;                       // 0 = green, 1 = yellow, 2 = red
unsigned long lastHeartbeatMs = 0;         // millis() at the last heartbeat toggle
unsigned long lastTrafficMs = 0;           // millis() when the current light started

// =============================================================================
// SECTION: Arduino Entry Points
// =============================================================================

// -----------------------------------------------------------------------------
// setup()
// Configures all four LED pins as outputs and starts the pattern on green.
// Called once by the Arduino core at power-up or reset.
// -----------------------------------------------------------------------------
void setup() {
  pinMode(RED_PIN, OUTPUT);
  pinMode(YELLOW_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(HEARTBEAT_PIN, OUTPUT);
  setTrafficLights(0);                     // Start on green
  lastTrafficMs = millis();
}

// -----------------------------------------------------------------------------
// loop()
// Runs two independent timers: the heartbeat and the traffic pattern.
// Called repeatedly by the Arduino core; never blocks (no delay()).
// -----------------------------------------------------------------------------
void loop() {
  updateHeartbeat();
  updateTraffic();
}

// =============================================================================
// SECTION: Helper Functions (alphabetical)
// =============================================================================

// -----------------------------------------------------------------------------
// setTrafficLights()
// Turns on exactly one traffic LED: 0 = green, 1 = yellow, 2 = red.
// Called from setup() once and from updateTraffic() at each step change.
// -----------------------------------------------------------------------------
void setTrafficLights(int step) {
  digitalWrite(GREEN_PIN, step == 0 ? HIGH : LOW);
  digitalWrite(YELLOW_PIN, step == 1 ? HIGH : LOW);
  digitalWrite(RED_PIN, step == 2 ? HIGH : LOW);
}

// -----------------------------------------------------------------------------
// updateHeartbeat()
// Toggles the onboard LED every HEARTBEAT_MS without stopping the program.
// Called from loop() every pass; acts only when its interval has elapsed.
// -----------------------------------------------------------------------------
void updateHeartbeat() {
  unsigned long now = millis();
  if (now - lastHeartbeatMs >= HEARTBEAT_MS) {
    lastHeartbeatMs = now;
    heartbeatOn = !heartbeatOn;
    digitalWrite(HEARTBEAT_PIN, heartbeatOn ? HIGH : LOW);
  }
}

// -----------------------------------------------------------------------------
// updateTraffic()
// Advances green -> yellow -> red -> green when the current light's time is up.
// Called from loop() every pass; acts only when the current step has expired.
// -----------------------------------------------------------------------------
void updateTraffic() {
  unsigned long now = millis();
  unsigned long stepMs = GREEN_MS;         // Duration of the current step
  if (trafficStep == 1) {
    stepMs = YELLOW_MS;
  } else if (trafficStep == 2) {
    stepMs = RED_MS;
  }
  if (now - lastTrafficMs >= stepMs) {
    lastTrafficMs = now;
    trafficStep = (trafficStep + 1) % 3;   // Wrap 2 -> 0
    setTrafficLights(trafficStep);
  }
}
