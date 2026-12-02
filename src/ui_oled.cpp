#include "ui_oled.h"
#include "pins.h"
#include "config.h"
#include <Wire.h>
#include <U8g2lib.h>

// 適用常見 0.96" 4P SSD1306 I2C 128x64
static U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, /* reset=*/ U8X8_PIN_NONE);

void UiOled::begin() {
  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);
  u8g2.begin();
  u8g2.enableUTF8Print();
}

void UiOled::renderTestScreen(ControlMode mode, int stationIdx, int totalStations,
                              const char* stationName, int volume, const char* statusText) {
  u8g2.clearBuffer();

  // 頂部狀態列：模式提示 + 電台編號
  u8g2.setFont(u8g2_font_6x12_tr);
  u8g2.setCursor(0, 10);
  u8g2.print(mode == ControlMode::VOLUME ? "[VOL MODE]" : "[CH MODE ]");

  char chBuf[16];
  snprintf(chBuf, sizeof(chBuf), "CH %02d/%02d", stationIdx + 1, totalStations);
  u8g2.setCursor(76, 10);
  u8g2.print(chBuf);

  u8g2.drawHLine(0, 13, 128);

  // 中間主顯示區：電台名稱
  u8g2.setFont(u8g2_font_ncenB10_tr);
  u8g2.setCursor(0, 31);
  u8g2.print(stationName);

  // 狀態副標
  u8g2.setFont(u8g2_font_6x10_tr);
  u8g2.setCursor(0, 44);
  u8g2.print(statusText);

  // 底部音量條與數值
  u8g2.setCursor(0, 60);
  u8g2.print("VOL");

  int barX = 24;
  int barY = 52;
  int barW = 80;
  int barH = 9;
  u8g2.drawFrame(barX, barY, barW, barH);
  int fillW = map(volume, VOLUME_MIN, VOLUME_MAX, 0, barW - 4);
  if (fillW > 0) {
    u8g2.drawBox(barX + 2, barY + 2, fillW, barH - 4);
  }

  char volBuf[8];
  snprintf(volBuf, sizeof(volBuf), "%2d", volume);
  u8g2.setCursor(110, 60);
  u8g2.print(volBuf);

  u8g2.sendBuffer();
}