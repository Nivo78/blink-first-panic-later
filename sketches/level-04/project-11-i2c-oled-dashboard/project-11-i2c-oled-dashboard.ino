// =============================================================================
// Blink First, Panic Later — Project 11: Live I2C OLED Dashboard
// Board: Arduino Nano ESP32 with Headers, ABX00083 (3.3V Logic — pins are NOT 5V tolerant)
// Repo:  sketches/level-04/project-11-i2c-oled-dashboard/project-11-i2c-oled-dashboard.ino
// Libraries (Library Manager): "Adafruit SSD1306", "Adafruit GFX Library"
// =============================================================================

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// =============================================================================
// SECTION: Pin Assignments (I2C uses A4 = SDA, A5 = SCL automatically)
// =============================================================================
const int POT_PIN = A0;                    // Potentiometer wiper; ends to 3V3 and GND
const int THERMISTOR_PIN = A1;             // Junction of 10k fixed resistor and thermistor

// =============================================================================
// SECTION: Display Constants
// =============================================================================
const uint8_t OLED_ADDRESS = 0x3C;         // Most 0.96" SSD1306 modules; some use 0x3D
const int SCREEN_HEIGHT = 64;              // Pixels
const int SCREEN_WIDTH = 128;              // Pixels

// =============================================================================
// SECTION: Thermistor Constants (same part as Project 6, now on 3.3V)
// =============================================================================
const float BETA = 3950.0;                 // Thermistor Beta value
const float FIXED_OHMS = 10000.0;          // Fixed resistor from 3V3 to A1
const float NOMINAL_KELVIN = 298.15;       // 25 C in kelvin
const float NOMINAL_OHMS = 10000.0;        // Thermistor resistance at 25 C
const float SUPPLY_MV = 3300.0;            // Divider supply in millivolts

// =============================================================================
// SECTION: Timing Constants
// =============================================================================
const unsigned long REFRESH_MS = 250;      // Redraw the screen 4 times per second

// =============================================================================
// SECTION: State Variables
// =============================================================================
bool displayReady = false;                 // false if the OLED did not answer at startup
unsigned long lastRefreshMs = 0;           // millis() of the last redraw

// =============================================================================
// SECTION: Objects
// =============================================================================
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1); // -1 = no reset pin

// =============================================================================
// SECTION: Arduino Entry Points
// =============================================================================

// -----------------------------------------------------------------------------
// setup()
// Starts USB serial, then the I2C display. Reports if the display is missing.
// Called once by the Arduino core at power-up or reset.
// -----------------------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  delay(1000);                             // Give the USB serial port time to appear
  displayReady = display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS);
  if (!displayReady) {
    Serial.println("OLED not found at 0x3C. Check SDA=A4, SCL=A5, VCC=3V3, GND.");
  }
}

// -----------------------------------------------------------------------------
// loop()
// Every REFRESH_MS: reads both sensors and redraws the dashboard.
// Called repeatedly by the Arduino core; a redraw takes about 25 ms.
// -----------------------------------------------------------------------------
void loop() {
  unsigned long now = millis();
  if (now - lastRefreshMs < REFRESH_MS) {
    return;
  }
  lastRefreshMs = now;
  float tempC = readTemperatureC();
  int potPercent = readPotPercent();
  Serial.print("tempC:");
  Serial.print(tempC, 1);
  Serial.print(",pot:");
  Serial.println(potPercent);
  if (displayReady) {
    drawDashboard(tempC, potPercent);
  }
}

// =============================================================================
// SECTION: Helper Functions (alphabetical)
// =============================================================================

// -----------------------------------------------------------------------------
// drawDashboard()
// Draws temperature (F and C), the dial percent, and a bar graph.
// Called from loop() once per REFRESH_MS when the display is present.
// -----------------------------------------------------------------------------
void drawDashboard(float tempC, int potPercent) {
  float tempF = tempC * 9.0 / 5.0 + 32.0;
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print("BENCH DASHBOARD");
  display.setTextSize(2);
  display.setCursor(0, 14);
  display.print(tempF, 1);
  display.print(" F");
  display.setTextSize(1);
  display.setCursor(0, 32);
  display.print(tempC, 1);
  display.print(" C");
  display.setCursor(0, 46);
  display.print("Dial ");
  display.print(potPercent);
  display.print("%");
  display.drawRect(60, 46, 66, 8, SSD1306_WHITE);              // Bar outline
  display.fillRect(61, 47, potPercent * 64 / 100, 6, SSD1306_WHITE); // Bar fill
  display.display();                       // Send the frame over I2C
}

// -----------------------------------------------------------------------------
// readPotPercent()
// Reads the dial and scales it to 0..100 percent.
// Called from loop() once per REFRESH_MS.
// -----------------------------------------------------------------------------
int readPotPercent() {
  int millivolts = analogReadMilliVolts(POT_PIN);
  int percent = (int)(millivolts * 100.0 / SUPPLY_MV + 0.5);
  return constrain(percent, 0, 100);
}

// -----------------------------------------------------------------------------
// readTemperatureC()
// Reads the divider voltage in millivolts, finds thermistor ohms, applies Beta.
// Called from loop() once per REFRESH_MS.
// -----------------------------------------------------------------------------
float readTemperatureC() {
  float millivolts = analogReadMilliVolts(THERMISTOR_PIN);
  millivolts = constrain(millivolts, 1.0f, SUPPLY_MV - 1.0f); // Guard against divide-by-zero
  float thermistorOhms = FIXED_OHMS * millivolts / (SUPPLY_MV - millivolts);
  float kelvin = 1.0 / (1.0 / NOMINAL_KELVIN + log(thermistorOhms / NOMINAL_OHMS) / BETA);
  return kelvin - 273.15;
}
