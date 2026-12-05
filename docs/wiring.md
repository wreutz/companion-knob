# Wiring: Grayhill 61K256 → Seeed XIAO RP2040

## Why the resistors

The 61K has **push-pull outputs at 5 V** (datasheet: VOH ≥ 4.5 V, VOL ≤ 0.5 V, 8 mA, rise/fall ≤ 100 ns).
The RP2040's inputs are **3.3 V** and not 5 V tolerant, so each output goes through a voltage divider:

```
            10 kΩ
  A (5 V) ──/\/\/──┬────── D0 (GPIO26)
                   │
                  ┌┴┐
                  │ │ 18 kΩ
                  └┬┘
                   │
  GND ─────────────┴─────── GND
```

Same for **B → D1 (GPIO27)**.

High level at the pin: 5.0 V × 18 / 28 = **3.2 V** (4.5–5.25 V gives 2.9–3.4 V; the RP2040 reads ≥ 2.0 V as high).
Low level: ≤ 0.5 V × 18 / 28 = 0.3 V. The encoder sees a 28 kΩ load (≈ 0.2 mA), well within spec.
With ~10 pF pin capacitance the RC delay is < 100 ns: far faster than the 61K's maximum
of ~1.3 kHz per channel (300 RPM × 256 cycles).

Any similar pair works (e.g. 4.7 kΩ / 10 kΩ → 3.4 V, or 1 kΩ / 2 kΩ). Keep the ratio around 0.64–0.66.

## Connections

| 61K pin | Signal | XIAO RP2040 |
|---|---|---|
| `+` | +5 V supply (20 mA max) | **5V** pin (= USB VBUS) |
| `G` | Ground | **GND** |
| `A` | Channel A (5 V) | 10 kΩ → **D0** (GPIO26), 18 kΩ from D0 to GND |
| `B` | Channel B (5 V) | 10 kΩ → **D1** (GPIO27), 18 kΩ from D1 to GND |

**Do not** connect A or B to the XIAO directly, and **do not** power the encoder from 3V3
(the 61K needs 5.0 ± 0.25 V).

Optional: 100 nF ceramic capacitor between `+` and `G` close to the encoder.

The 61K is the **pin header** version (4 pins, 0.1" pitch): a 4-pin Dupont/Molex KK housing
(the cable versions use Molex 14-56-3046) or soldered wires.

## Direction

Datasheet: *channel A leads channel B for clockwise rotation*. The firmware counts that as
positive (= rotate right in Companion = increase in hover & turn). If it's reversed (A and B
swapped), set `s.reverse = true` in `makeSettings()` or swap the two wires.

## Mechanics (from the datasheet, for your enclosure)

| | |
|---|---|
| Bushing | 3/8"-32 UNEF thread, Ø 9.5 mm panel hole; keyway for anti-rotation, or non-turn washer 12C1087-1 |
| Bushing length | drawing shows 0.219" (5.6 mm) and 0.350" (8.9 mm) near the bushing: measure yours before fixing the panel thickness (thin panel, ~2–3 mm, is safe) |
| Shaft | Ø 1/4" (6.35 mm) with flat, 0.725" (18.4 mm) from the mounting surface |
| Body | Ø 1.25" (31.75 mm), 0.499" (12.7 mm) deep behind the panel, plus pins/connector |
| Torque | 1.5 in-oz, **no detents**; max 300 RPM; mounting torque 20 in-lbs max |

A heavy knob (aluminium, 40–60 mm) suits the smooth, detent-free feel.

## XIAO RP2040 pins used

```
          USB-C
     ┌─────────────┐
 D0  │●           ●│ 5V   ── encoder +
 D1  │●           ●│ GND  ── encoder G, divider grounds
     │●           ●│ 3V3  (unused)
     │      …      │
     └─────────────┘
   RGB LED on board (GPIO12, power GPIO11): shows the Companion button colour
```
