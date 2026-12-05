# CLAUDE.md — companion-knob

One Grayhill 61K256 encoder on a Seeed XIAO RP2040 as a USB MIDI surface for Bitfocus Companion.
User docs: `README.md`, wiring: `docs/wiring.md`.

Related repos (owner wreutz): `companion-surface-intech-en16` (surface module that drives this
device: it speaks its wire protocol) and `companion-module-uaudio-console` (hover & turn, the main
use case).

## Layout

```
firmware/companion-knob/companion-knob.ino   Arduino sketch (arduino-pico core, Adafruit TinyUSB stack)
firmware/companion-knob/knob_logic.h         Pure logic: quadrature table, Stepper (divisor, acceleration, rate limit)
test/knob_logic_test.cpp                     Host tests: make test
docs/wiring.md                               Dividers, pinout, 61K mechanics
```

## Facts that drive the design

- **61K (datasheet rev 2024/12):** Hall-effect, 5.0 ± 0.25 V, 20 mA, **push-pull** outputs
  (VOH ≥ 4.5 V), rise/fall ≤ 100 ns, 300 RPM max, no detents, A leads B clockwise.
  Pins `G B A +`. 61K256 = 256 cycles → 1024 counts per turn.
- RP2040 is 3.3 V and not 5 V tolerant → 10k/18k dividers on A and B. No pull-ups (push-pull).
- **Companion rotate actions only see ±1** (`rotateById` magnitude doesn't reach the action; the
  uaudio hover preset uses fixed `delta: ±1`). So the firmware sends **one MIDI message per step**,
  never 64 ± n with n > 1, and rate-limits (default 1 step per 4 ms, backlog 16).
- EN16 protocol subset: CC 0 relative (64 ± 1) on ch 1, CC 126 hello after USB mount; LED 0
  colour via CC 0 on ch 14/15/16, apply on blue. The module sends all 16 LEDs; ignore cc != 0.
- The EN16 module matches MIDI ports by name (`grid|intech`, env `COMPANION_GRID_MIDI_MATCH`) and
  Companion only scans when a USB id from the module's manifest `usbIds` appears.

## Not done / next

- Proper support in the EN16 module: device profiles (`match`, encoder count, layout 1×1, no
  pincode map), knob's VID/PID in `usbIds` (own PID from pid.codes `1209:xxxx` or Raspberry Pi
  `2e8a:xxxx`; `2e8a:1145` is the RP2350 Grid), then `TinyUSBDevice.setID()` here.
- Not compiled for RP2040 yet (sandbox couldn't fetch the Arduino toolchain); not tried on hardware.
- Tuning divisor / acceleration against hoverPx on real plugins.
