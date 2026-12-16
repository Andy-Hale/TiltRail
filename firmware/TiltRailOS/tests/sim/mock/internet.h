// A pretend internet, in place of the second half of the firmware's internet.h. The functions are
// described there. The answers come from world.h.
#pragma once

namespace world {
  extern bool netUp, fwTrial, fwConfirmed;
  extern std::string syncDev;
  int httpsGet(const char* url, String& text);
  int httpsPost(const char* url, const String& body, String& answer);
  const char* installFirmware(const char* url, uint32_t size, const char* sha256, const char* signature);
  bool syncKeyMake(uint8_t* priv, uint8_t* pub);
  bool syncSign(const char* message, uint8_t* signature);
}

int httpsGet(const char* url, String& text, size_t = 4096) { return world::httpsGet(url, text); }
int httpsPost(const char* url, const String& json, String& answer) { return world::httpsPost(url, json, answer); }
bool internetAnswers() { return world::netUp; }

const char* installFirmware(const char* url, uint32_t size, const char* sha256, const char* signature,
                            void (*progress)(float share)) {
  progress(0.5f);
  return world::installFirmware(url, size, sha256, signature);
}
bool updateKeyWorks() { return true; }
bool firmwareIsOnTrial() { return world::fwTrial; }
void confirmFirmware() {
  world::fwTrial = false;
  world::fwConfirmed = true;
}

bool syncKeyMake(uint8_t priv[32], uint8_t pub[65]) { return world::syncKeyMake(priv, pub); }
bool syncSign(const uint8_t*, const char* message, uint8_t signature[64]) { return world::syncSign(message, signature); }
void syncDevId(const uint8_t*, char id[13]) { snprintf(id, 13, "%s", world::syncDev.c_str()); }
bool syncSelfTest() { return true; }
