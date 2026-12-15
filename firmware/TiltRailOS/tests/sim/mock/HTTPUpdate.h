#pragma once
#include "HTTPClient.h"
#include <functional>
typedef enum { HTTP_UPDATE_FAILED, HTTP_UPDATE_NO_UPDATES, HTTP_UPDATE_OK } t_httpUpdate_return;
struct HTTPUpdate {
  void setFollowRedirects(int) {}
  void onProgress(std::function<void(int, int)> f) { f(50, 100); }
  t_httpUpdate_return update(WiFiClientSecure&, const char*) { return HTTP_UPDATE_FAILED; }
};
extern HTTPUpdate httpUpdate;
