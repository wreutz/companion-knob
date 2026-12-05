// Host tests for src/knob_logic.h:  pio test -e native
#include <unity.h>
#include "knob_logic.h"

void setUp() {}
void tearDown() {}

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

static knob::Settings noAccel() {
	knob::Settings s;
	s.fastDivisor = s.divisor;
	s.maxStepsPerTick = 100;
	s.maxBacklog = 1000;
	return s;
}

void test_quadrature_one_turn() {
	TEST_ASSERT_EQUAL_INT32(1024, spin(256, true));  // one turn of a 61K256
	TEST_ASSERT_EQUAL_INT32(-1024, spin(256, false));
}

void test_quadrature_invalid_edges() {
	TEST_ASSERT_EQUAL_INT8(0, knob::quadDelta(0b00, 0b00));  // no change
	TEST_ASSERT_EQUAL_INT8(0, knob::quadDelta(0b00, 0b11));  // missed edge: dropped
	TEST_ASSERT_EQUAL_INT8(0, knob::quadDelta(0b10, 0b01));
}

void test_slow_turn_gives_64_steps() {
	knob::Stepper st(noAccel());
	int32_t steps = 0;
	for (int i = 0; i < 1024; i++) steps += st.update(1, 4);  // ~0.24 turns/s
	TEST_ASSERT_EQUAL_INT32(64, steps);
}

void test_remainder_is_kept() {
	knob::Stepper st(noAccel());
	TEST_ASSERT_EQUAL_INT32(0, st.update(10, 4));
	TEST_ASSERT_EQUAL_INT32(1, st.update(10, 4));  // 20 -> 1 step, 4 left
	TEST_ASSERT_EQUAL_INT32(1, st.update(12, 4));  // 16 -> 1 step
}

void test_direction_change_drops_remainder() {
	knob::Stepper st(noAccel());
	TEST_ASSERT_EQUAL_INT32(0, st.update(15, 4));    // 15 pending clockwise
	TEST_ASSERT_EQUAL_INT32(0, st.update(-1, 4));    // reversing drops them
	TEST_ASSERT_EQUAL_INT32(-1, st.update(-15, 4));  // -16 -> one step back
}

void test_reverse() {
	knob::Settings s = noAccel();
	s.reverse = true;
	knob::Stepper st(s);
	TEST_ASSERT_EQUAL_INT32(-1, st.update(16, 4));
}

void test_rate_limit_and_backlog() {
	knob::Settings s;  // defaults: 1 step per tick, backlog 16
	s.fastDivisor = s.divisor;
	knob::Stepper st(s);
	int32_t first = st.update(16 * 40, 4);  // a burst worth 40 steps
	TEST_ASSERT_EQUAL_INT32(1, first);
	int32_t rest = 0;
	for (int i = 0; i < 100; i++) rest += st.update(0, 4);
	TEST_ASSERT_EQUAL_INT32(16, first + rest);  // capped at 16, the rest dropped
}

void test_acceleration() {
	knob::Settings s;
	s.maxStepsPerTick = 1000;
	s.maxBacklog = 100000;
	knob::Stepper slow(s), fast(s);
	int32_t a = 0, b = 0;
	for (int i = 0; i < 1024; i++) a += slow.update(1, 4);  // 250 counts/s
	for (int i = 0; i < 1024 / 20; i++) b += fast.update(20, 4);  // 5000 counts/s = 300 RPM
	b += fast.update(1024 % 20, 4);
	TEST_ASSERT_EQUAL_INT32(64, a);
	TEST_ASSERT_GREATER_THAN_INT32(200, b);  // ~256 at full acceleration
}

void test_relative_value() {
	TEST_ASSERT_EQUAL_UINT8(65, knob::relativeValue(1));
	TEST_ASSERT_EQUAL_UINT8(63, knob::relativeValue(-1));
	TEST_ASSERT_EQUAL_UINT8(127, knob::relativeValue(200));
	TEST_ASSERT_EQUAL_UINT8(1, knob::relativeValue(-200));
}

int main() {
	UNITY_BEGIN();
	RUN_TEST(test_quadrature_one_turn);
	RUN_TEST(test_quadrature_invalid_edges);
	RUN_TEST(test_slow_turn_gives_64_steps);
	RUN_TEST(test_remainder_is_kept);
	RUN_TEST(test_direction_change_drops_remainder);
	RUN_TEST(test_reverse);
	RUN_TEST(test_rate_limit_and_backlog);
	RUN_TEST(test_acceleration);
	RUN_TEST(test_relative_value);
	return UNITY_END();
}
