# SparkBot ESPHome

[English](#english) | [繁體中文](#繁體中文)

## English

Control ESP-SparkBot with ESPHome. The ESP32-S3 head (v0.4) includes an idle clock/weather/battery display, independent battery telemetry, the camera, animated expressions, Home Assistant Assist/OpenAI voice, and UART motion control. The ESP32-C2 tracked base (v0.1) preserves the original head-to-base UART interface and controls the motors, charging indicators, and LEDs. The two ESPHome devices can be updated independently and retain the original four-pin magnetic UART connection.

Head v0.4 passed a full firmware compilation from the public GitHub packages with ESPHome 2026.12.2 / ESP-IDF 6.1.1. The unchanged base v0.1 previously passed a clean full build from the public GitHub packages. Both devices also passed full compilation on ESPHome 2026.11.3 / ESP-IDF 5.5.6 using an isolated Git checkout with only the minimum version lowered. Git package loading, configuration validation, C++ source generation and host-side regression tests also passed. Physical flashing and hardware testing remain outstanding.

### Installation via GitHub

ESPHome's `packages` loads the complete device YAML configuration, while `external_components` automatically downloads the board-specific C++ headers, including the 1.9 MB LCD expression data. This is not a Home Assistant HACS `custom_components` integration.

1. Use ESPHome 2026.11.3 or 2026.12.2 (both verified), or a newer version that you have verified to be compatible.
2. Save [examples/head.yaml](examples/head.yaml) and [examples/base.yaml](examples/base.yaml) as two separate local YAML files, for example `sparkbot.yaml` and `sparkbot-base.yaml`. Use only the configuration for the board you intend to flash; do not combine the head and base in one ESPHome node.
3. `sparkbot_repo_url` is already set to this repository's Git clone URL. Set `sparkbot_repo_ref` to a verified branch, tag, or commit; a fixed revision is recommended. This public GitHub repository requires no authentication. For a private repository, supply local `username` and `password` values in both the package definition and the external component Git source (use a fine-grained GitHub PAT with read-only repository access, stored in `secrets.yaml`, never committed). Change the URL if using a different repository.
4. Following [examples/secrets.example.yaml](examples/secrets.example.yaml), merge the Wi-Fi credentials and separate API keys into your existing ESPHome `secrets.yaml`. Generate each API key with `openssl rand -base64 32`. Keep the OpenAI API key in Home Assistant; it is not required in the firmware or repository.
5. Select **Validate → Install**. Use USB for the first installation. OTA updates are supported for devices already running the previous version if the node name, partition table, and API key remain unchanged. Back up the stock firmware first. The default 2 MB base build occupies 99.0% of its app slot on 2026.11.3 (about 7.3 KiB free), or 96.6% on 2026.12.2. The newer tested version is preferred for more space. Verify the actual flash capacity with `esptool flash-id` first; if the module has 4 MB, set `base_flash_size: 4MB` in the local configuration. Changing the partition table requires USB reflashing.
6. Add both ESPHome devices to Home Assistant. Optionally use the dashboard examples in `ha/`. For voice, follow the [original head installation guide](docs/head-standalone.md) to configure HA Assist and OpenAI.

Git updates are downloaded at compile time, not automatically flashed onto the device. Recompile and use Install/OTA to apply updates. The first build downloads ESP-IDF and other dependencies. Validate new versions before upgrading.

### Standby display (head v0.4)

Auto mode displays an HA-synchronized clock, weather and the separate head/base battery levels while idle. Voice and movement automatically switch back to the original animated faces. A `Face Auto` option retains the expression-only behavior. See [LCD display setup and previews](docs/head-v0.4-display.md).

![Sample idle dashboard](assets/status-online-preview.png)

### Battery monitoring and charging

Head v0.3 adds independent battery voltage, estimated level and low-battery state. The base already provides these entities and its own active charging signal. The head only exposes its physical charge LED, not a true charging-status GPIO. The schematic supports simultaneous charging of both cells from the base USB-C input, subject to input voltage and load. See [battery monitoring and charging](docs/head-v0.3-battery.md) and the [combined HA battery card](ha/battery-dashboard.yaml).

### Repository structure

- `packages/head.yaml` / `packages/base.yaml`: complete hardware configurations, using secret substitutions supplied by the local device YAML.
- `components/sparkbot_head` / `components/sparkbot_base`: ESPHome external components containing the C++ helpers and LCD RLE data.
- `assets/`: original expression assets and licenses. The local wake-word model is loaded from a pinned official GitHub commit; its JSON and TFLite files match those included with the original v0.2 package.
- `ha/`: Home Assistant dashboards and optional voice-control scripts.
- `docs/`: hardware, installation, and validation records from the standalone ZIP releases. The standalone installation steps are retained for reference; use the Git instructions above for this repository.
- `tests/`: standalone C++17 compatibility and expression tests.

The head remains the sole source of motion commands for the base; no separate competing motion-control interface is exposed. The stock base's long-running dance command is not executed. Software stop protection, the charging interlock, and actual hardware behavior must be tested with the tracks lifted off the ground. They are not a physical emergency stop. Read the hardware limitations and acceptance tests in the original installation guides.

### Validation

See the [Git installation validation](docs/git-package-validation.md) and the original [head](docs/head-validation.md) and [base](docs/base-validation.md) validation records.

### License and attribution

Original SparkBot hardware, firmware, and expression assets: [ESP-Friends upstream project](https://gitee.com/esp-friends/esp_sparkbot/tree/d42c5b43e25168fa3592a9c3d113ab5631f47023) and [esp_sparkbot GitHub mirror](https://github.com/techedger/esp_sparkbot/tree/dc3b4831772b88fc3ed0e4851c1c373ad004e807). The original Apache-2.0 license is included in [LICENSE](LICENSE) and [assets/LICENSE-upstream.txt](assets/LICENSE-upstream.txt). See [NOTICE](NOTICE) for attribution and modifications. The Okay Nabu model has separate copyright and licensing information in [assets/wake/LICENSE](assets/wake/LICENSE). See the original validation documents for ESPHome component and local model sources.

---

## 繁體中文

以 ESPHome 控制 ESP-SparkBot：ESP32-S3 頭部 V0.4（待機時鐘、天氣、雙電池資訊頁、獨立電池電量、攝影機、表情、HA Assist/OpenAI 語音、UART 車控），ESP32-C2 底座 V0.1（原廠頭部 UART 相容、馬達、充電及 LED）。兩個 ESPHome 裝置可獨立升級，保留 4P 磁吸 UART。頭部 V0.4 已使用公開 GitHub 套件，在 ESPHome 2026.12.2 / ESP-IDF 6.1.1 環境完整編譯通過；未修改的底座 V0.1 曾使用公開 GitHub 套件完整編譯通過；頭部及底座亦已使用獨立 Git 測試副本（只調低最低版本），於 ESPHome 2026.11.3 / ESP-IDF 5.5.6 完整編譯通過；Git 套件載入、設定驗證、C++ 生成及 host 回歸測試亦通過。尚無實機燒錄結果。

### ESPHome Git 安裝

ESPHome 的 `packages` 載入完整裝置的 YAML；`external_components` 自動下載板子相依 C++ headers（無須另外複製 1.9 MB LCD 表情檔）。不是 Home Assistant 的 HACS `custom_components`。

1. 使用 ESPHome 2026.11.3 或 2026.12.2（兩版皆已驗證），或經自行確認相容的新版。
2. 將 [examples/head.yaml](examples/head.yaml) 與 [examples/base.yaml](examples/base.yaml) 分別存成兩個本地 YAML，例如 `sparkbot.yaml` 和 `sparkbot-base.yaml`。只需要想燒錄的板子；不要把頭部與底座載入同一個 ESPHome node。
3. `sparkbot_repo_url` 已設為此 repository 的 Git clone URL；`sparkbot_repo_ref` 可用已驗證的 branch/tag，優先固定版本。GitHub 公開 repo 不需要認證；私人 repo 請在 package 定義與 external component 的 git source 都提供本地 `username`/ `password`（GitHub fine-grained read-only PAT；保存在 secrets.yaml，不得 commit）。若使用不同 repository 路徑，修改 URL 即可。
4. 依 [examples/secrets.example.yaml](examples/secrets.example.yaml) 合併 Wi-Fi 與各自 API key 到原有 ESPHome `secrets.yaml`，金鑰使用 `openssl rand -base64 32`。OpenAI API key 仍留在 HA，無須放在韌體或 repo。
5. Validate → Install，首次 USB；已裝先前版本且名字、分割區、API key 都一致的裝置可用 OTA。原廠韌體建議先備份。底座 2MB 預設建置在 2026.11.3 使用 99.0% app slot（僅剩約 7.3 KiB），在 2026.12.2 則使用 96.6%；建議使用有較多剩餘空間的新版；先用 esptool flash-id 確認，若是 4MB 可在本地設定 `base_flash_size: 4MB`，變更分割表須用 USB 重刷。
6. 加入 HA 的兩個 ESPHome 裝置，HA Dashboard 可選用 `ha/` 中的範例。語音依 [頭部原始安裝說明](docs/head-standalone.md) 設定 HA Assist/OpenAI。

Git 更新是 ESPHome 編譯時下載，不會自動對裝置燒錄。需要重新編譯與 Install/OTA；首次建置需下載 ESP-IDF 等依賴。建議驗證新版本再升級。

### 待機資訊頁（頭部 V0.4）

Auto 模式待機顯示 HA 同步時間、天氣與頭部／底座電量；語音或移動時自動切換回原廠動畫表情。`Face Auto` 保留只有表情的舊自動模式。詳見[LCD 設定及預覽](docs/head-v0.4-display.md)。

### 雙電池監測與充電

頭部 V0.3 新增獨立的電池電壓、估計電量及低電量狀態。底座已具備相同電量資訊及自己的充電中感測器；頭部的 CHRG# 只接實體充電 LED，並未接 MCU。原理圖支持透過底座 USB-C 同時為兩顆電池充電，實際需確認輸入電壓與負載。詳見[雙電池電路與監測](docs/head-v0.3-battery.md)及[雙電池 HA 卡片](ha/battery-dashboard.yaml)。

### 結構

- `packages/head.yaml` / `base.yaml`：完整硬體配置，從 device YAML 取得 local secret substitutions。
- `components/sparkbot_head` / `sparkbot_base`：ESPHome external components，包含原始 C++ helpers、LCD RLE。
- `assets`：原廠表情素材及授權；本地喚醒詞以官方 GitHub 固定 commit 載入，確認 JSON/TFLite 與原始 V0.2 所附完全相同。
- `ha`：HA dashboards、可選 voice scripts。
- `docs`：原本獨立 ZIP 版硬體、安裝、測試紀錄（獨立安裝步驟作歷史參考，使用 Git 版本請以上述方式）。
- `tests`：純 C++17 相容性/表情測試。

底部 motor control 維持頭部主控，不額外暴露第二套獨立移動控制入口。底部原廠長時間 dance 指令不執行；軟體停止保護、充電鎖及硬體實際行為需在履帶架空時確認，且不等於物理急停。請閱讀原版安裝說明中的驗收和硬體限制。

### 驗證

參見 [Git 安裝驗證](docs/git-package-validation.md) 以及原始頭部/底座驗證紀錄。

### 授權

原始 SparkBot 硬體/韌體與表情資產：[ESP-Friends 原始專案](https://gitee.com/esp-friends/esp_sparkbot/tree/d42c5b43e25168fa3592a9c3d113ab5631f47023)、[esp_sparkbot GitHub 鏡像](https://github.com/techedger/esp_sparkbot/tree/dc3b4831772b88fc3ed0e4851c1c373ad004e807)，Apache-2.0 原授權見 LICENSE 和 assets/LICENSE-upstream.txt。Okay Nabu 模型版權及授權另見 assets/wake/LICENSE。ESPHome 元件與本地模型來源見原始驗證說明。
