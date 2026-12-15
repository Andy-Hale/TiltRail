#pragma once
#include "Arduino.h"
typedef enum { ESP_SLEEP_WAKEUP_UNDEFINED, ESP_SLEEP_WAKEUP_ALL, ESP_SLEEP_WAKEUP_EXT0, ESP_SLEEP_WAKEUP_EXT1, ESP_SLEEP_WAKEUP_TIMER } esp_sleep_wakeup_cause_t;
typedef enum { ESP_EXT1_WAKEUP_ANY_LOW, ESP_EXT1_WAKEUP_ANY_HIGH } esp_sleep_ext1_wakeup_mode_t;
namespace simw { extern esp_sleep_wakeup_cause_t wakeCause; extern bool ext0Armed, ext1Armed; }
inline esp_sleep_wakeup_cause_t esp_sleep_get_wakeup_cause() { return simw::wakeCause; }
inline esp_err_t esp_sleep_enable_ext0_wakeup(gpio_num_t, int) { simw::ext0Armed = true; return ESP_OK; }
inline esp_err_t esp_sleep_enable_ext1_wakeup(uint64_t, esp_sleep_ext1_wakeup_mode_t) { simw::ext1Armed = true; return ESP_OK; }
[[noreturn]] inline void esp_deep_sleep_start() { throw simw::Sleep{simw::ext0Armed}; }
