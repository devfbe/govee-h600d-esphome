#include "slot_fallback.h"
#include "esphome/core/log.h"
#include <esp_ota_ops.h>
#include <esp_system.h>

namespace esphome::slot_fallback {

static const char *const TAG = "slot_fallback";
static const uint32_t MAX_CRASHES = 5;  // safe_mode acts at 10
static const uint32_t GOOD_AFTER_MS = 5 * 60 * 1000;

static bool crashed() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON:  // switched at the wall
    case ESP_RST_SW:       // orderly restart, OTA
    case ESP_RST_DEEPSLEEP:
    case ESP_RST_EXT:
    case ESP_RST_USB:
    case ESP_RST_JTAG:
      return false;
    default:
      return true;
  }
}

void SlotFallback::store_(uint32_t crashes) {
  this->pref_.save(&crashes);
  global_preferences->sync();
}

void SlotFallback::check() {
  this->pref_ = global_preferences->make_preference<uint32_t>(0x5F4B1C01, true);
  uint32_t crashes = 0;
  if (!this->pref_.load(&crashes))
    crashes = 0;
  if (!crashed())
    return;
  crashes++;
  ESP_LOGW(TAG, "Crash %" PRIu32 " of %" PRIu32, crashes, MAX_CRASHES);
  if (crashes < MAX_CRASHES) {
    this->store_(crashes);
    return;
  }
  this->store_(0);
  // Checks the whole image first and leaves the boot slot alone if it is not valid.
  esp_err_t err = esp_ota_set_boot_partition(esp_ota_get_next_update_partition(nullptr));
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "No valid firmware in the other slot: %s", esp_err_to_name(err));
    return;
  }
  // Acts on the slot just selected: Govee's firmware never confirms itself, so a
  // bootloader with rollback would otherwise return here at its next restart.
  esp_ota_mark_app_valid_cancel_rollback();
  ESP_LOGW(TAG, "Starting the firmware in the other slot");
  esp_restart();
}

void SlotFallback::setup() {
  this->set_timeout(GOOD_AFTER_MS, [this]() {
    uint32_t crashes = 0;
    if (this->pref_.load(&crashes) && crashes != 0)
      this->store_(0);
  });
}

}  // namespace esphome::slot_fallback
