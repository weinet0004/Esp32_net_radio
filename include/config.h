#pragma once

// OLED 設定 (SSD1306 128x64 I2C)
constexpr int OLED_WIDTH  = 128;
constexpr int OLED_HEIGHT = 64;

// 音量範圍設定 (ESP32-audioI2S 支援 0 ~ 21)
constexpr int VOLUME_MIN     = 0;
constexpr int VOLUME_MAX     = 21;
constexpr int VOLUME_DEFAULT = 10;

// KY-040 按鍵防抖時間 (ms)
constexpr unsigned long BTN_DEBOUNCE_MS = 40;