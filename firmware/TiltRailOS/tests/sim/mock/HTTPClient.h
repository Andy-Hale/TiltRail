#pragma once
#include "WiFiClientSecure.h"
enum { HTTPC_DISABLE_FOLLOW_REDIRECTS = 0, HTTPC_STRICT_FOLLOW_REDIRECTS = 1 };
// v9.0.0: the firmware's network calls go through fw::httpGetText / fw::fwInstall, which the
// simulator answers itself (simw::manifest, simw::fwResult). Nothing uses this class now.
struct HTTPClient { void end() {} };
