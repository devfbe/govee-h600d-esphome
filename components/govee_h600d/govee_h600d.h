#pragma once
#include <algorithm>
#include <cmath>
#include "esphome/components/light/light_output.h"
#include "esphome/core/component.h"
#include "esphome/core/hal.h"
#include "levels.h"

namespace esphome::govee_h600d {

class GoveeH600D : public light::LightOutput, public Component {
 public:
  void set_data_pin(GPIOPin *p) { this->data_ = p; }
  void set_clock_pin(GPIOPin *p) { this->clock_ = p; }
  void setup() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::HARDWARE; }
  light::LightTraits get_traits() override;
  void write_state(light::LightState *state) override;

 protected:
  void send_(const uint8_t *data, size_t len);
  void write_byte_(uint8_t value);
  GPIOPin *data_{nullptr};
  GPIOPin *clock_{nullptr};
  Levels last_{};
  bool sent_{false};
};

}  // namespace esphome::govee_h600d
