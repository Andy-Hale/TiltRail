// The internet: HTTPS requests, installing a new firmware, and signatures.
//
// The main loop waits while any of these run, so every wait has a limit, and callers put
// startLongJob() and endLongJob() around them.
#pragma once
#include "screens.h"

// ---- bytes as text: two hexadecimal digits for each ----
void bytesToHex(const uint8_t* bytes, int count, char* hex) {
  for (int i = 0; i < count; i++) snprintf(hex + 2 * i, 3, "%02x", bytes[i]);
}
bool hexToBytes(const char* hex, uint8_t* bytes, int count) {
  if ((int)strlen(hex) != 2 * count) return false;
  for (int i = 0; i < count; i++) {
    unsigned value;
    if (sscanf(hex + 2 * i, "%2x", &value) != 1) return false;
    bytes[i] = (uint8_t)value;
  }
  return true;
}

// ---- JSON ----
// What stands after "key": a text, a number, or an object in { }. "" if it isn't there. It knows
// nothing about objects inside of objects: cut out the one you want first.
String jsonValue(const String& json, const char* key) {
  String quoted = String("\"") + key + "\"";
  int at = json.indexOf(quoted);
  if (at >= 0) at = json.indexOf(':', at + quoted.length());
  if (at < 0) return "";
  at++;
  while (isspace(json[at])) at++;
  int end = at;
  if (json[at] == '"') {
    at++;
    end = json.indexOf('"', at);
  } else if (json[at] == '{') {
    end = json.indexOf('}', at) + 1;
  } else {
    while (end < (int)json.length() && !strchr(",} \r\n", json[end])) end++;
  }
  return end > at ? json.substring(at, end) : String("");
}

#ifdef SIMULATOR
#include "tests/sim/mock/internet.h"          // the simulator has a pretend internet
#else

#include <HTTPClient.h>
#include <Update.h>
#include <WiFiClientSecure.h>
#include "esp_ota_ops.h"
#include "esp_random.h"
#include "mbedtls/base64.h"
#include "mbedtls/bignum.h"
#include "mbedtls/ecdsa.h"
#include "mbedtls/ecp.h"
#include "mbedtls/pk.h"
#include "mbedtls/sha256.h"

// ---- requests ----
// Takes an answer as text, up to `room` letters: a bad server can't fill the memory.
class LimitedText : public Stream {
public:
  LimitedText(String& text, size_t room) : text(text), room(room) {}
  size_t write(const uint8_t* data, size_t n) override {
    if (n > room || !text.concat((const char*)data, n)) return 0;
    room -= n;
    return n;
  }
  size_t write(uint8_t c) override { return write(&c, 1); }
  int available() override { return 0; }
  int read() override { return -1; }
  int peek() override { return -1; }
private:
  String& text;
  size_t room;
};

// Without these limits a secure connection on bad WiFi can wait for two minutes.
//
// The server's certificate isn't checked, because nothing depends on it: a new firmware has its
// own signature (see below), scores are signed by the device, and everything else is public.
struct HttpsRequest {
  WiFiClientSecure connection;
  HTTPClient http;

  bool begin(const char* url) {
    connection.setInsecure();
    connection.setHandshakeTimeout(10);       // seconds
    http.setConnectTimeout(6000);
    http.setTimeout(12000);
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
    return http.begin(connection, url);
  }
  bool readText(String& text, size_t maxLength) {
    if (http.getSize() > (int)maxLength) return false;
    LimitedText limited(text, maxLength);     // (an answer doesn't always say its size first)
    return http.writeToStream(&limited) >= 0;
  }
  ~HttpsRequest() { http.end(); }
};

// Both return the server's code (200 = fine, 404 = not there), or less than 0 without an answer.
int httpsGet(const char* url, String& text, size_t maxLength = 4096) {
  HttpsRequest request;
  if (!request.begin(url)) return -1;
  int code = request.http.GET();
  if (code == 200 && !request.readText(text, maxLength)) return -2;
  return code;
}
int httpsPost(const char* url, const String& json, String& answer) {
  HttpsRequest request;
  if (!request.begin(url)) return -1;
  request.http.addHeader("Content-Type", "application/json");
  int code = request.http.POST((uint8_t*)json.c_str(), json.length());
  if (code > 0 && !request.readText(answer, 2048)) return -2;
  return code;
}

// Any answer from github.com counts. It is the only site this device has to reach.
bool internetAnswers() {
  HttpsRequest request;
  return request.begin("https://github.com/") && request.http.sendRequest("HEAD") > 0;
}

// ---- is a firmware file genuine? ----
// The public half of the key that signs the updates. The private half is not in this repository,
// so nobody else can make a file that this device installs. (To publish a firmware of your own,
// put your own key here. README.md says how to make one.)
const char UPDATE_KEY[] =
  "-----BEGIN PUBLIC KEY-----\n"
  "MFkwEwYHKoZIzj0CAQYIKoZIzj0DAQcDQgAEiguM49NFfWPYg3zWGmG6g53U6a9M\n"
  "MHVZ1UpvXEydcas3Ozc2m3V/vhoH4Vhu6uAzW8ptGa+nNx3+4Z6baBuqjw==\n"
  "-----END PUBLIC KEY-----\n";

struct Signature {
  uint8_t bytes[80];
  size_t length = 0;
  bool read(const char* base64) {
    return mbedtls_base64_decode(bytes, sizeof bytes, &length, (const uint8_t*)base64, strlen(base64)) == 0
        && length >= 60;
  }
};

// Was this hash signed with the private key?
bool isSigned(const uint8_t hash[32], const Signature& signature) {
  mbedtls_pk_context key;
  mbedtls_pk_init(&key);
  bool ok = mbedtls_pk_parse_public_key(&key, (const uint8_t*)UPDATE_KEY, sizeof UPDATE_KEY) == 0
         && mbedtls_pk_verify(&key, MBEDTLS_MD_SHA256, hash, 32, signature.bytes, signature.length) == 0;
  mbedtls_pk_free(&key);
  return ok;
}

// For the serial console's U command. A text that was signed with TiltRail's private key has to
// pass, and has to fail after a change.
bool updateKeyWorks() {
  const char* TEXT = "TiltRail update key self-test";
  Signature signature;
  uint8_t hash[32];
  mbedtls_sha256((const uint8_t*)TEXT, strlen(TEXT), hash, 0);
  if (!signature.read("MEUCIQDMLsw/ffUCSzP/t220PTeSveBE+KuW+blAmWU4xeBVSgIgZppHGDTnxMdozh7O/PbYLNxnxTAiQE4Iaj0xQdLGFcY=")) return false;
  if (!isSigned(hash, signature)) return false;
  hash[0] ^= 1;
  return !isSigned(hash, signature);
}

// ---- installing a firmware file ----
// Loads the file into the app slot that isn't running, and works out its hash.
// Returns what went wrong, or nullptr.
const char* loadIntoSpareSlot(HttpsRequest& request, uint32_t size, uint8_t hash[32], void (*progress)(float share)) {
  static uint8_t block[2048];
  auto stream = request.http.getStreamPtr();
  mbedtls_sha256_context sha;
  mbedtls_sha256_init(&sha);
  mbedtls_sha256_starts(&sha, 0);
  const char* problem = nullptr;
  uint32_t loaded = 0, lastData = millis(), lastProgress = 0;
  while (loaded < size && !problem) {
    loopIsAlive();
    uint32_t waiting = stream->available();
    if (!waiting) {
      if (!request.http.connected() && !stream->available()) problem = "connection lost";
      else if (millis() - lastData > 20000) problem = "download stalled";
      delay(2);
      continue;
    }
    int got = stream->readBytes(block, min({waiting, size - loaded, (uint32_t)sizeof block}));
    if (got <= 0) continue;
    mbedtls_sha256_update(&sha, block, got);
    if (Update.write(block, got) != (size_t)got) problem = "flash write failed";
    loaded += got;
    lastData = millis();
    if (every(250, lastProgress, lastData)) progress((float)loaded / size);
  }
  mbedtls_sha256_finish(&sha, hash);
  mbedtls_sha256_free(&sha);
  return problem;
}

// Downloads a firmware and checks it. The next start runs it. Returns what went wrong, or
// nullptr. After any problem the present firmware stays.
const char* installFirmware(const char* url, uint32_t size, const char* sha256, const char* signatureText,
                            void (*progress)(float share)) {
  uint8_t expected[32], hash[32];
  Signature signature;
  if (!hexToBytes(sha256, expected, 32)) return "manifest: bad hash";
  if (!signature.read(signatureText)) return "manifest: bad signature";

  HttpsRequest request;
  if (!request.begin(url)) return "could not connect";
  int code = request.http.GET();
  if (code == 404) return "file not in the release";
  if (code != 200) return "download refused";
  int announced = request.http.getSize();
  if (announced > 0 && (uint32_t)announced != size) return "file size is wrong";
  if (!Update.begin(size)) return "no room for the update";

  const char* problem = loadIntoSpareSlot(request, size, hash, progress);
  if (!problem && memcmp(hash, expected, 32) != 0) problem = "file damaged (hash)";
  if (!problem && !isSigned(hash, signature)) problem = "not a TiltRail file";
  if (!problem && !Update.end(true)) problem = "could not finish";
  if (problem) Update.abort();
  return problem;
}

// A new firmware runs on trial. If it restarts before confirmFirmware(), the ESP32 goes back to
// the old one. (Its core looks for a function with this name, which says: the sketch confirms.)
extern "C" bool verifyRollbackLater() { return true; }

bool firmwareIsOnTrial() {
  esp_ota_img_states_t state;
  return esp_ota_get_state_partition(esp_ota_get_running_partition(), &state) == ESP_OK
      && state == ESP_OTA_IMG_PENDING_VERIFY;
}
void confirmFirmware() { esp_ota_mark_app_valid_cancel_rollback(); }

// ---- the device's own signature, for Score Sync ----
// >>> SYNC CRYPTO  (tests/crypto cuts out the lines up to the matching mark, runs them on a
//     computer, and checks that the leaderboard's server accepts what they sign)
//
// The private key is 32 bytes, the public one 65 bytes (0x04, X, Y). A signature is 64 bytes: r
// and s, the form that WebCrypto checks.
static int syncRng(void*, unsigned char* out, size_t len) {
  esp_fill_random(out, len);
  return 0;
}

bool syncKeyMake(uint8_t priv[32], uint8_t pub[65]) {
  mbedtls_ecp_group grp;
  mbedtls_mpi d;
  mbedtls_ecp_point Q;
  size_t n = 0;
  mbedtls_ecp_group_init(&grp);
  mbedtls_mpi_init(&d);
  mbedtls_ecp_point_init(&Q);
  bool ok = mbedtls_ecp_group_load(&grp, MBEDTLS_ECP_DP_SECP256R1) == 0 &&
            mbedtls_ecp_gen_keypair(&grp, &d, &Q, syncRng, nullptr) == 0 &&
            mbedtls_mpi_write_binary(&d, priv, 32) == 0 &&
            mbedtls_ecp_point_write_binary(&grp, &Q, MBEDTLS_ECP_PF_UNCOMPRESSED, &n, pub, 65) == 0 && n == 65;
  mbedtls_ecp_point_free(&Q);
  mbedtls_mpi_free(&d);
  mbedtls_ecp_group_free(&grp);
  return ok;
}

bool syncSign(const uint8_t priv[32], const char* msg, uint8_t sig[64]) {
  uint8_t hash[32];
  mbedtls_sha256((const uint8_t*)msg, strlen(msg), hash, 0);
  mbedtls_ecp_group grp;
  mbedtls_mpi d, r, s;
  mbedtls_ecp_group_init(&grp);
  mbedtls_mpi_init(&d);
  mbedtls_mpi_init(&r);
  mbedtls_mpi_init(&s);
  bool ok = mbedtls_ecp_group_load(&grp, MBEDTLS_ECP_DP_SECP256R1) == 0 &&
            mbedtls_mpi_read_binary(&d, priv, 32) == 0 &&
            mbedtls_ecdsa_sign(&grp, &r, &s, &d, hash, 32, syncRng, nullptr) == 0 &&
            mbedtls_mpi_write_binary(&r, sig, 32) == 0 && mbedtls_mpi_write_binary(&s, sig + 32, 32) == 0;
  mbedtls_mpi_free(&s);
  mbedtls_mpi_free(&r);
  mbedtls_mpi_free(&d);
  mbedtls_ecp_group_free(&grp);
  return ok;
}

// Does the signature fit the text and the public key? (The server checks it the same way.)
bool syncVerify(const uint8_t pub[65], const char* msg, const uint8_t sig[64]) {
  uint8_t hash[32];
  mbedtls_sha256((const uint8_t*)msg, strlen(msg), hash, 0);
  mbedtls_ecp_group grp;
  mbedtls_ecp_point Q;
  mbedtls_mpi r, s;
  mbedtls_ecp_group_init(&grp);
  mbedtls_ecp_point_init(&Q);
  mbedtls_mpi_init(&r);
  mbedtls_mpi_init(&s);
  bool ok = mbedtls_ecp_group_load(&grp, MBEDTLS_ECP_DP_SECP256R1) == 0 &&
            mbedtls_ecp_point_read_binary(&grp, &Q, pub, 65) == 0 &&
            mbedtls_mpi_read_binary(&r, sig, 32) == 0 && mbedtls_mpi_read_binary(&s, sig + 32, 32) == 0 &&
            mbedtls_ecdsa_verify(&grp, hash, 32, &Q, &r, &s) == 0;
  mbedtls_mpi_free(&s);
  mbedtls_mpi_free(&r);
  mbedtls_ecp_point_free(&Q);
  mbedtls_ecp_group_free(&grp);
  return ok;
}

// The device's public name on the leaderboard: the first 6 bytes of the public key's hash, in
// 12 hexadecimal digits.
void syncDevId(const uint8_t pub[65], char out[13]) {
  uint8_t hash[32];
  mbedtls_sha256(pub, 65, hash, 0);
  for (int i = 0; i < 6; i++) snprintf(out + 2 * i, 3, "%02x", hash[i]);
}

// For the serial console's K command.
bool syncSelfTest() {
  uint8_t priv[32], pub[65], sig[64];
  return syncKeyMake(priv, pub) && pub[0] == 4 && syncSign(priv, "tiltrail self-test", sig) &&
         syncVerify(pub, "tiltrail self-test", sig) && !syncVerify(pub, "tiltrail self-tesT", sig);
}
// <<< SYNC CRYPTO
#endif
