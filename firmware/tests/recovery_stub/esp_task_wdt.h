#pragma once
inline unsigned watchdogAdds = 0, watchdogResets = 0;
inline esp_err_t esp_task_wdt_add(void*) { ++watchdogAdds; return ESP_OK; }
inline esp_err_t esp_task_wdt_status(void*) { return ESP_OK; }
inline esp_err_t esp_task_wdt_reset() { ++watchdogResets; return ESP_OK; }
