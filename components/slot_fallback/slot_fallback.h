#pragma once
#include "esphome/core/component.h"
#include "esphome/core/preferences.h"

namespace esphome::slot_fallback {

class SlotFallback : public Component {
 public:
  void check();          // runs before any component is set up
  void setup() override;

 protected:
  void store_(uint32_t crashes);
  ESPPreferenceObject pref_;
};

}  // namespace esphome::slot_fallback
