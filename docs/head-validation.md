# V0.2 build / validation record

2026-12-24. Source release: original S3 camera / C2 control plus ST7789 faces, ES8311 audio, HA Assist + OpenAI pipeline and optional local Okay Nabu wake word.

| Test | Result |
|---|---|
| ESPHome 2026.12.2 schema (including bundled wake-word model) | PASS |
| Original LCD asset rendering (360 source timeline frames; 165 distinct RGB565 frames, 148,517 runs, 594,068 RLE bytes) | PASS |
| Host C++17 face tests: decode all 165 distinct frames, boundaries, original timeline/segment, automatic/manual selection | PASS |
| Host C++17 original C2 motion regression: 2,401 mixed axes, stop, expiry, echo, link/reconnect, wrap | PASS |
| HA Dashboard and optional voice script YAML parse and target consistency | PASS |
| Combined V0.2 ESP32-S3 / ESP-IDF 6.1.1 application compile | PASS (all camera / UART / LCD / I2S / ES8311 / Voice Assistant / local wake word sources compiled and linked) |
| Earlier V0.1 (camera + motor) full ESP32-S3 firmware build | PASS, but not evidence of V0.2 full build |
| Actual physical ST7789 orientation, ES8311 mic/output, wake word accuracy, camera & motion, HA OpenAI pipeline and concurrent resource use | NOT TESTED (no physical device / HA server attached) |

The complete ESP32-S3 factory and OTA images generated successfully after fixing two ESPHome 2026.12 select/display API mismatches in sparkbot.yaml. Final image 1,841,686 bytes, 22.7% of the 7,936 KiB app slot; 127,138 / 341,760 bytes static DIRAM (37.2%). This is a link-time report, not the runtime free heap or PSRAM.

The project contains source, original open assets, and bundled local wake model, not the test binary or credentials. First compile may download the ESP-IDF audio/TFLite libraries. Set up HA Assist/OpenAI as described in the README. Full combined build confirmed 2026-12-24 20:36 Taipei. Use this corrected ZIP instead of the preliminary source ZIP supplied while compilation was still in progress. Real hardware remains untested.

Reproduce:
```sh
esphome config sparkbot.yaml
esphome compile sparkbot.yaml
g++ -std=c++17 -Wall -Wextra -Werror -O2 tests/motion_test.cpp -o /tmp/sparkbot-motion-test && /tmp/sparkbot-motion-test
g++ -std=c++17 -Wall -Wextra -Werror -O2 tests/face_test.cpp -o /tmp/sparkbot-face-test && /tmp/sparkbot-face-test
```
No physical device was flashed and no OpenAI requests were made.
