// MIDI transport: one implementation per board family, chosen by a KNOB_TRANSPORT_* build flag.
//   MIDIUSB   Arduino Micro / Leonardo (ATmega32U4) and RP2040, MIDIUSB API
//   ESP32USB  ESP32-S2/S3 native USB, Arduino-ESP32 (pioarduino) USBMIDI
//   BLE       classic ESP32 (no native USB), BLE MIDI + MIDI Library
#pragma once
#include <stdint.h>

namespace transport {

typedef void (*CcHandler)(uint8_t channel, uint8_t cc, uint8_t value);  // channel 1-16

void begin(const char *name, CcHandler onCc);
// True while the host can receive (USB configured / BLE connected).
bool connected();
void sendCC(uint8_t channel, uint8_t cc, uint8_t value);  // channel 1-16
// Read incoming MIDI and call the handler; call often.
void poll();

}  // namespace transport
