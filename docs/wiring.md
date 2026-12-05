# Wiring

## The encoder (Grayhill 61K256, datasheet rev. 2024/12)

- 4 pins: `G` ground, `B` channel B, `A` channel A, `+` supply **5.0 ± 0.25 V**, max 20 mA
- **Push-pull** outputs, 5 V levels (VOH ≥ 4.5 V, VOL ≤ 0.5 V), rise/fall ≤ 100 ns: **no pull-ups**
- 256 cycles per turn = 1024 counts, max 300 RPM (~1.3 kHz per channel)
- Channel A leads B when turning **clockwise**; the firmware counts that as "rotate right"
- Optional: 100 nF ceramic capacitor between `+` and `G` close to the encoder
- Pin header, 0.1" pitch: a 4-pin Dupont/Molex KK housing or soldered wires

Always power the encoder from **5 V**, never from 3V3.

## Arduino Micro (recommended): direct

5 V logic, so the outputs go straight to the inputs.

| 61K pin | Arduino Micro |
|---|---|
| `+` | **5V** |
| `G` | **GND** |
| `A` | **D2** (interrupt) |
| `B` | **D3** (interrupt) |

LED: the on-board `L` LED (pin 13).

## 3.3 V boards (XIAO RP2040, XIAO ESP32S3, ESP32 DevKit / NodeMCU): voltage dividers

Their inputs are 3.3 V and not 5 V tolerant, so each output goes through a divider:

```
            10 kΩ
  A (5 V) ──/\/\/──┬────── input pin
                   │
                  ┌┴┐
                  │ │ 18 kΩ
                  └┬┘
                   │
  GND ─────────────┴─────── GND
```

Same for **B**. High at the pin: 5.0 V × 18 / 28 = **3.2 V** (2.9–3.4 V over the supply range);
low ≤ 0.3 V. The encoder sees 28 kΩ (≈ 0.2 mA). Any pair with a ratio of about 0.64–0.66 works
(e.g. 4.7 kΩ / 10 kΩ, 1 kΩ / 2 kΩ).

| 61K pin | XIAO RP2040 | XIAO ESP32S3 | ESP32 DevKit / NodeMCU-32S |
|---|---|---|---|
| `+` | **5V** | **5V** | **5V** / **VIN** (see note) |
| `G` | GND | GND | GND |
| `A` → divider → | **D0** (GPIO26) | **D0** (GPIO1) | **GPIO32** |
| `B` → divider → | **D1** (GPIO27) | **D1** (GPIO2) | **GPIO33** |
| LED | on-board RGB (GPIO12, power GPIO11) | user LED GPIO21 (active low) | GPIO2 (if the board has one) |

Note on the ESP32 dev boards: their 5V/VIN pin is often fed from USB through a diode (~4.6 V),
slightly under the 61K's 4.75 V minimum. Measure it; Hall-effect encoders usually still work.

Pins are set in `platformio.ini` (`KNOB_PIN_A`, `KNOB_PIN_B`); any interrupt-capable input works.

## Direction

If clockwise turns the wrong way, swap the A and B wires or set `s.reverse = true` in
`src/config.h`.

## Mechanics (from the datasheet, for your enclosure)

| | |
|---|---|
| Bushing | 3/8"-32 UNEF thread, Ø 9.5 mm panel hole; keyway for anti-rotation, or non-turn washer 12C1087-1 |
| Bushing length | drawing shows 0.219" (5.6 mm) and 0.350" (8.9 mm) near the bushing: measure yours before fixing the panel thickness (thin panel, ~2–3 mm, is safe) |
| Shaft | Ø 1/4" (6.35 mm) with flat, 0.725" (18.4 mm) from the mounting surface |
| Body | Ø 1.25" (31.75 mm), 0.499" (12.7 mm) deep behind the panel, plus pins/connector |
| Torque | 1.5 in-oz, **no detents**; max 300 RPM; mounting torque 20 in-lbs max |

A heavy knob (aluminium, 40–60 mm) suits the smooth, detent-free feel.
