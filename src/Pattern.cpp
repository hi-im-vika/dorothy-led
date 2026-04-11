#include "Pattern.hpp"

namespace {
    constexpr uint8_t scroll_update_time = 9;
    constexpr uint8_t rainbow_update_time = 10;
    constexpr uint8_t wave_max = 255;
    constexpr uint8_t wave_min = 8;

    uint8_t rainbow_hue = 0;
    uint8_t wave_offset = 255;
    uint8_t pulse_idx = 0;
}

namespace Pattern {
    void patt_solid(CRGBArray<LED_COUNT> strip, uint8_t startup_idx) {
        fill_solid(strip, startup_idx, CHSV(PRIMARY_HUE, 255, 255));
    }

    void patt_pulse(CRGBArray<LED_COUNT> strip, uint8_t startup_idx) {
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

    void patt_scroll(CRGBArray<LED_COUNT> strip, uint8_t startup_idx) {
        for (int i = 0; i < startup_idx; i++) {
            strip[i] = hsv2rgb_spectrum(CHSV(
                PRIMARY_HUE, 255,
                map(cubicwave8(50 * i + wave_offset), 0, 255, wave_min, wave_max)));
        }
        EVERY_N_MILLIS(scroll_update_time) wave_offset--;
    }

    void patt_rainbow(CRGBArray<LED_COUNT> strip, uint8_t startup_idx) {
        EVERY_N_MILLIS(rainbow_update_time) rainbow_hue--;
        fl::fill_rainbow_circular(strip, startup_idx, rainbow_hue, false);
    }
}