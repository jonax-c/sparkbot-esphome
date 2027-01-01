# Git package validation

2026-12-26. ESPHome 2026.12.2. Used an isolated local Git repository via file:// and two device YAMLs in a separate directory, with test-only credentials.

- Head: remote package clone + external component clone, complete schema validation, --only-generate PASS; all three headers copied into generated ESPHome component paths and included in esphome.h.
- Base: remote package clone + external component clone, complete schema validation, --only-generate PASS; both headers copied and included.
- Pinned official wake model commit 40ff33f57f8fc6ad71a75ef085abbf742495b225, SHA256 of model JSON and tflite identical to the original V0.2 ZIP. ESPHome fetched the pinned model successfully.
- Pure C++17 original tests rerun: head 2,401 motion pairs and 165 unique/360 timeline face frames; base 2,601 head V0.2 axis pairs plus parser/timeout/echo tests. PASS.
- Full target compilations were previously performed for the standalone head V0.2 and base V0.1, not repeated for the new Git entry point. The Git layout leaves C++ helpers unchanged.
- No hardware was flashed; no actual HA service or OpenAI requests.


## Public GitHub end-to-end build (2026-12-26, head v0.3)

- Clean public clone of `38ae8ee1e9859a075ff495e0321bfa7aca35773e`; both package and external component refs pinned to the identical commit; no GitHub credentials needed. Actual public Git configuration validation and source generation passed on both nodes.
- **Full target compile and link: PASS** for both head V0.3 (S3, 16 MB Flash: image 1,854,224 bytes; 22.8% of OTA slot, 37.9% static RAM) and base V0.1 (C2, 2 MB Flash: image 760,016 bytes; 96.6% of OTA slot, 52.6% static RAM) with ESPHome 2026.12.2 / ESP-IDF 6.1.1. Factory/OTA files generated with dummy credentials and are not published.
- Battery helper tests, all head frame/motion and base motion host tests passed; generated head ADC channel verified.
- Actual hardware and charging performance still untested. See [head battery monitoring and simultaneous charging](head-v0.3-battery.md).


## ESPHome 2026.11.3 compatibility (2027-01-01)

- Tested from public main commit `1e2bf8cadaedbcf0578dfeded4c7a6437218fece` using an isolated Git checkout and the normal package/external component entry points with test credentials. Both unmodified packages initially rejected 2026.11.3 solely due to the declared minimum. The test lowered each package's `min_version` to `2026.11.3`; no functionality or partition changes were made.
- ESPHome 2026.11.3 / ESP-IDF 5.5.6: both configurations validated, generated C++ and successfully compiled and linked factory/OTA firmware. esptool verified chip IDs, image checksum and validation hash.
- Head v0.4 (16 MB): OTA image 1,846,272 bytes / 8,126,464-byte app slot (22.7%); static RAM 128,823 / 341,760 bytes (37.7%).
- Base v0.1 (2 MB): OTA image 778,960 bytes / 786,432-byte app slot (99.0%); just 7,472 bytes (7.3 KiB) remain; static RAM 100,282 / 191,344 bytes (52.4%). The 2026.12.2 build has more margin. Do not assume future changes will fit the 2 MB configuration.
- All five host regression programs passed: base UART/protocol (2,601 axis pairs), head motion (2,401 pairs), battery, original animations (165 unique / 360 timeline frames), and standby display. No physical flashing or Home Assistant/voice hardware tests were performed.
