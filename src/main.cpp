#include <Arduino.h>
#include <FastLED.h>
#include <EEPROM.h>

#define ARRAY_SIZE(A) (sizeof(A) / sizeof((A)[0]))

#define LED_PIN 10        // data pin for LED strip
#define SENSE_PIN 16      // sense pin to detect if strip is connected
#define PATT_PIN 2        // button pin to switch animations

#define LED_COUNT 18      // how many LEDs on strip
#define PRIMARY_HUE 224
#define WAVE_MAX 255
#define WAVE_MIN 8

#define SCROLL_UPDATE_TIME 9
#define RAINBOW_UPDATE_TIME 10
#define MASK_STARTUP_UPDATE_TIME 20

#define DEBOUNCE_DELAY 10

// globals
// LED stuff
uint8_t wave_offset = 255;
CRGBArray<LED_COUNT> strip;
uint8_t rainbow_hue = 0;
uint8_t global_brightness = 255;
uint8_t mask_brightness = 0;
uint8_t visor_brightness = 0;

uint8_t startup_idx = 0;
bool next_startup_idx = true;

uint8_t mask_idx = 0;
bool next_mask_idx = true;

// state machine
unsigned long pressed_millis = 0;
bool do_startup = true;
bool do_mask_startup = true;
uint8_t pulse_idx = 0;

// debounce
bool pressed = false;
bool acted_patt = false;

void next_pattern();
void patt_solid();
void patt_pulse();
void patt_scroll();
void patt_rainbow();

typedef void (*pattern_list_t[])();
pattern_list_t patterns = {patt_solid, patt_pulse, patt_scroll, patt_rainbow};
uint8_t current_pattern_idx = 0;

void poll_button() {
  // debounce tomfoolery
  bool any_button_pressed = digitalRead(PATT_PIN) == LOW;
  if (any_button_pressed && !pressed) {
    pressed = true;
    pressed_millis = millis();
  }

  // switch anim
  if (pressed) {
    // logic
    if (millis() - pressed_millis > DEBOUNCE_DELAY) {
      if (digitalRead(PATT_PIN) == LOW && !acted_patt) {
        next_pattern();
        acted_patt = true;
        // EEPROM.write(0, current_pattern_idx);
        // EEPROM.commit();
      } else if (digitalRead(PATT_PIN) == HIGH && acted_patt) {
        pressed = false;
        acted_patt = false;
      }
    }
  }
}

void setup() {
  pinMode(PATT_PIN, INPUT_PULLUP);
  CFastLED::addLeds<NEOPIXEL, LED_PIN>(strip, LED_COUNT);

  EEPROM.begin(); // read last chosen animation
  current_pattern_idx = EEPROM.read(0);
  global_brightness = EEPROM.read(1);

  if (current_pattern_idx > ARRAY_SIZE(patterns)) {
    current_pattern_idx = 0;
    EEPROM.write(0, current_pattern_idx);
  }

  FastLED.setBrightness(global_brightness);
  FastLED.clear();
  FastLED.show(); // turn off all LEDs ASAP
}

void loop() {
  patterns[current_pattern_idx]();
  // update visor
  if (do_startup) {
    // FastLED.clear();
    EVERY_N_MILLIS(MASK_STARTUP_UPDATE_TIME) next_startup_idx = true;
    if (do_startup && next_startup_idx) {
      if (startup_idx < LED_COUNT) {
        startup_idx++;
      } else {
        do_startup = false;
      }
      next_startup_idx = false;
    }
  }
  if (!do_startup) {
    poll_button();
    FastLED.setBrightness(global_brightness);
  }
  // update mask

  // show all
  FastLED.show();
  yield();
}

void next_pattern() {
  // check for underflow
  uint8_t result = global_brightness >> 1;
  if (result > 1) {
    global_brightness = global_brightness >> 1;
    EEPROM.write(1, global_brightness);
  } else {
    global_brightness = 255;
    current_pattern_idx = (current_pattern_idx + 1) % ARRAY_SIZE(patterns);
    EEPROM.write(0, current_pattern_idx);
    EEPROM.write(1, global_brightness);
  }
}

void patt_solid() {
  fill_solid(strip, startup_idx, CHSV(PRIMARY_HUE, 255, 255));
}

void patt_pulse() {
  strip[pulse_idx].setHSV(PRIMARY_HUE, 255, 255);
  EVERY_N_MILLIS(20) {
    if (pulse_idx < LED_COUNT) {
      pulse_idx++;
    } else {
      pulse_idx = 0;
    }
  }
  EVERY_N_MILLIS(1) strip.fadeToBlackBy(8);
}

void patt_scroll() {
  for (int i = 0; i < startup_idx; i++) {
    strip[i] = hsv2rgb_spectrum(CHSV(
        PRIMARY_HUE, 255,
        map(cubicwave8(50 * i + wave_offset), 0, 255, WAVE_MIN, WAVE_MAX)));
  }
  EVERY_N_MILLIS(SCROLL_UPDATE_TIME) wave_offset--;
}

void patt_rainbow() {
  EVERY_N_MILLIS(RAINBOW_UPDATE_TIME) rainbow_hue--;
  fl::fill_rainbow_circular(strip, startup_idx, rainbow_hue, false);
}