#include "Ui.h"

#include <Wire.h>

#include "Config.h"

bool Ui::begin() {
  if (!display_.begin(SSD1306_SWITCHCAPVCC, cfg::kOledAddress)) return false;
  display_.setTextColor(SSD1306_WHITE);
  display_.clearDisplay();
  display_.display();
  return true;
}

void Ui::showIdle(uint16_t queueCount, int batteryPercent) {
  display_.clearDisplay();

  display_.setTextSize(2);
  display_.setCursor(0, 0);
  display_.print("Ready");

  display_.setTextSize(1);
  display_.setCursor(0, 28);
  display_.printf("Queued: %u", queueCount);

  if (batteryPercent >= 0) {
    display_.setCursor(0, 40);
    display_.printf("Battery: %d%%", batteryPercent);
  }

  display_.setCursor(0, 56);
  display_.print("REC:note CMD:hold M:sync");
  display_.display();
}

void Ui::showRecording(uint32_t elapsedMs, uint8_t peakLevel, bool isCommand) {
  display_.clearDisplay();

  display_.setTextSize(2);
  display_.setCursor(0, 0);
  display_.print(isCommand ? "CMD" : "REC");
  display_.fillCircle(120, 8, 5, SSD1306_WHITE);

  const uint32_t secs = elapsedMs / 1000;
  display_.setCursor(0, 24);
  display_.printf("%02u:%02u", secs / 60, secs % 60);

  // VU meter bar
  const int width = (peakLevel * 124) / 100;
  display_.drawRect(0, 50, 128, 12, SSD1306_WHITE);
  display_.fillRect(2, 52, width, 8, SSD1306_WHITE);
  display_.display();
}

void Ui::showSyncing(uint16_t current, uint16_t total) {
  display_.clearDisplay();
  display_.setTextSize(2);
  display_.setCursor(0, 0);
  display_.print("Syncing");
  display_.setCursor(0, 28);
  display_.printf("%u / %u", current, total);
  display_.display();
}

void Ui::showMessage(const char* line1, const char* line2) {
  display_.clearDisplay();
  display_.setTextSize(2);
  display_.setCursor(0, 8);
  display_.print(line1);
  if (line2) {
    display_.setTextSize(1);
    display_.setCursor(0, 36);
    display_.print(line2);
  }
  display_.display();
}

void Ui::off() {
  display_.clearDisplay();
  display_.display();
}
