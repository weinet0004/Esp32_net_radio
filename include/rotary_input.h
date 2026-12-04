#pragma once
#include <Arduino.h>

class RotaryInput {
public:
  void begin(int pinClk, int pinDt, int pinSw);
  void update();

  int consumeDelta();
  bool consumeClick();
  bool consumeLongPress();

private:
  int _pinClk = -1;
  int _pinDt  = -1;
  int _pinSw  = -1;

  uint8_t _prevAb = 0;
  int8_t  _stepAcc = 0;
  int     _delta = 0;

  bool          _lastBtnState    = HIGH;
  bool          _btnDown         = false;
  bool          _longPressFired  = false;
  bool          _clickEvent      = false;
  bool          _longPressEvent  = false;
  unsigned long _lastDebounceMs  = 0;
  unsigned long _btnPressStartMs = 0;
};