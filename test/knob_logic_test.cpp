// Host test for firmware/companion-knob/knob_logic.h:  make test
#include <cstdio>
#include <cstdlib>
#include "../firmware/companion-knob/knob_logic.h"

static int failures = 0;
#define CHECK(cond)                                                      \
	do {                                                                 \
		if (!(cond)) {                                                   \
			std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); \
			failures++;                                                  \
		}                                                                \
	} while (0)

// Clockwise per datasheet: A leads B -> AB = 00, 10, 11, 01, 00 ...
static const uint8_t CW[4] = {0b00, 0b10, 0b11, 0b01};

static int32_t spin(int cycles, bool cw) {
	int32_t total = 0;
	uint8_t s = CW[0];
	for (int i = 1; i <= cycles * 4; i++) {
		uint8_t n = cw ? CW[i % 4] : CW[(4 - (i % 4)) % 4];
		total += knob::quadDelta(s, n);
		s = n;
	}
	return total;
}

static void testQuadrature() {
	CHECK(spin(256, true) == 1024);   // one turn of a 61K256
	CHECK(spin(256, false) == -1024);
	CHECK(knob::quadDelta(0b00, 0b00) == 0);  // no change
	CHECK(knob::quadDelta(0b00, 0b11) == 0);  // missed edge: dropped
	CHECK(knob::quadDelta(0b10, 0b01) == 0);
}

static knob::Settings noAccel() {
	knob::Settings s;
	s.fastDivisor = s.divisor;
	s.maxStepsPerTick = 100;
	s.maxBacklog = 1000;
	return s;
}

static void testSlowTurnGives64StepsPerTurn() {
	knob::Stepper st(noAccel());
	int32_t steps = 0;
	// a slow turn: 1024 counts spread over 1024 ticks of 4 ms (~0.24 turns/s)
	for (int i = 0; i < 1024; i++) steps += st.update(1, 4);
	CHECK(steps == 64);
}

static void testRemainderIsKept() {
	knob::Stepper st(noAccel());
	CHECK(st.update(10, 4) == 0);
	CHECK(st.update(10, 4) == 1);  // 20 counts -> 1 step, 4 left
	CHECK(st.update(12, 4) == 1);  // 16 -> 1 step
}

static void testDirectionChangeDropsRemainder() {
	knob::Stepper st(noAccel());
	CHECK(st.update(15, 4) == 0);   // 15 counts pending clockwise
	CHECK(st.update(-1, 4) == 0);   // reversing: pending dropped, -1 pending now
	CHECK(st.update(-15, 4) == -1); // -16 -> one step back, not +0
}

static void testReverse() {
	knob::Settings s = noAccel();
	s.reverse = true;
	knob::Stepper st(s);
	CHECK(st.update(16, 4) == -1);
}

static void testRateLimitAndBacklog() {
	knob::Settings s;  // defaults: 1 step per tick, backlog 16
	s.fastDivisor = s.divisor;
	knob::Stepper st(s);
	int32_t first = st.update(16 * 40, 4);  // a burst worth 40 steps
	CHECK(first == 1);
	int32_t rest = 0;
	for (int i = 0; i < 100; i++) rest += st.update(0, 4);
	CHECK(first + rest == 16);  // backlog capped at 16 steps, the rest dropped
}

static void testAcceleration() {
	knob::Settings s;
	s.maxStepsPerTick = 1000;
	s.maxBacklog = 100000;
	knob::Stepper slow(s), fast(s);
	int32_t a = 0, b = 0;
	// one full turn slowly (1 count per 4 ms = 250 counts/s)
	for (int i = 0; i < 1024; i++) a += slow.update(1, 4);
	// one full turn fast (20 counts per 4 ms = 5000 counts/s = ~300 RPM)
	for (int i = 0; i < 1024 / 20; i++) b += fast.update(20, 4);
	b += fast.update(1024 % 20, 4);
	std::printf("  steps per turn: slow %d, fast %d\n", a, b);
	CHECK(a == 64);
	CHECK(b > 200);  // ~256 at full acceleration
	CHECK(fast.currentDivisor() == s.fastDivisor || fast.speed() < s.accelFull);
}

static void testRelativeValue() {
	CHECK(knob::relativeValue(1) == 65);
	CHECK(knob::relativeValue(-1) == 63);
	CHECK(knob::relativeValue(200) == 127);
	CHECK(knob::relativeValue(-200) == 1);
}

int main() {
	testQuadrature();
	testSlowTurnGives64StepsPerTurn();
	testRemainderIsKept();
	testDirectionChangeDropsRemainder();
	testReverse();
	testRateLimitAndBacklog();
	testAcceleration();
	testRelativeValue();
	if (failures) {
		std::printf("%d check(s) failed\n", failures);
		return 1;
	}
	std::printf("all knob_logic tests passed\n");
	return 0;
}
