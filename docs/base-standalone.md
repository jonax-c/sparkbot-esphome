# SparkBot ESPHome 底座 V0.1

本專案把既有 ESP32-C2 履帶底座移植至 ESPHome；**不需要改動已交付的 SparkBot ESPHome 頭部 V0.2**。頭部仍是唯一的前進、後退、轉向控制來源，底座另外以 Wi-Fi 登錄 Home Assistant 提供電量、充電、燈光及禁止移動。底座 Wi-Fi 或 HA 斷線不會阻斷頭部本地 UART 控制；頭部停止發送有效運動命令時，底座自己停止。

```text
HA ── ESPHome Native API ── ESP32-S3 head (V0.2, unchanged)
                                  │ 4P magnet 5V/GND/UART
                                  │ 115200 / 8N1 + ASCII echo
HA ── ESPHome Native API ── ESP32-C2 base
                                  ├─ TC118S ×2 → N20 motors
                                  ├─ 6 × WS2812B RGB
                                  └─ VBAT ADC / TP4056 CHRG#
```

## 一、硬體與版本

依原廠 Tracked Chassis V1.1 原理圖和 `example/tank/c2_tracked_chassis` 原始碼。

| 功能 | C2 腳位／設定 |
|---|---|
| 模組 | ESP8684-WROOM-02C (ESP32-C2)，26 MHz XTAL 按原廠 sdkconfig |
| 與頭部 UART | TX GPIO10 → S3 GPIO48；RX GPIO18 ← S3 GPIO38，115200 8N1 |
| 左馬達 TC118S INA/INB | GPIO4/GPIO5，4 kHz PWM |
| 右馬達 TC118S INA/INB | GPIO6/GPIO7，4 kHz PWM |
| LED | GPIO0，6 個 GRB WS2812B；C2 沒有 RMT，採用 SPI2 MOSI 編碼 |
| 電池電壓 | GPIO3 ADC、R5/R6 皆 510 kΩ，分壓 ×2 |
| 底座充電中 | GPIO2 / TP4056 CHRG#：active low |
| USB-C 程式燒錄 | CP2102N USB-UART bridge（UART0） |

**請確認模組 Flash**：ESP8684-WROOM-02C 有 2 MB 與 4 MB 版本；原理圖未指明容量。本專案預設 2 MB（不會假定有 4 MB），2 MB 版已實際完整編譯，但 OTA app slot 只剩約 3.4% 空間；未來添加功能前須再檢查空間。實際為 4 MB 時建議在 YAML 把 `base_flash_size` 改為 `4MB`，第一次用 USB 重新安裝，不能藉 OTA 改分割表。原廠項目指定 26 MHz XTAL；若實際為其他硬體版本，不可直接套用。

## 二、燒錄方式

1. 建議拆下頭部，把履帶懸空、底座 USB-C 接電腦（必須是資料線，不是僅充電線）。確認既有原廠韌體先運作正常。
2. 先確認 Flash ID；如需備份，使用本地 esptool 5.x，將 PORT 改成實際 serial port。
   ```sh
   esptool --chip esp32c2 --port PORT flash-id
   # 2 MB 時：
   esptool --chip esp32c2 --port PORT read-flash 0 0x200000 sparkbot-base-stock.bin
   # 若實際是 4 MB，改為 0x400000。
   ```
   請把備份保存於本地；它不是通用可分享韌體。
3. 將 `sparkbot-base.yaml`、`sparkbot_base_protocol.h` 和 `sparkbot_base_runtime.h` 放入 ESPHome 設定資料夾（通常 /config/esphome/）。把 `secrets.example.yaml` 的 keys 合併到既有 secrets.yaml。Wi-Fi 可和頭部共用，但底座 API key 使用獨立的 32-byte Base64 key：`openssl rand -base64 32`。
4. ESPHome Device Builder 2026.12.2：Validate → Install → USB。若無法自動進 download mode，依原板 BOOT/RESET 操作進下載模式。**ZIP 是原始碼套件，不含任何測試 Wi-Fi 的二進位。** 首次安裝由本地 ESPHome 依照你的 secrets 編譯。
5. 在 HA 設定 > 裝置與服務 > ESPHome 新增 `sparkbot-base`（自動探索或 IP）。後續使用同一分割表及 API key OTA。
6. 頭部 V0.2 不必重刷。保留原本頭部 camera / control Dashboard。底座可另外使用本套件的 Dashboard。

CLI：
```sh
python3 -m venv .venv
source .venv/bin/activate
pip install "esphome==2026.12.2"
esphome config sparkbot-base.yaml
esphome run sparkbot-base.yaml
```

## 三、UART 相容性

- `x0.00y0.35` 為原廠頭部與 V0.2 同樣的格式，x 為轉向、y 為前後。也接受原廠網頁的 `x0y0`、兩位小數、可選符號及 x/y 之間的空格。
- 收到完整有效指令後才原樣回傳 UART echo；沒有換行也可以。底座依原廠差速公式 L=y+x、R=y−x，兩方向均限制在 ±100%；頭部 V0.2 另有 80% 上限。
- `w0`～`w8` 相容原廠顏色/動畫編號；`c-0.01`/ `c0.01` 調整左右馬達係數，每次 2.5%，最低 70%；本版另外以 `c0` 還原兩側。
- 原廠 `d1` 是長時間阻塞式自動舞蹈。本版辨識並回覆，但只停止馬達、不執行舞蹈，以避免脫離頭部的失聯保護。**這是刻意未移植的功能**，頭部 V0.2 未提供 dance 指令。
- 每 100ms 由頭部 V0.2 發送一包。底座在 350ms 內未收到有效 x/y 指令時停止（正常 ESPHome 排程下；不是硬體急停），之後須先收到 x0y0 才可移動。基於原廠網頁第一次可能直接發非零，若仍用原廠頭部，第一次請先放開搖桿一次；V0.2 自動送零，正常不必手動操作。
- 無效、過長指令、連線逾時或緩衝積壓會停止並解除允許移動；OTA 開始則鎖死至重啟。切方向先將相反輸出設為零；馬達互相獨立。
- Echo 代表 UART 通訊正常，不代表馬達正在轉動。HA 顯示的 Motor Output Active 是 PWM 指令（不是編碼器回饋）；本底座沒有移動回授感測器。

## 四、Home Assistant

估計 entity_id（實際名稱以 HA 新增裝置所生成為準）：

| Entity | 作用 |
|---|---|
| sensor.sparkbot_base_battery_voltage | 底座電池電壓 |
| sensor.sparkbot_base_battery_level_estimate | 3.30–4.20 V 線性電量估算 |
| binary_sensor.sparkbot_base_charging | TP4056 CHRG# 正在充電 |
| binary_sensor.sparkbot_base_low_battery | 估計電量 <=20%（3.48 V） |
| binary_sensor.sparkbot_base_head_uart_link | 最近收到有效 x/y |
| binary_sensor.sparkbot_base_motor_output_active | 有馬達 PWM 命令 |
| select.sparkbot_base_light_mode | 原廠 9 種燈模式，充電/低電量自動覆蓋 |
| switch.sparkbot_base_drive_inhibit | 手動禁止移動，解除後須收到零指令 |
| switch.sparkbot_base_lock_drive_while_charging | 充電時禁止移動，預設 ON |

不新增底座獨立遙控按鈕，避免底座 HA 命令與頭部 UART 同時爭奪馬達；原本 `esphome.sparkbot_drive`、`esphome.sparkbot_stop` 繼續由頭部執行。底座充電或低電量指示優先，結束後恢復所選燈光模式。原廠燈光效果以非阻塞動畫重做，節奏依原始碼近似，不保證逐 bit 完全相同。底座 RGB 控制與原廠充電 LED 指示一致為第 2 顆紅光。

**電量說明：** GPIO3 的 ADC ×2 是原理圖比例；校正後才有準確電壓。電池百分比為電壓線性估算，負載/充電中會變動。可用電錶量實際 VBAT，修改 `battery_scale`（實際電壓 ÷ ADC 腳位電壓）校正。CHRG# 為低有效充電狀態：充滿或未連接電源時都可能為高，不能判斷是否已停靠，也無法確認頭部電池是否充電。「Lock Drive While Charging」不等於插頭偵測或硬體互鎖，需實際驗證。若確需在充電狀態移動，須刻意關閉此鎖（先確認不會拉扯充電線）。本版沒有改動原廠 TP4056 電路、電池保護或供電切換。

## 五、實機驗收

1. 頭部拆下、履帶懸空，確認底座正常啟動、HA 成功連線，馬達不動。檢查電池電壓對照電錶、6 RGB 顏色順序和充電中紅燈。
2. 接原廠 4P 磁吸頭部。HA Head UART Link 與頭部的 Chassis UART Link 都應 on。
3. 頭部以 10–20% PWM 短按四方向，比對與原廠一致。停止、指令到期、移除頭部 4P 均應歸零。重新接上，須有新的運動命令才會動。
4. 試 HA Drive Inhibit，確定行進命令被阻止；關閉後先確認零指令。
5. 頭部與底座 Wi-Fi 分別中斷，確認頭部 Wi-Fi 中斷時停止；底座 Wi-Fi 中斷不妨礙仍正常的頭部 UART。不在運動中進行 OTA。
6. 實際接 USB 充電、確認充電中的紅色呼吸與 HA charging；充電完成後顯示恢復。底座 CHRG# 不代表頭部充電。
7. 所有測試都正常才在空曠地面運行。未驗證前，請不要讓車子自行撞向 Dock，勿在桌邊、樓梯遙控。

## 來源

- [原廠硬體](https://oshwhub.com/esp-college/esp-sparkbot)，原理圖 Tracked Chassis V1.1。
- [原廠 C2 韌體](https://github.com/techedger/esp_sparkbot/tree/dc3b4831772b88fc3ed0e4851c1c373ad004e807/example/tank/c2_tracked_chassis)，Apache-2.0（保留原授權）；頭部相容性測試使用先前交付 V0.2 的 motion header。
- [ESP8684-WROOM-02C 官方模組說明](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32c2/esp8684-devkitc-02/user_guide.html)
- [ESPHome ESP32](https://esphome.io/components/esp32/)、[LEDC](https://esphome.io/components/output/ledc/)、[ADC](https://esphome.io/components/sensor/adc/)、[UART](https://esphome.io/components/uart/)、[OTA](https://esphome.io/components/ota/esphome/)
