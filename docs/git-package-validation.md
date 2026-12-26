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
