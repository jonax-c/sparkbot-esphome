# Head v0.4 display / 頭部待機資訊頁

## English

Head v0.4 adds a 240×240 standby dashboard using the original ST7789 LCD. It keeps the original five animated expressions and all head v0.3 and base v0.1 functions.

![Online dashboard rendered by the actual firmware renderer using sample values](../assets/status-online-preview.png)

The standby dashboard includes:
- 24-hour clock and date synchronized through Home Assistant's native API. When no timezone is configured, ESPHome 2026.12.2 obtains the timezone from HA on time synchronization. A synchronized clock can keep running offline until reboot.
- Weather condition, icon, current temperature and temperature unit imported from a configurable HA weather entity. No independent weather API or external weather key is used.
- Separate head and base estimated battery percentages, with colored level bars. Head uses its local ADC telemetry; base data comes from HA. The `CHG` label refers only to the base's TP4056 CHRG# signal, never to the head's physical charge LED.
- HA API subscription connectivity. Unknown, missing, or unavailable data renders as placeholders rather than fabricated readings.

![Offline dashboard rendered with sample head battery and unavailable HA data](../assets/status-offline-preview.png)

Images are exact host-rendered pixel previews based on sample inputs, not actual measured device states or photographs.

### Display modes

Existing HA `LCD Expression` select entity remains unchanged by name.
- **Auto** (default): dashboard while idle; Ask during listening, Think during reasoning, Speak during audio reply, Running during a requested movement. Voice phase takes priority over motion. Returns to the dashboard when idle.
- **Face Auto**: original expression-only automatic mode, including Look while inactive.
- **Look / Ask / Think / Speak / Running**: manual expression selection, only changes the display, never controls motion.

The dashboard and faces share the same 115,200-byte PSRAM frame buffer; there is no second full LCD buffer or per-frame heap allocation. Dashboard frames redraw only when the visible state changes, with transitions forcing a redraw. The face playback cadence is unchanged (configured about 12 FPS maximum). Backlight and speaker amplifier still share GPIO46, so independent dimming is not introduced. Normal physical display and concurrent resource/latency testing remain necessary.

### Setup

Edit local `examples/head.yaml` if HA's actual entity IDs differ:
```yaml
substitutions:
  dashboard_weather_entity: weather.forecast_home
  dashboard_base_battery_entity: sensor.sparkbot_base_battery_level_estimate
  dashboard_base_charging_entity: binary_sensor.sparkbot_base_charging
```

Find your weather entity in HA Developer Tools > States. Select one with a numeric `temperature` attribute and `temperature_unit` when available; adjust the substitution. The head has no dependency on a working weather integration for the rest of its functionality. The base firmware does not need an update for this feature. After head OTA and HA connection, select Auto. If clock has not synced, it displays `--:--`. Disconnected HA data is hidden; local head battery and the last synchronized time remain usable. A missing base entity displays `--%` and no charging label. No direct head charging state is asserted.

### Verification

ESPHome package config and source-level tests are covered in the validation record. The renderer's pure C++17 test exercises auto mode selection, voice priority, HA input conversion, all weather icons, unknown and disconnected states and both buffer boundaries. Previews were produced directly from the renderer's RGB565 buffer. This is not a physical screen test.

Sources: [ESPHome Home Assistant time](https://esphome.io/components/time/homeassistant/), [HA numeric sensor](https://esphome.io/components/sensor/homeassistant/), [HA text sensor](https://esphome.io/components/text_sensor/homeassistant/).

---

## 繁體中文

頭部 V0.4 在原廠 ST7789 240×240 LCD 新增待機資訊頁，並保留原始五種動態表情以及頭部 V0.3、底座 V0.1 的功能。

待機頁顯示：
- HA 同步的 24 小時制時間與日期。ESPHome 2026.12.2 未指定時區時，會在與 HA 同步時間時取得 HA 時區。
- 讀取指定 HA weather entity 的天氣狀態、圖示、目前溫度與單位。不需另外設定天氣 API。
- 頭部、底座分別顯示估計電量百分比及電量條。頭部讀取本地 ADC；底座透過 HA 取得，`CHG` 只代表底座 TP4056 正在充電，不代表頭部正在充電。
- HA API 狀態；尚未取得、無法使用或 HA 失聯的資料顯示空缺符號。

預覽圖是韌體實際 RGB565 繪製器以示範數值輸出的畫面，非實機照片或真實量測。

### 螢幕模式

HA 原有的 `LCD Expression` 選單保留同名：
- **Auto（預設）**：待機顯示資訊頁；開始聆聽、思考、語音播放及移動指令時分別切為 Ask、Think、Speak、Running。語音優先於移動，閒置後回資訊頁。
- **Face Auto**：原版表情自動模式，待機時呈現 Look 表情。
- **Look / Ask / Think / Speak / Running**：手動選擇表情，只改 LCD，不會控制車輛。

資訊頁與表情共用同一塊 115,200 bytes PSRAM 畫面緩衝，不另外配置整個 framebuffer。資訊變化才更新螢幕，切換模式會強制重畫；動畫仍維持原本設定最高約 12 FPS。背光和擴大器共用 GPIO46，未加入獨立亮度調整。實機 LCD、相機及語音同時運行仍待測。

### 安裝設定

在頭部本地 YAML 內設定 `dashboard_weather_entity`、`dashboard_base_battery_entity`、`dashboard_base_charging_entity`。可在 HA 開發者工具 > 狀態查詢正確 ID，天氣需選擇有 `temperature` 屬性的 weather entity，最好也有 `temperature_unit`。底座不需要重刷，頭部 OTA 後選 Auto。時間尚未同步顯示 `--:--`；HA 斷線時頭部電量及已同步時間仍可用，天氣及底座電量會顯示空缺。不額外推測頭部充電狀態。

### 驗證

純 C++17 測試覆蓋待機／表情切換、語音優先、HA 資料轉換、各天氣圖示、失聯及缺失狀態、畫面緩衝邊界。預覽來自實際繪製器。尚未進行實機螢幕測試。

### Full build / 完整編譯 (2026-12-26)

The v0.4 head's local Git package + external components build passed ESPHome 2026.12.2 / ESP-IDF 6.1.1 from a fresh workspace. Configuration, generated C++, all previous face/motion/battery tests, and the new display tests passed. Factory and OTA images generated with dummy local credentials (not included in the repository). OTA image = 1,865,824 bytes, 23.0% of the app partition; static RAM = 129,954 / 341,760 bytes (38.0%). Static RAM is not free runtime memory. The already validated base V0.1 firmware is unchanged.

頭部 V0.4 已完成完整編譯及程式測試，OTA 映像 1,865,824 bytes（23.0% 分割區），靜態 RAM 38.0%。底座韌體未修改。持續保留實機螢幕、HA 資料、充電、語音及圖傳同時運作的驗收需求。

The same head v0.4 firmware also passed a complete compile using a fresh public GitHub checkout and both package/external component sources pinned to commit `8cb0b25cdc5bf88f12f3db58af4e817dbcd461ae`; the image and static memory usage exactly match the local build. No repository credentials were needed.

另以公開 GitHub 固定版本 `8cb0b25cdc5bf88f12f3db58af4e817dbcd461ae` 完整編譯通過，韌體與靜態記憶體用量與本地驗證一致，不需 GitHub Token。
