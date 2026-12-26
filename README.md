# SparkBot ESPHome

以 ESPHome 控制 ESP-SparkBot：ESP32-S3 頭部 V0.2（攝影機、表情、HA Assist/OpenAI 語音、UART 車控），ESP32-C2 底座 V0.1（原廠頭部 UART 相容、馬達、充電及 LED）。兩個 ESPHome 裝置可獨立升級，保留 4P 磁吸 UART。兩款原始韌體曾分別完整編譯，這個 Git 安裝結構已另外通過 ESPHome 2026.12.2 的 Git 套件載入、設定驗證和 C++ source generation、host 回歸測試。尚無實機燒錄結果。

## ESPHome Git 安裝

ESPHome 的 `packages` 載入完整裝置的 YAML；`external_components` 自動下載板子相依 C++ headers（無須另外複製 1.9 MB LCD 表情檔）。不是 Home Assistant 的 HACS `custom_components`。

1. 使用 ESPHome Device Builder 2026.12.2 或經自行確認相容的新版。
2. 將 [examples/head.yaml](examples/head.yaml) 與 [examples/base.yaml](examples/base.yaml) 分別存成兩個本地 YAML，例如 `sparkbot.yaml` 和 `sparkbot-base.yaml`。只需要想燒錄的板子；不要把頭部與底座載入同一個 ESPHome node。
3. `sparkbot_repo_url` 已設為此 repository 的 Git clone URL；`sparkbot_repo_ref` 可用已驗證的 branch/tag，優先固定版本。GitHub 公開 repo 不需要認證；私人 repo 請在 package 定義與 external component 的 git source 都提供本地 `username`/ `password`（GitHub fine-grained read-only PAT；保存在 secrets.yaml，不得 commit）。若使用不同 repository 路徑，修改 URL 即可。
4. 依 [examples/secrets.example.yaml](examples/secrets.example.yaml) 合併 Wi-Fi 與各自 API key 到原有 ESPHome `secrets.yaml`，金鑰使用 `openssl rand -base64 32`。OpenAI API key 仍留在 HA，無須放在韌體或 repo。
5. Validate → Install，首次 USB；已裝先前版本且名字、分割區、API key 都一致的裝置可用 OTA。原廠韌體建議先備份。底座 2MB 預設建置已使用接近 97% app slot；先用 esptool flash-id 確認，若是 4MB 可在本地設定 `base_flash_size: 4MB`，變更分割表須用 USB 重刷。
6. 加入 HA 的兩個 ESPHome 裝置，HA Dashboard 可選用 `ha/` 中的範例。語音依 [頭部原始安裝說明](docs/head-standalone.md) 設定 HA Assist/OpenAI。

Git 更新是 ESPHome 編譯時下載，不會自動對裝置燒錄。需要重新編譯與 Install/OTA；首次建置需下載 ESP-IDF 等依賴。建議驗證新版本再升級。

## 結構

- `packages/head.yaml` / `base.yaml`：完整硬體配置，從 device YAML 取得 local secret substitutions。
- `components/sparkbot_head` / `sparkbot_base`：ESPHome external components，包含原始 C++ helpers、LCD RLE。
- `assets`：原廠表情素材及授權；本地喚醒詞以官方 GitHub 固定 commit 載入，確認 JSON/TFLite 與原始 V0.2 所附完全相同。
- `ha`：HA dashboards、可選 voice scripts。
- `docs`：原本獨立 ZIP 版硬體、安裝、測試紀錄（獨立安裝步驟作歷史參考，使用 Git 版本請以上述方式）。
- `tests`：純 C++17 相容性/表情測試。

底部 motor control 維持頭部主控，不額外暴露第二套獨立移動控制入口。底部原廠長時間 dance 指令不執行；軟體停止保護、充電鎖及硬體實際行為需在履帶架空時確認，且不等於物理急停。請閱讀原版安裝說明中的驗收和硬體限制。

## 驗證

參見 [Git 安裝驗證](docs/git-package-validation.md) 以及原始頭部/底座驗證紀錄。

## 授權

原始 SparkBot 硬體/韌體與表情資產：[ESP-Friends 原始專案](https://gitee.com/esp-friends/esp_sparkbot/tree/d42c5b43e25168fa3592a9c3d113ab5631f47023)、[esp_sparkbot GitHub 鏡像](https://github.com/techedger/esp_sparkbot/tree/dc3b4831772b88fc3ed0e4851c1c373ad004e807)，Apache-2.0 原授權見 LICENSE 和 assets/LICENSE-upstream.txt。Okay Nabu 模型版權及授權另見 assets/wake/LICENSE。ESPHome 元件與本地模型來源見原始驗證說明。
