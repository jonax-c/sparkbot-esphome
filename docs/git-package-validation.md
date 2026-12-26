# Git package validation

2026-12-26. ESPHome 2026.12.2. Used an isolated local Git repository via file:// and two device YAMLs in a separate directory, with test-only credentials.

- Head: remote package clone + external component clone, complete schema validation, --only-generate PASS; all three headers copied into generated ESPHome component paths and included in esphome.h.
- Base: remote package clone + external component clone, complete schema validation, --only-generate PASS; both headers copied and included.
- Pinned official wake model commit 40ff33f57f8fc6ad71a75ef085abbf742495b225, SHA256 of model JSON and tflite identical to the original V0.2 ZIP. ESPHome fetched the pinned model successfully.
- Pure C++17 original tests rerun: head 2,401 motion pairs and 165 unique/360 timeline face frames; base 2,601 head V0.2 axis pairs plus parser/timeout/echo tests. PASS.
- Full target compilations were previously performed for the standalone head V0.2 and base V0.1, not repeated for the new Git entry point. The Git layout leaves C++ helpers unchanged.
- No hardware was flashed; no actual HA service or OpenAI requests.
