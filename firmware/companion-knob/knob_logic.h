// Pure logic of the Companion Knob: quadrature decoding and turning counts into steps.
// No Arduino calls in here, so test/knob_logic_test.cpp can run it on any computer.
#pragma once
#include <stdint.h>

namespace knob {

// Quadrature decoder. state = (A << 1) | B. Returns +1 / -1 per valid edge, 0 for none or a
// skipped state (both bits changed: an edge was missed, so the step is dropped, not guessed).
// Datasheet (Grayhill 61K): channel A leads B for clockwise rotation -> clockwise counts +1.
inline int8_t quadDelta(uint8_t prev, uint8_t now) {
	static const int8_t table[16] = {
		//        now: 00  01  10  11
		/* prev 00 */ 0, -1, +1, 0,
		/* prev 01 */ +1, 0, 0, -1,
		/* prev 10 */ -1, 0, 0, +1,
		/* prev 11 */ 0, +1, -1, 0,
	};
	return table[((prev & 3) << 2) | (now & 3)];
}

struct Settings {
	// Encoder counts per step when turning slowly. 61K256 = 1024 counts per turn,
	// so 16 -> 64 steps per turn.
	int32_t divisor = 16;
	// Counts per step when turning fast (acceleration). Same as divisor = no acceleration.
	int32_t fastDivisor = 4;
	// Speed (counts per second) from which fastDivisor applies; linear in between.
	int32_t accelStart = 600;  // ~0.6 turns/s
	int32_t accelFull = 3000;  // ~3 turns/s
	// At most this many steps are sent per tick. The rest is kept (up to maxBacklog steps)
	// and sent in the next ticks, so a fast spin can't flood Companion.
	int32_t maxStepsPerTick = 1;
	int32_t maxBacklog = 16;
	bool reverse = false;
};

// Turns raw counts into steps. Call update() once per tick with the counts since the last tick.
// The return value is the number of steps to send now (negative = counterclockwise); the caller
// sends each one as its own message, because Companion's rotate actions only ever see ±1.
class Stepper {
public:
	explicit Stepper(const Settings &s = Settings()) : s_(s) {}

	void configure(const Settings &s) {
		s_ = s;
		reset();
	}

	void reset() {
		acc_ = 0;
		backlog_ = 0;
		speed_ = 0;
	}

	// counts: counts since last call. tickMs: time since last call (> 0).
	int32_t update(int32_t counts, uint32_t tickMs) {
		if (s_.reverse) counts = -counts;
		if (tickMs == 0) tickMs = 1;

		// direction change: drop what's left of the other direction
		if ((counts > 0 && (acc_ < 0 || backlog_ < 0)) || (counts < 0 && (acc_ > 0 || backlog_ > 0))) {
			acc_ = 0;
			backlog_ = 0;
		}

		// smoothed speed in counts per second (exponential average, ~4 ticks)
		int32_t inst = (int32_t)((int64_t)(counts < 0 ? -counts : counts) * 1000 / tickMs);
		speed_ += (inst - speed_) / 4;

		acc_ += counts;
		int32_t div = currentDivisor();
		int32_t whole = acc_ / div;  // truncates toward zero
		acc_ -= whole * div;
		backlog_ += whole;
		if (backlog_ > s_.maxBacklog) backlog_ = s_.maxBacklog;
		if (backlog_ < -s_.maxBacklog) backlog_ = -s_.maxBacklog;

		int32_t out = backlog_;
		if (out > s_.maxStepsPerTick) out = s_.maxStepsPerTick;
		if (out < -s_.maxStepsPerTick) out = -s_.maxStepsPerTick;
		backlog_ -= out;
		return out;
	}

	int32_t currentDivisor() const {
		int32_t slow = s_.divisor < 1 ? 1 : s_.divisor;
		int32_t fast = s_.fastDivisor < 1 ? 1 : s_.fastDivisor;
		if (fast >= slow || speed_ <= s_.accelStart) return slow;
		if (speed_ >= s_.accelFull || s_.accelFull <= s_.accelStart) return fast;
		int32_t span = s_.accelFull - s_.accelStart;
		return slow - (int32_t)((int64_t)(slow - fast) * (speed_ - s_.accelStart) / span);
	}

	int32_t speed() const { return speed_; }

private:
	Settings s_;
	int32_t acc_ = 0;
	int32_t backlog_ = 0;
	int32_t speed_ = 0;
};

// Encoding used by the EN16 surface module (relative binary offset).
inline uint8_t relativeValue(int32_t steps) {
	int32_t v = 64 + steps;
	if (v < 1) v = 1;
	if (v > 127) v = 127;
	return (uint8_t)v;
}

}  // namespace knob
