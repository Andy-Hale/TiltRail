#pragma once

// ---- GitHub self-update ----
// "v7.5.0" -> 7005000, so tags compare in order; anything unparseable -> 0
long verNum(const String& t) {
  int a = 0, b = 0, c = 0;
  if (sscanf(t.c_str(), "v%d.%d.%d", &a, &b, &c) < 2) return 0;
  return a * 1000000L + b * 1000L + c;
}
// ---- v9.0.0: UPDATES from GitHub, by manifest ----
// A release of github.com/Andy-Hale/TiltRail carries one firmware file per device and a
// small text file, manifest.json, that describes them:
//   { "version": "v9.0.1", "min": "v9.0.0", "notes": "one line about the release",
//     "g2": { "file": "tiltrail-g2.bin", "size": 1300000, "sha256": "<64 hex>", "sig": "<base64>" },
//     "e2": { ... }, "s3": { ... } }
// Check Update reads it from .../releases/latest/download/manifest.json: a plain file
// download, so GitHub's API limits do not apply. Then, for this device's own entry:
//   - "version" must be newer than this firmware, and this firmware at least "min";
//   - the file is downloaded into the spare app slot while its SHA-256 is worked out;
//   - the hash must equal "sha256", and "sig" must be a valid ECDSA P-256 signature of
//     that hash, made with the private key that goes with UPDATE_PUBKEY below. A file
//     that fails either check is thrown away, and the running firmware stays;
//   - only on USB power, or with the battery at UPDATE_MIN_PCT or more.
// The signature is what makes the update safe: only the holder of the private key can
// make a file this device will install (so the HTTPS certificate is not checked as well).
// tools/make_release.command builds manifest.json and signs the files.
//
// ROLLBACK. After an update the bootloader runs the new firmware on trial. Once it has
// run for UPDATE_TRIAL_MS (the main loop alive, the strips and the rail sampler up) it is
// confirmed. If it crashes or hangs before that, the restart goes back to the old one.
const char* GH_MANIFEST = "https://github.com/Andy-Hale/TiltRail/releases/latest/download/manifest.json";
const char* GH_FILE_FMT = "https://github.com/Andy-Hale/TiltRail/releases/download/%s/%s";
const int UPDATE_MIN_PCT = 30;
const uint32_t UPDATE_TRIAL_MS = 15000;
// The public half of the update signing key. The private half is in keys/ beside the
// sketch on Andy's computer and is never published.
const char UPDATE_PUBKEY[] =
  "-----BEGIN PUBLIC KEY-----\n"
  "MFkwEwYHKoZIzj0CAQYIKoZIzj0DAQcDQgAEiguM49NFfWPYg3zWGmG6g53U6a9M\n"
  "MHVZ1UpvXEydcas3Ozc2m3V/vhoH4Vhu6uAzW8ptGa+nNx3+4Z6baBuqjw==\n"
  "-----END PUBLIC KEY-----\n";

// the text after "key": in a flat piece of JSON, as a string or a number; "" if absent
String jsonValue(const String& src, const char* key) {
  String k = String("\"") + key + "\"";
  int i = src.indexOf(k);
  if (i < 0) return "";
  i = src.indexOf(':', i + k.length());
  if (i < 0) return "";
  i++;
  while (i < (int)src.length() && (src[i] == ' ' || src[i] == '\n' || src[i] == '\r' || src[i] == '\t')) i++;
  if (i >= (int)src.length()) return "";
  if (src[i] == '"') { int e = src.indexOf('"', i + 1); return e < 0 ? String("") : src.substring(i + 1, e); }
  int e = i;
  while (e < (int)src.length() && src[e] != ',' && src[e] != '}' && src[e] != '\n' && src[e] != ' ') e++;
  return src.substring(i, e);
}
// the { ... } that follows "key": ("" if absent)
String jsonObject(const String& src, const char* key) {
  String k = String("\"") + key + "\"";
  int i = src.indexOf(k);
  if (i < 0) return "";
  int a = src.indexOf('{', i + k.length());
  if (a < 0) return "";
  int b = src.indexOf('}', a);
  return b < 0 ? String("") : src.substring(a, b + 1);
}

struct UpdInfo { String version, minVer, notes, file, sha, sig; uint32_t size = 0; };
enum : uint8_t { UPD_OK, UPD_NO_NET, UPD_NONE, UPD_BAD_MANIFEST, UPD_NOT_FOR_DEVICE };

#ifndef TILTRAIL_SIM
#include <Update.h>
#include "esp_ota_ops.h"
#include "mbedtls/sha256.h"
#include "mbedtls/pk.h"
#include "mbedtls/base64.h"
#include "mbedtls/ecp.h"           // v9.1.0: Score Sync signs with the device's own key
#include "mbedtls/ecdsa.h"
#include "mbedtls/bignum.h"
#include "esp_random.h"
// trial runs: tell the core that this sketch confirms a new firmware itself
extern "C" bool verifyRollbackLater() { return true; }   // (a C function in the core, declared weak there)
namespace fw {
// Takes a reply as text, up to `room` characters: a bad server can't fill the memory.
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
  String& text; size_t room;
};
// Every HTTPS request is one of these, so each one gives up in good time. (Left alone, a
// secure connection on bad WiFi waits two minutes, and the whole device waits with it.)
// The certificate isn't checked: updates are signed, scores are signed, and the rest is public.
struct HttpsRequest {
  WiFiClientSecure tls;
  HTTPClient http;
  bool begin(const char* url) {
    tls.setInsecure();
    tls.setHandshakeTimeout(10);       // seconds
    http.setConnectTimeout(6000);
    http.setTimeout(12000);
    return http.begin(tls, url);
  }
  bool readText(String& out, size_t maxLen) {
    if (http.getSize() > (int)maxLen) return false;
    LimitedText text(out, maxLen);     // (a reply doesn't always say its size first)
    return http.writeToStream(&text) >= 0;
  }
  ~HttpsRequest() { http.end(); }
};
// 200 with the text in `out`, 404 when nothing is published, anything else: no luck
int httpGetText(const char* url, String& out, int maxLen = 4096) {
  HttpsRequest r;
  if (!r.begin(url)) return -1;
  r.http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  int code = r.http.GET();
  if (code == 200 && !r.readText(out, maxLen)) code = -2;
  return code;
}
// Download `url` into the spare app slot, check it, and make it the firmware to start
// next. Returns nullptr when all is well, else a short reason for the screen.
const char* fwInstall(const char* url, const UpdInfo& u, void (*progress)(uint32_t, uint32_t)) {
  uint8_t want[32];
  if (u.sha.length() != 64) return "manifest: bad hash";
  for (int i = 0; i < 32; i++) { char h[3] = {u.sha[2 * i], u.sha[2 * i + 1], 0}; want[i] = (uint8_t)strtoul(h, nullptr, 16); }
  uint8_t sig[80]; size_t sigLen = 0;
  if (mbedtls_base64_decode(sig, sizeof sig, &sigLen, (const uint8_t*)u.sig.c_str(), u.sig.length()) != 0 || sigLen < 60)
    return "manifest: bad signature";
  HttpsRequest r;
  if (!r.begin(url)) return "could not connect";
  r.http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  int code = r.http.GET();
  if (code != 200) return code == 404 ? "file not in the release" : "download refused";
  int len = r.http.getSize();
  if (len > 0 && (uint32_t)len != u.size) return "file size is wrong";
  if (!Update.begin(u.size)) return "no room for the update";
  mbedtls_sha256_context sh; mbedtls_sha256_init(&sh); mbedtls_sha256_starts(&sh, 0);
  static uint8_t buf[2048];
  WiFiClient* st = r.http.getStreamPtr();
  uint32_t got = 0, lastData = millis(), lastShow = 0;
  const char* err = nullptr;
  while (got < u.size) {
    size_t av = st->available();
    if (av) {
      size_t want2 = u.size - got; if (want2 > sizeof buf) want2 = sizeof buf; if (want2 > av) want2 = av;
      int n = st->readBytes(buf, want2);
      if (n <= 0) continue;
      mbedtls_sha256_update(&sh, buf, n);
      if (Update.write(buf, n) != (size_t)n) { err = "flash write failed"; break; }
      got += n; lastData = millis();
      if (progress && millis() - lastShow >= 250) { lastShow = millis(); progress(got, u.size); }
    } else {
      if (!r.http.connected() && !st->available()) { err = "connection lost"; break; }
      if (millis() - lastData > 20000) { err = "download stalled"; break; }
      delay(2);
    }
    loopBeatMs = millis();
  }
  uint8_t hash[32]; mbedtls_sha256_finish(&sh, hash); mbedtls_sha256_free(&sh);
  if (!err && memcmp(hash, want, 32) != 0) err = "file damaged (hash)";
  if (!err) {
    mbedtls_pk_context pk; mbedtls_pk_init(&pk);
    if (mbedtls_pk_parse_public_key(&pk, (const uint8_t*)UPDATE_PUBKEY, sizeof UPDATE_PUBKEY) != 0) err = "key error";
    else if (mbedtls_pk_verify(&pk, MBEDTLS_MD_SHA256, hash, 32, sig, sigLen) != 0) err = "not a TiltRail file";
    mbedtls_pk_free(&pk);
  }
  if (err) { Update.abort(); return err; }
  if (!Update.end(true)) return "could not finish";
  return nullptr;
}
// Console U: check the signature code and the key in this firmware against a known answer
// (a short text signed with the private key when v9.0.0 was made). PASS means this device
// will accept updates signed with that key, and nothing else.
bool fwSelfTest() {
  static const char MSG[] = "TiltRail update key self-test";
  static const char SIG64[] = "MEUCIQDMLsw/ffUCSzP/t220PTeSveBE+KuW+blAmWU4xeBVSgIgZppHGDTnxMdozh7O/PbYLNxnxTAiQE4Iaj0xQdLGFcY=";
  uint8_t sig[80], hash[32]; size_t sigLen = 0;
  if (mbedtls_base64_decode(sig, sizeof sig, &sigLen, (const uint8_t*)SIG64, strlen(SIG64)) != 0) return false;
  mbedtls_sha256((const uint8_t*)MSG, strlen(MSG), hash, 0);
  mbedtls_pk_context pk; mbedtls_pk_init(&pk);
  bool ok = mbedtls_pk_parse_public_key(&pk, (const uint8_t*)UPDATE_PUBKEY, sizeof UPDATE_PUBKEY) == 0 &&
            mbedtls_pk_verify(&pk, MBEDTLS_MD_SHA256, hash, 32, sig, sigLen) == 0;
  if (ok) { hash[0] ^= 1; ok = mbedtls_pk_verify(&pk, MBEDTLS_MD_SHA256, hash, 32, sig, sigLen) != 0; }   // and a changed file must fail
  mbedtls_pk_free(&pk);
  return ok;
}
// Score Sync: send a small JSON text, get a small text back.
int httpPostText(const char* url, const String& body, String& out) {
  HttpsRequest r;
  if (!r.begin(url)) return -1;
  r.http.addHeader("Content-Type", "application/json");
  int code = r.http.POST((uint8_t*)body.c_str(), body.length());
  if (code > 0 && !r.readText(out, 2048)) code = -2;
  return code;
}
// >>> SYNC CRYPTO  (tests/crypto builds the lines down to the matching mark on a computer, with
//     the same mbedtls library, and checks that the relay accepts what they sign)
// Score Sync: this device's own P-256 key pair. The private key is 32 bytes, the public key
// 65 bytes (0x04, X, Y). A signature is 64 bytes: r then s (the form WebCrypto checks).
static int syncRng(void*, unsigned char* out, size_t len) { esp_fill_random(out, len); return 0; }
bool syncKeyMake(uint8_t priv[32], uint8_t pub[65]) {
  mbedtls_ecp_group grp; mbedtls_mpi d; mbedtls_ecp_point Q; size_t n = 0;
  mbedtls_ecp_group_init(&grp); mbedtls_mpi_init(&d); mbedtls_ecp_point_init(&Q);
  bool ok = mbedtls_ecp_group_load(&grp, MBEDTLS_ECP_DP_SECP256R1) == 0 &&
            mbedtls_ecp_gen_keypair(&grp, &d, &Q, syncRng, nullptr) == 0 &&
            mbedtls_mpi_write_binary(&d, priv, 32) == 0 &&
            mbedtls_ecp_point_write_binary(&grp, &Q, MBEDTLS_ECP_PF_UNCOMPRESSED, &n, pub, 65) == 0 && n == 65;
  mbedtls_ecp_point_free(&Q); mbedtls_mpi_free(&d); mbedtls_ecp_group_free(&grp);
  return ok;
}
bool syncSign(const uint8_t priv[32], const char* msg, uint8_t sig[64]) {
  uint8_t hash[32];
  mbedtls_sha256((const uint8_t*)msg, strlen(msg), hash, 0);
  mbedtls_ecp_group grp; mbedtls_mpi d, r, s;
  mbedtls_ecp_group_init(&grp); mbedtls_mpi_init(&d); mbedtls_mpi_init(&r); mbedtls_mpi_init(&s);
  bool ok = mbedtls_ecp_group_load(&grp, MBEDTLS_ECP_DP_SECP256R1) == 0 &&
            mbedtls_mpi_read_binary(&d, priv, 32) == 0 &&
            mbedtls_ecdsa_sign(&grp, &r, &s, &d, hash, 32, syncRng, nullptr) == 0 &&
            mbedtls_mpi_write_binary(&r, sig, 32) == 0 && mbedtls_mpi_write_binary(&s, sig + 32, 32) == 0;
  mbedtls_mpi_free(&s); mbedtls_mpi_free(&r); mbedtls_mpi_free(&d); mbedtls_ecp_group_free(&grp);
  return ok;
}
// does `sig` fit `msg` and the public key? (the relay does the same check; here it is the self-test)
bool syncVerify(const uint8_t pub[65], const char* msg, const uint8_t sig[64]) {
  uint8_t hash[32];
  mbedtls_sha256((const uint8_t*)msg, strlen(msg), hash, 0);
  mbedtls_ecp_group grp; mbedtls_ecp_point Q; mbedtls_mpi r, s;
  mbedtls_ecp_group_init(&grp); mbedtls_ecp_point_init(&Q); mbedtls_mpi_init(&r); mbedtls_mpi_init(&s);
  bool ok = mbedtls_ecp_group_load(&grp, MBEDTLS_ECP_DP_SECP256R1) == 0 &&
            mbedtls_ecp_point_read_binary(&grp, &Q, pub, 65) == 0 &&
            mbedtls_mpi_read_binary(&r, sig, 32) == 0 && mbedtls_mpi_read_binary(&s, sig + 32, 32) == 0 &&
            mbedtls_ecdsa_verify(&grp, hash, 32, &Q, &r, &s) == 0;
  mbedtls_mpi_free(&s); mbedtls_mpi_free(&r); mbedtls_ecp_point_free(&Q); mbedtls_ecp_group_free(&grp);
  return ok;
}
// the device's public id on the leaderboard: the first 6 bytes of SHA-256(public key), as 12 hex digits
void syncDevId(const uint8_t pub[65], char out[13]) {
  uint8_t hash[32];
  mbedtls_sha256(pub, 65, hash, 0);
  for (int i = 0; i < 6; i++) snprintf(out + 2 * i, 3, "%02x", hash[i]);
}
// console 'K': make a key pair, sign, check; a changed text must fail
bool syncSelfTest() {
  uint8_t priv[32], pub[65], sig[64];
  return syncKeyMake(priv, pub) && pub[0] == 4 && syncSign(priv, "tiltrail self-test", sig) &&
         syncVerify(pub, "tiltrail self-test", sig) && !syncVerify(pub, "tiltrail self-tesT", sig);
}
// <<< SYNC CRYPTO
// v9.0.1: does the internet answer right now? One HEAD request to github.com, the only
// site TiltRail OS talks to. Any HTTP answer counts. It can take a few seconds.
bool netReachable() {
  HttpsRequest r;
  return r.begin("https://github.com/") && r.http.sendRequest("HEAD") > 0;
}
bool fwOnTrial() {
  esp_ota_img_states_t stt;
  return esp_ota_get_state_partition(esp_ota_get_running_partition(), &stt) == ESP_OK && stt == ESP_OTA_IMG_PENDING_VERIFY;
}
void fwConfirm() { esp_ota_mark_app_valid_cancel_rollback(); }
#else
namespace fw {
// the simulator's stand-ins: a pretend GitHub (simw::manifest) and a pretend flash
int httpGetText(const char* url, String& out, int = 4096) { return simw::httpGetText(url, out); }
int httpPostText(const char* url, const String& body, String& out) { return simw::httpPostText(url, body, out); }
bool syncKeyMake(uint8_t priv[32], uint8_t pub[65]) { return simw::syncKeyMake(priv, pub); }
bool syncSign(const uint8_t*, const char* msg, uint8_t sig[64]) { return simw::syncSign(msg, sig); }
void syncDevId(const uint8_t*, char out[13]) { snprintf(out, 13, "%s", simw::syncDev.c_str()); }
bool syncSelfTest() { return true; }
const char* fwInstall(const char* url, const UpdInfo& u, void (*progress)(uint32_t, uint32_t)) {
  if (progress) progress(u.size / 2, u.size);
  return simw::fwInstall(url, u.size, u.sha.c_str(), u.sig.c_str());
}
bool fwSelfTest() { return true; }
bool netReachable() { return simw::netUp; }
bool fwOnTrial() { return simw::fwTrial; }
void fwConfirm() { simw::fwTrial = false; simw::fwConfirmed = true; }
#endif

uint8_t updCheck(UpdInfo& u) {
  String m;
  int code = httpGetText(GH_MANIFEST, m);
  if (code == 404) return UPD_NONE;                 // no release, or a release with no manifest
  if (code != 200) return UPD_NO_NET;
  u.version = jsonValue(m, "version"); u.minVer = jsonValue(m, "min"); u.notes = jsonValue(m, "notes");
  if (verNum(u.version) == 0) return UPD_BAD_MANIFEST;
  String d = jsonObject(m, FW_DEVICE);
  if (!d.length()) return UPD_NOT_FOR_DEVICE;
  u.file = jsonValue(d, "file"); u.sha = jsonValue(d, "sha256"); u.sig = jsonValue(d, "sig");
  u.size = (uint32_t)jsonValue(d, "size").toInt();
  if (!u.file.length() || u.sha.length() != 64 || !u.sig.length() || u.size < 100000 || u.size > 3000000 ||
      u.file.indexOf('/') >= 0 || u.file.length() > 40) return UPD_BAD_MANIFEST;
  return UPD_OK;
}
void updProgress(uint32_t cur, uint32_t total) {
  oled.clearBuffer();
  oled.setFont(u8g2_font_6x10_tr); drawCentered("downloading update", 20);
  oled.drawFrame(14, 30, 100, 8);
  if (total > 0) oled.drawBox(14, 30, (int)(100ULL * cur / total), 8);
  drawCentered("do not power off", 54);
  oled.sendBuffer();
}
}   // namespace fw

// ---- update screen state ----
namespace upd {
  int phase; UpdInfo info; uint32_t doneT0;
  void done(const char* a, const char* b) { showMessage(a, b); phase = 9; doneT0 = millis(); }
  void enter() {
    phase = 0;
    if (WiFi.status() != WL_CONNECTED) { done("NO WIFI", "run WiFi Setup first"); return; }
    showMessage("CHECKING...", "GitHub: latest release");
  }
  void check() {
    info = UpdInfo();
    guardPause(true); uint8_t r = fw::updCheck(info); guardPause(false);
    if (r == UPD_NO_NET) { done("CHECK FAILED", "network or repo issue"); return; }
    if (r == UPD_NONE) { done("NO UPDATE YET", "nothing is published"); return; }
    if (r == UPD_BAD_MANIFEST) { done("CHECK FAILED", "the release's manifest is not right"); return; }
    long have = verNum(String(FW_VERSION)), got = verNum(info.version);
    if (got <= have) {                     // v7.5.0: never offer an older or unparseable release
      char b[40]; snprintf(b, sizeof b, got == have ? "%s is current" : "%s is newer", FW_VERSION);
      done("UP TO DATE", b); return;
    }
    if (r == UPD_NOT_FOR_DEVICE) { done("NOT FOR THIS RIG", "the release has no file for it"); return; }
    if (info.minVer.length() && verNum(info.minVer) > have) {
      char b[48]; snprintf(b, sizeof b, "%s needs a USB update first", info.version.c_str());
      done("UPDATE BY USB", b); return;
    }
    phase = 1; restartList();
  }
  void tick(uint32_t now) {
    if (phase == 9) { if (now - doneT0 >= 3500) goScreen(SCR_ONLINE); return; }
    if (phase == 0 && !tune::busy()) { check(); return; }
    if (phase == 1) {
      char title[40]; snprintf(title, sizeof title, "found %s - install?", info.version.c_str());
      static const char* opts[] = {"Install", "Cancel"};
      int pick = listMenu(now, title, opts, 2);
      if (pick == 0) {
        int pct = battery::pctShown();
        if (!usbConnected() && pct >= 0 && pct < UPDATE_MIN_PCT) { done("PLUG IN USB", "the battery is too low to update"); return; }
        phase = 2; showMessage("UPDATING", "do not power off");
        strip.clear(); strip.show();
        char url[200]; snprintf(url, sizeof url, GH_FILE_FMT, info.version.c_str(), info.file.c_str());
        guardPause(true); const char* err = fw::fwInstall(url, info, fw::updProgress); guardPause(false);
        if (err) { cue(CUE_ERROR, 200, 200); done("UPDATE FAILED", err); return; }
        showMessage("UPDATED", "restarting"); cue(CUE_SUCCESS, 990, 150); delay(1200);
        power::busOff();
        ESP.restart();
      }
      else if (pick == 1) goScreen(SCR_ONLINE);
    }
  }
}
