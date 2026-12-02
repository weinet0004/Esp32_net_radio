#include "rotary_input.h"
#include "config.h"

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
  pinMode(_pinDt, INPUT_PULLUP);
  pinMode(_pinSw, INPUT_PULLUP);

  uint8_t a = digitalRead(_pinClk);
  uint8_t b = digitalRead(_pinDt);
  _prevAb = (a << 1) | b;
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

    // 常見 KY-040 每卡一格會產生 2 或 4 個狀態變化，此處以 2 格為一單位
    if (_stepAcc >= 2) {
      _delta++;
      _stepAcc = 0;
    } else if (_stepAcc <= -2) {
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