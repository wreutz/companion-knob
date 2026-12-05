// Host tests for src/blemidi.h:  pio test -e native
#include <unity.h>
#include <vector>
#include "blemidi.h"

void setUp() {}
void tearDown() {}

struct Msg {
	uint8_t s, d1, d2;
};

static std::vector<Msg> parseAll(const std::vector<uint8_t> &p) {
	std::vector<Msg> out;
	blemidi::parse(p.data(), p.size(), [&](uint8_t s, uint8_t a, uint8_t b) { out.push_back({s, a, b}); });
	return out;
}

void test_writer_single_cc() {
	blemidi::Writer w;
	TEST_ASSERT_TRUE(w.add(0x1234 & 0x1FFF, 0xB0, 0, 65));
	const uint8_t expected[] = {0x80 | ((0x1234 >> 7) & 0x3F), 0x80 | (0x1234 & 0x7F), 0xB0, 0, 65};
	TEST_ASSERT_EQUAL_UINT32(sizeof(expected), w.size());
	TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, w.data(), sizeof(expected));
}

void test_writer_respects_mtu() {
	blemidi::Writer w(20);  // 1 header + 4 per message -> 4 messages fit
	for (int i = 0; i < 4; i++) TEST_ASSERT_TRUE(w.add(10, 0xB0, 0, 65));
	TEST_ASSERT_FALSE(w.add(10, 0xB0, 0, 65));
	TEST_ASSERT_EQUAL_UINT32(17, w.size());
	w.clear();
	TEST_ASSERT_TRUE(w.empty());
}

void test_roundtrip() {
	blemidi::Writer w(64);
	w.add(500, 0xBD, 0, 100);  // red ch 14
	w.add(500, 0xBE, 0, 50);   // green ch 15
	w.add(501, 0xBF, 0, 0);    // blue ch 16
	std::vector<uint8_t> p(w.data(), w.data() + w.size());
	auto m = parseAll(p);
	TEST_ASSERT_EQUAL_UINT32(3, m.size());
	TEST_ASSERT_EQUAL_HEX8(0xBD, m[0].s);
	TEST_ASSERT_EQUAL_UINT8(100, m[0].d2);
	TEST_ASSERT_EQUAL_HEX8(0xBF, m[2].s);
}

void test_parse_running_status_without_timestamp() {
	// header, ts, CC ch14 #0=10, then running status data (no ts) #1=20, then ts + data #2=30
	auto m = parseAll({0x80, 0x81, 0xBD, 0, 10, 1, 20, 0x82, 2, 30});
	TEST_ASSERT_EQUAL_UINT32(3, m.size());
	TEST_ASSERT_EQUAL_UINT8(1, m[1].d1);
	TEST_ASSERT_EQUAL_UINT8(20, m[1].d2);
	TEST_ASSERT_EQUAL_HEX8(0xBD, m[2].s);
	TEST_ASSERT_EQUAL_UINT8(30, m[2].d2);
}

void test_parse_skips_sysex_and_realtime() {
	auto m = parseAll({0x80, 0x80, 0xF0, 0x7E, 0x01, 0x80, 0xF7, 0x80, 0xF8, 0x80, 0xB0, 0, 65});
	TEST_ASSERT_EQUAL_UINT32(1, m.size());
	TEST_ASSERT_EQUAL_HEX8(0xB0, m[0].s);
}

void test_parse_program_change_one_byte() {
	auto m = parseAll({0x80, 0x80, 0xC0, 5, 0x80, 0xB0, 1, 2});
	TEST_ASSERT_EQUAL_UINT32(2, m.size());
	TEST_ASSERT_EQUAL_UINT8(5, m[0].d1);
	TEST_ASSERT_EQUAL_HEX8(0xB0, m[1].s);
}

void test_parse_garbage_does_not_hang() {
	TEST_ASSERT_EQUAL_UINT32(0, parseAll({}).size());
	TEST_ASSERT_EQUAL_UINT32(0, parseAll({0x00, 0x01, 0x02}).size());   // no header bit
	TEST_ASSERT_EQUAL_UINT32(0, parseAll({0x80, 0x05, 0x06}).size());   // data without status
	TEST_ASSERT_EQUAL_UINT32(0, parseAll({0x80, 0x80, 0xB0, 0}).size());  // truncated
	TEST_ASSERT_EQUAL_UINT32(0, parseAll({0x80, 0x80}).size());
}

int main() {
	UNITY_BEGIN();
	RUN_TEST(test_writer_single_cc);
	RUN_TEST(test_writer_respects_mtu);
	RUN_TEST(test_roundtrip);
	RUN_TEST(test_parse_running_status_without_timestamp);
	RUN_TEST(test_parse_skips_sysex_and_realtime);
	RUN_TEST(test_parse_program_change_one_byte);
	RUN_TEST(test_parse_garbage_does_not_hang);
	return UNITY_END();
}
