#include "Button.h"

Button::Button(uint8_t pin, uint32_t longPressMs)
    : pin_(pin), longPressMs_(longPressMs) {}

void Button::begin() { pinMode(pin_, INPUT_PULLUP); }

ButtonEvent Button::poll() {
  const bool rawDown = (digitalRead(pin_) == LOW);
  const uint32_t now = millis();

  if (rawDown != pressed_) {
    if (now - lastChangeMs_ < kDebounceMs) return ButtonEvent::None;
    lastChangeMs_ = now;
    pressed_ = rawDown;

    if (pressed_) {  // just pressed
      pressStartMs_ = now;
      longFired_ = false;
      return ButtonEvent::None;
    }
    // just released: short press unless long already fired
    return longFired_ ? ButtonEvent::None : ButtonEvent::ShortPress;
  }

  if (pressed_ && !longFired_ && now - pressStartMs_ >= longPressMs_) {
    longFired_ = true;
    return ButtonEvent::LongPress;
  }
  return ButtonEvent::None;
}
