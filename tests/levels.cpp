// Reads "mode a b c brightness blue green red warm cold" lines, recorded from firmware 1.00.14.
#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include "../components/govee_h600d/levels.h"
using namespace esphome::govee_h600d;

static float linear(float x) { return power(x, 1.0f); }  // gamma_correct: 1.0
static int total(const Levels &l) { return l.r + l.g + l.b + l.warm + l.cold; }
static int distance(const Levels &a, const Levels &b) {
  return std::max({abs(a.r - b.r), abs(a.g - b.g), abs(a.b - b.b), abs(a.warm - b.warm), abs(a.cold - b.cold)});
}

int main() {
  char mode;
  int a, b, c, bri, n = 0, worst = 0;
  Levels govee;
  while (scanf(" %c %d %d %d %d %hu %hu %hu %hu %hu", &mode, &a, &b, &c, &bri, &govee.b, &govee.g, &govee.r,
               &govee.warm, &govee.cold) == 10) {
    const bool color = mode == 'c';
    const auto at = [&](float drive, bool even) {
      return color ? levels_rgb(a / 255.0f, b / 255.0f, c / 255.0f, drive, even) : levels_white(a, drive);
    };
    const float original = color ? MIN_COLOUR : MIN_WHITE;
    // The defaults are Govee's own dimming; Govee truncates to whole percent.
    worst = std::max(worst, distance(at(dim(linear, bri / 100.0f, original), false), govee));
    assert(worst <= 6);
    assert(bri != 100 || distance(at(1.0f, false), govee) <= 3);
    n++;
    const bool black = color && a + b + c == 0;
    for (const auto curve : {cie1931, linear}) {
      for (const bool even : {false, true}) {
        for (const float minimum : {original, MIN_DRIVER}) {
          int last = black ? 0 : 1;
          for (int i = 1; i <= 1000; i++) {
            const int t = total(at(dim(curve, i / 1000.0f, minimum), even));
            assert(t >= last - 1 && t <= 1023);  // rises (give or take rounding), never above the limit
            assert(black || t > 0);              // never dark
            last = t;
          }
        }
        // 1 % is the lowest step the driver has: 1 for each colour that is lit
        assert(total(at(dim(curve, 0.01f, MIN_DRIVER), even)) <= 3);
      }
    }
  }
  assert(n == 599);
  // gamma_correct: 0 means no gamma in ESPHome; bad values must not get past the limits either
  for (const float gamma : {0.0f, -1.0f, NAN, 0.1f, 2.2f, 100.0f, INFINITY}) {
    for (int i = 1; i <= 1000; i++) {
      const float drive = dim([&](float x) { return power(x, gamma); }, i / 1000.0f, MIN_COLOUR);
      assert(drive >= MIN_COLOUR && drive <= 1.0f);
      assert(gamma > 0 || drive == dim(linear, i / 1000.0f, MIN_COLOUR));
    }
  }
  // only Govee's linear dimming keeps a mix at full brightness over the top of the range
  for (const float gamma : {0.5f, 1.1f, 2.2f, 3.0f}) {
    const auto white = [&](float bri) {
      return total(levels_rgb(1, 1, 1, dim([&](float x) { return power(x, gamma); }, bri, MIN_COLOUR), !is_linear(gamma)));
    };
    assert(white(0.9f) < white(1.0f));
  }
  assert(is_linear(1.0f) && is_linear(0.0f) && is_linear(-1.0f) && is_linear(NAN));
  // a neutral mix keeps all three colours down to the lowest step
  const Levels low = levels_rgb(1, 1, 1, MIN_DRIVER, false);
  assert(low.r == 1 && low.g == 1 && low.b == 1);

  printf("OK: %d settings, defaults at most %d / 1023 away from the original\n\n        white, 2700 K                   red\n", n, worst);
  printf("        original min   extended        original min   extended\n        cie  linear    cie  linear     cie  linear    cie  linear\n");
  for (int p : {1, 2, 3, 5, 10, 20, 30, 50, 75, 100}) {
    printf("%3d %%", p);
    for (const float m : {MIN_WHITE, MIN_DRIVER})
      printf("  %5d %6d  ", total(levels_white(2700, dim(cie1931, p / 100.0f, m))), total(levels_white(2700, dim(linear, p / 100.0f, m))));
    for (const float m : {MIN_COLOUR, MIN_DRIVER})
      printf("  %5d %6d  ", total(levels_rgb(1, 0, 0, dim(cie1931, p / 100.0f, m), true)), total(levels_rgb(1, 0, 0, dim(linear, p / 100.0f, m), false)));
    puts("");
  }
}
