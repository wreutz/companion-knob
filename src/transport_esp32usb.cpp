// ESP32-S2/S3 native USB (TinyUSB in OTG mode): Arduino-ESP32 USBMIDI class.
#ifdef KNOB_TRANSPORT_ESP32USB
#include <Arduino.h>
#include <USB.h>
#include <USBMIDI.h>
#include "config.h"
#include "transport.h"

#if !defined(ARDUINO_USB_MODE) || ARDUINO_USB_MODE != 0
#error "USB MIDI needs ARDUINO_USB_MODE=0 (USB-OTG / TinyUSB), see platformio.ini"
#endif
#if !CONFIG_TINYUSB_MIDI_ENABLED
#error "This Arduino-ESP32 build has no TinyUSB MIDI support"
#endif

static USBMIDI midi(KNOB_NAME);

namespace transport {

static CcHandler handler = nullptr;

void begin(const char *name, CcHandler h) {
	handler = h;
	USB.productName(name);
	USB.manufacturerName("DIY");
	midi.begin();
	USB.begin();
}

bool connected() { return (bool)USB; }

void sendCC(uint8_t channel, uint8_t cc, uint8_t value) { midi.controlChange(cc, value, channel); }

void poll() {
	midiEventPacket_t p;
	while (midi.readPacket(&p)) {
		if ((p.header & 0x0F) == 0x0B && handler) handler((p.byte1 & 0x0F) + 1, p.byte2, p.byte3);
	}
}

}  // namespace transport
#endif
