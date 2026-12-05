// BLE MIDI packet format (MIDI over Bluetooth LE spec), pure functions for the BLE transport.
// No Arduino calls, so test/test_blemidi runs it on the host.
//
// Packet: header (1 0 t12..t7), then per message: timestamp (1 t6..t0), status, data...
// A message may omit status (running status) and, if it shares the timestamp, the timestamp too.
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace blemidi {

// Service and characteristic UUIDs defined by the BLE MIDI spec
static const char *const SERVICE_UUID = "03b80e5a-ede8-4b33-a751-6ce34ec4c700";
static const char *const CHARACTERISTIC_UUID = "7772e5db-3868-4112-a1a9-f2669d106bf3";

// Builds outgoing packets of 3-byte channel messages (status, d1, d2).
class Writer {
public:
	// maxLen: payload size the link allows (ATT MTU - 3; 20 for the default MTU of 23).
	explicit Writer(size_t maxLen = 20) : max_(maxLen > CAP ? CAP : maxLen) {}

	// Appends a message. Returns false if it doesn't fit: send the packet (data/size), clear(), retry.
	bool add(uint16_t timestampMs, uint8_t status, uint8_t d1, uint8_t d2) {
		size_t need = (len_ == 0 ? 1 : 0) + 4;
		if (len_ + need > max_) return false;
		if (len_ == 0) buf_[len_++] = (uint8_t)(0x80 | ((timestampMs >> 7) & 0x3F));
		buf_[len_++] = (uint8_t)(0x80 | (timestampMs & 0x7F));
		buf_[len_++] = status;
		buf_[len_++] = (uint8_t)(d1 & 0x7F);
		buf_[len_++] = (uint8_t)(d2 & 0x7F);
		return true;
	}

	const uint8_t *data() const { return buf_; }
	size_t size() const { return len_; }
	bool empty() const { return len_ == 0; }
	void clear() { len_ = 0; }

private:
	static const size_t CAP = 64;
	uint8_t buf_[CAP];
	size_t len_ = 0;
	size_t max_;
};

// Parses an incoming packet and calls onMessage(status, d1, d2) for every channel message
// (d2 = 0 for 1-byte messages). System and SysEx messages are skipped (Companion sends none).
template <typename F>
void parse(const uint8_t *d, size_t n, F onMessage) {
	if (n < 2 || !(d[0] & 0x80)) return;
	size_t i = 1;
	uint8_t running = 0;
	while (i < n) {
		if (d[i] & 0x80) {  // timestamp byte
			i++;
			if (i >= n) break;
			if (d[i] & 0x80) {  // status byte
				uint8_t s = d[i++];
				if (s >= 0xF8) continue;  // real-time: no data, keeps running status
				if (s == 0xF0) {          // SysEx: skip to its end
					while (i < n && d[i] != 0xF7) i++;
					i++;
					running = 0;
					continue;
				}
				if (s >= 0xF0) {  // system common: not used here
					running = 0;
					continue;
				}
				running = s;
			}
		}
		if (i >= n) break;
		if (!running || (d[i] & 0x80)) {
			if (!(d[i] & 0x80)) i++;  // stray data byte
			continue;
		}
		uint8_t type = running & 0xF0;
		size_t len = (type == 0xC0 || type == 0xD0) ? 1 : 2;
		if (i + len > n) break;
		if (len == 2 && (d[i + 1] & 0x80)) {
			i++;
			continue;
		}
		onMessage(running, d[i], len == 2 ? d[i + 1] : (uint8_t)0);
		i += len;
	}
}

}  // namespace blemidi
