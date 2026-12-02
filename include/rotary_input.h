#pragma once
#include <Arduino.h>

class RotaryInput {
public:
  void begin(int pinClk, int pinDt, int pinSw);
  void update();

  // 取得自上次讀取後的旋轉格數變化 (+1 順時針, -1 逆時針, 0 無變化)
  int consumeDelta();

  // 取得自上次讀取後是否發生短按事件
  bool consumeClick();

private:
  int _pinClk = -1;
  int _pinDt  = -1;
  int _pinSw  = -1;

  uint8_t _prevAb = 0;
  int8_t  _stepAcc = 0;
  int     _delta = 0;

  bool          _lastBtnState = HIGH;
  bool          _btnPressed   = false;
  unsigned long _lastDebounceTime = 0;
};