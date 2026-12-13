#include "color_processing.hpp"
#include "config.hpp"
#include "hardware/pio.h"
#include "pico/stdlib.h"
#include "pwm_input.hpp"
#include "ws2812.pio.h"
#include <cstddef>
#include <cstdint>
#include <vector>

std::vector<ArgbOutput> outputs = {
    ArgbOutput(15, 0, 120, 100, OutputMode::SOLID, 0.5f),
};

int main() {
  PIO pio = pio0;
  uint offset = pio_add_program(pio, &ws2812_program);
  for (auto &out : outputs) {
    ws2812_program_init(pio, out.sm, offset, out.pin, 800000, false);
  }

  init_pwm_inputs();

  float sr = 0.0f, sg = 0.0f, sb = 0.0f;
  uint32_t frame = 0;

  while (true) {
    frame++;

    float r_in =
        gamma_18(apply_soft_floor(read_pwm_float(in_r)) / 255.0f) * 255.0f;
    float g_in =
        gamma_18(apply_soft_floor(read_pwm_float(in_g)) / 255.0f) * 255.0f;
    float b_in =
        gamma_18(apply_soft_floor(read_pwm_float(in_b)) / 255.0f) * 255.0f;

    sr = smooth_adaptive(sr, r_in, 0.04f, 0.30f);
    sg = smooth_adaptive(sg, g_in, 0.04f, 0.30f);
    sb = smooth_adaptive(sb, b_in, 0.04f, 0.30f);

    for (auto &out : outputs) {
      float scale = static_cast<float>(out.maxBrightness) / 255.0f;
      float r0 = sr * scale;
      float g0 = sg * scale;
      float b0 = sb * scale;

      uint32_t c0 = pack_rgb(float_to_u8_dithered(r0, frame, 11u),
                             float_to_u8_dithered(g0, frame, 23u),
                             float_to_u8_dithered(b0, frame, 37u));

      out.ring.push(c0);

      if (out.mode == OutputMode::SOLID) {
        for (uint i = 0; i < out.numLeds; ++i) {
          pio_sm_put_blocking(pio, out.sm, c0 << 8u);
        }
      } else {
        float r1 = 0.0f, g1 = 0.0f, b1 = 0.0f;
        rotate_rgb_accent(r0, g0, b0, out.hueShift, r1, g1, b1);

        std::size_t ring_count = out.ring.size();
        float age_span =
            (ring_count > 1) ? static_cast<float>(ring_count - 1) : 0.0f;

        for (uint i = 0; i < out.numLeds; ++i) {
          float led_norm = (out.numLeds > 1)
                               ? (static_cast<float>(i) /
                                  static_cast<float>(out.numLeds - 1))
                               : 0.0f;

          uint32_t hist_px =
              sample_history_smooth(out.ring, led_norm * age_span, frame, i);
          uint8_t hr, hg, hb;
          unpack_rgb(hist_px, hr, hg, hb);

          uint32_t px = lerp_rgb_dithered(hr, hg, hb, r1, g1, b1, led_norm,
                                          frame, i * 13u);
          pio_sm_put_blocking(pio, out.sm, px << 8u);
        }
      }
    }

    sleep_ms(2);
  }

  return 0;
}