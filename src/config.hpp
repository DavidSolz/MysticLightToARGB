#pragma once

#include "cyclic_buffer.hpp"
#include <cstddef>
#include <cstdint>
#include <vector>


#define PIN_R 2
#define PIN_G 3
#define PIN_B 4

#define MIN_PULSE_US 2
#define PWM_STALE_TIMEOUT_US 5000
#define DUTY_SOFT_FLOOR 2.0f

#define RING_CAPACITY 2

enum class OutputMode { SOLID, GRADIENT };

struct ArgbOutput {
  unsigned pin;
  unsigned sm;
  unsigned numLeds;
  uint8_t maxBrightness;
  OutputMode mode;
  float hueShift;
  CyclicBuffer<uint32_t, RING_CAPACITY> ring;

  ArgbOutput(unsigned p, unsigned s, unsigned leds, uint8_t max_b, OutputMode m,
             float h_shift)
      : pin(p), sm(s), numLeds(leds), maxBrightness(max_b), mode(m),
        hueShift(h_shift) {}
};

extern std::vector<ArgbOutput> outputs;