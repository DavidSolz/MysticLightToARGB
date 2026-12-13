#pragma once

#include <cstdint>

struct PwmInput {
  unsigned pin;
  volatile uint32_t fall_time;
  volatile uint32_t low_duration;
  volatile uint32_t period;
  volatile uint32_t last_edge_time;
  volatile uint32_t valid_samples;
};

extern PwmInput in_r;
extern PwmInput in_g;
extern PwmInput in_b;

void init_pwm_inputs(void);
float read_pwm_float(PwmInput &ch);