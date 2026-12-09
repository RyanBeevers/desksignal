# DeskSignal

See your status. Control your calls.

A wired desktop meeting-status indicator for an ESP32-S2 Mini, three WS2812B pixels and an optional SH1106 I2C OLED. Built for a wooden desktop enclosure.

## Phase 1: status only

The firmware receives newline-delimited JSON over native USB CDC. A Windows PowerShell bridge reads an existing, separately supplied localhost Teams status API. The bridge can also generate synthetic samples for bench testing. No Teams control actions, keyboard emulation, Wi-Fi, Graph credentials, cloud integration or logging of user data in this phase.

The existing Teams reader/widget/server are **not** included in this repository. Only an authorized local status API compatible with the documented contract is required for live integration. Never expose the endpoint externally.

## Quick start on a personal Mac

Install PlatformIO CLI (e.g. `brew install platformio`) and clone this repository. From the repository root:

    pio run -d firmware
    pio device list
    pio run -d firmware -t upload

If upload cannot discover the device, hold BOOT, briefly press RESET, release BOOT, list ports again and specify `--upload-port /dev/cu.usbmodem...`. After upload, reset normally and list ports again. Do not use the bootloader port for the bridge.

For a simulated status cycle, install pyserial in a local virtual environment:

    python3 -m venv .venv
    source .venv/bin/activate
    python -m pip install -r tools/requirements.txt
    python tools/bench.py --port /dev/cu.usbmodemXXXX

Press Ctrl+C to stop. The indicators must become unknown/disconnected within six seconds of the last valid packet, if the device remains powered. The bench program intentionally sends fake status; never run it when relying on live meeting indicators.

## Windows

Use only if your organization's policy permits the scripts and custom USB device. No elevation, execution-policy bypass, persistence, or network exposure is required or included. If blocked, stop and consult IT.

    [System.IO.Ports.SerialPort]::GetPortNames()
    .\bridge\serial-bridge.ps1 -Port COM5 -Mode Demo

For live status, start your existing local server, then run:

    Invoke-RestMethod http://localhost:8765/api/local-status
    .\bridge\serial-bridge.ps1 -Port COM5 -Mode Live

COM5 is an example; explicitly select the DeskSignal port. The bridge retries the selected port after disconnect; if Windows changes the port, stop it and restart with the new COM name.

## Documentation

- [Wiring and first power-on](docs/hardware.md)
- [Status contract and validation](docs/protocol.md)

Build target: LOLIN S2 Mini. OLED target: Hosyond 1.3-inch white 128x64 SH1106 I2C module, optional at boot; probes 0x3C then 0x3D. Connect at 3.3 V after verifying module pin labels and voltage rating. No headset charging circuit is implemented yet. Physical control buttons and volume HID are planned after status verification.

The Teams UI Automation source is experimental. A reported unmuted Teams UI does not prove the headset is physically unmuted or audio is transmitted. Unknown values must never be treated as unmuted.

Development status: initial prototype; hardware and Windows integration require validation.
