# SparkBot Base V0.1 validation

2026-12-26 (Taipei). ESPHome 2026.12.2, ESP-IDF 6.1.1, ESP32-C2, 26 MHz XTAL.

| Check | Result |
|---|---|
| Board pins, driver, ADC divider, charging polarity against stock V1.1 schematic and stock source | PASS |
| ESPHome schema: 2 MB | PASS |
| ESPHome schema override: 4 MB | PASS (4 MB not separately compiled) |
| 2 MB full compile & link, including PWM, SPI LED backend, ADC, UART, HA API and OTA | PASS |
| Host C++17: 2,601 real head V0.2 frame combinations; exact byte echo; split/merged frames; legacy zero, light, trim; malformed/out-of-range/oversized input; timeout/re-arm; interlock; wrap | PASS |
| HA dashboard YAML parse | PASS |
| Physical C2 flash, actual Wi-Fi and HA onboarding, UART timing/stop latency, motors, LEDs, ADC calibration, charging | NOT TESTED (hardware/HA instance not attached) |

Final 2 MB build generated factory and OTA images with compile-only secrets. Flash report 759,694 / 786,432 bytes (96.6%); image file 0xb98d0 bytes, 0x6730 bytes free in the app slot (~3.4%). Dual 768 KiB OTA partitions. Static RAM report 100,562 / 191,344 bytes (52.6%); not runtime free heap. Effective sdkconfig confirmed CONFIG_XTAL_FREQ_26 and CONFIG_XTAL_FREQ=26. Firmware images intentionally not distributed; compile with your own Wi-Fi and API key. 2 MB capacity is supported by this exact build, but future feature growth requires careful size checks. The schematic does not identify actual flash capacity, so verify flash-id before initial installation.

Differences: original x/y, w and c commands supported with bounded parsing and exact echo on valid frames. Original dance d recognized, but stops motor instead of executing uncontrolled long dance. LED timing recreated from source; LED electrical output not measured. UART watchdog, motor zero on OTA, and lock while charging are software-level safeguards, not hardware emergency stop.

Reproduce:
```sh
esphome config sparkbot-base.yaml
esphome compile sparkbot-base.yaml
g++ -std=c++17 -Wall -Wextra -Werror -O2 tests/protocol_test.cpp -o /tmp/sparkbot-base-test
/tmp/sparkbot-base-test
```
