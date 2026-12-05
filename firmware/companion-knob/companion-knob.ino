// Companion Knob: one Grayhill 61K256 encoder as a USB MIDI surface for Bitfocus Companion.
// Speaks the EN16 surface module's wire protocol (see README.md):
//   knob -> Companion: CC 0 = 64 +/- 1 per step on MIDI ch 1, CC 126 = hello after USB connect
//   Companion -> knob: CC 0 on ch 14/15/16 = red/green/blue 0-127 (on-board RGB LED, applied on blue)
//
// Board: Seeed XIAO RP2040, Arduino core "Raspberry Pi Pico/RP2040" (Earle Philhower),
// Tools > USB Stack: "Adafruit TinyUSB". Libraries: "MIDI Library" (FortySevenEffects),
// "Adafruit NeoPixel".

#include <Adafruit_TinyUSB.h>
#include <MIDI.h>
#include <Adafruit_NeoPixel.h>
#include "knob_logic.h"

// ---------------------------------------------------------------- settings
// USB name: macOS shows the MIDI port under this name. The EN16 module finds the knob by it
// (COMPANION_GRID_MIDI_MATCH must match it, e.g. 'grid|intech|knob').
#define USB_PRODUCT_NAME "Companion Knob"
#define USB_MANUFACTURER "DIY"

// Encoder inputs (through the voltage dividers, see docs/wiring.md). XIAO D0 = GPIO26, D1 = GPIO27.
const uint8_t PIN_A = 26;
const uint8_t PIN_B = 27;

// XIAO RP2040 on-board NeoPixel (set USE_LED 0 to disable)
#define USE_LED 1
const uint8_t PIN_LED_POWER = 11;
const uint8_t PIN_LED_DATA = 12;

const uint8_t INPUT_CHANNEL = 1;  // channel we send on (1-based, module default 1)
const uint8_t RED_CHANNEL = 14;   // green = 15, blue = 16 (module default)
const uint8_t ENCODER_INDEX = 0;  // we are "encoder 0" (control 0/0 in Companion)
const uint8_t CC_HELLO = 126;

const uint32_t TICK_MS = 4;  // how often counts are turned into steps

knob::Settings makeSettings() {
	knob::Settings s;
	s.divisor = 16;          // slow: 1024 / 16 = 64 steps per turn
	s.fastDivisor = 4;       // fast: 256 steps per turn
	s.accelStart = 600;      // counts/s
	s.accelFull = 3000;      // counts/s
	s.maxStepsPerTick = 1;   // at most 1 step per 4 ms = 250 steps/s
	s.maxBacklog = 16;
	s.reverse = false;       // set true if clockwise turns the wrong way
	return s;
}

// ---------------------------------------------------------------- state
Adafruit_USBD_MIDI usbMidi;
MIDI_CREATE_INSTANCE(Adafruit_USBD_MIDI, usbMidi, MIDI);

#if USE_LED
Adafruit_NeoPixel pixel(1, PIN_LED_DATA, NEO_GRB + NEO_KHZ800);
uint8_t ledR = 0, ledG = 0;
#endif

volatile int32_t isrCount = 0;
volatile uint8_t isrState = 0;

knob::Stepper stepper(makeSettings());
uint32_t lastTick = 0;
bool wasMounted = false;

// ---------------------------------------------------------------- encoder
void onEdge() {
	uint8_t now = (digitalRead(PIN_A) << 1) | digitalRead(PIN_B);
	isrCount += knob::quadDelta(isrState, now);
	isrState = now;
}

int32_t takeCounts() {
	noInterrupts();
	int32_t c = isrCount;
	isrCount = 0;
	interrupts();
	return c;
}

// ---------------------------------------------------------------- MIDI in (LED colour)
void onControlChange(byte channel, byte cc, byte value) {
	if (cc != ENCODER_INDEX) return;  // the module sends all 16 LEDs; we only have LED 0
#if USE_LED
	if (channel == RED_CHANNEL) ledR = value;
	else if (channel == RED_CHANNEL + 1) ledG = value;
	else if (channel == RED_CHANNEL + 2) {
		// blue arrives last: apply now (MIDI 0-127 -> 0-255)
		pixel.setPixelColor(0, pixel.Color(ledR * 2, ledG * 2, value * 2));
		pixel.show();
	}
#else
	(void)channel;
	(void)value;
#endif
}

// ---------------------------------------------------------------- setup / loop
void setup() {
	TinyUSBDevice.setManufacturerDescriptor(USB_MANUFACTURER);
	TinyUSBDevice.setProductDescriptor(USB_PRODUCT_NAME);
	usbMidi.setStringDescriptor(USB_PRODUCT_NAME);
	if (!TinyUSBDevice.isInitialized()) TinyUSBDevice.begin(0);

	MIDI.begin(MIDI_CHANNEL_OMNI);
	MIDI.turnThruOff();
	MIDI.setHandleControlChange(onControlChange);

	// re-enumerate so the host sees the names above (the core may have enumerated already)
	if (TinyUSBDevice.mounted()) {
		TinyUSBDevice.detach();
		delay(10);
		TinyUSBDevice.attach();
	}

#if USE_LED
	pinMode(PIN_LED_POWER, OUTPUT);
	digitalWrite(PIN_LED_POWER, HIGH);
	pixel.begin();
	pixel.setPixelColor(0, pixel.Color(0, 0, 40));  // dim blue until Companion sends a colour
	pixel.show();
#endif

	// The 61K has push-pull outputs: no pull-ups needed (the dividers define the level).
	pinMode(PIN_A, INPUT);
	pinMode(PIN_B, INPUT);
	isrState = (digitalRead(PIN_A) << 1) | digitalRead(PIN_B);
	attachInterrupt(digitalPinToInterrupt(PIN_A), onEdge, CHANGE);
	attachInterrupt(digitalPinToInterrupt(PIN_B), onEdge, CHANGE);

	lastTick = millis();
}

void loop() {
	MIDI.read();  // handles incoming LED colours

	bool mounted = TinyUSBDevice.mounted();
	if (mounted && !wasMounted) {
		delay(200);  // let the host open the port
		MIDI.sendControlChange(CC_HELLO, 127, INPUT_CHANNEL);
		stepper.reset();
		takeCounts();
	}
	wasMounted = mounted;

	uint32_t now = millis();
	uint32_t dt = now - lastTick;
	if (dt < TICK_MS) return;
	lastTick = now;

	int32_t steps = stepper.update(takeCounts(), dt);
	if (!mounted) return;
	// one message per step: Companion's rotate actions (e.g. hover & turn) only see ±1
	uint8_t value = knob::relativeValue(steps > 0 ? 1 : -1);
	for (int32_t i = 0; i < (steps < 0 ? -steps : steps); i++) {
		MIDI.sendControlChange(ENCODER_INDEX, value, INPUT_CHANNEL);
	}
}
