#include <Arduino.h>
#include <FastLED.h>
#include <EEPROM.h>
#include <OneButton.h>

#include "types.hpp"
#include "Pattern.hpp"

#define ARRAY_SIZE(A) (sizeof(A) / sizeof((A)[0]))

#define LED_PIN 10        // data pin for LED strip
#define SENSE_PIN 16      // sense pin to detect if strip is connected
#define PATT_PIN 2        // button pin to switch animations
#define TRIG_PIN 3        // button pin for trigger

#define MASK_STARTUP_UPDATE_TIME 20

#define DEBOUNCE_DELAY 10

// globals
// LED stuff
CRGBArray<LED_COUNT> strip;
uint8_t global_brightness = 255;
uint8_t zap_idx = 0;

// state machine
unsigned long pressed_millis = 0;
bool do_startup = true;

uint8_t startup_idx = 0;
bool next_startup_idx = true;

OneButton patt_btn;
OneButton trig_btn;
bool pause = false;

void next_pattern();
void prev_pattern();

typedef void (*pattern_list_t[])(CRGBArray<LED_COUNT> strip, uint8_t startup_idx);
pattern_list_t patterns = { Pattern::patt_solid, Pattern::patt_pulse, Pattern::patt_scroll, Pattern::patt_rainbow };
uint8_t current_pattern_idx = 0;

void long_click_cb() {
  pause = !pause;
}

void setup() {
  patt_btn.setup(PATT_PIN, INPUT_PULLUP, true);
  patt_btn.attachClick(next_pattern);
  patt_btn.attachDoubleClick(prev_pattern);
  patt_btn.attachLongPressStart(long_click_cb);
  patt_btn.setDebounceMs(DEBOUNCE_DELAY);
  patt_btn.setClickMs(150);
  patt_btn.setLongPressIntervalMs(300);

  trig_btn.setup(TRIG_PIN, INPUT_PULLUP, true);
  trig_btn.attachClick(next_pattern);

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
  if (!pause) {
    patterns[current_pattern_idx](strip, startup_idx);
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
      patt_btn.tick();
      trig_btn.tick();
      CRGB currcol = strip[zap_idx];
      strip[zap_idx].setHSV(0,0,255);
      EVERY_N_MILLIS(10) {
          if (zap_idx < LED_COUNT) {
          zap_idx++;
          } else {
          zap_idx = 0;
          }
      }
      FastLED.setBrightness(global_brightness);
    }
  } else{
    patt_btn.tick();
    trig_btn.tick();
    FastLED.clear();
  }

  // show all
  FastLED.show();
  yield();
}

void prev_pattern() {
  // check for underflow
  uint8_t result = (global_brightness << 1) + 1;
  if (result == global_brightness) {
    global_brightness = 0b11;
    current_pattern_idx = (current_pattern_idx - 1) % ARRAY_SIZE(patterns);
    EEPROM.write(0, current_pattern_idx);
    EEPROM.write(1, global_brightness);
  } else {
    global_brightness = (global_brightness << 1) + 1;
    EEPROM.write(1, global_brightness);
  }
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