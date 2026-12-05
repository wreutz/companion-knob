// USB MIDI through the MIDIUSB API:
//   Arduino Micro / Leonardo (ATmega32U4): arduino-libraries/MIDIUSB. The USB product name comes
//     from board_build.usb_product in platformio.ini.
//   RP2040 / RP2350 (arduino-pico core >= 4): the core's built-in MIDIUSB library on its own USB
//     stack (no Adafruit TinyUSB needed). Names are set here.
#ifdef KNOB_TRANSPORT_MIDIUSB
#include <Arduino.h>
#include <MIDIUSB.h>
#include "transport.h"

#ifdef ARDUINO_ARCH_RP2040
#include <USB.h>
#endif

namespace transport {

static CcHandler handler = nullptr;

void begin(const char *name, CcHandler onCc) {
	handler = onCc;
#ifdef ARDUINO_ARCH_RP2040
	USB.setManufacturer("DIY");
	USB.setProduct(name);
	MidiUSB.setName(name);  // MIDI interface name
	MidiUSB.begin();        // adds the MIDI interface and re-enumerates
	// the cable (port) name can only be set once running; reconnect to publish it
	MidiUSB.setCableName(1, name);
	USB.disconnect();
	USB.connect();
#else
	(void)name;
#endif
}

bool connected() {
#ifdef ARDUINO_ARCH_RP2040
	return MidiUSB.connected();
#else
	return USBDevice.configured();
#endif
}

void sendCC(uint8_t channel, uint8_t cc, uint8_t value) {
	midiEventPacket_t p = {0x0B, (uint8_t)(0xB0 | ((channel - 1) & 0x0F)), (uint8_t)(cc & 0x7F), (uint8_t)(value & 0x7F)};
	MidiUSB.sendMIDI(p);
	MidiUSB.flush();
}

void poll() {
	for (;;) {
		midiEventPacket_t rx = MidiUSB.read();
		if (rx.header == 0) return;
		if ((rx.header & 0x0F) == 0x0B && handler) handler((rx.byte1 & 0x0F) + 1, rx.byte2, rx.byte3);
	}
}

}  // namespace transport
#endif
