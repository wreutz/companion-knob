// Settings shared by all boards. Board-specific values (pins, LED, transport) come from
// build flags in platformio.ini.
#pragma once
#include "knob_logic.h"

// Name of the MIDI device / port on the Mac. The EN16 surface module finds the knob by it
// (COMPANION_GRID_MIDI_MATCH must match it, e.g. 'grid|intech|knob').
#ifndef KNOB_NAME
#define KNOB_NAME "Companion Knob"
#endif

#if !defined(KNOB_PIN_A) || !defined(KNOB_PIN_B)
#error "Set KNOB_PIN_A and KNOB_PIN_B in platformio.ini"
#endif

#ifndef KNOB_LED_PIN
#define KNOB_LED_PIN -1
#endif
#ifndef KNOB_LED_ACTIVE_LOW
#define KNOB_LED_ACTIVE_LOW 0
#endif

// EN16 wire protocol (see companion-surface-intech-en16 src/protocol.ts)
const uint8_t INPUT_CHANNEL = 1;  // we send on ch 1 (1-based)
const uint8_t RED_CHANNEL = 14;   // LED colour: red 14, green 15, blue 16 (blue last = apply)
const uint8_t ENCODER_INDEX = 0;  // we are encoder 0 = control 0/0 in Companion
const uint8_t CC_HELLO = 126;

const uint32_t TICK_MS = 4;  // how often counts are turned into steps

inline knob::Settings knobSettings() {
	knob::Settings s;
	s.divisor = 16;          // slow: 1024 / 16 = 64 steps per turn
	s.fastDivisor = 4;       // fast: 256 steps per turn
	s.accelStart = 600;      // counts/s (~0.6 turns/s)
	s.accelFull = 3000;      // counts/s (~3 turns/s)
	s.maxStepsPerTick = 1;   // at most 1 step per tick = 250 steps/s
	s.maxBacklog = 16;
	s.reverse = false;       // true if clockwise turns the wrong way
	return s;
}
