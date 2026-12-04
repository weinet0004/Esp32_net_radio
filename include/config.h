#pragma once

// OLED 設定 (SSD1306 128x64 I2C)
constexpr int OLED_WIDTH  = 128;
constexpr int OLED_HEIGHT = 64;

// 音量範圍設定 (ESP32-audioI2S 支援 0 ~ 21)
constexpr int VOLUME_MIN     = 0;
constexpr int VOLUME_MAX     = 21;
constexpr int VOLUME_DEFAULT = 10;

// KY-040 按鍵防抖與長按時間 (ms)
constexpr unsigned long BTN_DEBOUNCE_MS   = 40;
constexpr unsigned long BTN_LONG_PRESS_MS = 600;

// NVS 儲存設定
constexpr const char* NVS_NAMESPACE = "webradio";
constexpr const char* NVS_KEY_SSID  = "wifi_ssid";
constexpr const char* NVS_KEY_PASS  = "wifi_pass";

struct RadioStation {
  const char* name;
  const char* url;
  bool favorite;
};

// 預設電台清單（可依實際串流網址修改）
static const RadioStation DEFAULT_STATIONS[] = {
  {"Jazz24",         "https://live.wostreaming.net/direct/ppm-jazz24mp3-ibc1", true},
  {"Radio Paradise", "https://stream.radioparadise.com/aac-128",               true},
  {"SomaFM Groove",  "https://ice1.somafm.com/groovesalad-128-mp3",            false},
  {"SomaFM Drone",   "https://ice1.somafm.com/dronezone-128-mp3",              false}
};
constexpr int DEFAULT_STATION_COUNT = sizeof(DEFAULT_STATIONS) / sizeof(DEFAULT_STATIONS[0]);