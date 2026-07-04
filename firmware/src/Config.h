// Config.h — all pins, tunables and constants in one place.
#pragma once

#include <Arduino.h>

namespace cfg {

// ---------- Pins (ELEGOO ESP32 DevKit, WROOM-32) ----------
// INMP441 I2S microphone
constexpr int kPinI2sSck  = 26;  // BCLK
constexpr int kPinI2sWs   = 25;  // LRCL / WS
constexpr int kPinI2sSd   = 33;  // DOUT of mic -> data in
// SD card module (VSPI)
constexpr int kPinSdCs    = 5;   // SCK=18, MISO=19, MOSI=23 (default VSPI)
// SSD1306 OLED (I2C): SDA=21, SCL=22 (defaults)
constexpr uint8_t kOledAddress = 0x3C;
// Buttons (to GND, internal pull-ups). GPIO32 is RTC-capable -> deep sleep wake.
constexpr int kPinBtnRecord  = 32;  // toggle note recording / wake from sleep
constexpr int kPinBtnCommand = 27;  // hold-to-talk command clip
constexpr int kPinBtnMenu    = 14;  // short: sync now, long: sleep now
// Optional battery voltage divider (100k/100k from BAT+), comment out if unused.
constexpr int kPinBatteryAdc = 35;

// ---------- Audio ----------
constexpr uint32_t kSampleRate   = 16000;  // what Whisper expects
constexpr uint16_t kBitsPerSample = 16;
constexpr size_t   kI2sReadSamples = 512;  // samples per process() chunk
constexpr uint32_t kMaxRecordingMs = 10UL * 60UL * 1000UL;  // safety cap: 10 min

// ---------- Storage ----------
constexpr const char* kQueueDir = "/queue";   // recordings waiting for upload

// ---------- Upload ----------
constexpr const char* kUploadPath   = "/upload";
constexpr uint32_t kWifiTimeoutMs   = 12000;
constexpr uint32_t kHttpTimeoutMs   = 30000;
constexpr bool kAutoSyncAfterStop   = true;   // try upload right after recording

// ---------- Power / UI ----------
constexpr uint32_t kIdleSleepMs   = 60000;  // deep sleep after 60 s idle
constexpr uint32_t kLongPressMs   = 800;

}  // namespace cfg
