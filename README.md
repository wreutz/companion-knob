# Companion Knob

One high-resolution **Grayhill 61K256** encoder (1024 counts per turn, no detents) as a MIDI
surface for **Bitfocus Companion**. Its main purpose is **hover & turn** of
[companion-module-uaudio-console](https://github.com/wreutz/companion-module-uaudio-console):
point the mouse at a knob in UAD Console and turn this one.

It speaks the wire protocol of
[companion-surface-intech-en16](https://github.com/wreutz/companion-surface-intech-en16), so that
surface module drives it; no extra Companion module is needed.

```
61K256 ──A/B──▶ microcontroller ──USB MIDI (or BLE MIDI)──▶ EN16 surface module
                                                              │ rotate left/right
                                                              ▼
              Companion button "hover & turn" (uaudio module) ──▶ UAD Hover & Turn app ──▶ UAD Console
```

## Boards

PlatformIO project, one environment per board:

| Env | Board | Link to the Mac | Encoder wiring |
|---|---|---|---|
| `micro` (default) | Arduino Micro (ATmega32U4) | **USB MIDI** | **direct** (5 V logic) |
| `xiao_rp2040` | Seeed XIAO RP2040 | USB MIDI | voltage dividers (3.3 V) |
| `xiao_esp32s3` | Seeed XIAO ESP32S3 | USB MIDI | voltage dividers (3.3 V) |
| `esp32_nodemcu` | Joy-IT SBC-NodeMCU-ESP32 (ESP32-WROOM-32) | BLE MIDI | voltage dividers (3.3 V) |
| `esp32_devkit` | ESP32 DevKit (ESP32-WROOM-32) | BLE MIDI | voltage dividers (3.3 V) |

**Recommended: Arduino Micro.** It is a class-compliant USB MIDI device, and its 5 V inputs take
the 61K's 5 V push-pull outputs directly: four wires, no resistors.

The ESP32-WROOM-32 boards have **no native USB**: their USB port is a USB-serial chip for
flashing. They can only be a MIDI device over Bluetooth LE: pairing in Audio MIDI Setup, more
latency, and macOS doesn't always reconnect by itself. Use them only if you want the knob wireless
(and then think about power).

Wiring for every board: [docs/wiring.md](docs/wiring.md).

## Build and upload

Install [PlatformIO](https://platformio.org/) (VS Code extension or `pip install platformio`), then:

```bash
pio run -e micro -t upload
```

(Other boards: replace `micro` with the env name. XIAO ESP32S3: hold **BOOT** while plugging in
for the first and every later upload, because the firmware uses the USB port for MIDI.
XIAO RP2040: if the upload doesn't find the board, hold **BOOT** while plugging in.)

Host tests of the encoder logic and the BLE MIDI packet format:

```bash
pio test -e native
```

After uploading, macOS shows a MIDI device **Companion Knob** (Audio MIDI Setup → MIDI Studio).
On the Arduino Micro the device keeps its name "Companion Knob" but the manufacturer is "Arduino".
Check with MIDI Monitor: turning sends `CC 0` value 65 (clockwise) / 63 on channel 1, and on
connect `CC 126` (hello).

BLE boards: Audio MIDI Setup → MIDI Studio → Bluetooth icon → *Companion Knob* → Connect.

## Settings

In `src/config.h`:

| Setting | Default | Meaning |
|---|---|---|
| `divisor` | 16 | counts per step when turning slowly → 64 steps per turn |
| `fastDivisor` | 4 | counts per step at full speed → 256 steps per turn (acceleration) |
| `accelStart` / `accelFull` | 600 / 3000 | speed range (counts/s) over which acceleration ramps up |
| `maxStepsPerTick` | 1 | max steps per 4 ms (= 250 steps/s), protects Companion from floods |
| `maxBacklog` | 16 | steps kept for later when turning faster than that; the rest is dropped |
| `reverse` | false | flip the direction |

Pins and LED per board are build flags in `platformio.ini`.

Each step is sent as **its own** MIDI message (value 64 ± 1). Companion's rotate actions, and
the uaudio hover & turn action, only ever move by ±1 per event, so a bundled value like 64 + 5 would
be lost.

## Companion setup

### Quick test (no module changes)

The EN16 surface module finds devices by MIDI port name (`grid|intech`), overridable with the
environment variable `COMPANION_GRID_MIDI_MATCH`. Apps started from the Dock don't see shell
variables, so set it for the GUI session and then quit and restart Companion:

```bash
launchctl setenv COMPANION_GRID_MIDI_MATCH 'grid|intech|knob'
```

(Lasts until logout; `launchctl unsetenv COMPANION_GRID_MIDI_MATCH` removes it.) Then the knob
shows up as an "EN16" surface; its encoder is control **0/0** (top-left button of the page).
Companion scans for surfaces when a USB device listed by the module appears, so with an EN16
plugged in (or after *Rescan USB* in Companion) the knob is found.

### Button

On the knob's button, use the uaudio module's **Hover & turn** preset
(*rotate left* → `hover_turn` −1, *rotate right* → +1). Its "fine" mode (`hover_fine`) can be
toggled from any other button (Stream Deck, EN16), since this knob has no push button.

The feel is tuned in two places:

- **here** (`divisor`, acceleration): how many steps a turn produces,
- **uaudio module** settings `hoverPx` / `hoverFinePx`: how many pixels one step drags (default 3 / 1).

## LED

The board LED shows the Companion button colour (the module sends LED 0 on MIDI ch 14/15/16,
blue last). XIAO RP2040: full colour (on-board NeoPixel). Other boards: single-colour LED,
brightness = brightest channel (Micro: `L` LED on pin 13). Dim = waiting for Companion.

## Status

All five environments build, host tests pass. Not yet tried on hardware.
