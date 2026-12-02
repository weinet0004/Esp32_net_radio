# ESP32-S3 網路收音機｜ESP32-S3 Internet Radio

以 **ESP32-S3（N16R8：16MB Flash + 8MB Octal PSRAM）** 為核心的網路收音機專案，搭配 **0.96 吋 I2C OLED** 顯示狀態、**KY-040 旋轉編碼器** 操作切台與音量，並透過 **MAX98357A** I2S 擴大器驅動喇叭播放網路音訊串流。本專案採用 **PlatformIO** 開發，並透過 **GitHub Actions** 自動編譯產出韌體檔（`firmware.bin`）。

> An ESP32-S3 (N16R8) internet radio project featuring a 0.96" I2C OLED display, a KY-040 rotary encoder, and a MAX98357A I2S amplifier, built with PlatformIO and GitHub Actions.

## 設計目標

- 使用 ESP32-S3 提供 2.4 GHz Wi-Fi 網路連線，並利用 8MB PSRAM 提升音訊串流緩衝穩定度。
- 連線至設定的網路音訊串流並透過 I2S（MAX98357A）播放。
- 使用 KY-040 旋轉編碼器進行切台、調整音量與按鍵操作，並在 0.96 吋 OLED 顯示電台資訊、音量與連線狀態。
- 維持清晰的模組化目錄結構與 GitHub Actions 自動建置流程，方便後續擴充與維護。

## 系統架構與資料流


[網路音訊串流 (MP3/AAC 等)]
         │
         ▼ (2.4 GHz Wi-Fi)
[ESP32-S3 N16R8 (16MB Flash / 8MB PSRAM)]
  ├── I2S (BCLK/LRC/DIN) ──▶ [MAX98357A] ──▶ [喇叭 Speaker]
  ├── I2C (SDA/SCL)      ──▶ [0.96" OLED]
  └── GPIO (CLK/DT/SW)   ◀── [KY-040 編碼器]
  
  專案目錄架構
  
  Esp32_net_radio/
├── .github/
│   └── workflows/
│       └── build.yml          # GitHub Actions 自動編譯韌體並上傳 Artifact
├── include/
│   ├── pins.h                 # GPIO 腳位集中定義
│   └── config.h               # 電台清單與系統參數設定（開發中）
├── src/
│   └── main.cpp               # 主程式進入點與模組整合
├── platformio.ini             # PlatformIO 建置設定（N16R8 QIO/OPI PSRAM 與函式庫）
└── README.md                  # 專案說明文件
硬體需求
ESP32-S3 開發板（規格為 N16R8：16MB Flash、8MB Octal PSRAM）

0.96 吋 I2C OLED 單色螢幕（3.3V 邏輯相容）

KY-040 旋轉編碼器模組（含旋轉脈衝與按鍵 SW）

MAX98357A I2S 類別 D 音訊放大模組 與 喇叭

可用的 2.4 GHz Wi-Fi 網路

USB 資料線與 5V 電源（喇叭放大電流較大，請確保供電充足）

硬體接線與 GPIO 腳位表
供電與腳位提醒：KY-040 的 + 腳位請接 3.3V；MAX98357A 的 VIN 接 5V 供喇叭放大；所有模組需與 ESP32-S3 共地（GND）。N16R8 的 Octal PSRAM 會佔用部分內部腳位，接線請依下表配置，避免使用 Strapping 腳位或 PSRAM 佔用腳位。

線路接線圖

ESP32-S3 (N16R8)                 周邊模組
────────────────                 ────────
3V3  ──────────────────────────▶ OLED VCC / KY-040 +
5V   ──────────────────────────▶ MAX98357A VIN (及視需求接 SD)
GND  ──────────────────────────▶ OLED GND / KY-040 GND / MAX98357A GND

GPIO 8 (SDA) ──────────────────▶ OLED SDA
GPIO 9 (SCL) ──────────────────▶ OLED SCL

GPIO 4 (CLK) ◀───────────────── KY-040 CLK (建議外接 10kΩ 上拉至 3.3V)
GPIO 5 (DT)  ◀───────────────── KY-040 DT  (建議外接 10kΩ 上拉至 3.3V)
GPIO 6 (SW)  ◀───────────────── KY-040 SW  (內部上拉 INPUT_PULLUP)

GPIO 15 (BCLK) ────────────────▶ MAX98357A BCLK
GPIO 16 (LRC)  ────────────────▶ MAX98357A LRC
GPIO 17 (DIN)  ────────────────▶ MAX98357A DIN

### GPIO 腳位對照表

| 模組名稱       | 模組腳位    | ESP32-S3 腳位  | 說明                                |
| :------------- | :-----------| :------------- | :----------------------------------------------------------------- |
| 0.96" OLED     | VCC / GND   | 3V3 / GND      | 3.3V 供電與共地                          |
| 0.96" OLED     | SDA / SCL   | GPIO 8 / GPIO 9| I2C 通訊腳位                            |
| KY-040 編碼器  | + / GND     | 3V3 / GND      | 務必接 3.3V 與共地（勿接 5V）                   |
| KY-040 編碼器  | CLK / DT    | GPIO 4 / GPIO 5| 旋轉編碼器訊號（建議各接 10kΩ 上拉電阻至 3.3V）          |
| KY-040 編碼器  | SW          | GPIO 6         | 按鍵輸入（程式啟用內部上拉 INPUT_PULLUP）             |
| MAX98357A      | VIN / GND   | 5V / GND       | 喇叭功率放大供電與共地                       |
| MAX98357A      | BCLK        | GPIO 15        | I2S 位元時脈                            |
| MAX98357A      | LRC         | GPIO 16        | I2S 左右聲道時脈                          |
| MAX98357A      | DIN         | GPIO 17        | I2S 音訊資料輸出                          |
| MAX98357A      | SD / GAIN   | 依需求接線      | SD 接高電位啟用輸出；GAIN 調整增益（先接 GND 或懸空防破音）    |

開發、編譯與燒錄
1. 開發環境與套件（PlatformIO）
開發框架：Arduino（ESP32-S3、esp32-s3-devkitc-1）

記憶體設定：16MB Flash、8MB Octal PSRAM（qio_opi）、huge_app.csv 分區表

主要函式庫：

olikraus/U8g2（OLED 顯示驅動）

schreibfaul1/ESP32-audioI2S（網路音訊串流解碼與 I2S 輸出）

2. GitHub Actions 自動編譯與取得韌體
推送程式碼至 main 分支，GitHub Actions（.github/workflows/build.yml）會自動執行 pio run 編譯韌體。

編譯完成後，於該次 Workflow 執行結果的 Artifacts 區塊下載 esp32-s3-n16r8-firmware，解壓縮即可取得 firmware.bin。
