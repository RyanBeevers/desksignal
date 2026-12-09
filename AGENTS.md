# Project rules

- Keep initial status path read-only, USB CDC only; no Wi-Fi, telemetry, credentials, employer data or LAN services.
- Preserve tri-state values and confidence/freshness gates. Never show green based on unknown, stale, or synthetic data in live mode.
- Use explicit selected COM port; no device impersonation or policy bypass.
- No control protocol or HID actions until status-only validation; future commands need explicit opt-in, desired state, target revalidation and acknowledgement.
- Do not add charging power through MCU board; use approved protected independent charging or a suitable hub.
- Document hardware assumptions and distinguish compilation from actual hardware validation.
