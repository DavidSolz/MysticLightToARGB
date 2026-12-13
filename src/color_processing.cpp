#include "color_processing.hpp"
#include <algorithm>
#include <cmath>

float apply_soft_floor(float val, float floor_val) {
  if (val <= 0.0f) {
    return 0.0f;
  }
  if (val < floor_val) {
    float t = val / floor_val;
    return val * (t * t);
  }
  return val;
}

float smooth_adaptive(float prev, float target, float min_alpha,
                      float max_alpha) {
  float diff = std::fabs(target - prev);
  float t = std::clamp(diff / 16.0f, 0.0f, 1.0f);
  float alpha = min_alpha + t * (max_alpha - min_alpha);
  return prev + alpha * (target - prev);
}

float gamma_18(float norm_0_1) {
  float c = std::clamp(norm_0_1, 0.0f, 1.0f);
  return std::pow(c, 1.8f);
}

uint8_t float_to_u8_dithered(float val, uint32_t frame, uint32_t salt) {
  float clamped = std::clamp(val, 0.0f, 255.0f);
  float floor_v = std::floor(clamped);
  float frac = clamped - floor_v;

  uint32_t phase = ((frame * 5u + salt * 7u) & 0x0Fu);
  float threshold = (static_cast<float>(phase) + 0.5f) / 16.0f;

  int out = static_cast<int>(floor_v) + ((frac > threshold) ? 1 : 0);
  return static_cast<uint8_t>(std::clamp(out, 0, 255));
}

void unpack_rgb(uint32_t color, uint8_t &r, uint8_t &g, uint8_t &b) {
  r = (color >> 16) & 0xFF;
  g = (color >> 8) & 0xFF;
  b = (color >> 0) & 0xFF;
}

uint32_t lerp_rgb_dithered(float r0, float g0, float b0, float r1, float g1,
                           float b1, float t, uint32_t frame, uint32_t salt) {
  t = std::clamp(t, 0.0f, 1.0f);
  float mr = r0 + (r1 - r0) * t;
  float mg = g0 + (g1 - g0) * t;
  float mb = b0 + (b1 - b0) * t;

  return pack_rgb(float_to_u8_dithered(mr, frame, salt + 1u),
                  float_to_u8_dithered(mg, frame, salt + 2u),
                  float_to_u8_dithered(mb, frame, salt + 3u));
}

uint32_t sample_history_smooth(const CyclicBuffer<uint32_t, RING_CAPACITY> &ring,
                               float age_pos, uint32_t frame, uint32_t salt) {
  std::size_t n = ring.size();
  if (n == 0) {
    return 0;
  }
  if (n == 1) {
    return ring[0];
  }

  float max_age = static_cast<float>(n - 1);
  age_pos = std::clamp(age_pos, 0.0f, max_age);

  std::size_t age0 = static_cast<std::size_t>(std::floor(age_pos));
  std::size_t age1 = std::min(age0 + 1, n - 1);
  float frac = age_pos - static_cast<float>(age0);

  std::size_t idx0 = (n - 1) - age0;
  std::size_t idx1 = (n - 1) - age1;

  uint8_t r0, g0, b0, r1, g1, b1;
  unpack_rgb(ring[idx0], r0, g0, b0);
  unpack_rgb(ring[idx1], r1, g1, b1);
  return lerp_rgb_dithered(r0, g0, b0, r1, g1, b1, frac, frame, salt);
}

void rotate_rgb_accent(float r, float g, float b, float mix, float &out_r,
                       float &out_g, float &out_b) {
  float m = std::clamp(mix, 0.0f, 1.0f);
  float rot_r = g;
  float rot_g = b;
  float rot_b = r;

  out_r = r + (rot_r - r) * m;
  out_g = g + (rot_g - g) * m;
  out_b = b + (rot_b - b) * m;
}