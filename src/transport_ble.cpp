// Classic ESP32 (ESP32-WROOM-32 boards: no native USB, their USB port is only a serial bridge):
// BLE MIDI, implemented on Arduino-ESP32's BLE library (4.x API). Pair it on the Mac in
// Audio MIDI Setup -> MIDI Studio -> Bluetooth (BLE MIDI configuration) -> Connect.
#ifdef KNOB_TRANSPORT_BLE
#include <Arduino.h>
#include <BLE.h>
#include "blemidi.h"
#include "transport.h"

namespace transport {

static CcHandler handler = nullptr;
static BLECharacteristic midiChr;
static blemidi::Writer writer(20);
static volatile size_t payloadMax = 20;  // ATT MTU - 3, updated on connect
static volatile bool linkUp = false;

// Incoming messages arrive on the BLE task; hand them to loop() through a queue.
static QueueHandle_t rxQueue = nullptr;
struct RxMsg {
	uint8_t status, d1, d2;
};

static void flush() {
	if (writer.empty()) return;
	if (midiChr.getSubscribedCount() > 0) midiChr.notify(writer.data(), writer.size());
	writer.clear();
}

void begin(const char *name, CcHandler h) {
	handler = h;
	rxQueue = xQueueCreate(64, sizeof(RxMsg));

	if (!BLE.begin(name)) return;
	BLEServer server = BLE.createServer();
	server.onConnect([](BLEServer, const BLEConnInfo &conn) {
		linkUp = true;
		uint16_t mtu = conn.getMTU();
		payloadMax = mtu > 23 ? mtu - 3 : 20;
	});
	server.onDisconnect([](BLEServer, const BLEConnInfo &, uint8_t) {
		linkUp = false;
		BLE.startAdvertising();
	});

	BLEService svc = server.createService(BLEUUID(blemidi::SERVICE_UUID));
	midiChr = svc.createCharacteristic(BLEUUID(blemidi::CHARACTERISTIC_UUID),
	                                   BLEProperty::Read | BLEProperty::WriteNR | BLEProperty::Notify,
	                                   BLEPermission::ReadWriteOpen);
	midiChr.setValue((const uint8_t *)"", 0);  // spec: reads return no payload
	midiChr.onWrite([](BLECharacteristic &chr, const BLEConnInfo &) {
		size_t len = 0;
		const uint8_t *data = chr.getValue(&len);
		blemidi::parse(data, len, [](uint8_t s, uint8_t d1, uint8_t d2) {
			RxMsg m = {s, d1, d2};
			xQueueSend(rxQueue, &m, 0);
		});
	});
	server.start();

	BLEAdvertising adv = BLE.getAdvertising();
	adv.addServiceUUID(BLEUUID(blemidi::SERVICE_UUID));
	adv.start();
}

// "Connected" once the Mac subscribed to notifications (it does right after connecting).
bool connected() { return linkUp && midiChr.getSubscribedCount() > 0; }

void sendCC(uint8_t channel, uint8_t cc, uint8_t value) {
	uint16_t ts = (uint16_t)(millis() & 0x1FFF);
	uint8_t status = (uint8_t)(0xB0 | ((channel - 1) & 0x0F));
	if (writer.size() == 0) writer = blemidi::Writer(payloadMax);
	if (!writer.add(ts, status, cc, value)) {
		flush();
		writer = blemidi::Writer(payloadMax);
		writer.add(ts, status, cc, value);
	}
}

void poll() {
	flush();  // one notification per loop with everything sent since the last one
	RxMsg m;
	while (rxQueue && xQueueReceive(rxQueue, &m, 0) == pdTRUE) {
		if ((m.status & 0xF0) == 0xB0 && handler) handler((m.status & 0x0F) + 1, m.d1, m.d2);
	}
}

}  // namespace transport
#endif
