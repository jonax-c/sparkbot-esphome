# Head v0.3 battery monitoring / 頭部電量監測

## English

The SparkBot head (Main Board V1.2) has a battery divider: R36=100 kΩ from VBAT to VBAT_ADC, R39=100 kΩ from VBAT_ADC to GND, C55=10 µF to GND. The connector routes VBAT_ADC to ESP32-S3 GPIO14 (ADC2 channel 3). Head v0.3 uses ESPHome's calibrated ADC oneshot sensor, fixed 12 dB attenuation, four averaged samples every 10 seconds, and a default ×2 scale.

| Head HA entity (example ID) | Meaning |
| --- | --- |
| `sensor.sparkbot_battery_voltage` | Estimated measured battery voltage in volts |
| `sensor.sparkbot_battery_level_estimate` | Approximate battery percentage, 3.30–4.20 V mapped linearly to 0–100% |
| `binary_sensor.sparkbot_low_battery` | Voltage at or below 3.48 V (20% on the estimate) |

The percentage is not a fuel gauge. Calibrate `head_battery_scale` against the actual VBAT voltage using an accurate voltmeter, and compare at rest. ADC2 shares hardware resources with Wi-Fi; intermittent invalid measurements may occur. Out-of-range or non-finite readings are published as unknown rather than falsely indicating an empty or full battery. The voltage and estimate timeout after 35 s without a sample. The low-battery state is invalidated with invalid readings.

**No direct head charging-status entity:** head TP4056 U14 CHRG# is wired to physical LED1 through R35, not to a microcontroller GPIO; STDBY# is not connected. Do not infer actual charging or dock detection from battery voltage, UART link or the base's charging entity. The base's GPIO2 CHRG# is available separately.

The combined [HA battery card](../ha/battery-dashboard.yaml) displays head and base measurements and the base's active charging status. The head-only card is [ha/head-dashboard.yaml](../ha/head-dashboard.yaml).

### Charging through the base

Original tracked chassis V1.1 and head V1.2 schematics:

- Base USB_5V directly supplies the base's TP4056 U2 VCC/CE and its own cell.
- Base USB_5V also passes through Schottky D1 (1N5819W) to VOUT, then H9 pin 4 / 4P magnetic connector to the head's DOCK_5V.
- On the head, D4 (DSS24) conducts from DOCK_5V to VBUS. VBUS feeds head TP4056 U14 VCC/CE and head load-power path; U14 charges the head cell independently. The head's separate USB path also feeds VBUS.
- Both chargers have their own 5.1 kΩ PROG resistor and cell; there is no direct parallel connection of the batteries. The original hardware selects external supply over battery power. Charging is a hardware function, not implemented in ESPHome.

This schematic supports simultaneous charging when the base's USB-C input actually receives adequate 5 V, the 4P contacts are seated, and the head's VBUS remains high enough for its charger. The two series Schottky drops and cable/contact resistance may reduce head charging current or prevent it reaching full charge, especially under load. A 5 V regulated source with adequate current (e.g. 2 A available), first with a known-good USB-A-to-C data/charging cable, is recommended for an attended initial test. Do not force 9 V/12 V fast-charge voltage. The base's CC pins have no populated CC pull-down resistors in the V1.1 schematic; some USB-C-to-C power supplies may not provide VBUS. Start with both batteries partly charged, motors stopped and the dock unpowered until proper alignment is confirmed. Check both the base red breathing LED / HA Charging and the head's separate physical charge LED; monitor voltage trends, then compare with direct head USB charging if necessary. Do not use the base CHRG# signal as proof both cells are charging or the robot is docked.

Sources: [original schematics](https://oshwhub.com/esp-college/esp-sparkbot) (Main Board V1.2 and Tracked Chassis V1.1); [TP4056 manufacturer datasheet](https://toppwr.com/uploadfile/file/20240130/65b892bb04a3c.pdf); [ESPHome ADC](https://esphome.io/components/sensor/adc/); [ESP32-S3 ADC oneshot](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/peripherals/adc/adc_oneshot.html). This is schematic verification, not a physical charging test.

---

## 繁體中文

頭部 V1.2 原理圖中 R36/R39 均為 100 kΩ，C55 為 10 µF；VBAT 經二分之一分壓接到 VBAT_ADC，透過連接器接 S3 GPIO14（ADC2_CH3）。頭部 V0.3 使用 ESPHome 校正 ADC、12 dB 量程、每 10 秒平均 4 次取樣，預設倍率 ×2。

| 頭部 HA entity（預期 ID） | 功能 |
| --- | --- |
| `sensor.sparkbot_battery_voltage` | 電池電壓（V） |
| `sensor.sparkbot_battery_level_estimate` | 3.30–4.20 V 線性估計 0–100% |
| `binary_sensor.sparkbot_low_battery` | 電壓 <=3.48 V，約 20% |

電量百分比是估算而非庫倫計。可用電錶對照靜止時實際 VBAT，調整 `head_battery_scale`。ADC2 與 Wi-Fi 共享硬體資源，可能出現無效讀值；超出合理範圍或無效樣本回報未知，不當成 0% 或滿電；35 秒無樣本時取消舊讀值，低電量狀態也無效化。

**頭部沒有可直接讀取的充電狀態 GPIO。** TP4056 U14 的 CHRG# 只接 R35 與實體 LED1，STDBY# 未連接，不能從頭部電池電壓、UART 連線或底座 Charging 推論頭部正在充電或已停靠。底座 GPIO2 CHRG# 則可獨立讀取。

[雙電池 HA 卡片](../ha/battery-dashboard.yaml) 同時顯示頭部及底座電量，以及底座的充電中狀態；頭部單獨使用 [ha/head-dashboard.yaml](../ha/head-dashboard.yaml)。

### 底部充電是否能同時為頭部充電

原廠底座 V1.1、頭部 V1.2 電路路徑：

- 底座 USB_5V 直接接到底座 TP4056 U2 的 VCC/CE，替底座電池充電。
- 底座 USB_5V 也經 D1（1N5819W Schottky）到 VOUT，經 H9 pin4、4P 磁吸接點通到頭部 DOCK_5V。
- 頭部 DOCK_5V 經 D4（DSS24）到 VBUS，頭部 TP4056 U14 的 VCC/CE 接 VBUS，獨立為頭部電池充電，並供應頭部負載電源路徑。頭部 USB 也有獨立路徑到 VBUS。
- 兩顆電池各自由獨立 TP4056 及 5.1 kΩ PROG 電阻設定充電，並非直接並聯；原廠電路選擇外部電源優先。此為硬體功能，不需韌體介入。

因此底座接 USB-C 且確實取得足夠 5 V、4P 接觸良好且頭部 VBUS 電壓足夠時，原理圖支持兩顆電池同時充電。兩顆串聯 Schottky 二極體及線材/接點會造成壓降，可能導致頭部在負載高或接近滿電時充電電流下降、無法充滿。首次測試建議用已知良好的 5 V USB-A-to-C 線及電源（如 5 V 2 A 能力），勿強制 9 V/12 V 快充；底座 V1.1 CC 未接下拉電阻，部分 USB-C-to-C 供電器可能不輸出 5 V。兩顆電池先保持未滿、停止馬達，Dock 先完成無電乾式配合測試，再在有人看顧時通電；觀察底座紅色呼吸燈／HA Charging 與頭部獨立紅色充電燈及兩顆電池電壓，必要時與頭部直接 USB 充電比較。不能以底座 CHRG# 證明兩顆電池都在充電或已入 Dock。

來源：[原廠電路圖](https://oshwhub.com/esp-college/esp-sparkbot)（Main Board V1.2、Tracked Chassis V1.1）；[TP4056 原廠規格書](https://toppwr.com/uploadfile/file/20240130/65b892bb04a3c.pdf)；[ESPHome ADC](https://esphome.io/components/sensor/adc/)；[ESP32-S3 ADC oneshot](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/peripherals/adc/adc_oneshot.html)。以上是電路圖核對，並非實機充電驗證。

## Validation / 驗證

- ESPHome 2026.12.2: local Git package configuration and C++ source generation pass; generated source selects ADC_UNIT_2 / ADC_CHANNEL_3 and includes the battery helper.
- C++17 battery helper tests: divider, linear estimate, boundary clamp, monotonicity, and invalid/unknown readings pass.
- Prior head and base motion and face host regression tests remain included. The new target full compile has now passed; real measurements on hardware remain unverified.
- ESPHome 2026.12.2 Git 套件設定與 C++ 生成驗證通過，確認 ADC2_CH3；電量轉換及異常讀值測試通過。完整韌體重編譯已通過，實機量測仍未驗證。


### Clean public GitHub full compilation / 公開 GitHub 完整編譯 (2026-12-26)

Commit `38ae8ee1e9859a075ff495e0321bfa7aca35773e`, both packages and external components pinned to that commit. ESPHome 2026.12.2, ESP-IDF 6.1.1, dummy local secrets only. The public repository was freshly cloned, config/--only-generate passed, and both complete builds exited successfully with factory and OTA images.

| Target | OTA image bytes | App partition usage | Static RAM usage |
| --- | ---: | ---: | ---: |
| Head V0.3, S3 N16R8 | 1,854,224 | 22.8% | 37.9% |
| Base V0.1, C2 2 MB | 760,016 | 96.6% | 52.6% |

Static RAM is a link-time report, not runtime free heap. Test images contain local test credentials and are not distributed. ADC calibration, Wi-Fi coexistence, actual charging, camera, audio, and motion remain to be verified on hardware.

兩款公開 GitHub 套件完整編譯成功；底座 2 MB app slot 接近滿載，更新前請確認實體 Flash 容量。本次無實機燒錄或充電測試。
