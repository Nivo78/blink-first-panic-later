// =============================================================================
// Blink First, Panic Later — Project 13: Wi-Fi Local Web Switch
// Board: Arduino Nano ESP32 with Headers, ABX00083 (3.3V Logic — pins are NOT 5V tolerant)
// Repo:  sketches/level-05/project-13-wifi-local-web-switch/project-13-wifi-local-web-switch.ino
// Edit arduino_secrets.h (the second tab) with your Wi-Fi name and password first.
// =============================================================================

#include <WiFi.h>
#include <WebServer.h>
#include "arduino_secrets.h"

// =============================================================================
// SECTION: Pin Assignments
// =============================================================================
const int BUZZER_PIN = 3;                  // Passive piezo buzzer via 1k-ohm resistor
const int LED_PIN = 2;                     // Red LED via 330-ohm resistor (Project 10)

// =============================================================================
// SECTION: Timing Constants
// =============================================================================
const unsigned long CONNECT_TIMEOUT_MS = 20000; // Give up on the first connect after 20 s
const unsigned long RECONNECT_MS = 10000;  // While disconnected, retry every 10 s

// =============================================================================
// SECTION: State Variables
// =============================================================================
unsigned long lastReconnectMs = 0;         // millis() of the last reconnect attempt
bool ledOn = false;                        // Current LED state

// =============================================================================
// SECTION: Objects
// =============================================================================
WebServer server(80);                      // HTTP server on the standard web port

// =============================================================================
// SECTION: Arduino Entry Points
// =============================================================================

// -----------------------------------------------------------------------------
// setup()
// Joins Wi-Fi, registers the web pages, and starts the server.
// Called once by the Arduino core at power-up or reset; may take up to 20 s.
// -----------------------------------------------------------------------------
void setup() {
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  setLed(false);
  Serial.begin(115200);
  delay(1000);                             // Give the USB serial port time to appear
  connectWifi();
  server.on("/", handleRoot);              // Each path calls a plain function
  server.on("/on", handleOn);
  server.on("/off", handleOff);
  server.on("/beep", handleBeep);
  server.onNotFound(handleNotFound);
  server.begin();
}

// -----------------------------------------------------------------------------
// loop()
// Answers any waiting web request and keeps the Wi-Fi link alive.
// Called repeatedly by the Arduino core; never blocks.
// -----------------------------------------------------------------------------
void loop() {
  server.handleClient();
  updateWifiReconnect();
}

// =============================================================================
// SECTION: Helper Functions (alphabetical)
// =============================================================================

// -----------------------------------------------------------------------------
// buildPage()
// Returns the HTML for the control page, showing the current LED state.
// Called from handleRoot() on every page load.
// -----------------------------------------------------------------------------
String buildPage() {
  String page = "<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width'>";
  page += "<title>Bench Switch</title></head><body style='font-family:sans-serif;text-align:center'>";
  page += "<h1>Bench Switch</h1><p>LED is <b>";
  page += ledOn ? "ON" : "OFF";
  page += "</b></p>";
  page += "<p><a href='/on'><button style='font-size:24px'>ON</button></a> ";
  page += "<a href='/off'><button style='font-size:24px'>OFF</button></a></p>";
  page += "<p><a href='/beep'><button style='font-size:24px'>BEEP</button></a></p>";
  page += "</body></html>";
  return page;
}

// -----------------------------------------------------------------------------
// connectWifi()
// Starts joining the network and waits up to CONNECT_TIMEOUT_MS, then prints the IP.
// Called from setup() once; blocks while it waits (startup only).
// -----------------------------------------------------------------------------
void connectWifi() {
  Serial.print("Connecting to ");
  Serial.println(WIFI_SSID);
  WiFi.mode(WIFI_STA);                     // Station mode: join an existing network
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < CONNECT_TIMEOUT_MS) {
    delay(250);
    Serial.print(".");
  }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Connected. Open this address in a browser: http://");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("Not connected yet. Check arduino_secrets.h; will keep retrying.");
  }
}

// -----------------------------------------------------------------------------
// handleBeep()
// Plays a short beep, then sends the browser back to the main page.
// Called by the web server when a browser requests /beep.
// -----------------------------------------------------------------------------
void handleBeep() {
  tone(BUZZER_PIN, 2000, 150);
  redirectHome();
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
// handleOff()
// Turns the LED off, then sends the browser back to the main page.
// Called by the web server when a browser requests /off.
// -----------------------------------------------------------------------------
void handleOff() {
  setLed(false);
  redirectHome();
}

// -----------------------------------------------------------------------------
// handleOn()
// Turns the LED on, then sends the browser back to the main page.
// Called by the web server when a browser requests /on.
// -----------------------------------------------------------------------------
void handleOn() {
  setLed(true);
  redirectHome();
}

// -----------------------------------------------------------------------------
// handleRoot()
// Sends the control page.
// Called by the web server when a browser requests /.
// -----------------------------------------------------------------------------
void handleRoot() {
  server.send(200, "text/html", buildPage());
}

// -----------------------------------------------------------------------------
// redirectHome()
// Tells the browser to load / (HTTP 303), so a refresh does not repeat the action.
// Called from handleBeep(), handleOff(), and handleOn().
// -----------------------------------------------------------------------------
void redirectHome() {
  server.sendHeader("Location", "/");
  server.send(303);
}

// -----------------------------------------------------------------------------
// setLed()
// Sets the LED and remembers its state for the web page.
// Called from setup(), handleOn(), and handleOff().
// -----------------------------------------------------------------------------
void setLed(bool on) {
  ledOn = on;
  digitalWrite(LED_PIN, on ? HIGH : LOW);
  Serial.println(on ? "LED ON" : "LED OFF");
}

// -----------------------------------------------------------------------------
// updateWifiReconnect()
// If the network drops, asks to reconnect every RECONNECT_MS without blocking.
// Called from loop() every pass.
// -----------------------------------------------------------------------------
void updateWifiReconnect() {
  unsigned long now = millis();
  if (WiFi.status() == WL_CONNECTED || now - lastReconnectMs < RECONNECT_MS) {
    return;
  }
  lastReconnectMs = now;
  Serial.println("Wi-Fi lost — reconnecting...");
  WiFi.reconnect();
}
