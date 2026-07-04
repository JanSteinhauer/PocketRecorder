// Button.h — debounced button with short/long-press events and raw state.
#pragma once

#include <Arduino.h>

enum class ButtonEvent : uint8_t { None, ShortPress, LongPress };

class Button {
 public:
  Button(uint8_t pin, uint32_t longPressMs);

  void begin();

  // Call frequently. Returns at most one event per press.
  ButtonEvent poll();

  // Raw debounced state (true while held). Used for push-to-talk.
  bool isDown() const { return pressed_; }

 private:
  const uint8_t pin_;
  const uint32_t longPressMs_;
  static constexpr uint32_t kDebounceMs = 30;

  bool pressed_ = false;
  bool longFired_ = false;
  uint32_t pressStartMs_ = 0;
  uint32_t lastChangeMs_ = 0;
};
