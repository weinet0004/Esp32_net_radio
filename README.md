# ESP32 網路收音機｜ESP32 Internet Radio

以 **ESP32** 為核心的網路收音機設計專案，目標是透過 Wi-Fi 連線至網路音訊來源，並播放串流音訊。此專案目前處於設計／開發階段；實際支援的音訊來源、輸出硬體與操作方式，將依後續韌體及硬體實作更新。

> An ESP32-based internet radio project. The goal is to connect to online audio sources over Wi-Fi and play streamed audio. Supported sources and hardware details will be documented as the implementation develops.

## 設計目標

- 使用 ESP32 提供 Wi-Fi 網路連線。
- 連線至設定的網路音訊串流並播放。
- 保留擴充控制介面、電台清單及播放狀態顯示的空間。
- 以容易組裝、設定與修改為設計方向。

## 系統概念

```text
網路音訊來源 → Wi-Fi / ESP32 → 音訊輸出電路 → 喇叭或耳機
```

音訊輸出可能需要外接 DAC 或 I2S 音訊放大器；請依實際使用的 ESP32 開發板與音訊硬體確認接線及相容性。本 README 不預設特定模組或腳位配置。

## 硬體需求（依實作調整）

- ESP32 開發板
- 可用的 2.4 GHz Wi-Fi 網路
- 音訊輸出硬體（例如相容的 I2S DAC／放大器及喇叭）
- USB 線與電源

## 開發與使用

目前尚未提供完整韌體、接線圖或建置設定。待相關內容加入專案後，請在此補上：

1. 所需開發環境與套件版本。
2. 硬體接線圖及 GPIO 腳位表。
3. Wi-Fi 與音訊串流設定方式。
4. 編譯、燒錄及操作步驟。

## 專案狀態

**設計／開發中。** 支援的串流格式、電台設定方式、使用者介面與音訊硬體尚待實作確認。

## License

目前尚未指定授權條款。若要讓其他人使用或修改本專案，請新增適合的 `LICENSE` 檔案。
