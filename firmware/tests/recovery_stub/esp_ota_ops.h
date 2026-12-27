#pragma once
using esp_err_t = int;
constexpr esp_err_t ESP_OK = 0;
struct esp_partition_t {};
enum esp_ota_img_states_t { ESP_OTA_IMG_PENDING_VERIFY, ESP_OTA_IMG_VALID };
inline esp_ota_img_states_t otaState = ESP_OTA_IMG_PENDING_VERIFY;
inline unsigned confirmed = 0, rejected = 0, selected = 0;
inline bool rollbackPossible = true;
inline unsigned imageChecks = 0;
inline const esp_partition_t* esp_ota_get_running_partition() { static esp_partition_t partition; return &partition; }
inline const esp_partition_t* esp_ota_get_next_update_partition(const esp_partition_t*) { return esp_ota_get_running_partition(); }
inline esp_err_t esp_ota_get_state_partition(const esp_partition_t*, esp_ota_img_states_t* state) { *state = otaState; return ESP_OK; }
inline esp_err_t esp_ota_mark_app_valid_cancel_rollback() { ++confirmed; otaState = ESP_OTA_IMG_VALID; return ESP_OK; }
inline esp_err_t esp_ota_mark_app_invalid_rollback_and_reboot() { ++rejected; return ESP_OK; }
inline bool esp_ota_check_rollback_is_possible() { ++imageChecks; return rollbackPossible; }
inline esp_err_t esp_ota_set_boot_partition(const esp_partition_t*) { ++selected; return ESP_OK; }
