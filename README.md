# Companion Knob

One high-resolution **Grayhill 61K256** encoder (1024 counts per turn, no detents) as a USB MIDI
surface for **Bitfocus Companion**. Its main purpose is to drive **hover & turn** of
[companion-module-uaudio-console](https://github.com/wreutz/companion-module-uaudio-console):
point the mouse at a knob in UAD Console and turn this one.

It speaks the wire protocol of
[companion-surface-intech-en16](https://github.com/wreutz/companion-surface-intech-en16), so that
surface module drives it; no extra Companion module is needed.

```
61K256 ──A/B (5 V)──▶ dividers ──▶ XIAO RP2040 ──USB MIDI──▶ EN16 surface module
                                                              │ rotate left/right
                                                              ▼
              Companion button "hover & turn" (uaudio module) ──▶ UAD Hover & Turn app ──▶ UAD Console
```

## Parts

- Grayhill 61K256 (pin version: pins `G B A +`)
- Seeed Studio XIAO RP2040 (USB-C, on-board RGB LED)
- 2 × 10 kΩ, 2 × 18 kΩ resistors (voltage dividers 5 V → 3.2 V), optional 100 nF
- USB-C cable, enclosure and knob of your choice

Wiring and mechanical data: [docs/wiring.md](docs/wiring.md).

## Firmware

1. Arduino IDE → Boards Manager URL
   `https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json`,
   install **Raspberry Pi Pico/RP2040/RP2350** (Earle Philhower).
2. Libraries: **MIDI Library** (FortySevenEffects) and **Adafruit NeoPixel**.
   Adafruit TinyUSB comes with the core.
3. Board **Seeed XIAO RP2040**, *Tools → USB Stack → Adafruit TinyUSB*.
4. Open `firmware/companion-knob/companion-knob.ino` and upload. The first time, hold **BOOT**
   while plugging in.

After that, macOS shows a MIDI device **Companion Knob** (Audio MIDI Setup → MIDI Studio).
Check with MIDI Monitor: turning sends `CC 0` value 65 (clockwise) / 63 on channel 1, and on
connect it sends `CC 126` (hello).

Settings are at the top of the sketch (`makeSettings()`):

| Setting | Default | Meaning |
|---|---|---|
| `divisor` | 16 | counts per step when turning slowly → 64 steps per turn |
| `fastDivisor` | 4 | counts per step at full speed → 256 steps per turn (acceleration) |
| `accelStart` / `accelFull` | 600 / 3000 | speed range (counts/s) where the acceleration ramps up |
| `maxStepsPerTick` | 1 | max steps per 4 ms (= 250 steps/s), protects Companion from floods |
| `maxBacklog` | 16 | steps kept for later when turning faster than that; the rest is dropped |
| `reverse` | false | flip the direction |

Each step is sent as **its own** MIDI message (value 64 ± 1). Companion's rotate actions — and
the uaudio hover & turn action — only ever move by ±1 per event, so a bundled value like 64 + 5 would
be lost.

## Companion setup

### Quick test (no module changes)

The EN16 surface module finds devices by MIDI port name (`grid|intech`), overridable with the
environment variable `COMPANION_GRID_MIDI_MATCH`. Apps started from the Dock don't see shell
variables, so set it for the GUI session and then quit and restart Companion:

```bash
launchctl setenv COMPANION_GRID_MIDI_MATCH 'grid|intech|knob'
```

(Lasts until logout; `launchctl unsetenv COMPANION_GRID_MIDI_MATCH` removes it.) Then the knob shows up as an "EN16" surface; its encoder is control **0/0** (top-left button of
the page). Companion scans for surfaces when a USB device listed by the module appears, so with an
EN16 plugged in (or after *Rescan USB* in Companion) the knob is found.

### Button

On the knob's button, use the uaudio module's **Hover & turn** preset
(*rotate left* → `hover_turn` −1, *rotate right* → +1). Its "fine" mode (`hover_fine`) can be
toggled from any other button (Stream Deck, EN16), since this knob has no push button.

Feel is tuned in two places:

- **here** (`divisor`, acceleration): how many steps a turn produces,
- **uaudio module** settings `hoverPx` / `hoverFinePx`: how many pixels one step drags (default 3 / 1).

The 61K's resolution makes 1 px per step meaningful: e.g. `hoverPx` 2 and `divisor` 16 = 128 px
per turn.

## LED

The XIAO's on-board RGB LED shows the Companion button colour (the module sends LED 0 on MIDI
ch 14/15/16, blue last). Dim blue = waiting for Companion. Disable with `USE_LED 0`.

## Tests

```bash
make test
```

runs the quadrature/step logic (`firmware/companion-knob/knob_logic.h`) on the host.

## Status

Logic tested on the host only. Not yet compiled for the RP2040 nor tried on hardware.
