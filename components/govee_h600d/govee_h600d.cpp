#include "govee_h600d.h"
#include "esphome/core/log.h"

namespace esphome::govee_h600d {

static const char *const TAG = "govee_h600d";
static constexpr uint32_t BUS_DELAY_US = 2;
// Frame as in led_driver_write_channels (0x4201d2a0): all five channels on,
// 8 mA for the colours, 13 mA for the whites.
static constexpr uint8_t ADDR_ALL = 0xB0, ADDR_STANDBY = 0x80, ENABLE_ALL = 0x1F;
static constexpr uint8_t CURRENT_RGB = 8, CURRENT_WHITE = 13;

void GoveeH600D::setup() {
  // Idle bus = both lines high. Level first, so that no edge looks like a start.
  this->data_->digital_write(true);
  this->clock_->digital_write(true);
  this->data_->setup();
  this->clock_->setup();
  this->data_->digital_write(true);
  this->clock_->digital_write(true);
}

void GoveeH600D::dump_config() {
  ESP_LOGCONFIG(TAG, "Govee H600D light");
  LOG_PIN("  Data Pin: ", this->data_);
  LOG_PIN("  Clock Pin: ", this->clock_);
  ESP_LOGCONFIG(TAG, "  Dimming: %s, %s minimum", this->cie_curve_ ? "CIE 1931" : "gamma_correct",
                this->extend_low_range_ ? "extended" : "original");
}

light::LightTraits GoveeH600D::get_traits() {
  auto t = light::LightTraits();
  t.set_supported_color_modes({light::ColorMode::RGB, light::ColorMode::COLOR_TEMPERATURE});
  t.set_min_mireds(1000000.0f / 6500.0f);
  t.set_max_mireds(1000000.0f / 2700.0f);
  return t;
}

void GoveeH600D::write_state(light::LightState *state) {
  const auto &v = state->current_values;
  const float on = v.get_state() * v.get_brightness();
  Levels l;
  if (on > 0.0f) {
    const auto curve = [&](float x) { return this->cie_curve_ ? cie1931(x) : power(x, this->gamma_); };
    if (v.get_color_mode() == light::ColorMode::COLOR_TEMPERATURE) {
      const float minimum = this->extend_low_range_ ? MIN_DRIVER : MIN_WHITE;
      l = levels_white(1000000.0f / v.get_color_temperature(), dim(curve, on, minimum));
    } else {
      const float minimum = this->extend_low_range_ ? MIN_DRIVER : MIN_COLOUR;
      const float c = v.get_color_brightness();
      l = levels_rgb(v.get_red() * c, v.get_green() * c, v.get_blue() * c, dim(curve, on, minimum),
                     this->cie_curve_ || !is_linear(this->gamma_));
    }
  }
  if (this->sent_ && l == this->last_)
    return;
  this->last_ = l;
  this->sent_ = true;

  const uint16_t ch[5] = {l.b, l.g, l.r, l.warm, l.cold};  // OUT1..OUT5
  uint8_t frame[17] = {ADDR_ALL,    ENABLE_ALL,  CURRENT_RGB,  CURRENT_RGB,
                       CURRENT_RGB, CURRENT_WHITE, CURRENT_WHITE};
  for (int i = 0; i < 5; i++) {
    frame[7 + 2 * i] = ch[i] & 0x1F;
    frame[8 + 2 * i] = ch[i] >> 5;
  }
  this->send_(frame, sizeof(frame));
  if (l == Levels{}) {  // off: sleep, then standby (led_driver_sleep / _standby)
    const uint8_t sleep[2] = {ADDR_ALL, 0x00};
    this->send_(sleep, sizeof(sleep));
    this->send_(&ADDR_STANDBY, 1);
  }
  ESP_LOGV(TAG, "r=%u g=%u b=%u warm=%u cold=%u", l.r, l.g, l.b, l.warm, l.cold);
}

void GoveeH600D::write_byte_(uint8_t value) {
  for (uint8_t mask = 0x80; mask; mask >>= 1) {
    this->data_->digital_write(value & mask);
    delayMicroseconds(BUS_DELAY_US);
    this->clock_->digital_write(true);
    delayMicroseconds(BUS_DELAY_US);
    this->clock_->digital_write(false);
  }
  // ninth clock: the chip acknowledges, we release the line
  this->data_->pin_mode(gpio::FLAG_INPUT);
  delayMicroseconds(BUS_DELAY_US);
  this->clock_->digital_write(true);
  delayMicroseconds(BUS_DELAY_US);
  this->clock_->digital_write(false);
  this->data_->digital_write(false);
  this->data_->pin_mode(gpio::FLAG_OUTPUT);
}

void GoveeH600D::send_(const uint8_t *data, size_t len) {
  // start: data falls while the clock is high
  this->data_->digital_write(false);
  delayMicroseconds(BUS_DELAY_US);
  this->clock_->digital_write(false);
  delayMicroseconds(BUS_DELAY_US);
  for (size_t i = 0; i < len; i++)
    this->write_byte_(data[i]);
  // stop: data (low since the last byte) rises while the clock is high
  delayMicroseconds(BUS_DELAY_US);
  this->clock_->digital_write(true);
  delayMicroseconds(BUS_DELAY_US);
  this->data_->digital_write(true);
  delayMicroseconds(BUS_DELAY_US);
}

}  // namespace esphome::govee_h600d
