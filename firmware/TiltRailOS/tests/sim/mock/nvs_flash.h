// The memory for saved values, erased as a whole. While the WiFi is on, its copy of the login comes back.
#pragma once
#include "WiFi.h"

inline void nvs_flash_erase() {
  auto wifiCopy = world::nvs["nvs.net80211"];
  world::nvs.clear();
  world::nvsWrites++;
  if (WiFi.on) world::nvs["nvs.net80211"] = wifiCopy;
}
inline void nvs_flash_init() {}
