// Ui.h — all SSD1306 OLED screens in one place.
#pragma once

#include <Adafruit_SSD1306.h>
#include <Arduino.h>

class Ui {
 public:
  bool begin();

  void showIdle(uint16_t queueCount, int batteryPercent);  // battery -1 = n/a
  void showRecording(uint32_t elapsedMs, uint8_t peakLevel, bool isCommand);
  void showSyncing(uint16_t current, uint16_t total);
  void showMessage(const char* line1, const char* line2 = nullptr);
  void off();

 private:
  Adafruit_SSD1306 display_{128, 64, &Wire, -1};
};
