#pragma once
#include "rmt_tx.h"
typedef struct { uint16_t level0 : 1, duration0 : 15, level1 : 1, duration1 : 15; } rmt_symbol_word_t;
typedef struct {
  rmt_symbol_word_t bit0, bit1;
  struct { uint32_t msb_first : 1; } flags;
} rmt_bytes_encoder_config_t;

inline esp_err_t rmt_new_bytes_encoder(const rmt_bytes_encoder_config_t*, rmt_encoder_handle_t* encoder) {
  *encoder = (rmt_encoder_handle_t)1;
  return ESP_OK;
}
inline esp_err_t rmt_encoder_reset(rmt_encoder_handle_t) { return ESP_OK; }
inline esp_err_t rmt_del_encoder(rmt_encoder_handle_t) { return ESP_OK; }
