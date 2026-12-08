# Project 14: Live Weather / API Fetcher to OLED

From *Blink First, Panic Later*, Chapter 14 (Level 5).

- **Board:** Arduino Nano ESP32 with Headers, ABX00083 (**3.3V logic — pins are not 5V tolerant**)
- **Boards Manager package:** Arduino ESP32 Boards
- **New parts for this project:** None (Nano ESP32 Wi-Fi + OLED); weather from Open-Meteo, no API key
- **What it teaches:** HTTPS, JSON parsing, retry with back-off
- **Libraries (Library Manager):** ArduinoJson (v7), Adafruit SSD1306, Adafruit GFX Library
- **Before uploading:** open the `arduino_secrets.h` tab and type your 2.4 GHz Wi-Fi name and password.

Open `project-14-live-weather-oled-fetcher.ino` in the Arduino IDE. The folder and the file must keep the same name.
