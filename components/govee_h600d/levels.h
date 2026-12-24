#pragma once
// Pure channel maths, no ESPHome dependency, so it can be tested on a PC.
// Taken from firmware 1.00.14: led_set_rgb (0x4201d5de), led_set_temperature
// (0x4201d35e) and the R+G+B limit in led_driver_write_channels (0x4201d2a0).
#include <cstdint>

namespace esphome::govee_h600d {

struct Levels {
  uint16_t r{0}, g{0}, b{0}, warm{0}, cold{0};  // 0..1023 each
  bool operator==(const Levels &) const = default;
};

/// r, g, b: 0..255, bri: 1..100
inline Levels levels_rgb(int r, int g, int b, int bri) {
  const int s = bri * 95 / 100 + 5;
  Levels l;
  uint32_t cr = r * s * 1023 / 25500 * 99 / 100;
  uint32_t cg = g * s * 1023 / 25500 * 75 / 100;
  uint32_t cb = b * s * 1023 / 25500 * 88 / 100;
  // Thermal limit: all three colours together never exceed one full channel.
  const uint32_t sum = cr + cg + cb;
  if (sum > 1023) {
    cr = cr * 1023 / sum;
    cg = cg * 1023 / sum;
    cb = cb * 1023 / sum;
  }
  l.r = cr;
  l.g = cg;
  l.b = cb;
  return l;
}

/// kelvin: 2700..6500, bri: 1..100. warm + cold never exceed 1023.
inline Levels levels_white(int kelvin, int bri) {
  if (kelvin < 2700)
    kelvin = 2700;
  if (kelvin > 6500)
    kelvin = 6500;
  Levels l;
  l.warm = (6500 - kelvin) * 1023 / 3800 * bri / 100;
  l.cold = (kelvin - 2700) * 1023 / 3800 * bri / 100;
  return l;
}

}  // namespace esphome::govee_h600d
