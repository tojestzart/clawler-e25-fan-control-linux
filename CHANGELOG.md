# Changelog

## 0.5.0-lite.2 — review snapshot

- Preserve the minimal hwmon driver with independent fan channels and standard modes 0/1/2.
- Fix Lite.1 unload cleanup by unregistering the platform device.
- Keep read-only default and opt-in writes.
- No watchdog, temperature guard, nvidia-smi, Python service or API token.
- Document the five-cycle reload and supervised CoolerControl tests, including the minimum duty issue.
- Retain the exact tested source, including the cosmetic literal newline escape in the unload log.

This package does not include changes from Lite.3 or the older 0.4 beta.
