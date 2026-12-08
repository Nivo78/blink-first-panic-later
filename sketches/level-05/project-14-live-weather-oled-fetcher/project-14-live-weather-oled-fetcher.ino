// =============================================================================
// Blink First, Panic Later — Project 14: Live Weather / API Fetcher to OLED
// Board: Arduino Nano ESP32 with Headers, ABX00083 (3.3V Logic — pins are NOT 5V tolerant)
// Repo:  sketches/level-05/project-14-live-weather-oled-fetcher/project-14-live-weather-oled-fetcher.ino
// Libraries (Library Manager): "ArduinoJson" (v7), "Adafruit SSD1306", "Adafruit GFX Library"
// Weather data: Open-Meteo (open-meteo.com) — free for non-commercial use, no API key.
// Edit arduino_secrets.h (Wi-Fi) and LATITUDE / LONGITUDE below first.
// =============================================================================

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "arduino_secrets.h"

// =============================================================================
// SECTION: Location (replace with your own; these are the geographic center of the US)
// =============================================================================
const char LATITUDE[] = "39.83";
const char LONGITUDE[] = "-98.58";

// =============================================================================
// SECTION: Display Constants
// =============================================================================
const uint8_t OLED_ADDRESS = 0x3C;         // SSD1306 from Project 11
const int SCREEN_HEIGHT = 64;              // Pixels
const int SCREEN_WIDTH = 128;              // Pixels

// =============================================================================
// SECTION: Timing Constants
// =============================================================================
const unsigned long CONNECT_TIMEOUT_MS = 20000; // Give up on the first connect after 20 s
const unsigned long FETCH_INTERVAL_MS = 600000; // Normal refresh: every 10 minutes
const unsigned long HTTP_TIMEOUT_MS = 8000;     // Abandon a slow request after 8 s
const unsigned long MAX_RETRY_MS = 300000;      // Back off no further than 5 minutes
const unsigned long RECONNECT_MS = 10000;       // While disconnected, retry Wi-Fi every 10 s
const unsigned long RETRY_START_MS = 30000;     // First retry 30 s after a failure
const unsigned long SCREEN_MS = 1000;           // Redraw once per second (age counter)

// =============================================================================
// SECTION: State Variables
// =============================================================================
bool displayReady = false;                 // true once the OLED answers
int failCount = 0;                         // Failures in a row (0 = last fetch worked)
bool haveWeather = false;                  // true after the first successful fetch
float humidityPct = 0.0;                   // Latest relative humidity, %
unsigned long lastFetchMs = 0;             // millis() of the last fetch attempt
unsigned long lastGoodFetchMs = 0;         // millis() of the last successful fetch
unsigned long lastReconnectMs = 0;         // millis() of the last Wi-Fi reconnect attempt
unsigned long lastScreenMs = 0;            // millis() of the last redraw
unsigned long nextWaitMs = 0;              // Wait before the next fetch (0 = fetch now)
String statusText = "Starting";            // One-line status for the screen
float temperatureF = 0.0;                  // Latest temperature, F
float windMph = 0.0;                       // Latest wind speed, mph

// =============================================================================
// SECTION: Objects
// =============================================================================
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// =============================================================================
// SECTION: Arduino Entry Points
// =============================================================================

// -----------------------------------------------------------------------------
// setup()
// Starts serial, the OLED, and Wi-Fi. The first fetch happens on the first loop().
// Called once by the Arduino core at power-up or reset; may take up to 20 s.
// -----------------------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  delay(1000);                             // Give the USB serial port time to appear
  displayReady = display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS);
  connectWifi();
}

// -----------------------------------------------------------------------------
// loop()
// Keeps Wi-Fi alive, fetches on schedule (with back-off after failures), redraws.
// Called repeatedly by the Arduino core; a fetch blocks for up to HTTP_TIMEOUT_MS.
// -----------------------------------------------------------------------------
void loop() {
  updateWifiReconnect();
  updateFetchTimer();
  unsigned long now = millis();
  if (displayReady && now - lastScreenMs >= SCREEN_MS) {
    lastScreenMs = now;
    drawWeather();
  }
}

// =============================================================================
// SECTION: Helper Functions (alphabetical)
// =============================================================================

// -----------------------------------------------------------------------------
// buildUrl()
// Builds the Open-Meteo request for current temperature, humidity, and wind.
// Called from fetchWeather() before each request.
// -----------------------------------------------------------------------------
String buildUrl() {
  String url = "https://api.open-meteo.com/v1/forecast?latitude=";
  url += LATITUDE;
  url += "&longitude=";
  url += LONGITUDE;
  url += "&current=temperature_2m,relative_humidity_2m,wind_speed_10m";
  url += "&temperature_unit=fahrenheit&wind_speed_unit=mph";
  return url;
}

// -----------------------------------------------------------------------------
// connectWifi()
// Joins the network, waiting up to CONNECT_TIMEOUT_MS, and prints the result.
// Called from setup() once; blocks while it waits (startup only).
// -----------------------------------------------------------------------------
void connectWifi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < CONNECT_TIMEOUT_MS) {
    delay(250);
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Wi-Fi connected: ");
    Serial.println(WiFi.localIP());
    statusText = "Wi-Fi OK";
  } else {
    Serial.println("Wi-Fi not connected yet; will keep trying.");
    statusText = "No Wi-Fi";
  }
}

// -----------------------------------------------------------------------------
// drawWeather()
// Shows temperature, humidity, wind, data age, and the status line.
// Called from loop() once per SCREEN_MS when the display is present.
// -----------------------------------------------------------------------------
void drawWeather() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print("WEATHER");
  if (haveWeather) {
    display.setTextSize(2);
    display.setCursor(0, 12);
    display.print(temperatureF, 1);
    display.print(" F");
    display.setTextSize(1);
    display.setCursor(0, 32);
    display.print("Humidity ");
    display.print(humidityPct, 0);
    display.print("%");
    display.setCursor(0, 42);
    display.print("Wind ");
    display.print(windMph, 1);
    display.print(" mph");
    display.setCursor(80, 0);
    display.print((millis() - lastGoodFetchMs) / 60000);
    display.print("m ago");
  }
  display.setCursor(0, 55);
  display.print(statusText);
  display.display();
}

// -----------------------------------------------------------------------------
// fetchWeather()
// Requests the forecast over HTTPS, parses the JSON, and stores the readings.
// Called from updateFetchTimer() when a fetch is due; blocks up to HTTP_TIMEOUT_MS.
// -----------------------------------------------------------------------------
bool fetchWeather() {
  if (WiFi.status() != WL_CONNECTED) {
    statusText = "No Wi-Fi";
    return false;
  }
  WiFiClientSecure client;
  client.setInsecure();                    // Encrypts, but skips server identity check (see Ch. 14)
  HTTPClient http;
  http.setTimeout(HTTP_TIMEOUT_MS);
  if (!http.begin(client, buildUrl())) {
    statusText = "Bad URL";
    return false;
  }
  int code = http.GET();
  if (code != 200) {
    statusText = "HTTP " + String(code);   // Negative codes = connection errors
    http.end();
    return false;
  }
  String payload = http.getString();
  http.end();
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, payload);
  if (err) {
    statusText = "JSON error";
    return false;
  }
  JsonObject current = doc["current"];
  if (!current["temperature_2m"].is<float>()) {
    statusText = "Missing data";
    return false;
  }
  temperatureF = current["temperature_2m"].as<float>();
  humidityPct = current["relative_humidity_2m"].as<float>();
  windMph = current["wind_speed_10m"].as<float>();
  statusText = "Updated OK";
  return true;
}

// -----------------------------------------------------------------------------
// handleFetchResult()
// Success: normal 10-minute schedule. Failure: wait 30 s, then 60 s, 120 s ... max 5 min.
// Called from updateFetchTimer() after each fetch attempt.
// -----------------------------------------------------------------------------
void handleFetchResult(bool ok) {
  if (ok) {
    failCount = 0;
    haveWeather = true;
    lastGoodFetchMs = millis();
    nextWaitMs = FETCH_INTERVAL_MS;
    Serial.print("tempF:");
    Serial.print(temperatureF, 1);
    Serial.print(",humidity:");
    Serial.print(humidityPct, 0);
    Serial.print(",windMph:");
    Serial.println(windMph, 1);
    return;
  }
  failCount++;
  unsigned long wait = RETRY_START_MS;
  for (int i = 1; i < failCount && wait < MAX_RETRY_MS; i++) {
    wait = wait * 2;                       // Exponential back-off
  }
  nextWaitMs = min(wait, MAX_RETRY_MS);
  Serial.print("Fetch failed (");
  Serial.print(statusText);
  Serial.print("). Retry in ");
  Serial.print(nextWaitMs / 1000);
  Serial.println(" s");
}

// -----------------------------------------------------------------------------
// updateFetchTimer()
// Starts a fetch when nextWaitMs has passed since the last attempt.
// Called from loop() every pass.
// -----------------------------------------------------------------------------
void updateFetchTimer() {
  unsigned long now = millis();
  if (lastFetchMs != 0 && now - lastFetchMs < nextWaitMs) {
    return;
  }
  lastFetchMs = now;
  if (lastFetchMs == 0) {
    lastFetchMs = 1;                       // 0 means "never fetched"; avoid it
  }
  statusText = "Fetching...";
  if (displayReady) {
    drawWeather();
  }
  handleFetchResult(fetchWeather());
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
  WiFi.reconnect();
}
