#pragma once

#include "config.hpp"
#include <cstddef>
#include <cstdint>

float apply_soft_floor(float val, float floor_val = DUTY_SOFT_FLOOR);
float smooth_adaptive(float prev, float target, float min_alpha = 0.04f,
                      float max_alpha = 0.30f);
float gamma_18(float norm_0_1);
uint8_t float_to_u8_dithered(float val, uint32_t frame, uint32_t salt);

inline uint32_t pack_rgb(uint8_t r, uint8_t g, uint8_t b) {
  return ((uint32_t)(r) << 16) | ((uint32_t)(g) << 8) | (uint32_t)(b);
}

void unpack_rgb(uint32_t color, uint8_t &r, uint8_t &g, uint8_t &b);

uint32_t lerp_rgb_dithered(float r0, float g0, float b0, float r1, float g1,
                           float b1, float t, uint32_t frame, uint32_t salt);

uint32_t sample_history_smooth(const CyclicBuffer<uint32_t, RING_CAPACITY> &ring,
                               float age_pos, uint32_t frame, uint32_t salt);

void rotate_rgb_accent(float r, float g, float b, float mix, float &out_r,
                       float &out_g, float &out_b);