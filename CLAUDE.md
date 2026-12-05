# CLAUDE.md — companion-knob

One Grayhill 61K256 encoder on a small microcontroller as a MIDI surface for Bitfocus Companion.
PlatformIO project. User docs: `README.md`, wiring: `docs/wiring.md`.

Related repos (owner wreutz): `companion-surface-intech-en16` (surface module that drives this
device: it speaks its wire protocol) and `companion-module-uaudio-console` (hover & turn, the main
use case).

## Layout

```
platformio.ini            one env per board + native (host tests)
src/main.cpp              encoder ISR, stepper tick, LED, hello on connect
src/config.h              shared settings (Stepper settings, protocol channels, KNOB_NAME)
src/knob_logic.h          pure: quadrature table, Stepper (divisor, acceleration, rate limit)
src/blemidi.h             pure: BLE MIDI packet writer/parser
src/transport.h           begin / connected / sendCC / poll
src/transport_midiusb.cpp ATmega32U4 (MIDIUSB lib) and RP2040 (arduino-pico's built-in MIDIUSB)
src/transport_esp32usb.cpp ESP32-S3 USBMIDI (USB OTG mode)
src/transport_ble.cpp     classic ESP32: BLE MIDI on Arduino-ESP32 4.x BLE library
test/test_logic, test/test_blemidi   Unity tests: pio test -e native
.github/workflows/ci.yml  builds every env + runs host tests
```

## Facts that drive the design

- **61K:** Hall-effect, 5.0 ± 0.25 V, 20 mA, **push-pull** outputs (VOH ≥ 4.5 V), 300 RPM max,
  no detents, A leads B clockwise. Pins `G B A +`. 256 cycles → 1024 counts per turn.
  Arduino Micro: wire directly. 3.3 V boards: 10k/18k dividers. No pull-ups.
- **Companion rotate actions only see ±1** (the uaudio hover preset uses fixed `delta: ±1`), so
  the firmware sends **one MIDI message per step**, never 64 ± n with n > 1, and rate-limits
  (1 step per 4 ms tick, backlog 16).
- EN16 protocol subset: CC 0 relative (64 ± 1) on ch 1, CC 126 hello on connect; LED 0 colour via
  CC 0 on ch 14/15/16, applied on blue. The module sends all 16 LEDs; ignore cc != 0.
- The EN16 module matches MIDI ports by name (`grid|intech`, env `COMPANION_GRID_MIDI_MATCH`) and
  Companion only scans when a USB id from the module's manifest `usbIds` appears.

## Toolchain gotchas (found while making all envs build)

- **ATmega32U4:** `board_build.usb_product` sets the USB product name; the manufacturer always
  comes from the board definition ("Arduino"), there is no override.
- **RP2040 (maxgerhardt platform, arduino-pico 6.x):** the core ships its own `MIDIUSB` library on
  the Pico SDK USB stack. Adafruit TinyUSB + `-DUSE_TINYUSB` collides with it at link time
  (duplicate `tud_midi_*`), so don't use TinyUSB. `MidiUSB.setCableName()` only works after
  `begin()`, then `USB.disconnect(); USB.connect()` publishes it. `lib_ignore = BLE`: otherwise
  the include in transport_ble.cpp pulls the core's BLE library, which asserts.
- **ESP32 (pioarduino, Arduino-ESP32 4.0):** the official PlatformIO espressif32 platform is on
  2.x; don't mix it with pioarduino in one project (they share `~/.platformio/penv` and the old
  one then misses `intelhex`). USB MIDI needs `ARDUINO_USB_MODE=0` (unflag the board's =1; a
  `#error` guards it). The core's USB library includes `FS.h` without declaring it → extra `-I`.
  Arduino-ESP32 4.x has a **new BLE API** (`BLE.h`, `BLEServer`, `BLEProperty::WriteNR`...);
  lathoub/BLE-MIDI doesn't build against it, hence our own `blemidi.h` + transport.
- Sandbox: pioarduino's penv ships its own certifi; behind a TLS-intercepting proxy its CA
  bundle needs the proxy CA appended.

## Not done / next

- Not tried on hardware yet (any board). First target: Arduino Micro.
- Proper support in the EN16 module: device profiles (`match`, encoder count, layout 1×1, no
  pincode map) and the knob's USB ids in `usbIds` (Micro: Arduino 2341:8037).
- Tuning divisor / acceleration against hoverPx on real plugins.
