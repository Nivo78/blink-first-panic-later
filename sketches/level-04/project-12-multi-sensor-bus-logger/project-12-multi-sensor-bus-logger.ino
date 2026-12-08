// =============================================================================
// Blink First, Panic Later — Project 12: Multi-Sensor Bus Scanner & Data Logger
// Board: Arduino Nano ESP32 with Headers, ABX00083 (3.3V Logic — pins are NOT 5V tolerant)
// Repo:  sketches/level-04/project-12-multi-sensor-bus-logger/project-12-multi-sensor-bus-logger.ino
// Libraries (Library Manager): "Adafruit BME280 Library" (installs "Adafruit Unified Sensor"),
//                              "Adafruit SSD1306", "Adafruit GFX Library"
// =============================================================================

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_BME280.h>

// =============================================================================
// SECTION: Constants
// =============================================================================
const uint8_t BME_ADDRESS_ALT = 0x77;      // BME280 address with SDO tied high
const uint8_t BME_ADDRESS_MAIN = 0x76;     // BME280 address with SDO tied low (most boards)
const uint8_t OLED_ADDRESS = 0x3C;         // SSD1306 from Project 11
const int RING_SIZE = 60;                  // Keep the last 60 samples (2 minutes)
const unsigned long SAMPLE_MS = 2000;      // One sample every 2 seconds
const int SCREEN_HEIGHT = 64;              // Pixels
const int SCREEN_WIDTH = 128;              // Pixels

// =============================================================================
// SECTION: State Variables
// =============================================================================
bool bmeReady = false;                     // true once the BME280 answers
bool displayReady = false;                 // true once the OLED answers
unsigned long lastSampleMs = 0;            // millis() of the last sample
int ringCount = 0;                         // How many slots hold real data (0..RING_SIZE)
float ringHumidity[RING_SIZE];             // Humidity history, percent
int ringNext = 0;                          // Slot the next sample will overwrite
float ringTempC[RING_SIZE];                // Temperature history, C

// =============================================================================
// SECTION: Objects
// =============================================================================
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
Adafruit_BME280 bme;

// =============================================================================
// SECTION: Arduino Entry Points
// =============================================================================

// -----------------------------------------------------------------------------
// setup()
// Scans the I2C bus, starts the display and the BME280, prints the CSV header.
// Called once by the Arduino core at power-up or reset.
// -----------------------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  delay(1000);                             // Give the USB serial port time to appear
  Wire.begin();
  scanI2cBus();
  displayReady = display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS);
  bmeReady = startBme280();
  Serial.println("ms,temp_c,humidity_pct,pressure_hpa");
}

// -----------------------------------------------------------------------------
// loop()
// Every SAMPLE_MS: reads the BME280, stores it in the ring buffer, logs and draws.
// Called repeatedly by the Arduino core; never blocks.
// -----------------------------------------------------------------------------
void loop() {
  unsigned long now = millis();
  if (now - lastSampleMs < SAMPLE_MS) {
    return;
  }
  lastSampleMs = now;
  if (!bmeReady) {
    Serial.println("BME280 not found — check wiring and run the scan again (reset).");
    return;
  }
  float tempC = bme.readTemperature();
  float humidity = bme.readHumidity();
  float pressureHpa = bme.readPressure() / 100.0;
  addToRing(tempC, humidity);
  printCsvLine(now, tempC, humidity, pressureHpa);
  if (displayReady) {
    drawLogger(tempC, humidity, pressureHpa);
  }
}

// =============================================================================
// SECTION: Helper Functions (alphabetical)
// =============================================================================

// -----------------------------------------------------------------------------
// addToRing()
// Stores one sample, overwriting the oldest once the buffer is full.
// Called from loop() once per SAMPLE_MS.
// -----------------------------------------------------------------------------
void addToRing(float tempC, float humidity) {
  ringTempC[ringNext] = tempC;
  ringHumidity[ringNext] = humidity;
  ringNext = (ringNext + 1) % RING_SIZE;   // Wrap to slot 0 after the last slot
  if (ringCount < RING_SIZE) {
    ringCount++;
  }
}

// -----------------------------------------------------------------------------
// drawLogger()
// Shows the current reading plus the min and max temperature in the buffer.
// Called from loop() once per SAMPLE_MS when the display is present.
// -----------------------------------------------------------------------------
void drawLogger(float tempC, float humidity, float pressureHpa) {
  float minC = tempC;
  float maxC = tempC;
  for (int i = 0; i < ringCount; i++) {
    if (ringTempC[i] < minC) {
      minC = ringTempC[i];
    }
    if (ringTempC[i] > maxC) {
      maxC = ringTempC[i];
    }
  }
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print("LOGGER  ");
  display.print(ringCount);
  display.print("/");
  display.print(RING_SIZE);
  display.setCursor(0, 14);
  display.print("Temp  ");
  display.print(tempC, 1);
  display.print(" C");
  display.setCursor(0, 26);
  display.print("Humid ");
  display.print(humidity, 0);
  display.print(" %");
  display.setCursor(0, 38);
  display.print("Press ");
  display.print(pressureHpa, 0);
  display.print(" hPa");
  display.setCursor(0, 52);
  display.print("Min ");
  display.print(minC, 1);
  display.print("  Max ");
  display.print(maxC, 1);
  display.display();
}

// -----------------------------------------------------------------------------
// printCsvLine()
// Prints one comma-separated line: paste the Serial Monitor output into a sheet.
// Called from loop() once per SAMPLE_MS.
// -----------------------------------------------------------------------------
void printCsvLine(unsigned long ms, float tempC, float humidity, float pressureHpa) {
  Serial.print(ms);
  Serial.print(",");
  Serial.print(tempC, 2);
  Serial.print(",");
  Serial.print(humidity, 1);
  Serial.print(",");
  Serial.println(pressureHpa, 1);
}

// -----------------------------------------------------------------------------
// scanI2cBus()
// Knocks on every I2C address (1..126) and prints the ones that answer.
// Called from setup() once; takes well under a second.
// -----------------------------------------------------------------------------
void scanI2cBus() {
  int found = 0;
  Serial.println("Scanning I2C bus...");
  for (uint8_t address = 1; address < 127; address++) {
    Wire.beginTransmission(address);
    if (Wire.endTransmission() == 0) {     // 0 = a device acknowledged
      Serial.print("  device at 0x");
      if (address < 16) {
        Serial.print("0");
      }
      Serial.println(address, HEX);
      found++;
    }
  }
  Serial.print("Devices found: ");
  Serial.println(found);
}

// -----------------------------------------------------------------------------
// startBme280()
// Tries address 0x76, then 0x77; reports the chip ID so fakes are easy to spot.
// Called from setup() once.
// -----------------------------------------------------------------------------
bool startBme280() {
  bool ok = bme.begin(BME_ADDRESS_MAIN, &Wire);
  if (!ok) {
    ok = bme.begin(BME_ADDRESS_ALT, &Wire);
  }
  if (ok) {
    Serial.print("BME280 started. Chip ID 0x");
    Serial.println(bme.sensorID(), HEX);   // 0x60 = BME280
  } else {
    Serial.println("No BME280 at 0x76 or 0x77 (a BMP280 has ID 0x58 and no humidity).");
  }
  return ok;
}
