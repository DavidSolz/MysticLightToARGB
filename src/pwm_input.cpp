#include "pwm_input.hpp"
#include "config.hpp"
#include "hardware/gpio.h"
#include "hardware/irq.h"
#include "hardware/sync.h"
#include "pico/platform.h"
#include "pico/stdlib.h"
#include <algorithm>

PwmInput in_r = {PIN_R, 0, 0, 0, 0, 0};
PwmInput in_g = {PIN_G, 0, 0, 0, 0, 0};
PwmInput in_b = {PIN_B, 0, 0, 0, 0, 0};

static inline void __not_in_flash_func(process_pwm_pin)(PwmInput &ch,
                                                        uint32_t now,
                                                        uint32_t events) {
  if (events & GPIO_IRQ_EDGE_FALL) {
    if (ch.fall_time != 0) {
      uint32_t dt_period = now - ch.fall_time;
      if (dt_period >= MIN_PULSE_US) {
        ch.period = dt_period;
        ch.valid_samples++;
      }
    }
    ch.fall_time = now;
    ch.last_edge_time = now;
  }

  if (events & GPIO_IRQ_EDGE_RISE) {
    if (ch.fall_time != 0) {
      uint32_t dt_low = now - ch.fall_time;
      if (dt_low < MIN_PULSE_US) {
        dt_low = 0;
      }
      if (ch.period > 0 && dt_low > ch.period) {
        dt_low = ch.period;
      }
      ch.low_duration = dt_low;
      ch.valid_samples++;
    }
    ch.last_edge_time = now;
  }
}

static void __not_in_flash_func(pwm_raw_irq_handler)(void) {
  uint32_t now = time_us_32();
  const uint32_t mask = GPIO_IRQ_EDGE_FALL | GPIO_IRQ_EDGE_RISE;

  PwmInput *channels[3] = {&in_r, &in_g, &in_b};
  for (int i = 0; i < 3; ++i) {
    PwmInput *ch = channels[i];
    uint32_t ev = gpio_get_irq_event_mask(ch->pin) & mask;
    if (ev != 0) {
      gpio_acknowledge_irq(ch->pin, ev);
      process_pwm_pin(*ch, now, ev);
    }
  }
}

void init_pwm_inputs(void) {
  for (uint pin : {PIN_R, PIN_G, PIN_B}) {
    gpio_init(pin);
    gpio_set_dir(pin, GPIO_IN);
    gpio_pull_up(pin);
    gpio_set_irq_enabled(pin, GPIO_IRQ_EDGE_FALL | GPIO_IRQ_EDGE_RISE, true);
  }

  gpio_add_raw_irq_handler(PIN_R, pwm_raw_irq_handler);
  irq_set_enabled(IO_IRQ_BANK0, true);
}

float read_pwm_float(PwmInput &ch) {
  uint32_t now = time_us_32();

  uint32_t irq_state = save_and_disable_interrupts();
  uint32_t last_edge = ch.last_edge_time;
  uint32_t low_dur = ch.low_duration;
  uint32_t period = ch.period;
  uint32_t samples = ch.valid_samples;
  bool pin_high = gpio_get(ch.pin);
  restore_interrupts(irq_state);

  if (last_edge == 0 || (now - last_edge) > PWM_STALE_TIMEOUT_US) {
    return pin_high ? 0.0f : 255.0f;
  }

  if (samples < 2 || period == 0) {
    return pin_high ? 0.0f : 255.0f;
  }

  float duty =
      (static_cast<float>(low_dur) * 255.0f) / static_cast<float>(period);
  return std::clamp(duty, 0.0f, 255.0f);
}