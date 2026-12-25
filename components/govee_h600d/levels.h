#pragma once
// Pure channel maths, no ESPHome dependency, so it can be tested on a PC.
// Taken from firmware 1.00.14: led_set_rgb (0x4201d5de), led_set_temperature (0x4201d35e) and the
// R+G+B limit in led_driver_write_channels (0x4201d2a0). Govee dims linearly, down to MIN_COLOUR and
// MIN_WHITE. "drive" is the output of dim(), above 0 to 1.
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace esphome::govee_h600d {

struct Levels {
  uint16_t r{0}, g{0}, b{0}, warm{0}, cold{0};  // 0..1023 each
  bool operator==(const Levels &) const = default;
};

static constexpr float MIN_COLOUR = 0.05f, MIN_WHITE = 0.01f;  // Govee's lowest brightness
static constexpr float MIN_DRIVER = 1.0f / 1023;               // lowest step of the LED driver

/// CIE 1931 lightness, brightness and result 0..1
inline float cie1931(float bri) {
  const float l = std::clamp(bri, 0.0f, 1.0f) * 100.0f;
  return l <= 8.0f ? l / 903.3f : std::pow((l + 16.0f) / 116.0f, 3.0f);
}

/// True for 1, for 0 like ESPHome, and for anything else that gives no rising curve.
inline bool is_linear(float gamma) { return !(gamma >= 0.1f) || gamma == 1.0f; }

/// Gamma curve, brightness and result 0..1
inline float power(float bri, float gamma) { return is_linear(gamma) ? bri : std::pow(bri, gamma); }

/// Fits any rising curve between the minimum at 1 % brightness and full drive at 100 %.
template<typename Curve> float dim(Curve curve, float bri, float minimum) {
  const float low = curve(0.01f);
  return minimum + (1.0f - minimum) * std::max(curve(bri) - low, 0.0f) / (1.0f - low);
}

/// r, g, b: 0..1. even: a mix that reaches the sum limit dims over the whole range. Govee keeps it at full
/// brightness until it is dimmed below the limit.
inline Levels levels_rgb(float r, float g, float b, float drive, bool even) {
  r *= 1023 * 0.99f;
  g *= 1023 * 0.75f;
  b *= 1023 * 0.88f;
  const float top = std::max({r, g, b});
  if (top <= 0.0f)
    return {};
  // Thermal limit: all three colours together never exceed one full channel (1022 leaves room for rounding).
  const float limit = std::min(1.0f, 1022.0f / ((r + g + b) * (even ? 1.0f : drive)));
  // At the bottom end the strongest colour stays at 1. Mixes shift hue there: the driver has no finer steps.
  const float scale = std::max(limit * drive, 1.0f / top);
  Levels l;
  l.r = std::lround(r * scale);
  l.g = std::lround(g * scale);
  l.b = std::lround(b * scale);
  return l;
}

/// kelvin: 2700..6500. warm + cold is 1..1023.
inline Levels levels_white(float kelvin, float drive) {
  const long total = std::max(std::lround(1023 * drive), 1L);
  Levels l;
  l.cold = std::lround(total * (std::clamp(kelvin, 2700.0f, 6500.0f) - 2700.0f) / 3800.0f);
  l.warm = total - l.cold;
  return l;
}

}  // namespace esphome::govee_h600d
