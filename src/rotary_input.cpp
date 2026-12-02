#include "rotary_input.h"
#include "config.h"

// 若 config.h 沒定義,使用預設值
#ifndef BTN_DEBOUNCE_MS
#define BTN_DEBOUNCE_MS 30
#endif

// 每一個機械卡點(detent)對應幾個有效狀態變化
// 若轉一格音量跳兩格 → 改成 4
// 若轉一格完全不動   → 改成 1 或 2
#ifndef ENC_STEPS_PER_CLICK
#define ENC_STEPS_PER_CLICK 2
#endif

// 正交編碼器狀態轉移表 (濾除機械雜訊)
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
  pinMode(_pinDt,  INPUT_PULLUP);
  pinMode(_pinSw,  INPUT_PULLUP);

  uint8_t a = digitalRead(_pinClk);
  uint8_t b = digitalRead(_pinDt);
  _prevAb  = (a << 1) | b;
  _stepAcc = 0;
  _delta   = 0;

  _lastBtnState     = digitalRead(_pinSw);
  _btnPressed       = false;
  _clickEvent       = false;
  _lastDebounceTime = millis();
}

void RotaryInput::update() {
  // 1. 讀取旋轉編碼器
  uint8_t a = digitalRead(_pinClk);
  uint8_t b = digitalRead(_pinDt);
  uint8_t currAb = (a << 1) | b;

  if (currAb != _prevAb) {
    uint8_t idx = (_prevAb << 2) | currAb;
    _stepAcc += ENC_TABLE[idx];
    _prevAb = currAb;

    if (_stepAcc >= ENC_STEPS_PER_CLICK) {
      _delta++;
      _stepAcc = 0;
    } else if (_stepAcc <= -ENC_STEPS_PER_CLICK) {
      _delta--;
      _stepAcc = 0;
    }
  }

  // 2. 讀取按鍵並防抖 (低電位觸發)
  bool reading = digitalRead(_pinSw);
  if (reading != _lastBtnState) {
    _lastDebounceTime = millis();
  }

  if ((millis() - _lastDebounceTime) > BTN_DEBOUNCE_MS) {
    if (reading == LOW && !_btnPressed) {
      _btnPressed = true;
    } else if (reading == HIGH && _btnPressed) {
      _btnPressed = false;
      // 放開按鍵時判定為一次有效點擊
      _clickEvent = true;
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