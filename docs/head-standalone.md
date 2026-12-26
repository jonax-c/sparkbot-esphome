# SparkBot ESPHome 頭部移植 V0.2

**目標**：ESP32-S3 頭部改用 ESPHome。Home Assistant（HA）原生顯示攝影機畫面、直接控制前進／後退／左轉／右轉／停止，底座 ESP32-C2 不改韌體。此外保留原廠五種 LCD 表情，以 HA Assist + OpenAI 提供語音對話。

本版以原廠 **Main Board V1.2、ESP32-S3-WROOM-1-N16R8、OV2640、ST7789、ES8311** 為基準，保留 V0.1 車控與影像，加入原廠 LCD 表情和語音（HA Assist 串接 OpenAI）。未移植 USB 投屏、原廠自有離線語音辨識模型、其餘觸控功能、陀螺儀或原 AI 雲端 App。底部馬達、LED、充電由原廠 C2 控制。不提供自主導航或回充。

## 架構

```text
Home Assistant (ESPHome integration)
    |  Wi-Fi 2.4 GHz + encrypted Native API
    |  camera MJPEG + button/number/service
    v
ESP32-S3 SparkBot head
    +-- OV2640: DVP + I2C, JPEG -> ESPHome camera -> HA
    +-- ST7789: original Look/Ask/Think/Speak/Running animations
    +-- ES8311 analog mic + speaker -> Assist pipeline -> OpenAI STT/LLM/TTS
    +-- UART 115200 8N1 -> existing 4-pin magnetic connector
                             |
                             v
                    ESP32-C2 (original c2_tracked_chassis)
                    -> existing differential motor control
```

- 不需 MQTT、獨立影像伺服器、HACS、ESPHome external component。
- HA 透過原生 ESPHome integration 自動發現裝置和各 Entity；若 mDNS 找不到，手動輸入 IP。
- HA ESPHome camera integration 使用 Native API 取 JPEG，並支援 MJPEG stream。這不是 RTSP 或 WebRTC；實際 FPS／延遲由 Wi-Fi、HA 及相機決定。預設 320×240、10 FPS 上限、JPEG 品質 12、雙 PSRAM frame buffer，先重視控制反應及穩定性；可嘗試 640×480、5 FPS 並比較實機。
- Native API 及 OTA 使用一組自訂加密金鑰，不開 HTTP Camera server、不建立無密碼 AP。請勿把 ESPHome port 直接暴露於 Internet。

## 檔案

| 檔案 | 用途 |
|---|---|
| sparkbot.yaml | ESPHome 設定與 HA control |
| sparkbot_motion.h | UART 原廠命令、速度限制、echo 檢查、指令逾時 |
| sparkbot_face.h / sparkbot_face_data.h | 原廠表情播放、狀態選擇、RLE 資料 |
| assets/lottie/ | 原廠五個 Lottie JSON 及其來源授權 |
| assets/face-preview.jpg | 原廠動畫抽幀預覽 |
| assets/wake/ | 官方 ESPHome Okay Nabu 喚醒詞模型及授權 |
| tools/render_faces.py | 重新產生表情資料的選用工具（已預產生，不必安裝） |
| secrets.example.yaml | 填寫 Wi-Fi 和 API 金鑰的範例 |
| dashboard-card.yaml | 可貼入 HA Dashboard 的原生卡片（車控、相機、表情、語音） |
| ha-voice-scripts.example.yaml | 選用的固定短時長語音車控 HA scripts，須自行匯入及暴露給 Assist |
| tests/motion_test.cpp / face_test.cpp | C++17 host-side 測試，不需連硬體 |
| VALIDATION.md | 驗證結果與尚未驗證項目 |

## 1. 燒錄前

1. 核對頭部模組標示是 N16R8（16MB Flash／8MB Octal PSRAM）。V1.2 原始 SCH 的型號是 N16R8；若是其他板版或不同模組，先確認 Flash 和 PSRAM 設定再燒錄。
2. 底座維持/燒錄原始 `example/tank/c2_tracked_chassis` 韌體，並確認原廠 UART 版本與下面的協定相符。不需改 C2 或給 C2 Wi-Fi。
3. 首次 S3 燒錄前可備份原廠 Flash，避免未來想恢復原廠功能卻沒有映像（備份可能包含個人資料，請勿公開）。先取下頭部、將頭部 USB-C 連電腦，不要讓車輪接觸地板。首次安裝需用 USB serial 寫入 ESPHome 完整映像，不直接將原廠 App 用 ESPHome OTA 改。
4. 核對原廠硬體的充電/電源正常；本移植不改充電電路。

如需備份（本地 esptool 5.x，Flash 確認 16MB 後才用；PORT 改成實際 serial）：

```sh
esptool --chip esp32s3 --port PORT read-flash 0 0x1000000 sparkbot-stock-backup.bin
```

## 2. ESPHome Device Builder（建議）

此專案以 **ESPHome 2026.12.2** 測試。若 HA 的 ESPHome add-on 太舊，先升級至該版或相容新版。使用新版 OTA encryption 設定。

1. 將 `sparkbot.yaml`、`sparkbot_motion.h`、`sparkbot_face.h`、`sparkbot_face_data.h` 與 `assets/` 目錄全部放在 Home Assistant 的 ESPHome 設定目錄（通常 `/config/esphome/`）。**保留相對路徑**。若已裝 V0.1 且 node 名稱/加密金鑰未改，可直接 OTA 升級 V0.2。不要重複建立新設備或改掉原有 secrets。
2. 將 `secrets.example.yaml` 裡的 3 個鍵合併到既有 `secrets.yaml`，不要覆寫原有 secrets。填自己的 2.4 GHz SSID、Wi-Fi 密碼與 32 bytes Base64 API key：
   `openssl rand -base64 32`。API 與 OTA 使用此金鑰，保密。
3. 在 ESPHome Device Builder 重新整理，找到 SparkBot，先 Validate，再 Install。若尚未安裝 ESPHome，第一次選 USB（或下載完整 factory image 再使用 ESPHome Web USB 安裝）。若 USB 不出現，確認線材有資料功能；原廠 BOOT / 上電進 download mode 操作依實際版本。
4. 看到 Wi-Fi 連線及 `esp32_camera` 初始化 log 後，HA Settings > Devices & services > 新增 ESPHome，輸入發現的裝置／IP 及 API key。
5. 日後更新程式從 Device Builder 無線 OTA；不必每次插 USB。

也可在 Mac/Linux 用 CLI：

```sh
python3 -m venv .venv
source .venv/bin/activate
pip install "esphome==2026.12.2"
# 本目錄建立 secrets.yaml，或合併到既有檔案
esphome config sparkbot.yaml
esphome run sparkbot.yaml   # 選擇 S3 的 USB serial；後續可選 network
```

## 3. HA 實際控制

預期 entity（HA 可能根據已存在裝置重新命名，請以實際 entity_id 為準）：

| Entity | 功能 |
|---|---|
| camera.sparkbot_camera | 原生攝影機，即時 MJPEG |
| button.sparkbot_forward | 前進，有限時長 |
| button.sparkbot_backward | 後退，有限時長 |
| button.sparkbot_left / right | 原地左／右轉，有限時長 |
| button.sparkbot_stop | 清除移動命令 |
| number.sparkbot_drive_speed | 10–80%，預設 35% |
| number.sparkbot_drive_pulse | 150–2000 ms，預設 500 ms |
| binary_sensor.sparkbot_chassis_uart_link | 底座 UART echo 回應 |
| binary_sensor.sparkbot_drive_requested | S3 正在要求移動，非馬達實際速度／轉動回授 |
| select.sparkbot_lcd_expression | Auto / Look / Ask / Think / Speak / Running |
| button.sparkbot_talk / button.sparkbot_end_conversation | 開始／停止語音對話 |
| number.sparkbot_voice_volume | 喇叭音量 0–75%，預設 35% |
| switch.sparkbot_local_wake_word | 本地喚醒，初次安裝預設關閉 |

Dashboard：Edit dashboard > Add card > Manual，整段貼上 `dashboard-card.yaml`。用 HA 內建攝影機卡、速度/時間設定、方向按鈕，無需自訂前端模組。每次點擊只移動設定的時間，不會永久保持前進。放開後不需等待任意長的停止訊號，最多到指令時限。若將 `device_name` 改名，同步更改 card 中的 entity IDs。

### 進階：原生 API action

在 HA Developer tools > Actions，呼叫：

```yaml
action: esphome.sparkbot_drive
data:
  x: 0.0
  y: 0.35
  duration_ms: 500
```

`x` 方向轉向、`y` 前後。0 是中立、正負對應方向；上限輸入 ±1，並對兩軸合成後的左右履帶速度限制為 ±80%。負值與正值均受合成速度上限約束，非有限數值會停止。時長 < 150 ms 或 UART link 尚未有效時拒絕；> 2000 ms 時限制到 2000 ms。若你之後做搖桿卡片，可反覆發送短 lease，無新命令即停止（這版不自帶自訂搖桿 UI）。停止：

```yaml
action: esphome.sparkbot_stop
```

若兩條履帶實際方向與 UI 不符，先抬起車輪確認原廠馬達安裝方向，再調 YAML 頂部 `x_sign` 或 `y_sign` 為 -1.0；這不需要改動 C2。

## 4. LCD 表情

五個原廠 Lottie JSON 全部取自原 motion example，離線以 rlottie 預算 240×240 RGB565 幀。360 個時間軸幀、165 個獨立影像幀，壓成約 594 KB RLE，編到 Flash。S3 不必運行 LVGL/ThorVG，播放僅配置約 115KB PSRAM 緩衝區，SPI 以 40MHz 傳輸；播放上限約 12 FPS（原始 12/24 FPS 的時間軸保持，必要時跳過幀）。原廠 Running 使用 18–37 幀循環，以實際原素材播放，不是重畫圓眼睛。

| Auto 狀態 | 表情 |
|---|---|
| 等待／車停住 | Look 左顧右盼 |
| 存在移動命令 | Running「冲呀」 |
| 語音開始與聆聽 | Ask 疑問 |
| 語音辨識結束／AI 思考 | Think |
| TTS 回覆／發聲 | Speak |
| 對話結束或失敗 | 回到 Look 或 Running |

在 HA 可手動選任一表情（會覆蓋 Auto；選 Running 不代表馬達被控制）。切回 Auto 才跟隨狀態。語音狀態優先於移動表情。LCD 上顯示動畫本身，不代表馬達回授。

**GPIO46 是 V1.2 上的 LCD_BLK 與 NS4150B PA_CTRL 共用訊號。** 開機後維持 HIGH 以啟用背光與功放。本版不在 HA 暴露背光開關、PWM 或調光避免干擾喇叭。GPIO0、45、46 是原板用到的 strapping 腳，ESPHome 會警告；未新增外部電阻或改板，仍要核對實際板版。

## 5. 透過 Home Assistant 整合 OpenAI 語音

架構：SparkBot 麥克風（ES8311 ADC / I2S 16kHz 16bit mono）→ ESPHome Voice Assistant → HA Assist → OpenAI STT → OpenAI Conversation → OpenAI TTS → ES8311 DAC/I2S 喇叭。OpenAI API key 只在 Home Assistant、**不放入 S3 韌體**。非 OpenAI Realtime WebSocket，而是 Assist 的標準 STT/LLM/TTS 三階段；API 有費用，請設定使用量控管。選 OpenAI STT/TTS 會將語音與文字送往 OpenAI；可在 HA 改選本地 STT/TTS，只保留 OpenAI Conversation。

1. 在 HA Settings > Devices & services > Add Integration，新增 **OpenAI** 並自行填入 OpenAI API key。這和 ESPHome Native API 加密金鑰是兩回事；ChatGPT 訂閱也不等於 API 額度。
2. 在 OpenAI integration 新增三個服務：Add speech-to-text（預設 gpt-4o-mini-transcribe）、Add conversation agent（先選推薦模型；可在 HA 換成其他支援模型）、Add text-to-speech（現行 HA 使用 gpt-4o-mini-tts）。在 conversation 指示設定「你是 SparkBot，一個家用 AI 機器人；用繁體中文簡潔回答」。也可只選 OpenAI Conversation，STT/TTS 用本地服務。OpenAI 官方 integration 不支援 Azure/OpenAI-compatible endpoint。
3. HA Settings > Voice assistants > Add assistant，建立名為 SparkBot 的助理，依需要選中文/繁體中文語言，選上面的 STT、Conversation agent 及 TTS。先用 HA 的 Assist 對話介面確認能辨識並回覆。
4. 在 SparkBot device 的 Assist Satellite/語音設定，選 SparkBot assistant（若顯示 preferred assistant，亦可在 Voice assistants 將它設為 Preferred，但可能影響其他使用 preferred 的裝置）。確認該 device 的 Assist 已連線。
5. HA Dashboard 按 **開始對話**；或者短按頭部原有 BOOT(GPIO0)，放開後說話。系統在偵測停頓後送交 Assist。OpenAI 回答時應顯示 Speak，同時從喇叭播放。按 End Conversation 可停止。BOOT 長按/上電操作仍可能進入硬體下載模式。
6. 如需免按鍵對話，將 HA **Local Wake Word** 開關打開；使用內嵌的 ESPHome 官方英文模型 **Okay Nabu**，喚醒前音訊在 S3 本地處理。說 「Okay Nabu」 之後用中文提問。預設未啟用本地常駐喚醒。語音結束、失敗後在 Assist 已連線且開關為 ON 時重新開始偵測。關閉此開關停止常駐喚醒，仍能手動 Talk。

音訊原板 ES8311 同時做 ADC/DAC，模擬麥克風使用 analog mode（ESPHome 的 `use_microphone: false` 正是選類比，而不是停用 MIC）。同一 I2S full-duplex bus，兩端 16000 Hz / 16bit，MCLK 256fs。聲音若收不到、爆音或採樣錯誤，先測試麥克風/功放/原板接線，不需更改整個 Assist 架構。可嘗試在確認原板音訊後調 mic_gain 或左右聲道；不承諾實機 AEC（語音主要採問答、避免邊說邊聽）。

### 語音控制車輛（選用）
如果你希望說「SparkBot 前進一下」能控制車子，匯入附件 `ha-voice-scripts.example.yaml` 至 HA scripts.yaml（與既有 scripts 合併、重新載入）。所有動作仍使用原 V0.1 指令與停止機制，固定低速 25% 及 500ms。先在抬起履帶的情況手動驗證。只暴露這些你確定想用語音控制的 scripts；OpenAI agent 的 AI tools 選 Device control。一般聊天可關閉 Device control 或不暴露移動 entities，不要讓 AI 自主決定何時移動。原生 HA camera 與手動移動均不依賴 OpenAI。Gemini、Azure 或其他 backend 不是此次選用的整合。

## 6. 與原廠硬體的對應

原廠 motion example 的 BSP 與 Head V1.2 電路圖：

| 接口 | GPIO |
|---|---|
| Camera D0..D7 | 11, 9, 8, 10, 12, 18, 17, 16 |
| XCLK | 15，16 MHz |
| PCLK / VSYNC / HREF | 13 / 6 / 7 |
| I2C SDA/SCL | 4 / 5 |
| Reset / PWDN | 原 BSP 無 GPIO 控制 |
| 影像方向 | vertical_flip: true, horizontal_mirror: false |
| LCD MOSI/SCLK/CS/DC | 47 / 21 / 44 / 43 |
| LCD reset | 無 GPIO 控制 |
| LCD BLK + audio PA_CTRL | 46 共用 |
| ES8311 I2C address | 0x18 |
| I2S MCLK/BCLK/LRCLK | 45 / 39 / 41 |
| I2S ESP32 input/output | GPIO40 / GPIO42 |
| BOOT | GPIO0（短按開始對話） |
| S3 UART TX/RX | 38 / 48 |
| C2 UART RX/TX | 18 / 10 |
| Serial | 115200, 8N1 |
| S3 Flash/PSRAM | 16MB QIO Flash，8MB Octal PSRAM（80MHz） |

UART 使用原廠的 ASCII 命令格式（C2 用 sscanf 讀 x/y），例如 `x0.00y0.35`。兩軸合成的馬達命令不超過 80%，每 100ms 傳送一包完整指令，並讀取 C2 回傳的 echo。原廠的 UART RX 在 20ms 的讀取窗口內解析，避免連續連發或追加自訂 framing。這個 port 不新增 LED、dance 或係數指令。

### 失聯停止與操作安全

- 未觀測到有效的 C2 echo 或 echo 超過 400ms 未更新時，S3 拒絕/清除移動，發送零速度。
- 每次 HA 動作都有 150–2000ms 期限；沒有無限 latch。API client/Wi-Fi 發生 disconnect、無 state subscription client、或者 OTA/關機時清除命令。重連之後不會重放之前的移動。
- 停止命令在下一個 100ms UART tick 送出，正常排程下至多約 100ms（不是 RTOS 硬即時保證）。
- 原廠 C2 另外在連續超過 25 次 UART 接收循環沒有有效運動值時停止馬達；空閒情況約 0.5 秒，非保證時限。不能將這視為物理急停。
- Echo 只確認 UART 回程，不代表馬達已動，也不是充電回授；stock C2 沒有 battery status UART telemetry。底座原本的電量/充電 LED 仍沿用。
- OTA 開始時封鎖移動直到重啟。若 OTA 失敗，請先重新啟動頭部再試。不要在車子移動/停靠進行中 OTA。
- 首次測試先將履帶架空、以 10–20% 試方向與 stop，逐步確認正常後才在安全的空曠地面測試。請勿在桌邊、樓梯等地方遙控；影像有延遲，不可用它當防撞感測器。

## 7. 實機驗收清單

| 測試 | 預期 |
|---|---|
| 頭部單獨通電 | Wi-Fi、API 與 Camera 順利初始化；底座 link 為 off |
| HA 開啟 Camera | 看得到 OV2640 畫面、方向正確、影像持續更新 |
| LCD 開機 | 原本待機 Look 眼睛，手動五種表情切換，方向/顏色正確 |
| HA Talk 模式 | 問中文問題，Assist 收音並辨識，AI 思考表情，TTS 喇叭與 Speak，最後復原 |
| 啟用 Wake Word | 說 Okay Nabu 後開始中文對話；關閉後僅手動喚醒 |
| 語音/相機/LCD 同時運作 | 控制回應穩定、無記憶體不足、無重啟；初測先逐一驗證再併發 |
| 底座以原始韌體通電並接 4P | UART Link 變為 on（echo） |
| 履帶架空、逐一短按方向 | 四個方向正確，指定時間自動歸零 |
| 按 Stop | 正常排程下一 tick 發送 neutral |
| 短 lease 後不續發／斷開 Wi-Fi | S3 不保持移動，C2 本身也有 UART timeout |
| 頭部/底座分離後重新接 | Link 恢復，舊移動指令不重播 |
| OTA（車輪停止） | 重啟後 Camera、控制恢復，先前移動不持續 |

若 Camera Init 失敗，先確認模組、FPC 與 PSRAM；原板 BSP 無 PWDN/reset  GPIO。若 UART Link off，確認 C2 實際已燒原廠 motion firmware、底座電源與 4P 磁吸接點，不要隨意改 TX/RX 或電壓。

## 來源及版本

- [原始硬體](https://oshwhub.com/esp-college/esp-sparkbot)；主板 V1.2 SCH（使用此前匯出的原作者 PDF）。
- 開源程式鏡像（commit `dc3b4831772b88fc3ed0e4851c1c373ad004e807`）：[SparkBot motion BSP](https://github.com/techedger/esp_sparkbot/tree/dc3b4831772b88fc3ed0e4851c1c373ad004e807/example/tank/sparkbot_motion_control)，[C2 chassis](https://github.com/techedger/esp_sparkbot/tree/dc3b4831772b88fc3ed0e4851c1c373ad004e807/example/tank/c2_tracked_chassis)。
- [ESPHome ESP32 Camera](https://esphome.io/components/esp32_camera/) / [Native API](https://esphome.io/components/api/) / [UART](https://esphome.io/components/uart/) / [OTA](https://esphome.io/components/ota/esphome/).
- [原廠 Lottie](https://github.com/techedger/esp_sparkbot/tree/dc3b4831772b88fc3ed0e4851c1c373ad004e807/example/tank/sparkbot_motion_control/lottie_assets)；[Micro Wake Word 官方模型（Okay Nabu）](https://github.com/esphome/micro-wake-word-models/tree/main/models/v2)。
- [ESPHome MIPI SPI](https://esphome.io/components/display/mipi_spi/) / [ES8311](https://esphome.io/components/audio_dac/es8311/) / [Voice Assistant](https://esphome.io/components/voice_assistant/) / [Micro Wake Word](https://esphome.io/components/micro_wake_word/)。
- [HA OpenAI 整合](https://www.home-assistant.io/integrations/openai_conversation/) / [HA Assist](https://www.home-assistant.io/voice_control/)。
- [HA Picture Entity](https://www.home-assistant.io/dashboards/picture-entity/) / [Dashboard Actions](https://www.home-assistant.io/dashboards/actions/) / [HA ESPHome camera backend](https://github.com/home-assistant/core/blob/dev/homeassistant/components/esphome/camera.py).
