# Blink First Panic Later — Companion Code

Every sketch from **Blink First Panic Later: Build Working Arduino Circuits in Five Escalating Levels—Understand the Code and Electronics After the LED Lights Up** by Michael J. Gauthier (Nivo78).

*Panic is scheduled for after the LED lights up.*

The code printed in the book comes straight from this repository, so what you download matches the page.

## Get the code

- **No Git:** click **Code > Download ZIP** and unzip it.
- **With Git:** `git clone https://github.com/Nivo78/blink-first-panic-later.git`

## Boards

| Levels | Board | Logic | Boards Manager package |
| :--- | :--- | :--- | :--- |
| 1–3 | Arduino® Uno R4 WiFi | 5V | Arduino UNO R4 Boards |
| 4–5 | Arduino Nano ESP32 with Headers (ABX00083) | **3.3V — pins are not 5V tolerant** | Arduino ESP32 Boards |

**Use genuine Arduino boards.** The pin maps, pictures and steps were written for the genuine boards; look-alikes often differ in small ways that break instructions. Buying genuine also supports the people who build and maintain the open Arduino platform.

## Projects

| # | Level | Project | Board | Folder |
| :--- | :--- | :--- | :--- | :--- |
| 1 | 1 | First Blink | Uno R4 WiFi | `sketches/level-01/project-01-first-blink/` |
| 2 | 1 | Non-Blocking Heartbeat & Traffic Pattern | Uno R4 WiFi | `sketches/level-01/project-02-non-blocking-heartbeat/` |
| 2+ | 1 | Bonus: Beating Heart on the LED Matrix | Uno R4 WiFi | `sketches/level-01/bonus-02-matrix-heart/` |
| 3 | 1 | Tactile Button & Debounced Toggle | Uno R4 WiFi | `sketches/level-01/project-03-tactile-button-toggle/` |
| 4 | 2 | Dial-Controlled Dimmer & Serial Plotter | Uno R4 WiFi | `sketches/level-02/project-04-dial-dimmer-plotter/` |
| 5 | 2 | Night-Light Tripwire | Uno R4 WiFi | `sketches/level-02/project-05-night-light-tripwire/` |
| 6 | 2 | Bench Temperature Alarm | Uno R4 WiFi | `sketches/level-02/project-06-bench-temperature-alarm/` |
| 7 | 3 | Servo Sweep & Angle Pointer | Uno R4 WiFi | `sketches/level-03/project-07-servo-sweep-pointer/` |
| 8 | 3 | Ultrasonic Parking Sensor | Uno R4 WiFi | `sketches/level-03/project-08-ultrasonic-parking-sensor/` |
| 9 | 3 | DC Motor Speed & Direction Controller | Uno R4 WiFi | `sketches/level-03/project-09-dc-motor-controller/` |
| 10 | 4 | 3.3V Migration & Onboard RGB Blink | Nano ESP32 | `sketches/level-04/project-10-3v3-migration-rgb-blink/` |
| 11 | 4 | Live I2C OLED Dashboard | Nano ESP32 | `sketches/level-04/project-11-i2c-oled-dashboard/` |
| 12 | 4 | Multi-Sensor Bus Scanner & Data Logger | Nano ESP32 | `sketches/level-04/project-12-multi-sensor-bus-logger/` |
| 13 | 5 | Wi-Fi Local Web Switch | Nano ESP32 | `sketches/level-05/project-13-wifi-local-web-switch/` |
| 14 | 5 | Live Weather / API Fetcher to OLED | Nano ESP32 | `sketches/level-05/project-14-live-weather-oled-fetcher/` |
| 15 | 5 | Full Bench Monitor State Machine | Nano ESP32 | `sketches/level-05/project-15-bench-monitor-state-machine/` |

Each folder holds the sketch and a `README.md` listing that project's new parts and any libraries to install. A sketch's folder and file must keep the same name; the Arduino IDE requires it.

**Wi-Fi projects (13–15):** type your Wi-Fi name and password into the `arduino_secrets.h` tab before uploading — and never post that file online once it holds your real password.

## License

[AUTHOR DECISION PENDING]

Arduino® is a registered trademark of Arduino SA. This project is not affiliated with or endorsed by Arduino SA.
