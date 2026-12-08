// =============================================================================
// Blink First, Panic Later — Project 15: Full Bench Monitor State Machine
// Board: Arduino Nano ESP32 with Headers, ABX00083 (3.3V Logic — pins are NOT 5V tolerant)
// Repo:  sketches/level-05/project-15-bench-monitor-state-machine/project-15-bench-monitor-state-machine.ino
// Libraries (Library Manager): "Adafruit BME280 Library", "Adafruit SSD1306", "Adafruit GFX Library"
// Edit arduino_secrets.h (the second tab) with your Wi-Fi name and password first.
// =============================================================================

#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_BME280.h>
#include "arduino_secrets.h"

// =============================================================================
// SECTION: Pin Assignments (I2C uses A4 = SDA, A5 = SCL)
// =============================================================================
const int BUTTON_PIN = 4;                  // Pushbutton to GND, internal pull-up
const int BUZZER_PIN = 3;                  // Passive piezo buzzer via 1k-ohm resistor
const int LED_PIN = 2;                     // Red alarm LED via 330-ohm resistor

// =============================================================================
// SECTION: Alarm Settings
// =============================================================================
const float ALARM_F = 85.0;                // Alarm at or above this (a warm fingertip will do it)
const float CLEAR_F = 83.0;                // Alarm clears below this (2 F of hysteresis)

// =============================================================================
// SECTION: Hardware and Timing Constants
// =============================================================================
const uint8_t BME_ADDRESS_ALT = 0x77;      // BME280 alternate address
const uint8_t BME_ADDRESS_MAIN = 0x76;     // BME280 usual address
const unsigned long CONNECT_TIMEOUT_MS = 20000; // Leave CONNECTING after 20 s, Wi-Fi or not
const unsigned long DEBOUNCE_MS = 30;      // Button must hold steady this long
const unsigned long FAULT_RETRY_MS = 5000; // In FAULT, try the sensor again every 5 s
const uint8_t OLED_ADDRESS = 0x3C;         // SSD1306 display
const unsigned long RECONNECT_MS = 10000;  // While disconnected, retry Wi-Fi every 10 s
const unsigned long SAMPLE_MS = 1000;      // Read the sensor once per second
const int SCREEN_HEIGHT = 64;              // Pixels
const unsigned long SCREEN_MS = 500;       // Redraw twice per second
const int SCREEN_WIDTH = 128;              // Pixels
const unsigned long SILENCE_MS = 600000;   // A silenced alarm re-arms after 10 minutes

// =============================================================================
// SECTION: States
// =============================================================================
enum BenchState {
  STATE_BOOT,                              // Starting sensors
  STATE_CONNECTING,                        // Joining Wi-Fi (bounded wait)
  STATE_MONITORING,                        // Normal: watching temperature
  STATE_ALARM,                             // Too hot: LED flashes, buzzer beeps
  STATE_SILENCED,                          // Too hot, but acknowledged: LED steady, quiet
  STATE_FAULT                              // Sensor missing or failed: retrying
};

// =============================================================================
// SECTION: State Variables
// =============================================================================
BenchState currentState = STATE_BOOT;      // The one state the machine is in right now
bool displayReady = false;                 // true once the OLED answers
unsigned long lastAlarmBeepMs = 0;         // millis() of the last alarm beep
int lastRawButton = HIGH;                  // Raw button reading for debounce
float lastTempF = 0.0;                     // Latest good temperature reading, F
unsigned long lastButtonChangeMs = 0;      // millis() when the raw reading last changed
unsigned long lastReconnectMs = 0;         // millis() of the last Wi-Fi reconnect attempt
unsigned long lastSampleMs = 0;            // millis() of the last sensor read
unsigned long lastScreenMs = 0;            // millis() of the last redraw
bool sensorOk = false;                     // Result of the most recent sensor read
bool serverStarted = false;                // true once server.begin() has run
int stableButton = HIGH;                   // Debounced button state
unsigned long stateEnteredMs = 0;          // millis() when the current state began

// =============================================================================
// SECTION: Objects
// =============================================================================
Adafruit_BME280 bme;
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
WebServer server(80);

// =============================================================================
// SECTION: Arduino Entry Points
// =============================================================================

// -----------------------------------------------------------------------------
// setup()
// Sets up pins, serial, display, and the web pages. Everything else is the machine's job.
// Called once by the Arduino core at power-up or reset.
// -----------------------------------------------------------------------------
void setup() {
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  Serial.begin(115200);
  delay(1000);                             // Give the USB serial port time to appear
  Wire.begin();
  displayReady = display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS);
  server.on("/", handleRoot);
  server.on("/ack", handleAck);
  server.onNotFound(handleNotFound);
  changeState(STATE_BOOT);
}

// -----------------------------------------------------------------------------
// loop()
// Services the web server, runs exactly one state handler, then redraws.
// Called repeatedly by the Arduino core; never blocks.
// -----------------------------------------------------------------------------
void loop() {
  server.handleClient();
  updateWifiReconnect();
  bool pressed = readButtonPressed();
  switch (currentState) {
    case STATE_BOOT:       runBoot();               break;
    case STATE_CONNECTING: runConnecting();         break;
    case STATE_MONITORING: runMonitoring();         break;
    case STATE_ALARM:      runAlarm(pressed);       break;
    case STATE_SILENCED:   runSilenced();           break;
    case STATE_FAULT:      runFault();              break;
  }
  unsigned long now = millis();
  if (displayReady && now - lastScreenMs >= SCREEN_MS) {
    lastScreenMs = now;
    drawScreen();
  }
}

// =============================================================================
// SECTION: Helper Functions (alphabetical)
// =============================================================================

// -----------------------------------------------------------------------------
// buildStatusPage()
// Returns the status page HTML; it reloads itself every 5 seconds.
// Called from handleRoot() on every page load.
// -----------------------------------------------------------------------------
String buildStatusPage() {
  String page = "<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width'>";
  page += "<meta http-equiv='refresh' content='5'><title>Bench Monitor</title></head>";
  page += "<body style='font-family:sans-serif;text-align:center'><h1>Bench Monitor</h1>";
  page += "<p>State: <b>";
  page += stateName(currentState);
  page += "</b></p><p>Temperature: <b>";
  page += sensorOk ? String(lastTempF, 1) + " F" : String("--");
  page += "</b></p><p>Alarm at ";
  page += String(ALARM_F, 1);
  page += " F</p>";
  if (currentState == STATE_ALARM) {
    page += "<p><a href='/ack'><button style='font-size:24px'>SILENCE ALARM</button></a></p>";
  }
  page += "</body></html>";
  return page;
}

// -----------------------------------------------------------------------------
// changeState()
// The only place currentState changes: logs it, stamps the time, sets outputs.
// Called from setup() and every run...() handler that makes a transition.
// -----------------------------------------------------------------------------
void changeState(BenchState next) {
  Serial.print("STATE: ");
  Serial.print(stateName(currentState));
  Serial.print(" -> ");
  Serial.println(stateName(next));
  currentState = next;
  stateEnteredMs = millis();
  noTone(BUZZER_PIN);                      // Every state starts quiet
  digitalWrite(LED_PIN, next == STATE_SILENCED ? HIGH : LOW);
}

// -----------------------------------------------------------------------------
// drawScreen()
// Shows the state name, temperature, alarm point, and Wi-Fi address.
// Called from loop() once per SCREEN_MS when the display is present.
// -----------------------------------------------------------------------------
void drawScreen() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print(stateName(currentState));
  display.setTextSize(2);
  display.setCursor(0, 14);
  if (sensorOk) {
    display.print(lastTempF, 1);
    display.print(" F");
  } else {
    display.print("--.- F");
  }
  display.setTextSize(1);
  display.setCursor(0, 36);
  display.print("Alarm at ");
  display.print(ALARM_F, 1);
  display.print(" F");
  display.setCursor(0, 52);
  if (WiFi.status() == WL_CONNECTED) {
    display.print(WiFi.localIP());
  } else {
    display.print("Wi-Fi: offline");
  }
  display.display();
}

// -----------------------------------------------------------------------------
// handleAck()
// Web "SILENCE ALARM" button: same effect as pressing the bench button.
// Called by the web server when a browser requests /ack.
// -----------------------------------------------------------------------------
void handleAck() {
  if (currentState == STATE_ALARM) {
    changeState(STATE_SILENCED);
  }
  server.sendHeader("Location", "/");
  server.send(303);
}

// -----------------------------------------------------------------------------
// handleNotFound()
// Answers unknown paths with a plain 404 message.
// Called by the web server for any path not registered in setup().
// -----------------------------------------------------------------------------
void handleNotFound() {
  server.send(404, "text/plain", "Not found. Try /");
}

// -----------------------------------------------------------------------------
// handleRoot()
// Sends the status page.
// Called by the web server when a browser requests /.
// -----------------------------------------------------------------------------
void handleRoot() {
  server.send(200, "text/html", buildStatusPage());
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
// readSensor()
// Reads the BME280 once per SAMPLE_MS; sets sensorOk and lastTempF.
// Called from runMonitoring(), runAlarm() and runSilenced() every pass.
// Returns true when a new reading was taken this call.
// -----------------------------------------------------------------------------
bool readSensor() {
  unsigned long now = millis();
  if (now - lastSampleMs < SAMPLE_MS) {
    return false;
  }
  lastSampleMs = now;
  float tempC = bme.readTemperature();
  sensorOk = !isnan(tempC) && tempC > -40.0 && tempC < 85.0; // BME280 operating range
  if (sensorOk) {
    lastTempF = tempC * 9.0 / 5.0 + 32.0;
  }
  return true;
}

// -----------------------------------------------------------------------------
// runAlarm()
// Flashes the LED and beeps twice a second. Button or web page -> SILENCED.
// Cooling below CLEAR_F -> MONITORING. Lost sensor -> FAULT.
// Called from loop() every pass while in STATE_ALARM.
// -----------------------------------------------------------------------------
void runAlarm(bool pressed) {
  unsigned long now = millis();
  unsigned long phase = (now - stateEnteredMs) % 500; // 500 ms flash cycle
  digitalWrite(LED_PIN, phase < 250 ? HIGH : LOW);
  if (now - lastAlarmBeepMs >= 500) {
    lastAlarmBeepMs = now;
    tone(BUZZER_PIN, 2500, 150);
  }
  if (pressed) {
    changeState(STATE_SILENCED);
    return;
  }
  if (readSensor()) {
    if (!sensorOk) {
      changeState(STATE_FAULT);
    } else if (lastTempF < CLEAR_F) {
      changeState(STATE_MONITORING);
    }
  }
}

// -----------------------------------------------------------------------------
// runBoot()
// Starts the BME280. Found -> CONNECTING. Not found -> FAULT.
// Called from loop() while in STATE_BOOT (runs once, then always transitions).
// -----------------------------------------------------------------------------
void runBoot() {
  bool ok = bme.begin(BME_ADDRESS_MAIN, &Wire) || bme.begin(BME_ADDRESS_ALT, &Wire);
  if (!ok) {
    changeState(STATE_FAULT);
    return;
  }
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);    // Starts joining; does not wait
  changeState(STATE_CONNECTING);
}

// -----------------------------------------------------------------------------
// runConnecting()
// Waits for Wi-Fi without blocking. Connected or timed out -> MONITORING.
// Called from loop() every pass while in STATE_CONNECTING.
// -----------------------------------------------------------------------------
void runConnecting() {
  if (WiFi.status() == WL_CONNECTED) {
    startServer();
    Serial.print("Status page: http://");
    Serial.println(WiFi.localIP());
    changeState(STATE_MONITORING);
  } else if (millis() - stateEnteredMs >= CONNECT_TIMEOUT_MS) {
    startServer();                         // Starts now; answers once Wi-Fi arrives
    Serial.println("No Wi-Fi yet: monitoring locally, retrying in the background.");
    changeState(STATE_MONITORING);
  }
}

// -----------------------------------------------------------------------------
// runFault()
// Retries the sensor every FAULT_RETRY_MS; recovers to MONITORING when it answers.
// Called from loop() every pass while in STATE_FAULT.
// -----------------------------------------------------------------------------
void runFault() {
  sensorOk = false;
  digitalWrite(LED_PIN, ((millis() - stateEnteredMs) / 1000) % 2 == 0 ? HIGH : LOW); // Slow blink
  if (millis() - stateEnteredMs < FAULT_RETRY_MS) {
    return;
  }
  stateEnteredMs = millis();               // Restart the retry timer
  if (bme.begin(BME_ADDRESS_MAIN, &Wire) || bme.begin(BME_ADDRESS_ALT, &Wire)) {
    if (WiFi.status() != WL_CONNECTED) {
      WiFi.mode(WIFI_STA);
      WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    }
    startServer();
    changeState(STATE_MONITORING);
  } else {
    Serial.println("FAULT: BME280 still not answering.");
  }
}

// -----------------------------------------------------------------------------
// runMonitoring()
// Normal watch. Too hot -> ALARM. Bad reading -> FAULT.
// Called from loop() every pass while in STATE_MONITORING.
// -----------------------------------------------------------------------------
void runMonitoring() {
  if (!readSensor()) {
    return;
  }
  if (!sensorOk) {
    changeState(STATE_FAULT);
  } else if (lastTempF >= ALARM_F) {
    changeState(STATE_ALARM);
  }
}

// -----------------------------------------------------------------------------
// runSilenced()
// Quiet, LED steady. Cooled below CLEAR_F -> MONITORING. Still hot after
// SILENCE_MS -> ALARM again. Bad reading -> FAULT.
// Called from loop() every pass while in STATE_SILENCED.
// -----------------------------------------------------------------------------
void runSilenced() {
  if (millis() - stateEnteredMs >= SILENCE_MS) {
    changeState(STATE_ALARM);
    return;
  }
  if (!readSensor()) {
    return;
  }
  if (!sensorOk) {
    changeState(STATE_FAULT);
  } else if (lastTempF < CLEAR_F) {
    changeState(STATE_MONITORING);
  }
}

// -----------------------------------------------------------------------------
// startServer()
// Starts the web server the first time it is called; later calls do nothing.
// Called from runConnecting() and runFault().
// -----------------------------------------------------------------------------
void startServer() {
  if (!serverStarted) {
    server.begin();
    serverStarted = true;
  }
}

// -----------------------------------------------------------------------------
// stateName()
// Returns a short printable name for a state.
// Called from changeState(), drawScreen(), and buildStatusPage().
// -----------------------------------------------------------------------------
const char *stateName(BenchState state) {
  switch (state) {
    case STATE_BOOT:       return "BOOT";
    case STATE_CONNECTING: return "CONNECTING";
    case STATE_MONITORING: return "MONITORING";
    case STATE_ALARM:      return "ALARM";
    case STATE_SILENCED:   return "SILENCED";
    case STATE_FAULT:      return "FAULT";
  }
  return "UNKNOWN";
}

// -----------------------------------------------------------------------------
// updateWifiReconnect()
// Outside CONNECTING, asks to reconnect every RECONNECT_MS if the link is down.
// Called from loop() every pass.
// -----------------------------------------------------------------------------
void updateWifiReconnect() {
  unsigned long now = millis();
  if (currentState == STATE_BOOT || currentState == STATE_CONNECTING) {
    return;
  }
  if (WiFi.status() == WL_CONNECTED || now - lastReconnectMs < RECONNECT_MS) {
    return;
  }
  lastReconnectMs = now;
  WiFi.reconnect();
}
