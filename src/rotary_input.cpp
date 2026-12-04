#include "rotary_input.h"
#include "config.h"

static const int8_t ENC_TABLE[16] = {
   0, -1,  1,  0,
   1,  0,  0, -1,
  -1,  0,  0,  1,
   0,  1, -1,  0
};

void RotaryInput::begin(int pinClk, int pinDt, int pinSw) {
  _pinClk = pinClk;
  _pinDt  = pinDt;
  _pinSw  = pinSw;

  pinMode(_pinClk, INPUT_PULLUP);
  pinMode(_pinDt, INPUT_PULLUP);
  pinMode(_pinSw, INPUT_PULLUP);

  uint8_t a = digitalRead(_pinClk);
  uint8_t b = digitalRead(_pinDt);
  _prevAb = (a << 1) | b;
}

void RotaryInput::update() {
  uint8_t a = digitalRead(_pinClk);
  uint8_t b = digitalRead(_pinDt);
  uint8_t currAb = (a << 1) | b;

  if (currAb != _prevAb) {
    uint8_t idx = (_prevAb << 2) | currAb;
    _stepAcc += ENC_TABLE[idx];
    _prevAb = currAb;

    if (_stepAcc >= 2) {
      _delta++;
      _stepAcc = 0;
    } else if (_stepAcc <= -2) {
      _delta--;
      _stepAcc = 0;
    }
  }

  unsigned long now = millis();
  bool reading = digitalRead(_pinSw);

  if (reading != _lastBtnState) {
    _lastDebounceMs = now;
  }

  if ((now - _lastDebounceMs) > BTN_DEBOUNCE_MS) {
    if (reading == LOW && !_btnDown) {
      _btnDown = true;
      _longPressFired = false;
      _btnPressStartMs = now;
    } else if (reading == LOW && _btnDown && !_longPressFired) {
      if ((now - _btnPressStartMs) >= BTN_LONG_PRESS_MS) {
        _longPressFired = true;
        _longPressEvent = true;
      }
    } else if (reading == HIGH && _btnDown) {
      _btnDown = false;
      if (!_longPressFired) {
        _clickEvent = true;
      }
    }
  }

  _lastBtnState = reading;
}

int RotaryInput::consumeDelta() {
  int d = _delta;
  _delta = 0;
  return d;
}

bool RotaryInput::consumeClick() {
  bool c = _clickEvent;
  _clickEvent = false;
  return c;
}

bool RotaryInput::consumeLongPress() {
  bool lp = _longPressEvent;
  _longPressEvent = false;
  return lp;
}