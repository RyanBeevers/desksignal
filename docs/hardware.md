# Hardware and bench wiring

Target: LOLIN/WEMOS ESP32-S2 Mini, three bare WS2812B 5050 pixels, optional Hosyond 1.3-inch white I2C SH1106 128x64 OLED (0x3C or 0x3D). Verify the markings and datasheets for your actual modules before applying power.

Official board pinout: https://www.wemos.cc/en/latest/s2/s2_mini.html

| Signal | S2 Mini |
| --- | --- |
| OLED SDA | GPIO33 |
| OLED SCL | GPIO35 |
| OLED VCC | 3V3 (verify module accepts 3.3 V) |
| OLED GND | GND |
| LED data | GPIO12 through 74AHCT125 and 330 ohm series resistor |
| LED VDD | Verified 5 V USB VBUS rail |
| LED VSS | GND |
| Future encoder A/B/push | GPIO5/6/7 |
| Future mic/call/aux buttons | GPIO9/10/11 to GND |

Reserved input pins are not configured or used in phase 1.

## OLED

Use the SH1106 driver (not SSD1306), with no dedicated reset pin. Power the module from 3V3 so I2C pull-ups on a typical module are also at 3.3 V. Do not connect 5 V I2C pull-ups to the ESP32. Confirm the module voltage rating and pin labels before wiring. If neither supported address responds, the firmware continues without a display. The 1.3-inch diagonal refers to the screen, not the PCB or mounting hole spacing; measure your module before cutting wood.

## Three WS2812Bs

Connect all three VDD pads in parallel to 5 V, and all VSS pads to common ground. Wire data sequentially: GPIO12 -> 74AHCT125 input -> output -> 330 ohm -> pixel 1 DIN; pixel 1 DOUT -> pixel 2 DIN; pixel 2 DOUT -> pixel 3 DIN. Leave pixel 3 DOUT disconnected.

- Pixel order: availability, meeting, microphone.
- Use a 74AHCT125 powered at 5 V with common ground, enable pin active low, unused inputs tied to defined levels and unused outputs disabled. Add 100 nF bypass across its power pins.
- Add 100 nF ceramic across VDD/VSS close to each bare pixel; add 100–470 uF across the LED rail with correct polarity, considering USB inrush limits (use protected/current-limited power for bench).
- Confirm the actual 5050 pad layout from its datasheet; packages differ. Use breakout PCBs or securely insulated solder connections with strain relief. Do not rely on physical orientation alone.
- Confirm VBUS is approximately 5 V with USB powered before connecting the LEDs. Never connect 5 V to a GPIO or 3V3. Unplug USB before wiring.
- Firmware brightness is 32/255; budget up to 180 mA for three older pixels at full white plus board/display current, and observe the USB source and board limits. Do not power headphones through the MCU VBUS pin. If unsure, use an approved current-limited supply or hub, without tying independent 5 V sources together.

## Bench sequence

1. Flash using the bare board first; verify the native USB serial port appears after reset.
2. Disconnect power. Wire one LED, then test the synthetic sender; the first pixel cycles green/red/amber/unknown.
3. Disconnect power, add the remaining two pixels and their capacitors.
4. Add the optional Hosyond SH1106 OLED (128x64). With power disconnected, connect its labelled GND, VCC, SCL and SDA pads to the pins above; verify labels instead of assuming connector order. Firmware probes 0x3C then 0x3D. A different display controller or resolution requires firmware changes. OLED-only testing is also supported; no pixels need to be installed to see Waiting for USB at boot.
5. Stop the sender: all indicators must blink dim white after six seconds; display must say Disconnected. No green by default.
6. Test actual status on an authorized Windows system before relying on the display.

## Enclosure

Proposed external size 160 x 95 mm; front height about 20 mm, rear about 45 mm, with a sloped face. Use scrap wood and a removable base. Measure your actual modules, knob shaft and switch mounting depth before cutting. Use translucent diffusers for the bare pixels, insulating standoffs and strain relief. Keep the board accessible for BOOT/RESET.

Headset charging: deferred. Use a proper protected charging module or approved hub, not a bare USB-C connector spliced into VBUS; USB-C source signaling and current limits must be addressed separately.
