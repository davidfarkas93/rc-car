#pragma once
#include <stdint.h>
#ifdef ARDUINO_ARCH_ESP32
#include <esp_ota_ops.h>
#include <esp_task_wdt.h>
#endif

// The stock Arduino core confirms OTA before setup(). Defer it until our
// own bounded health check has exercised PWM, Bluetooth setup and web startup.
#ifdef ARDUINO_ARCH_ESP32
extern "C" bool verifyRollbackLater() { return true; }
#endif
class TrialHealth {
 public:
  bool healthy(uint32_t now, bool servicesReady) {
    if (!servicesReady) { tracking_ = false; return false; }
    if (!tracking_) { start_ = now; tracking_ = true; }
    return uint32_t(now - start_) >= 30000;
  }
 private:
  uint32_t start_ = 0;
  bool tracking_ = false;
};
class OtaRecovery {
 public:
  void begin() {
#ifdef ARDUINO_ARCH_ESP32
    esp_ota_img_states_t state;
    pending_ = esp_ota_get_state_partition(esp_ota_get_running_partition(), &state) == ESP_OK &&
               state == ESP_OTA_IMG_PENDING_VERIFY;
    started_ = millis();
    // Image validation may scan flash: cache it at boot/confirmation, never in
    // the 1 ms motor loop. A pending trial has no manual rollback button.
    rollbackAvailable_ = !pending_ && esp_ota_check_rollback_is_possible();
    // Loop task is not subscribed by default; a frozen loop must reboot during
    // a trial so the rollback-enabled bootloader can select the previous app.
    const esp_err_t watchdog = esp_task_wdt_add(nullptr);
    watchdogReady_ = watchdog == ESP_OK || esp_task_wdt_status(nullptr) == ESP_OK;
#endif
  }
  bool pending() const { return pending_; }
  bool failed() const { return failed_; }
  void tick(uint32_t now, bool servicesReady) {
#ifdef ARDUINO_ARCH_ESP32
    if (watchdogReady_) esp_task_wdt_reset();
    if (!pending_ || failed_) return;
    if (health_.healthy(now, servicesReady && watchdogReady_)) {
      if (esp_ota_mark_app_valid_cancel_rollback() == ESP_OK) {
        pending_ = false;
        rollbackAvailable_ = esp_ota_check_rollback_is_possible();
      }
    } else if (uint32_t(now - started_) >= 120000) {
      // The caller's loop keeps motors inhibited during the entire trial.
      failed_ = true;
      esp_ota_mark_app_invalid_rollback_and_reboot();
    }
#else
    (void)now; (void)servicesReady;
#endif
  }
  bool canRollback() const {
#ifdef ARDUINO_ARCH_ESP32
    return !pending_ && rollbackAvailable_;
#else
    return false;
#endif
  }
  bool selectPrevious() {
#ifdef ARDUINO_ARCH_ESP32
    if (!canRollback()) return false;
    return esp_ota_set_boot_partition(esp_ota_get_next_update_partition(nullptr)) == ESP_OK;
#else
    return false;
#endif
  }
 private:
  TrialHealth health_;
  bool pending_ = false, failed_ = false;
#ifdef ARDUINO_ARCH_ESP32
  bool rollbackAvailable_ = false;
  uint32_t started_ = 0;
  bool watchdogReady_ = false;
#endif
};
