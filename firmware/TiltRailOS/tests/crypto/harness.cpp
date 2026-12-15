// Builds the firmware's own Score Sync signing code (cut out of TiltRailOS.ino into gen.inc)
// on a computer, with the mbedtls library, and signs one text. See run.sh.
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <cstdlib>
#include "mbedtls/sha256.h"
#include "mbedtls/ecp.h"
#include "mbedtls/ecdsa.h"
#include "mbedtls/bignum.h"
static void esp_fill_random(void* buf, size_t len) {      // the board's random numbers, from the computer
  FILE* f = fopen("/dev/urandom", "rb");
  if (!f || fread(buf, 1, len, f) != len) { fprintf(stderr, "no random numbers\n"); exit(2); }
  fclose(f);
}
#include "gen.inc"
static void hex(const char* name, const uint8_t* p, int n, const char* end) {
  printf("\"%s\":\"", name); for (int i = 0; i < n; i++) printf("%02x", p[i]); printf("\"%s", end);
}
int main(int argc, char** argv) {
  if (argc < 2) { fprintf(stderr, "usage: harness <text to sign>\n"); return 2; }
  if (!syncSelfTest()) { fprintf(stderr, "syncSelfTest failed\n"); return 1; }
  uint8_t priv[32], pub[65], sig[64]; char id[13];
  if (!syncKeyMake(priv, pub) || !syncSign(priv, argv[1], sig) || !syncVerify(pub, argv[1], sig)) { fprintf(stderr, "signing failed\n"); return 1; }
  syncDevId(pub, id);
  printf("{"); hex("pub", pub, 65, ","); hex("sig", sig, 64, ","); printf("\"dev\":\"%s\"}\n", id);
  return 0;
}
