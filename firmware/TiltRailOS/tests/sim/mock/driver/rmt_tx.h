// The RMT, which sends the colors to the LED strips. Here it only takes its time.
#pragma once
#include "Arduino.h"
namespace world { extern uint32_t stripFrames; }

typedef struct rmt_channel_s* rmt_channel_handle_t;
typedef struct rmt_encoder_s* rmt_encoder_handle_t;
enum { RMT_CLK_SRC_DEFAULT = 0 };
typedef struct {
  gpio_num_t gpio_num;
  int clk_src;
  uint32_t resolution_hz;
  size_t mem_block_symbols, trans_queue_depth;
  int intr_priority;
  struct { uint32_t init_level : 1; } flags;
} rmt_tx_channel_config_t;
typedef struct {
  int loop_count;
  struct { uint32_t eot_level : 1, queue_nonblocking : 1; } flags;
} rmt_transmit_config_t;

inline esp_err_t rmt_new_tx_channel(const rmt_tx_channel_config_t*, rmt_channel_handle_t* channel) {
  *channel = (rmt_channel_handle_t)1;
  return ESP_OK;
}
inline esp_err_t rmt_enable(rmt_channel_handle_t) { return ESP_OK; }
inline esp_err_t rmt_disable(rmt_channel_handle_t) { return ESP_OK; }
inline esp_err_t rmt_del_channel(rmt_channel_handle_t) { return ESP_OK; }
inline esp_err_t rmt_transmit(rmt_channel_handle_t, rmt_encoder_handle_t, const void*, size_t, const rmt_transmit_config_t*) {
  world::stripFrames++;
  return ESP_OK;
}
inline esp_err_t rmt_tx_wait_all_done(rmt_channel_handle_t, int) {
  world::advanceUs(650);                      // two strips, 1.3 ms
  return ESP_OK;
}
