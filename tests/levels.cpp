// Reads "mode a b c brightness" lines, prints the five channel values.
#include <cstdio>
#include "../components/govee_h600d/levels.h"
using namespace esphome::govee_h600d;
int main() {
  char mode;
  int a, b, c, bri;
  while (scanf(" %c %d %d %d %d", &mode, &a, &b, &c, &bri) == 5) {
    const Levels l = mode == 'c' ? levels_rgb(a, b, c, bri) : levels_white(a, bri);
    printf("%u,%u,%u,%u,%u\n", l.b, l.g, l.r, l.warm, l.cold);
  }
}
