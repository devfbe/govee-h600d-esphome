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
  // Dimming options, may change at run time
  void set_cie_curve(bool on) {
    this->cie_curve_ = on;
    this->refresh_();
  }
  void set_extend_low_range(bool on) {
    this->extend_low_range_ = on;
    this->refresh_();
  }
  void set_gamma(float gamma) {
    this->gamma_ = gamma;
    this->refresh_();
  }
  void setup() override;
  void dump_config() override;
  float get_setup_priority() const override { return setup_priority::HARDWARE; }
  light::LightTraits get_traits() override;
  void setup_state(light::LightState *state) override { this->state_ = state; }
  void write_state(light::LightState *state) override;

 protected:
  void refresh_() {
    if (this->state_ != nullptr)
      this->write_state(this->state_);
  }
  void send_(const uint8_t *data, size_t len);
  void write_byte_(uint8_t value);
  GPIOPin *data_{nullptr};
  GPIOPin *clock_{nullptr};
  light::LightState *state_{nullptr};
  Levels last_{};
  bool sent_{false};
  bool cie_curve_{false};
  bool extend_low_range_{false};
  float gamma_{1.0f};
};

}  // namespace esphome::govee_h600d
