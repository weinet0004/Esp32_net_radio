#pragma once

// 0.96" I2C OLED
constexpr int PIN_OLED_SDA = 8;
constexpr int PIN_OLED_SCL = 9;

// KY-040 Rotary Encoder
constexpr int PIN_ENC_CLK = 4;
constexpr int PIN_ENC_DT  = 5;
constexpr int PIN_ENC_SW  = 6;

// MAX98357A I2S
constexpr int PIN_I2S_BCLK = 15;
constexpr int PIN_I2S_LRC  = 16;
constexpr int PIN_I2S_DIN  = 17;
constexpr int PIN_I2S_SD   = -1; // 若接硬體高電位可維持 -1；若接 GPIO 控制可改腳位編號