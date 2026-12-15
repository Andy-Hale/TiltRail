// The simulator's pretend internet, in place of the firmware's own internet.h. What it answers
// is set in sim_core.h. The functions are described in the real file.
#pragma once

int httpsGet(const char* url, String& text, size_t = 4096) { return simw::httpsGet(url, text); }
int httpsPost(const char* url, const String& json, String& answer) { return simw::httpsPost(url, json, answer); }
bool internetAnswers() { return simw::netUp; }

const char* installFirmware(const char* url, uint32_t size, const char* sha256, const char* signature,
                            void (*progress)(float share)) {
  progress(0.5f);
  return simw::installFirmware(url, size, sha256, signature);
}
bool updateKeyWorks() { return true; }
bool firmwareIsOnTrial() { return simw::fwTrial; }
void confirmFirmware() {
  simw::fwTrial = false;
  simw::fwConfirmed = true;
}

bool syncKeyMake(uint8_t priv[32], uint8_t pub[65]) { return simw::syncKeyMake(priv, pub); }
bool syncSign(const uint8_t*, const char* msg, uint8_t sig[64]) { return simw::syncSign(msg, sig); }
void syncDevId(const uint8_t*, char out[13]) { snprintf(out, 13, "%s", simw::syncDev.c_str()); }
bool syncSelfTest() { return true; }
