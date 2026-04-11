#pragma once

#include <FastLED.h>

#include "types.hpp"

namespace Pattern {
    void patt_solid(CRGBArray<LED_COUNT> strip, uint8_t startup_idx);
    void patt_pulse(CRGBArray<LED_COUNT> strip, uint8_t startup_idx);
    void patt_scroll(CRGBArray<LED_COUNT> strip, uint8_t startup_idx);
    void patt_rainbow(CRGBArray<LED_COUNT> strip, uint8_t startup_idx);
}