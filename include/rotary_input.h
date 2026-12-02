#pragma once

#include <Arduino.h>

class RotaryInput {
public:
  void begin(int pinClk, int pinDt, int pinSw);

  // 需要在 loop() 中高頻率呼叫
  void update();

  // 取得並清除累積的旋轉格數 (順時針為正,逆時針為負)
  int consumeDelta();

  // 取得並清除點擊事件 (放開按鍵時產生)
  bool consumeClick();

private:
  // 腳位
  int _pinClk = -1;
  int _pinDt  = -1;
  int _pinSw  = -1;

  // 旋轉編碼器狀態
  uint8_t _prevAb  = 0;
  int8_t  _stepAcc = 0;
  int     _delta   = 0;

  // 按鍵狀態
  bool     _lastBtnState     = HIGH;
  bool     _btnPressed       = false;
  bool     _clickEvent       = false;   // ← 這個就是缺少的宣告
  uint32_t _lastDebounceTime = 0;
};