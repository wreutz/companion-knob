// Companion Knob: one Grayhill 61K256 encoder as a MIDI surface for Bitfocus Companion.
// Speaks the EN16 surface module's wire protocol (README.md):
//   knob -> Companion: CC 0 = 64 +/- 1 per step on MIDI ch 1, CC 126 = hello after connecting
//   Companion -> knob: CC 0 on ch 14/15/16 = red/green/blue 0-127 (LED, applied when blue arrives)
#include <Arduino.h>
#include "config.h"
#include "knob_logic.h"
#include "transport.h"

#ifdef KNOB_NEOPIXEL_PIN
#include <Adafruit_NeoPixel.h>
static Adafruit_NeoPixel pixel(1, KNOB_NEOPIXEL_PIN, NEO_GRB + NEO_KHZ800);
#endif

// ---------------------------------------------------------------- encoder
static volatile int32_t isrCount = 0;
static volatile uint8_t isrState = 0;

static inline uint8_t readAB() {
	return (uint8_t)((digitalRead(KNOB_PIN_A) ? 2 : 0) | (digitalRead(KNOB_PIN_B) ? 1 : 0));
}

#if defined(ESP32)
static void IRAM_ATTR onEdge() {
#else
static void onEdge() {
#endif
	uint8_t now = readAB();
	isrCount += knob::quadDelta(isrState, now);
	isrState = now;
}

static int32_t takeCounts() {
	noInterrupts();
	int32_t c = isrCount;
	isrCount = 0;
	interrupts();
	return c;
}

// ---------------------------------------------------------------- LED
static uint8_t ledR = 0, ledG = 0;

static void showColor(uint8_t r, uint8_t g, uint8_t b) {  // 0-255
#ifdef KNOB_NEOPIXEL_PIN
	pixel.setPixelColor(0, pixel.Color(r, g, b));
	pixel.show();
#endif
#if KNOB_LED_PIN >= 0
	// single-colour LED: brightness of the brightest channel
	uint8_t v = r > g ? (r > b ? r : b) : (g > b ? g : b);
	analogWrite(KNOB_LED_PIN, KNOB_LED_ACTIVE_LOW ? 255 - v : v);
#endif
	(void)r;
	(void)g;
	(void)b;
}

static void onControlChange(uint8_t channel, uint8_t cc, uint8_t value) {
	if (cc != ENCODER_INDEX) return;  // the module sends all 16 LEDs; we only have LED 0
	if (channel == RED_CHANNEL) ledR = value;
	else if (channel == RED_CHANNEL + 1) ledG = value;
	else if (channel == RED_CHANNEL + 2) showColor(ledR * 2, ledG * 2, value * 2);  // blue last
}

// ---------------------------------------------------------------- setup / loop
static knob::Stepper stepper(knobSettings());
static uint32_t lastTick = 0;
static bool wasConnected = false;

void setup() {
#ifdef KNOB_NEOPIXEL_PIN
#ifdef KNOB_NEOPIXEL_POWER
	pinMode(KNOB_NEOPIXEL_POWER, OUTPUT);
	digitalWrite(KNOB_NEOPIXEL_POWER, HIGH);
#endif
	pixel.begin();
#endif
#if KNOB_LED_PIN >= 0
	pinMode(KNOB_LED_PIN, OUTPUT);
#endif
	showColor(0, 0, 40);  // dim until Companion sends a colour

	transport::begin(KNOB_NAME, onControlChange);

	// The 61K has push-pull outputs: no pull-ups (dividers or direct wiring define the level).
	pinMode(KNOB_PIN_A, INPUT);
	pinMode(KNOB_PIN_B, INPUT);
	isrState = readAB();
	attachInterrupt(digitalPinToInterrupt(KNOB_PIN_A), onEdge, CHANGE);
	attachInterrupt(digitalPinToInterrupt(KNOB_PIN_B), onEdge, CHANGE);

	lastTick = millis();
}

void loop() {
	transport::poll();

	bool connected = transport::connected();
	if (connected && !wasConnected) {
		delay(200);  // let the host open the port
		transport::sendCC(INPUT_CHANNEL, CC_HELLO, 127);
		stepper.reset();
		takeCounts();
	}
	wasConnected = connected;

	uint32_t now = millis();
	uint32_t dt = now - lastTick;
	if (dt < TICK_MS) return;
	lastTick = now;

	int32_t steps = stepper.update(takeCounts(), dt);
	if (!connected || steps == 0) return;
	// one message per step: Companion's rotate actions (e.g. hover & turn) only see +/-1
	uint8_t value = knob::relativeValue(steps > 0 ? 1 : -1);
	for (int32_t i = 0; i < (steps < 0 ? -steps : steps); i++) {
		transport::sendCC(INPUT_CHANNEL, ENCODER_INDEX, value);
	}
}
