// ============================================================================
// TILTRAIL OS v9.2.0 — the rail is the input, the OLED is the context,
// the LEDs guide the hand. The operating system of TiltRail, a handheld electronic
// balance game system: a real ball on sensing rails, with light and sound.
// (The OS was called LumenOS up to v8.0.0. The game Lumen Chase keeps its name.)
//
// github.com/Andy-Hale/TiltRail   (the sensing method: github.com/Andy-Hale/ball-sweep-rails)
//
// MENUS (v9.2.0) - no list has more than 6 items
//   Main        Games · Leaderboard · Settings · About
//   Games       Lumen Chase · Lava · Recall · Summit Putt · More Games
//   More Games  Music · Tracer · Quick Draw (2 players, pass the rig) · Rainbow Play
//   Settings    Brightness · Volume · Online · Device · Tools
//   Online      WiFi Setup · WiFi Status · Check Update · Score Sync
//   Device      Device Name · Rear Strip
//   Tools       Calibrate · Rail Check · Contact Meter · Undo Calibrate · Reset Scores
//
// UNIVERSAL GESTURES
//   Menus: the ball's position hovers an item (its LED segment glows); hold ~2.5 s to select.
//   Leave anything: lift the ball off the rails for 4 seconds -> main menu.
//   No ball at the main menu: the attract animation plays. Put the ball on to get the menu.
//   Tap the ball on the rails 5 times within 8 s at the main menu -> Calibrate (a way in
//   that works even when the saved calibration is wrong).
//
// WIRELESS
//   First boot: Settings > WiFi Setup starts an access point "TILTRAIL-SETUP";
//   join it with a phone, browse to 192.168.4.1, enter your WiFi credentials.
//   After that the device joins WiFi at boot, for Check Update and Score Sync.
//
//   Settings > Online > Check Update (v9.0.0) reads manifest.json from the latest release
//   of github.com/Andy-Hale/TiltRail. If the release is newer, it downloads this device's
//   own file ("tiltrail-g2.bin" on a G2, "tiltrail-e2.bin" on an E2, "tiltrail-s3.bin" on
//   the bench board), checks its hash and its signature, and installs it. A release needs
//   all three files and the manifest; tools/make_release.command makes them ready.
//   A unit on v8.2.0 or older can not read a manifest: update it once by USB.
//
// BOARD (v7.5.0 - the TiltRail board, ESP32-S3 N16R8):
//   Board "ESP32S3 Dev Module", USB CDC On Boot "Enabled", Flash Size "16MB (128Mb)",
//   Partition Scheme "16M Flash (3MB APP/9.9MB FATFS)" (two 3 MB app slots, so Check
//   Update can work), PSRAM "OPI PSRAM". Flash it over the native USB port.
// LIBRARIES: U8g2 only. The strips use the ESP-IDF RMT driver built into the core
// (v7.5.2; no NeoPixel library).
//
// v9.2.0 MENUS (11 Dec 2026) - from Andy's first day with Score Sync on the G2:
//   - New rule: no list has more than 6 items (with slightly dirty rails, 7 or 8 were hard
//     to pick from). Games, Settings, Reset Scores and Music's song list are split
//   - Main menu: Leaderboard takes the place of Rainbow Play, which moves to More Games
//   - Typing a name or a tag was very hard: the letter lists had 8 items, picked after
//     1.0 s, and the letters list carried on the dwell of the group just picked. Now the
//     groups have 5 letters on two pages, and every list has the menus' own timing
//   - Menus pick after 3.0 s on an item (it was 2.5 s)
//
// v9.1.0 SCORE SYNC (11 Dec 2026) - backlog F3, high scores to and from GitHub:
//   - Settings > Online > Score Sync. Off until the owner turns it on and picks a 3-letter
//     tag. Then the device sends its best scores to the public TiltRail leaderboard:
//     after a game with a new best (when it comes back to the menu), or with "Send Now"
//   - "Leaderboard" shows the top scores of each game on the OLED: roll to change the game
//   - Boards: Lumen Chase, Lava, Recall, Summit Putt, Tracer, and Music's Play Along time
//     for each song. The G2 and the E2 share their boards; the bench board has its own
//   - How it is sent: to a small relay (a Cloudflare Worker, SYNC_RELAY), which writes the
//     leaderboard file in the GitHub repo TiltRail-scores. This firmware holds no GitHub
//     token. Each device makes its own key pair and signs what it sends, so nobody else can
//     change its entries. What goes out: the tag, the scores, G2/E2/BENCH, the firmware
//     version, the public key and the signature. Nothing else
//   - Console 'K': a self-test of the signing code
//
// v9.0.1 WIFI SETUP ON A PHONE, WIFI STATUS (10 Dec 2026) - from the first online test of a G2:
//   - The WiFi Setup web page is made for a phone: it fits the screen's width and its
//     text is about six times the size it had. The page did not say how wide it was, so
//     a phone drew it as a shrunken desktop page. It also stops the phone from changing
//     the network name's capital letters, and it can show the password
//   - Settings > Online > WiFi Status: the saved network, whether the device is connected
//     and how strong the signal is, its address, and whether the internet answers right
//     now (one request to github.com, the only site TiltRail OS talks to). The strips
//     show the signal as a bar
//
// v9.0.0 SPEAKER SOUND, RECALL, CHARGING, REAR STRIP, SIGNED UPDATES (8 Dec 2026):
//   - SOUND on a speaker build (E2, bench) is new: interface sounds from samples (the
//     "Zen" set of UI SFX, uisfx.com, public domain; kept in src/zen_sounds.h), a struck-bar
//     voice for notes, a warm sliding voice, and noise for Lava. Game pitches play an
//     octave lower than on the buzzer. A G2 sounds exactly as it did in v8.1.0. See SOUND
//   - RECALL, a new game: watch a growing sequence of four colored pads, then roll into
//     each one in order. A new random sequence every game; the first mistake ends it
//   - CHARGING: on USB power with no ball, the charge screen now comes up after 1.5 s,
//     with a filling battery on the OLED and the level on the strips for 3 minutes
//   - REAR STRIP: it can show its own picture (for a player sitting across, in later
//     two-rig games), and Settings > Rear Strip can turn it off to save battery
//   - UPDATES: Check Update reads a manifest from the latest GitHub release, installs
//     only a file whose hash and signature are right, and goes back to the old firmware
//     if the new one does not run. See UPDATES
//   - MENUS: Recall joins Games (8 items). WiFi Setup and Check Update moved to
//     Settings > Online, which made room for Rear Strip
//   - The sketch now has a second file, src/zen_sounds.h (speaker builds only)
//
// v8.2.0 THE E2 (8 Dec 2026) - one source, three devices:
//   - DEVICE (just below this header) replaces DEVICE_G2: DEV_BENCH, DEV_G2 or DEV_E2
//   - The E2 is the handheld with a speaker. It sounds like the bench build (the amp and
//     the I2S voice), its picture is turned like a G2's (pins-down OLED), and it uses the
//     G2's rail geometry (same wings, strips and rail module). It names itself "E2" and
//     takes only "tiltrail-e2.bin" from Check Update
//   - Nothing else changed from v8.1.0: G2 and bench builds behave as before
//
// v8.1.0 DIRTY RAILS (2 Dec 2026) - on the first G2 the ball's light sat up to 50 mm to
// the tail side of a rolling ball at the head end, and menu dwells kept breaking. Wiping the
// rails and ball with alcohol fixed most of it. The cause: resistance in the ball's contact
// works against R11, the 1 M bleed on the pickup rail, and pulls the reading toward 0 V.
// The error grows with the rail voltage, so it is largest at the head end. This version makes
// the OS more tolerant of it and adds ways to measure it:
//   - SENSING: each 16 ms window now takes a high value of its touching samples (the third
//     highest of 16), not their median. Every error on the pickup pulls a sample down, so
//     the higher samples are the truer ones. This removes the sag of contact gaps and part
//     of a steady contact resistance; the rest needs clean rails or a larger R11
//   - MENUS: a flick to another item for under 0.7 s no longer restarts the dwell: coming
//     back carries on where it stopped. Lifting the ball still restarts it
//   - CONTACT SCORE: the share of samples, while the ball moves, that are neither a gap nor
//     sagged. Shown by the d line, by Rail Check (with a "wipe the rails" hint) and in About
//   - Tools > Contact Meter: the contact score live, while you roll the ball
//   - Console q: one line per roll - contact score, gaps, sag, noise with the motion
//     taken out, and how far the reading moved once the ball came to rest
//   - Console L: records 6 s of raw samples at 1 kHz and prints them as CSV
//   - The simulator's rails now have contact resistance and the R11 bleed (tests/sim)
//
// v8.0.2 OWN REPOSITORY (30 Nov 2026):
//   - About and Check Update point at github.com/Andy-Hale/TiltRail. (ball-sweep-rails
//     stays the home of the sensing method's public record, and is not used for updates.)
//     A unit on v8.0.1 or older still asks the old address: update it once by USB
//   - Check Update says NO UPDATE YET when the repository has no release, where it used
//     to say CHECK FAILED
//   - Comments and console text reworded for a public source file. No other change
//
// v8.0.1 NEW NAME (30 Nov 2026) - the system is TiltRail, and this is TiltRail OS:
//   - The boot screen, the main menu title, About, the console and the WiFi setup page
//     say TiltRail OS; the no-ball logo scene spells TiltRail
//   - WiFi setup access point: "TILTRAIL-SETUP" (was "LUMEN-SETUP")
//   - Default device name "TILTRAIL-1"; a unit still called "LUMEN-1" is renamed once
//   - Update files: "tiltrail-s3.bin" and "tiltrail-g2.bin" (were "lumenos-*.bin")
//   - Nothing else changed. Saved calibrations, scores and settings carry over from
//     v8.0.0. Lumen Chase (the game) keeps its name and its saved best
//
// v8.0.0 PLAY-TEST UPDATE (27 Nov 2026) - from the first week of play-testing a G2. Each
// number is an item in that week's feedback list:
//   #1  Idle on USB power shows a CHARGING / CHARGED screen instead of sleeping (chargeui)
//   #2  Every OLED message is word-wrapped and fitted to the screen (oledMsg2, oWrap)
//   #3  Lower minimums: brightness "Night" (10) and volume "Whisper"; a lit LED channel
//       never rounds down to off at low brightness
//   #4  The ball's position is no longer shifted one LED (PIXEL_OFFSET is gone), and a
//       menu's left end takes the first item, as its right end takes the last
//   #5  Lava rebuilt: ground built round the ball, shifts shown before they move, heat
//       instead of lives, eruptions, leaps, embers, waves, replay in place
//   #6  Lava's layout and timing are drawn at random as it plays (Lumen Chase already was)
//   #7  Reset Scores: one game at a time, behind a two-step check a non-reader can't pass
//   #9  Games list shows how each game is played (icon + line): 1 player / pass the rig
//   #10 Calibrate and Rail Check moved to Settings > Tools; Sleep Now removed (console S stays)
//   #11 Calibration: required when none is saved for the rails fitted, kept per rail module
//       (told apart by rail A's top voltage), done by resting the ball at each end, tried
//       before it is saved, with Undo
//   #12 No ball at the main menu: attract scenes on the OLED and a ghost ball on the strip
//   #13 Music rebuilt: colored xylophone lanes, Play Along / Echo / Rhythm, six full songs,
//       true note spacing on the G2 buzzer
//   #14 Tug of War removed
//   Also (found while reviewing the list): every game opens with a how-to card and never
//   starts a hazard or target under the ball; a menu that opens under a resting ball waits
//   before its dwell starts; Tracer's follower starts from the ghost's first position;
//   name entry picks a letter group, then a letter. Details: RELEASE_NOTES_v8.0.0.md
//
// v7.5.0 PRO BENCH PORT (29 Oct 2026) - same apps, new hardware layer:
//   - The TiltRail board's pin map (PINS below)
//   - Two strips (front + rear) on IO6 / IO10, each on its own RMT channel, showing the
//     same 43-pixel picture; both data lines idle LOW between frames
//   - The ESP32 switches the 5 V bus (IO5 -> boost EN). Switching on sends dark frames
//     back to back (~1.6 ms apart) for the first 100 ms, so a pixel that powers up lit
//     is cleared within a couple of ms
//   - Rail sensor: wiper / top ratio from the MCP6002 buffers (IO1 / IO2), powered through
//     Q4 (IO14 LOW = on). A reading counts only when top is above 2,000 mV, and the ball is
//     present only when the wiper is above 140 mV - ball off reads ~0 through R11's 1M
//   - Battery: 220k/220k divider on IO4, IR correction from the battery-side current,
//     brightness derate below 3.30 V, shutdown below 3.00 V (wakes when USB returns)
//   - SH1106 OLED and the IMU share I2C on IO15 / IO16; MAX98357 on IO11 / IO12 / IO17
//     with SD on IO18 (LOW = muted); audio levels halved for the amp's new 15 dB gain
//   - Sleep: after 5 idle minutes, or Settings > Sleep Now, the bus, sensor, amp and
//     OLED switch off and the IMU's motion interrupt (IO8) wakes it
//   - Serial console adds m<volts> (VBAT calibration), k<mOhm> (pack resistance), S (sleep)
//
// v7.5.1 STEADY SENSING (29 Oct 2026) - the ball no longer jumps or "disappears":
//   - A task on core 0 samples the rail every millisecond, whatever the OLED is doing.
//     The OS used to sample inside the main loop, which every OLED redraw stalls ~25 ms
//   - Each 16 ms window is judged as a whole. A rolling ball loses contact 2-5 times a roll
//     for 1-4.5 ms (the August roll tests), and R11's bleed pulls the reading toward 0 in
//     each gap: those samples are left out instead of being read as a position
//   - Present after 40 ms of contact, absent only after 250 ms without it
//   - Smoothing in real time (a "1-euro" filter): steady when still, quick when moving
//   - App logic runs at a steady 500 Hz, the rate the apps were written for
//   - Rail Check counts contact gaps of 6 ms or more, the August defect signature
//   - Console: p streams to the Serial Plotter, t runs an LED on/off test, d shows
//     raw vs smoothed noise and contact %
//
// v7.5.2 NO MORE FREEZES (29 Oct 2026) - v7.5.1 locked up 20-30 s after power-up:
//   - The main loop's only wait without a time limit was the LED strips' "frame sent"
//     signal in DualStrip::show(). The strips now use the ESP-IDF RMT driver directly:
//     each frame gets 50 ms to finish (it needs 1.3 ms). A frame that doesn't is dropped,
//     both channels are restarted, and the count shows on the d line and the About screen
//   - Each strip channel now has a 96-symbol buffer (was 48), so its refill interrupt can
//     arrive 58 us late instead of 29 us before a frame is disturbed
//   - Hang guard: a small task on core 0 (the main loop runs on core 1) checks that the
//     main loop and the rail sampler keep running. If the loop stops for 8 s (or the
//     sampler for 3 s) it notes where the loop was and restarts; the next boot shows
//     "RECOVERED" and that place. A crash or watchdog reset is reported the same way.
//     OTA, the GitHub update, the WiFi setup page and sleep pause it
//
// v7.5.3 G2 BUILD SWITCH (16 Nov 2026) - one source, two devices:
//   - DEVICE_G2 (v8.2.0: now DEVICE, just below this header) is 0 by default. At 0 the build is v7.5.2 with
//     a new version number: the board with its speaker, nothing else changed
//   - Set it to 1 for a G2, the handheld with no speaker (J8 empty):
//     * Sound plays on the board's buzzer LS1 (IO7) and the speaker amp stays shut down.
//       LS1 is loud only near 2.73 kHz, so every game pitch is squeezed toward it:
//       higher still sounds higher, jingles still rise and fall, but tunes keep their
//       rhythm and shape, not their true notes. Volume is the pulse width (Loud = 50 %).
//       Details and the numbers to tune are in the SOUND section
//     * The OLED picture is turned 180 degrees (U8G2_R2): a G2's display sits pins-down
//     * Check Update only installs the G2 file (now "tiltrail-g2.bin"), and the version reads "v7.5.3 G2",
//       so a G2 can't fetch the speaker build (silent, picture upside down)
//   - First run on a G2 board on 25 Nov 2026: charging, sleep and wake, OLED, strips, ball sensing all good
// ============================================================================

// ---- which device is this build for? (v8.2.0: three devices, one line to change) ----
// DEV_BENCH = the TiltRail board on the bench: speaker on J8, OLED pins-up, the bench rails.
// DEV_G2    = the G2 handheld: no speaker, so sound goes to the buzzer LS1 on IO7. Its OLED
//             is mounted pins-down, so the picture is turned 180 degrees. See v7.5.3 above.
// DEV_E2    = the E2 handheld: a speaker on J8, like the bench; the G2's wings, strips, OLED
//             pod and rail module, so the picture is turned and the rail geometry is the G2's.
// Board settings and libraries are the same for all three. The builds folder holds a ready
// copy of this sketch for each handheld (TiltRailOS_G2, TiltRailOS_E2).
#define DEV_BENCH 0
#define DEV_G2    1
#define DEV_E2    2
#define DEVICE DEV_BENCH

// what follows from the device (use these below, not DEVICE itself)
#define DEVICE_G2      (DEVICE == DEV_G2)      // sound on the buzzer; no speaker fitted
#define OLED_PINS_DOWN (DEVICE != DEV_BENCH)   // the display sits pins-down: turn the picture 180 degrees
#define RAILS_G2_GEOM  (DEVICE != DEV_BENCH)   // the G2 rail module and wings (the E2 uses the same parts)
#if DEVICE != DEV_BENCH && DEVICE != DEV_G2 && DEVICE != DEV_E2
#error "DEVICE must be DEV_BENCH, DEV_G2 or DEV_E2"
#endif

#include <Preferences.h>
#include <Wire.h>
#include "esp_sleep.h"
#include "esp_log.h"
#include "driver/rmt_tx.h"         // v7.5.2: the strips talk to the IDF RMT driver directly
#include "driver/rmt_encoder.h"

// v7.4.1 calibration aid. Set to 1 ONLY after installing "Adafruit MAX1704X" from
// Library Manager, and only for the one discharge run that calibrates the divider
// against the gauge. The shipping build does not need the library or the part.
#define USE_MAX17048 0
#if USE_MAX17048
  #include <Adafruit_MAX1704X.h>
  Adafruit_MAX17048 maxlipo;
  bool maxOK = false;
#endif
#include <U8g2lib.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <WebServer.h>
#include <HTTPClient.h>
#if !DEVICE_G2
#include <ESP_I2S.h>               // the speaker amp's I2S link; a G2 has no speaker
#include "src/zen_sounds.h"        // v9.0.0: the interface sounds (UI SFX "Zen", public domain)
#endif

const char* OS_NAME    = "TiltRail OS";   // v8.0.1: shown at boot, on the main menu and in About
#define FW_NUMBER "v9.2.0"
// A handheld names itself (boot screen, About, console) and takes only its own file from an
// update (FW_DEVICE picks its entry in the release's manifest; see UPDATES further down).
// The number alone is read when Check Update compares versions.
#if DEVICE == DEV_G2
const char* FW_VERSION = FW_NUMBER " G2";
#define FW_DEVICE "g2"
#elif DEVICE == DEV_E2
const char* FW_VERSION = FW_NUMBER " E2";
#define FW_DEVICE "e2"
#else
const char* FW_VERSION = FW_NUMBER;
#define FW_DEVICE "s3"
#endif

// ---- v8.0.0: simulator hooks. The host test harness defines TILTRAIL_SIM and these; in the
// firmware they compile to nothing.
#ifndef TILTRAIL_SIM
#define SIM_NOTE(tag, text)
#endif

struct SfxStep { uint16_t fq, ms; };   // one step of a sound effect: a game pitch (0 = rest) and its length

// ---- pins: the TiltRail board (the bench build and the G2 use the same PCB) ----
const int SENSE     = 1;    // MCP6002 OUT A - the wiper (rail B, through the ball)
const int SENSE_TOP = 2;    // MCP6002 OUT B - the top of rail A
const int VBAT      = 4;    // 220k / 220k divider from the battery junction
const int BOOST_EN  = 5;    // TPS61236 EN: HIGH = the whole 5 V bus is live (R38 holds it LOW)
const int LED_PIN   = 6;    // strip 1 (front) data, through the 74AHCT125
const int LED_PIN2  = 10;   // strip 2 (rear) data
const int BUZZ      = 7;    // buzzer transistor - the speaker build holds it LOW (DEVICE_G2: it beeps)
const int IMU_INT   = 8;    // IMU interrupt (GY-521 INT, later the 4503's INT1): the wake pin
const int CHG_PIN   = 9;    // charger CHG, open drain: LOW = charging
const int PGOOD_PIN = 13;   // charger PGOOD, open drain: LOW = USB power present
const int SENSE_EN  = 14;   // Q4's gate: LOW = rail sensor powered (R37 holds it off)
const int PIN_SDA   = 15, PIN_SCL = 16;
const int I2S_BCLK  = 11, I2S_LRC = 12, I2S_DOUT = 17;  // MAX98357
const int AMP_SD    = 18;   // MAX98357 SD: LOW = shut down, INPUT = play. Never drive it HIGH.
// Every analog input is on ADC1 (IO1-10): ADC2 (IO11-20) is unusable while WiFi runs.

// ---- v7.5.2 hang guard: where the main loop is right now ----
// Kept in RTC memory, which a restart or a crash leaves alone (a power cycle doesn't),
// so the next boot can say where the loop was when it stopped.
enum : uint8_t { CR_BOOT, CR_IDLE, CR_SENSE, CR_BATT, CR_CONSOLE, CR_SLEEP, CR_SOUND,
                 CR_APP, CR_LEDS, CR_OLED, CR_SAVE, CR_COUNT };
const char* const CR_NAME[CR_COUNT] = {"startup", "loop idle", "rail sensing", "battery",
  "console", "sleep", "sound", "app logic", "LED strips", "OLED", "flash save"};
const uint32_t HANG_MAGIC = 0x4C554D32;           // "LUM2"
RTC_NOINIT_ATTR volatile uint8_t crumb;           // what the loop is doing (CR_...)
RTC_NOINIT_ATTR volatile uint8_t crumbScr;        // on which screen
RTC_NOINIT_ATTR uint32_t crumbMagic;              // crumb is valid (set once per boot)
RTC_NOINIT_ATTR uint32_t hangMagic, hangInfo, hangUptimeS;   // written by the guard
volatile uint32_t loopBeatMs = 0;                 // millis() at the end of the last loop pass
volatile bool guardPaused = false;                // long jobs that block on purpose set this
void silence();
void guardPause(bool p) {
  if (p) silence();                               // the loop can't end a tone while the job runs
  loopBeatMs = millis(); guardPaused = p;
}

// ---- display: pick ONE (clock IO16, data IO15) ----
// typedef U8G2_SSD1306_128X64_NONAME_F_HW_I2C OledBase;  // 0.96" SSD1306
typedef U8G2_SH1106_128X64_NONAME_F_HW_I2C OledBase;       // 1.3" SH1106 (yours)
// v7.5.2: the same display, with sendBuffer() marking the hang guard's breadcrumb
class TiltRailOled : public OledBase {
public:
#if OLED_PINS_DOWN
  TiltRailOled() : OledBase(U8G2_R2, U8X8_PIN_NONE, 16, 15) {}   // v7.5.3: pins-down OLED (G2, E2), picture turned 180 degrees
#else
  TiltRailOled() : OledBase(U8G2_R0, U8X8_PIN_NONE, 16, 15) {}
#endif
  void sendBuffer() { uint8_t k = crumb; crumb = CR_OLED; OledBase::sendBuffer(); crumb = k; }
};
TiltRailOled oled;

const int NUM_LEDS = 43;    // per strip
// v8.0.0: PIXEL_OFFSET (-1 LED) is gone. It lined up the August rig, which had no calibration;
// with a calibration it pushed every reading one LED toward the head end (tally #4).
// Where the ball's center rests at an end stop, in LEDs beyond the end LED:
#if RAILS_G2_GEOM
const float END_REST_OVER = 0.10f;       // G2 CAD (lib.py): center at +-146.5 mm, end LEDs at +-145.8 mm (E2: same wings and module)
#else
const float END_REST_OVER = 0.0f;        // the bench rig: the ball's travel is mapped onto the whole strip
#endif

// LED current ceiling. The boost delivers 3 A on the 5 V bus; 2.7 A of it goes to the
// LEDs, leaving room for the amp, the level shifter and the pixels' own idle draw.
// (DEVICE_G2: the amp is shut down and the buzzer, 0.1 A at most, uses part of that room.)
// A WS2812B at full white is 60 mA, so bright_max = 255 * 2700 / (43 * 2 * 60) = 133.
const uint8_t NUM_STRIPS = 2;            // front + rear, showing the same picture
const uint32_t RAIL_BUDGET_MA = 2700;
const uint32_t _bmax = 255UL * RAIL_BUDGET_MA / ((uint32_t)NUM_LEDS * NUM_STRIPS * 60UL);
const uint8_t BRIGHT_MAX = _bmax > 255 ? 255 : (uint8_t)_bmax;
const uint8_t BRIGHT_LOWBATT = 100;      // below 3.30 V: about 2 A at full white
bool lowBatt = false;                    // set by batt::tick()
bool busOn = false;                      // the 5 V bus (boost) is on
volatile bool sleepRequest = false;      // console 'S'
volatile bool calRequest = false, eraseRequest = false;   // v8.0.0: console 'C' and 'X'
volatile bool keyTestRequest = false;                     // v9.0.0: console 'U'
volatile bool syncTestRequest = false;                    // v9.1.0: console 'K'
volatile uint16_t vbatPinMv = 0;         // v7.5.1: IO4 in mV, read by the rail sampler task
uint8_t clampBright(uint8_t b) {
  uint8_t cap = (lowBatt && BRIGHT_LOWBATT < BRIGHT_MAX) ? BRIGHT_LOWBATT : BRIGHT_MAX;
  return b > cap ? cap : b;
}

// ============================================================================
// LEDS - two WS2812B strips, one RMT channel each (v7.5.0; v7.5.2 driver)
// ============================================================================
// Stands in for the parts of Adafruit_NeoPixel the apps use. Each data pin keeps its own
// RMT channel, so between frames both lines idle LOW instead of floating. Brightness is
// applied when a pixel is set, as Adafruit's library does, so the buffer always holds
// what the strips will draw - batt::stripAmps() relies on that.
//
// v7.5.2: the channels are driven through the ESP-IDF RMT driver, not the Arduino
// rmtWrite() layer. A "bytes encoder" turns each pixel byte into WS2812B bit timings as
// the hardware needs them, and every wait has a time limit, so show() always returns.
class DualStrip {
public:
  bool begin() {
    for (int i = 0; i < 256; i++) gammaTab[i] = (uint8_t)(powf(i / 255.0f, 2.6f) * 255.0f + 0.5f);
    ok = makeChannel(0, LED_PIN) && makeChannel(1, LED_PIN2);
    clear();
    return ok;
  }
  bool isOk() const { return ok; }
  uint16_t bufSymbols(int k) const { return memSyms[k]; }
  uint32_t stalls = 0;       // frames that didn't finish in time (each one recovered)
  void setBrightness(uint8_t b) { bright = b; }
  uint8_t getBrightness() const { return bright; }
  void clear() { memset(px, 0, sizeof px); if (rear == REAR_OWN) memset(px2, 0, sizeof px2); }
  uint8_t* getPixels() { return px; }
  // ---- v9.0.0: the rear strip ----
  // REAR_MIRROR: the rear strip shows the front picture (how every version before worked).
  // REAR_OFF:    the rear strip stays dark (a setting: it saves battery in solo play).
  // REAR_OWN:    a game draws the rear strip itself with setRear() / setRearFacing(), for
  //              somebody sitting across from the player. goScreen() ends this mode.
  enum : uint8_t { REAR_MIRROR, REAR_OFF, REAR_OWN };
  void setRearMode(uint8_t m) { rear = m; if (m != REAR_MIRROR) memset(px2, 0, sizeof px2); }
  uint8_t rearMode() const { return rear; }
  // what the rear strip will draw (for the battery's current estimate, and the simulator)
  const uint8_t* rearPixels() const { return rear == REAR_MIRROR ? px : px2; }
  // rear LED n, numbered like the front strip: LED n of both strips is at the same place on the rail
  void setRear(uint16_t n, uint32_t c) {
    if (n >= NUM_LEDS || rear != REAR_OWN) return;
    uint16_t k = (uint16_t)bright + 1;
    px2[n * 3 + 0] = scaled((c >> 8) & 0xFF, k);
    px2[n * 3 + 1] = scaled((c >> 16) & 0xFF, k);
    px2[n * 3 + 2] = scaled(c & 0xFF, k);
  }
  // rear LED n as the person facing the rear strip counts them: their left is the player's
  // right, so their LED 0 is the player's last LED
  void setRearFacing(uint16_t n, uint32_t c) { if (n < NUM_LEDS) setRear(NUM_LEDS - 1 - n, c); }
  uint16_t numPixels() const { return NUM_LEDS; }
  void setPixelColor(uint16_t n, uint32_t c) {
    if (n >= NUM_LEDS) return;
    uint16_t k = (uint16_t)bright + 1;
    px[n * 3 + 0] = scaled((c >> 8) & 0xFF, k);     // G
    px[n * 3 + 1] = scaled((c >> 16) & 0xFF, k);    // R
    px[n * 3 + 2] = scaled(c & 0xFF, k);            // B
  }
  // v8.0.0: a channel that is lit never rounds down to off. At "Night" brightness (10)
  // anything under 24 would otherwise vanish - and at every brightness the menus' dim
  // segments (level 1 after gamma) did.
  static uint8_t scaled(uint8_t v, uint16_t k) {
    uint8_t s = (uint8_t)((v * k) >> 8);
    return (v && !s) ? 1 : s;
  }
  void setPixelColor(uint16_t n, uint8_t r, uint8_t g, uint8_t b) { setPixelColor(n, Color(r, g, b)); }
  static uint32_t Color(uint8_t r, uint8_t g, uint8_t b) {
    return ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
  }
  // HSV with hue 0..65535 once round the wheel: 0 red, 21845 green, 43690 blue
  static uint32_t ColorHSV(uint16_t hue, uint8_t sat = 255, uint8_t val = 255) {
    uint32_t h6 = (uint32_t)hue * 6;
    uint8_t sector = (h6 >> 16) % 6;
    uint16_t f = (h6 >> 8) & 0xFF;                       // position inside the sector
    uint8_t p = (uint16_t)val * (255 - sat) / 255;
    uint8_t q = (uint16_t)val * (255 - (uint16_t)sat * f / 255) / 255;
    uint8_t t = (uint16_t)val * (255 - (uint16_t)sat * (255 - f) / 255) / 255;
    switch (sector) {
      case 0:  return Color(val, t, p);
      case 1:  return Color(q, val, p);
      case 2:  return Color(p, val, t);
      case 3:  return Color(p, q, val);
      case 4:  return Color(t, p, val);
      default: return Color(val, p, q);
    }
  }
  uint32_t gamma32(uint32_t c) const {                   // gamma 2.6, per channel
    return ((uint32_t)gammaTab[(c >> 16) & 0xFF] << 16) |
           ((uint32_t)gammaTab[(c >> 8) & 0xFF] << 8) | gammaTab[c & 0xFF];
  }
  void show() {
    if (!ok) return;
    uint8_t keep = crumb; crumb = CR_LEDS;
    while ((uint32_t)(micros() - lastEnd) < 300) {}       // WS2812B latch: >= 280 us LOW
    rmt_transmit_config_t tc = {};
    tc.loop_count = 0;
    tc.flags.eot_level = 0;                               // lines idle LOW after the frame
    tc.flags.queue_nonblocking = 1;                       // never wait for a free slot
    bool good = true;
    for (int k = 0; k < 2; k++)                           // both strips at once, ~1.3 ms
      if (rmt_transmit(ch[k], enc[k], (k == 1 && rear != REAR_MIRROR) ? px2 : px, sizeof px, &tc) != ESP_OK) good = false;
    // The frame needs 1.3 ms. 50 ms covers a flash write holding off the refill interrupt;
    // past that, the frame is lost and the channels are restarted, rather than waiting forever.
    for (int k = 0; k < 2; k++)
      if (rmt_tx_wait_all_done(ch[k], 50) != ESP_OK) good = false;
    if (!good) recover();
    lastEnd = micros();
    crumb = keep;
  }
private:
  uint8_t px[NUM_LEDS * 3];
  uint8_t px2[NUM_LEDS * 3] = {0};      // v9.0.0: the rear strip's own picture (REAR_OFF: all dark)
  uint8_t rear = REAR_MIRROR;
  uint8_t gammaTab[256];
  uint8_t bright = 255;
  bool ok = false;
  uint32_t lastEnd = 0, lastStallMsg = 0;
  rmt_channel_handle_t ch[2] = {nullptr, nullptr};
  rmt_encoder_handle_t enc[2] = {nullptr, nullptr};
  uint16_t memSyms[2] = {0, 0};

  // One TX channel at 10 MHz (0.1 us ticks). 96 symbols uses two of the S3's 48-symbol
  // blocks; if they're taken, fall back to one.
  bool makeChannel(int k, int pin) {
    rmt_tx_channel_config_t c = {};
    c.gpio_num = (gpio_num_t)pin;
    c.clk_src = RMT_CLK_SRC_DEFAULT;
    c.resolution_hz = 10000000;
    c.trans_queue_depth = 2;
    c.intr_priority = 0;
    c.flags.init_level = 0;                               // LOW before the first frame
    const uint16_t sizes[2] = {96, 48};
    for (uint16_t n : sizes) {
      c.mem_block_symbols = n;
      if (rmt_new_tx_channel(&c, &ch[k]) == ESP_OK) { memSyms[k] = n; break; }
      ch[k] = nullptr;
    }
    if (!ch[k]) return false;
    rmt_bytes_encoder_config_t e = {};
    e.bit0.level0 = 1; e.bit0.duration0 = 4;              // a 0: high 0.4 us,
    e.bit0.level1 = 0; e.bit0.duration1 = 8;              //      then low 0.8 us
    e.bit1.level0 = 1; e.bit1.duration0 = 8;              // a 1: high 0.8 us,
    e.bit1.level1 = 0; e.bit1.duration1 = 4;              //      then low 0.4 us
    e.flags.msb_first = 1;                                // WS2812B: G, R, B, each MSB first
    if (rmt_new_bytes_encoder(&e, &enc[k]) != ESP_OK) return false;
    return rmt_enable(ch[k]) == ESP_OK;
  }

  // A frame didn't finish (or couldn't start): stop both channels, which hands back the
  // stuck frame, and start them again. If a channel won't restart, rebuild it.
  void recover() {
    stalls++;
    for (int k = 0; k < 2; k++) {
      rmt_disable(ch[k]);
      if (enc[k]) rmt_encoder_reset(enc[k]);
      if (rmt_enable(ch[k]) == ESP_OK) continue;
      if (enc[k]) { rmt_del_encoder(enc[k]); enc[k] = nullptr; }
      if (ch[k])  { rmt_del_channel(ch[k]);  ch[k] = nullptr; }
      if (!makeChannel(k, k ? LED_PIN2 : LED_PIN)) ok = false;
    }
    uint32_t now = millis();
    if (!ok) Serial.println("LED driver: a channel won't restart - the strips are off until a reset");
    else if (now - lastStallMsg >= 1000) {
      lastStallMsg = now;
      Serial.printf("LED driver: a frame didn't finish in 50 ms - channels restarted (%lu so far)\n",
                    (unsigned long)stalls);
    }
  }
};

DualStrip strip;
Preferences prefs;

// ---- persisted config ----
// v8.0.0: the ratio-mode calibration moved to the rail-module slots (see RAILS). c0/c1 stay
// here for the console's RAW mode. Volume has 5 steps (key "vol2"; the old 4-step "vol"
// is not read) and brightness starts at 10.
const uint8_t VOL_STEPS = 5;       // Mute / Whisper / Quiet / Normal / Loud
struct Cfg {
  float c0 = 4095.0f, c1 = 0.0f;   // RAW-mode calibration (counts with the ball at each end stop)
  uint8_t ratio = 1;               // v7.4.0: 1 = 4-wire ratiometric, 0 = raw single-ended
  float vbatCal = 2.00f;           // divider ratio (220k/220k on the board); trim with console m<volts>
  float rPack   = 70.0f;           // v7.5.0: cell + leads + XT30, measured 29 Oct (Power-up step 33)
  uint8_t bright = 60;             // 10..160
  uint8_t volume = 3;              // 0..4
  char name[16] = "TILTRAIL-1";
  char ssid[33] = "", pass[65] = "";
  uint8_t rearOff = 0;             // v9.0.0: 1 = the rear strip stays dark (Settings > Rear Strip)
} cfg;
uint8_t volIdx() { return cfg.volume < VOL_STEPS ? cfg.volume : VOL_STEPS - 1; }
// The strips get the chosen brightness, or the most the battery and the 5 V supply allow right now.
void applyBrightness() { strip.setBrightness(clampBright(cfg.bright)); }

void cfgLoad() {
  prefs.begin("cfg", false);
  cfg.c0 = prefs.getFloat("c0", 4095.0f);
  cfg.c1 = prefs.getFloat("c1", 0.0f);
  cfg.ratio = prefs.getUChar("rat", 1);
  cfg.vbatCal = prefs.getFloat("vcal", 2.00f);
  cfg.rPack   = prefs.getFloat("rpk", 70.0f);
  cfg.bright = prefs.getUChar("br", 60);
  cfg.volume = prefs.getUChar("vol2", 3);
  if (cfg.volume >= VOL_STEPS) cfg.volume = VOL_STEPS - 1;
  prefs.getString("name", cfg.name, sizeof(cfg.name));
  if (!cfg.name[0]) strcpy(cfg.name, "TILTRAIL-1");
  if (!strcmp(cfg.name, "LUMEN-1")) {             // v8.0.1: the old default name follows the new brand,
    strcpy(cfg.name, "TILTRAIL-1");               // once; a name somebody chose is left alone
    prefs.putString("name", cfg.name);
  }
  prefs.getString("ssid", cfg.ssid, sizeof(cfg.ssid));
  prefs.getString("pass", cfg.pass, sizeof(cfg.pass));
  cfg.rearOff = prefs.getUChar("rear", 0) ? 1 : 0;
  prefs.end();
}
void cfgSave() {
  uint8_t keep = crumb; crumb = CR_SAVE;
  prefs.begin("cfg", false);
  prefs.putFloat("c0", cfg.c0); prefs.putFloat("c1", cfg.c1);
  prefs.putUChar("rat", cfg.ratio);
  prefs.putFloat("vcal", cfg.vbatCal); prefs.putFloat("rpk", cfg.rPack);
  prefs.putUChar("br", cfg.bright); prefs.putUChar("vol2", cfg.volume);
  prefs.putString("name", cfg.name);
  prefs.putString("ssid", cfg.ssid); prefs.putString("pass", cfg.pass);
  prefs.putUChar("rear", cfg.rearOff);
  prefs.end();
  crumb = keep;
}

// ============================================================================
// BATTERY  (v7.4.1; v7.5.0: 220k/220k on IO4, 70 mOhm, low-battery derate + shutdown)
// ============================================================================
// A 220k/220k divider on an ADC1 pin replaces the MAX17048 fuel gauge: $4 and a
// TDFN-8 nobody can hand-solder, gone. The thing a gauge IC buys you is IR
// compensation -- this cell sags ~70 mOhm x I under load, and in the plateau region
// a Li-ion curve is only ~7 mV per 1% SOC, so 4.8 A of LEDs would read ~30% low.
//
// We don't need the IC for that, because unlike a phone THIS firmware knows
// exactly what the strip is about to draw: sum the pixel buffer. So we measure
// the sagged voltage, add back I_est x R_pack, and filter. Poor-man's ModelGauge.
//
// Calibrate both constants from the bench: cfg.vbatCal against a meter,
// cfg.rPack from the sag between a dark strip and a white one.
namespace batt {
  float v = 0, vFilt = 0, iLed = 0, iBat = 0, vPin = 0, vRaw = 0;
  int   pct = -1;
  uint32_t lastT = 0, emptyT0 = 0;
  bool valid = false;                     // a cell is connected (reads above 2.5 V)

  // The strip class applies brightness at setPixelColor time, as Adafruit_NeoPixel does,
  // so the buffer already holds scaled values. Each byte at 255 is one 20 mA channel,
  // and both strips show the same picture.
  float stripAmps() {
    const uint8_t* px = strip.getPixels(); const uint8_t* rp = strip.rearPixels();   // v9.0.0: the rear strip can differ
    uint32_t sum = 0;
    for (uint16_t i = 0; i < (uint16_t)NUM_LEDS * 3; i++) sum += (uint32_t)px[i] + rp[i];
    return sum * (0.020f / 255.0f);
  }

  int socFromV(float vv) {                      // open-circuit Li-ion curve
    static const float V[] = {3.00f, 3.30f, 3.40f, 3.50f, 3.60f, 3.70f,
                              3.80f, 3.90f, 4.00f, 4.10f, 4.20f};
    static const int   P[] = {0, 5, 10, 20, 35, 50, 64, 77, 85, 92, 100};
    if (vv <= V[0]) return 0;
    for (uint8_t i = 1; i < 11; i++)
      if (vv < V[i]) return P[i-1] + (int)((vv - V[i-1]) / (V[i] - V[i-1]) * (P[i] - P[i-1]));
    return 100;
  }

  void tick(uint32_t now) {
    if (now - lastT < 500) return;
    lastT = now;
    vPin = vbatPinMv / 1000.0f;                            // v7.5.1: read by the sampler task
    vRaw = vPin * cfg.vbatCal;                             // undo the divider
    // 5 V-side amps: the lit pixels, plus every pixel's ~0.9 mA idle draw while the bus is on
    iLed = busOn ? stripAmps() + NUM_LEDS * NUM_STRIPS * 0.0009f : 0.0f;       // (a dark rear strip still idles)
    // the boost turns each 5 V amp into more cell amps: I_bat = 5 V x I / (V_cell x 92%)
    iBat = iLed * 5.0f / ((vRaw > 2.8f ? vRaw : 2.8f) * 0.92f);
    v = vRaw + iBat * (cfg.rPack / 1000.0f);               // add the IR drop back
    valid = vRaw > 2.5f;
    if (!valid) { vFilt = 0; pct = -1; emptyT0 = 0; return; }
    if (vFilt < 1.0f) vFilt = v; else vFilt += 0.10f * (v - vFilt);
    pct = socFromV(vFilt);

    // v7.5.0 low battery: under 3.30 V cap the brightness, so a sagging cell keeps the
    // boost's input in range (back at 3.40 V). Under 3.00 V for 10 s, loop() shuts down.
    bool lb = lowBatt ? (vFilt < 3.40f) : (vFilt < 3.30f);
    if (lb != lowBatt) { lowBatt = lb; applyBrightness(); }
    if (vFilt < 3.00f) { if (!emptyT0) emptyT0 = now; } else emptyT0 = 0;
  }
}

// ---- v8.0.0: the charger's two status lines, and a level that makes sense while charging ----
bool usbPresent()  { return digitalRead(PGOOD_PIN) == LOW; }
bool chargingNow() { return digitalRead(CHG_PIN) == LOW; }
namespace batt {
  // While charging, the charge current lifts the cell's terminal voltage (about 0.9 A x the
  // pack resistance in the constant-current stage, less and less in the 4.2 V stage), so the
  // plain reading runs high. Take that lift back off, and never show 100 % until the
  // charger itself says it has finished.
  const float CHARGE_A = 0.9f;
  int pctShown() {
    if (pct < 0) return -1;
    if (!usbPresent() || !chargingNow()) return pct;
    float lift = CHARGE_A * (cfg.rPack / 1000.0f);
    if (vFilt > 4.15f) lift *= (4.20f - vFilt) / 0.05f;
    if (lift < 0) lift = 0;
    int p = socFromV(vFilt - lift);
    return p > 99 ? 99 : p;
  }
}

// ============================================================================
// SENSING
// ============================================================================
uint32_t nS = 0;                     // app-logic passes
uint16_t rawFilt = 0;                // position in 0..4095 "virtual counts" (calibration units)
bool  present = false, prevPresent = false;
float ballP = -1.0f;                 // position in LEDs, lightly smoothed - games
float uiP   = 21.0f;                 // position in LEDs, smoothed more - menus

// ---- the TiltRail board's buffered ratiometric front end (v7.5.0) -------------
// Rail A runs from 3V3_SENSE through R8 (top) to R9 (bottom); the ball joins rail B (the
// wiper) to rail A. MCP6002 followers buffer the wiper (IO1) and the top of rail A (IO2),
// so position ~ wiper / top: supply droop, the ADC's reference and its gain all cancel.
// R9 holds the bottom of travel near 0.28 V, well clear of "ball off" (~0 V through R11's
// 1M bleed) - so the wiper's level, not its steadiness, decides "present".
//
// ---- v7.5.1: why sampling moved to its own task -------------------------------
// LumenChase v6 sampled the rail in a tight 2 kHz loop and its detection was solid.
// The OS kept that code but added an OLED whose every redraw blocks the loop ~25 ms,
// and it judged "present" by whether the last few milliseconds of readings agreed. The
// August roll tests measured 2-5 contact gaps per roll, 1-4.5 ms each, on clean track.
// With nothing loading the pickup those gaps were harmless; R11's bleed now pulls the
// reading toward 0 in each one. So: sample steadily on core 0, and judge 16 ms windows.

// ---- SENSE CORE (host-tested: the same code runs in a simulator) ----
const uint16_t TOP_MIN_MV = 2000;    // top below this: the sensor is off or still waking - ignore
const uint16_t PRESENT_MV = 140;     // wiper above this: touching (R9 end ~280 mV, ball off ~0)
uint16_t presentMv = PRESENT_MV;     // v8.0.0: the threshold in use (RAILS lowers it for a rail with a weak low end)
const uint32_t ARRIVE_MS  = 40;      // contact this long before the ball counts as placed
const uint32_t LEAVE_MS   = 250;     // no contact this long before it counts as lifted
const uint32_t GAP_FLAG_MS = 6;      // contact gaps this long are worth reporting (Rail Check)
const int      SENSE_WIN  = 16;      // samples per judgment = 16 ms at 1 kHz
#if RAILS_G2_GEOM
const float MM_PER_PX = 1000.0f / 144.0f;          // G2 and E2: the ball's travel matches the strip, 6.94 mm per LED
#else
const float MM_PER_PX = 268.0f / (NUM_LEDS - 1);   // ~6.38 mm of rail per LED
#endif
uint16_t sTop = 0, sWip = 0;         // the latest window: top, and the wiper while touching, mV
uint16_t sWmin = 0, sWmax = 0;       // the latest window's lowest and highest wiper sample, mV
bool ratioOK = false;
bool contact = false;                // the latest window shows the ball touching both rails
float rawP = -1.0f;                  // position from the latest window, LEDs, unsmoothed
uint32_t gapSamples = 0;             // samples lost to contact gaps while the ball was present
uint32_t gapEvents = 0;              // contact gaps of GAP_FLAG_MS or longer
// v8.1.0: contact quality. A sample is "sagged" when it touches but reads well under its
// window's level: the contact's resistance, against R11's bleed, pulled it down.
const float    SAG_FRAC   = 0.06f;   // sagged = more than 6 % under the window's level...
const uint16_t SAG_MIN_MV = 30;      // ...and more than 30 mV (a fast ball moves the level 25 mV in a window)
const float    MOVING_LPS = 2.0f;    // LEDs per second (14 mm/s): faster than this counts as rolling
float ballV = 0;                     // the ball's speed, LEDs per second, + toward the tail: the slope of ballP, smoothed over 50 ms
uint16_t sWmed = 0;                  // the latest window: the median of its touching samples, mV
uint32_t sagSamples = 0;             // touching samples that sagged, while the ball was present
uint32_t gapLongest = 0;             // the longest contact gap since something last zeroed this, ms
uint32_t rollSamples = 0;            // samples taken while the ball was present and rolling
uint32_t rollBad = 0;                // of those: lost to a gap, or sagged
float    sagSum = 0; uint32_t sagWindows = 0;   // 1 - median / level, summed over rolling windows
// the contact score: the share of rolling samples that were neither a gap nor sagged
float contactScore(uint32_t samples, uint32_t bad) { return samples ? 100.0f * (1.0f - (float)bad / (float)samples) : 100.0f; }
// console L (v8.1.0): a few seconds of raw samples, copied out of the ring as they arrive
uint16_t *capT = nullptr, *capW = nullptr;
uint32_t capN = 0, capLen = 0;

// the sampler task (core 0) writes here; updateSense() (core 1) reads
const int SAMP_RING = 128;           // the last 128 ms
volatile uint16_t ringT[SAMP_RING], ringW[SAMP_RING];
volatile uint32_t ringN = 0;         // samples written so far

// v8.0.0: the calibration in use - the counts read with the ball resting against the left
// end stop (calA) and the right one (calB). RAILS sets them: from the fitted rail module's
// saved calibration, from an estimate when there is none, or from cfg.c0 / c1 in RAW mode.
float calA = 3950.0f, calB = 450.0f;
float countsToLeds(float c) {
  float den = calB - calA;
  if (fabsf(den) < 1.0f) den = -4095.0f;               // a broken calibration: use the default span
  return (c - calA) * ((NUM_LEDS - 1) + 2.0f * END_REST_OVER) / den - END_REST_OVER;
}

uint16_t medianOf(uint16_t* a, int n) {               // sorts a[] in place
  for (int i = 1; i < n; i++) {
    uint16_t v = a[i]; int j = i - 1;
    while (j >= 0 && a[j] > v) { a[j + 1] = a[j]; j--; }
    a[j + 1] = v;
  }
  return n > 0 ? a[n / 2] : 0;
}
// v8.1.0: the level of a window of touching samples, a[] sorted by medianOf(). Contact
// resistance and contact gaps only ever pull a sample DOWN (R11 bleeds the pickup toward
// 0 V), so the truest samples are the high ones. Take the third highest of 16 (one in
// eight is skipped, so a single noise spike can't set the level).
uint16_t levelOf(const uint16_t* a, int n) {
  if (n <= 0) return 0;
  int skip = n >= 8 ? n / 8 : (n >= 3 ? 1 : 0);
  return a[n - 1 - skip];
}

// "1-euro" filter (Casiez et al., CHI 2012): a low-pass whose cutoff rises with speed -
// heavy smoothing when the ball is nearly still, little lag when it moves.
struct OneEuro {
  float minCut, beta, dCut;          // Hz, Hz per (LED/s), Hz
  float x = 0, dx = 0; bool on = false;
  OneEuro(float m, float b, float d) : minCut(m), beta(b), dCut(d) {}
  static float alpha(float cut, float dt) { float r = 6.2831853f * cut * dt; return r / (r + 1.0f); }
  void reset(float v) { x = v; dx = 0; on = true; }
  float step(float v, float dt) {
    if (!on) { reset(v); return x; }
    dx += alpha(dCut, dt) * ((v - x) / dt - dx);
    x  += alpha(minCut + beta * fabsf(dx), dt) * (v - x);
    return x;
  }
};
OneEuro gameF(3.0f, 0.15f, 2.0f);    // ballP: games - quick
OneEuro menuF(1.0f, 0.05f, 1.0f);    // uiP: menus - steady

// Digest the samples taken since the last call; true when there were new ones.
bool updateSense() {
  static uint32_t seen = 0, acqT0 = 0, lastContactMs = 0, lastStepUs = 0, gapRun = 0;
  static uint16_t lastWtouch = 0;
  uint32_t n = ringN;
  __sync_synchronize();                               // the count before the data it covers
  if (n == seen) return false;

  // contact gaps among the new samples: under half the touching level (or PRESENT_MV)
  uint32_t first = (n - seen > (uint32_t)SAMP_RING) ? n - SAMP_RING : seen;
  bool rolling = present && fabsf(ballV) > MOVING_LPS;
  if (present) {
    uint16_t gapMv = lastWtouch / 2 > presentMv ? lastWtouch / 2 : presentMv;
    uint16_t sagTol = (uint16_t)(lastWtouch * SAG_FRAC) > SAG_MIN_MV ? (uint16_t)(lastWtouch * SAG_FRAC) : SAG_MIN_MV;
    uint16_t sagMv = lastWtouch > sagTol ? lastWtouch - sagTol : 0;
    for (uint32_t i = first; i < n; i++) {
      uint16_t v = ringW[i % SAMP_RING];
      bool bad = false;
      if (v < gapMv) { gapSamples++; gapRun++; if (gapRun > gapLongest) gapLongest = gapRun; bad = true; }
      else {
        if (gapRun >= GAP_FLAG_MS) gapEvents++;
        gapRun = 0;
        if (v < sagMv) { sagSamples++; bad = true; }
      }
      if (rolling) { rollSamples++; if (bad) rollBad++; }
    }
  } else gapRun = 0;
  if (capT && capN < capLen)                           // console L: keep the raw samples
    for (uint32_t i = first; i < n && capN < capLen; i++) { capT[capN] = ringT[i % SAMP_RING]; capW[capN] = ringW[i % SAMP_RING]; capN++; }
  seen = n;

  // judge the latest window
  int m = n < (uint32_t)SENSE_WIN ? (int)n : SENSE_WIN;
  uint16_t t[SENSE_WIN], w[SENSE_WIN], wt[SENSE_WIN];
  uint16_t wmin = 65535, wmax = 0;
  for (int i = 0; i < m; i++) {
    uint32_t j = (n - 1 - i) % SAMP_RING;
    t[i] = ringT[j]; w[i] = ringW[j];
    if (w[i] > wmax) wmax = w[i];
    if (w[i] < wmin) wmin = w[i];
  }
  sWmin = wmin; sWmax = wmax;
  uint16_t thr = wmax / 2 > presentMv ? wmax / 2 : presentMv;
  int mt = 0;
  for (int i = 0; i < m; i++) if (w[i] >= thr) wt[mt++] = w[i];
  sTop = medianOf(t, m);
  ratioOK = sTop >= TOP_MIN_MV;
  bool c = ratioOK && mt >= 3 && mt * 4 >= m;         // touching in at least a quarter of it
  if (c) {                                            // v8.1.0: the window's level is a high sample, not the median
    sWmed = medianOf(wt, mt);
    sWip = levelOf(wt, mt);
    if (rolling && sWip > 0) { sagSum += 1.0f - (float)sWmed / (float)sWip; sagWindows++; }
  } else sWip = sWmed = medianOf(w, m);
  if (c) {
    lastWtouch = sWip;
    float counts = cfg.ratio ? (float)sWip / (float)sTop * 4095.0f
                             : (sWip >= 3100 ? 4095.0f : sWip * 4095.0f / 3100.0f);  // RAW: wiper alone
    if (counts > 4095.0f) counts = 4095.0f;
    rawFilt = (uint16_t)(counts + 0.5f);
    rawP = countsToLeds(counts);
  }
  contact = c;

  // presence with hysteresis: a gap never reads as "the ball was lifted"
  uint32_t now = millis(), us = micros();
  if (c) {
    lastContactMs = now;
    if (!present) {
      if (!acqT0) acqT0 = now;
      if (now - acqT0 >= ARRIVE_MS) {
        present = true; acqT0 = 0;
        gameF.reset(rawP); menuF.reset(rawP); ballP = uiP = rawP; lastStepUs = us; ballV = 0;
      }
    }
  } else {
    acqT0 = 0;
    if (present && now - lastContactMs >= LEAVE_MS) present = false;
  }
  // smooth only real readings; through a gap the last position holds
  if (present && c) {
    float dt = (us - lastStepUs) / 1e6f;
    if (dt < 0.0005f) dt = 0.0005f;
    if (dt > 0.1f) dt = 0.1f;
    lastStepUs = us;
    float was = ballP;
    ballP = gameF.step(rawP, dt);
    uiP   = menuF.step(rawP, dt);
    ballV += (dt / (dt + 0.05f)) * ((ballP - was) / dt - ballV);       // v8.1.0
  }
  prevPresent = present;
  return true;
}
// ---- END SENSE CORE ----

static_assert(configTICK_RATE_HZ == 1000, "the rail sampler assumes a 1 ms FreeRTOS tick");
// one sample (v8.0.0: split out of the task so the host simulator can call it too)
void samplerOnce() {
  static uint32_t k = 0;
  uint16_t tt = analogReadMilliVolts(SENSE_TOP);
  uint16_t ww = analogReadMilliVolts(SENSE);
  uint32_t n = ringN;
  ringT[n % SAMP_RING] = tt;
  ringW[n % SAMP_RING] = ww;
  __sync_synchronize();                               // the data before the count, for core 1
  ringN = n + 1;
  if (++k % 50 == 0) vbatPinMv = analogReadMilliVolts(VBAT);     // the battery, every 50 ms
}
void samplerTask(void*) {
  TickType_t last = xTaskGetTickCount();
  for (;;) {
    samplerOnce();
    xTaskDelayUntil(&last, 1);                        // 1 kHz
  }
}
// Every ADC read in the firmware happens in this one task, so no two can collide.
void samplerBegin() {
  xTaskCreatePinnedToCore(samplerTask, "rail", 4096, nullptr, 3, nullptr, 0);
}

// ============================================================================
// RAILS - which rail module is fitted, and its calibration (v8.0.0)
// ============================================================================
// A G2's rail module can be swapped, and every printed rail has its own resistance, so a
// calibration belongs to one module. The firmware can tell modules apart with no ball on
// the rails: rail A sits between R8 (to 3.3 V) and R9 (to ground), so the voltage at its
// top, which the sampler already reads on IO2, depends on the rail's resistance
// (4.96 k reads about 2.60 V and 6.61 k about 2.73 V on the factory R8 / R9). That reading
// is the module's "fingerprint".
//
//   - Up to 4 modules keep a calibration each (plus the one before it, for Undo).
//   - At boot the fingerprint picks the matching module. No match -> Calibrate runs
//     before anything else. So does a first boot.
//   - The top voltage also follows the 3.3 V rail, which sags when the cell is nearly
//     flat. Below 3.55 V on battery the fingerprint isn't trusted: the module used last
//     is kept.
//   - Position itself stays ratiometric (wiper / top), so a wrong match costs little:
//     30 % more rail resistance moves the low end by under 1 LED.
//   - With nothing saved, an estimate made from the fingerprint stands in, so the ball's
//     light is roughly right even before the first calibration.
namespace rails {
  const int SLOTS = 4;
  const uint16_t FP_TOL_MV   = 45;      // a module matches within this (about 9 % of rail resistance)
  const uint16_t TOP_OPEN_MV = 2950;    // top above this: no rail fitted, or R8 / R9 far too small for it
  const float    FP_TRUST_V  = 3.55f;   // on battery, the fingerprint is believed above this
  const float    EST_HI = 0.965f;       // wiper / top with the ball at the head (R8) end stop
  const float    EST_R9_OVER_R8 = 0.33f;  // every row of the README's jumper table keeps about this ratio

  struct Slot {
    uint16_t fp;                         // top of rail A in mV when calibrated; 0 = empty
    float a, b;                          // counts with the ball resting at the left / right end stop
    float pa, pb;                        // the calibration before this one (equal = none)
    uint16_t lowMv;                      // the wiper in mV at the weaker end, for the presence threshold
    uint32_t stamp;                      // boot count when last used: the oldest slot is reused first
  };
  Slot slot[SLOTS];
  int active = -1, lastActive = -1;
  uint32_t boots = 0;
  enum : uint8_t { ST_UNKNOWN, ST_OK, ST_NEED_CAL, ST_OPEN, ST_SENSOR_OFF, ST_ESTIMATE, ST_RAW };
  uint8_t state = ST_UNKNOWN;
  bool firstEver = false;                // NEED_CAL because nothing was ever saved (not a new module)
  uint16_t topNow = 0;                   // the latest steady reading of rail A's top, mV
  uint32_t oddT0 = 0;                    // runtime watch: since when the top has disagreed with `state`

  void key(char* k, const char* base, int i) { snprintf(k, 8, "%s%d", base, i); }

  void load() {
    char k[8];
    prefs.begin("rails", false);
    boots = prefs.getUInt("boots", 0) + 1;
    prefs.putUInt("boots", boots);
    lastActive = prefs.getChar("act", -1);
    for (int i = 0; i < SLOTS; i++) {
      key(k, "fp", i); slot[i].fp = prefs.getUShort(k, 0);
      key(k, "a", i);  slot[i].a  = prefs.getFloat(k, 0);
      key(k, "b", i);  slot[i].b  = prefs.getFloat(k, 0);
      key(k, "pa", i); slot[i].pa = prefs.getFloat(k, 0);
      key(k, "pb", i); slot[i].pb = prefs.getFloat(k, 0);
      key(k, "mv", i); slot[i].lowMv = prefs.getUShort(k, 0);
      key(k, "st", i); slot[i].stamp = prefs.getUInt(k, 0);
      if (fabsf(slot[i].a - slot[i].b) < 400.0f) slot[i].fp = 0;      // not a usable calibration
    }
    prefs.end();
    if (lastActive >= SLOTS || (lastActive >= 0 && !slot[lastActive].fp)) lastActive = -1;
  }
  void saveSlot(int i) {
    char k[8];
    uint8_t keep = crumb; crumb = CR_SAVE;
    prefs.begin("rails", false);
    key(k, "fp", i); prefs.putUShort(k, slot[i].fp);
    key(k, "a", i);  prefs.putFloat(k, slot[i].a);
    key(k, "b", i);  prefs.putFloat(k, slot[i].b);
    key(k, "pa", i); prefs.putFloat(k, slot[i].pa);
    key(k, "pb", i); prefs.putFloat(k, slot[i].pb);
    key(k, "mv", i); prefs.putUShort(k, slot[i].lowMv);
    key(k, "st", i); prefs.putUInt(k, slot[i].stamp);
    prefs.putChar("act", (int8_t)active);
    prefs.end();
    crumb = keep;
  }
  void saveActive() {
    if (active == lastActive) return;
    lastActive = active;
    prefs.begin("rails", false); prefs.putChar("act", (int8_t)active); prefs.end();
  }
  int used() { int n = 0; for (int i = 0; i < SLOTS; i++) if (slot[i].fp) n++; return n; }
  void eraseAll() {
    prefs.begin("rails", false); prefs.clear(); prefs.putUInt("boots", boots); prefs.end();
    memset(slot, 0, sizeof slot);
    active = lastActive = -1;
  }

  // the saved module closest to this top voltage; -1 when none is within `tol`
  int match(uint16_t top, uint16_t tol) {
    int best = -1; uint16_t bestD = 65535;
    for (int i = 0; i < SLOTS; i++) {
      if (!slot[i].fp) continue;
      uint16_t d = slot[i].fp > top ? slot[i].fp - top : top - slot[i].fp;
      if (d <= tol && d < bestD) { bestD = d; best = i; }
    }
    return best;
  }

  // Where the two end stops should read, worked out from the fingerprint alone.
  // top / 3.3 V = (rail + R9) / (R8 + rail + R9), and the low end reads R9 / (rail + R9).
  void estimate(uint16_t top, float& a, float& b) {
    float t = top / 3300.0f;
    if (t < 0.55f) t = 0.55f;
    if (t > 0.88f) t = 0.88f;
    float lo = EST_R9_OVER_R8 * (1.0f - t) / t + 0.012f;      // + the bit of rail beyond the end stop
    a = EST_HI * 4095.0f;                                     // left = head = R8 end: the high reading
    b = lo * 4095.0f;
  }

  // The presence threshold: 140 mV, lowered only for a rail whose weak end sits close to it.
  uint16_t presenceFor(uint16_t lowMv) {
    if (!lowMv || lowMv >= 210) return PRESENT_MV;
    uint16_t t = (uint16_t)(lowMv * 0.67f);
    return t < 90 ? 90 : t;
  }

  // Hand the sense core the calibration that goes with the current state.
  void apply() {
    if (!cfg.ratio) { calA = cfg.c0; calB = cfg.c1; presentMv = PRESENT_MV; return; }
    if (active >= 0) { calA = slot[active].a; calB = slot[active].b; presentMv = presenceFor(slot[active].lowMv); return; }
    estimate((topNow >= TOP_MIN_MV && topNow <= TOP_OPEN_MV) ? topNow : 2560, calA, calB);
    presentMv = PRESENT_MV;
  }

  bool fpTrusted() {
    if (digitalRead(PGOOD_PIN) == LOW) return true;            // on USB the 3.3 V rail is solid
    float v = vbatPinMv / 1000.0f * cfg.vbatCal;
    return v < 2.5f || v >= FP_TRUST_V;                        // under 2.5 V: no cell reading at all
  }

  // Decide the state from a steady top reading.
  void evaluate(uint16_t top) {
    topNow = top; oddT0 = 0; firstEver = false;
    if (!cfg.ratio) { state = ST_RAW; active = -1; apply(); return; }
    if (top < TOP_MIN_MV)  { state = ST_SENSOR_OFF; active = -1; apply(); return; }
    if (top > TOP_OPEN_MV) { state = ST_OPEN; active = -1; apply(); return; }
    int m;
    if (fpTrusted()) m = match(top, FP_TOL_MV);
    else m = lastActive >= 0 ? lastActive : match(top, 400);
    if (m >= 0) {
      active = m; state = ST_OK;
      bool dirty = false;
      if (slot[m].stamp != boots) { slot[m].stamp = boots; dirty = (boots % 8 == 0); }
      if (fpTrusted()) {                                       // follow slow drift (temperature, wear)
        uint16_t f = (uint16_t)((slot[m].fp * 3UL + top + 2) / 4);
        if (abs((int)f - (int)slot[m].fp) >= 4) { slot[m].fp = f; dirty = true; }
      }
      if (dirty) saveSlot(m); else saveActive();
    } else {
      active = -1; state = ST_NEED_CAL; firstEver = (used() == 0);
    }
    apply();
  }

  // Read the top for 0.2 s and evaluate. setup() calls this once the sampler is running.
  void bootCheck() {
    uint32_t sum = 0, n = 0, t0 = millis();
    while (millis() - t0 < 200) { if (updateSense()) { sum += sTop; n++; } delay(2); }
    evaluate(n ? (uint16_t)(sum / n) : 0);
  }

  // Keep a new calibration: in the module's own slot if it has one, else in a free slot,
  // else over the one used longest ago.
  void store(uint16_t top, float a, float b, uint16_t lowMv) {
    int m = match(top, FP_TOL_MV);
    if (m < 0 && !fpTrusted() && lastActive >= 0) m = lastActive;
    if (m >= 0) { slot[m].pa = slot[m].a; slot[m].pb = slot[m].b; if (fpTrusted()) slot[m].fp = top; }
    else {
      for (int i = 0; i < SLOTS && m < 0; i++) if (!slot[i].fp) m = i;
      if (m < 0) { m = 0; for (int i = 1; i < SLOTS; i++) if (slot[i].stamp < slot[m].stamp) m = i; }
      slot[m].fp = top; slot[m].pa = slot[m].pb = 0;
    }
    slot[m].a = a; slot[m].b = b; slot[m].lowMv = lowMv; slot[m].stamp = boots;
    active = m; state = ST_OK; lastActive = m;
    saveSlot(m);
    apply();
  }
  bool canUndo() { return active >= 0 && fabsf(slot[active].pa - slot[active].pb) >= 400.0f; }
  bool undo() {
    if (!canUndo()) return false;
    Slot& s = slot[active];
    float ta = s.a, tb = s.b; s.a = s.pa; s.b = s.pb; s.pa = ta; s.pb = tb;
    saveSlot(active); apply();
    return true;
  }

  // While the main menu is up: notice a module being unplugged or plugged in.
  void watch(uint32_t now) {
    static uint32_t lastT = 0;
    if (now - lastT < 500 || !cfg.ratio) return;
    lastT = now;
    topNow = sTop;
    bool open = sTop > TOP_OPEN_MV, off = sTop < TOP_MIN_MV;
    bool agrees = (state == ST_OPEN) ? open : (state == ST_SENSOR_OFF) ? off : (!open && !off);
    if (agrees) { oddT0 = 0; return; }
    if (!oddT0) { oddT0 = now; return; }
    if (now - oddT0 >= 1500) evaluate(sTop);
  }

  void print() {
    Serial.printf("\nrails: state %u, active slot %d, top now %u mV, boot %lu\n",
                  state, active, topNow, (unsigned long)boots);
    for (int i = 0; i < SLOTS; i++)
      if (slot[i].fp) Serial.printf("  slot %d: top %u mV  left %.0f  right %.0f  low end %u mV  (before: %.0f / %.0f)\n",
                                    i, slot[i].fp, slot[i].a, slot[i].b, slot[i].lowMv, slot[i].pa, slot[i].pb);
    Serial.printf("  in use: left %.0f  right %.0f  presence above %u mV   RAW pair: %.0f / %.0f\n",
                  calA, calB, presentMv, cfg.c0, cfg.c1);
  }
}

// ---- bench console (Serial Monitor, 115200, native USB port) ---------------
//   d  toggle the 1 Hz stats line: raw vs smoothed noise, contact %, LED current
//   p  toggle a 100 Hz stream for Tools > Serial Plotter (wiper, its window min/max,
//      top, position x50, smoothed x50, present) - roll the ball and watch
//   t  LED test: 20 s of dark / white alternating every 2 s, ball held still mid-rail;
//      prints how far the reading moves when the strips light up
//   r  toggle RATIO <-> RAW front end  (each keeps its own calibration)
//   v  toggle the 1 Hz battery line  (set USE_MAX17048=1 to log the gauge beside it)
//   q  roll test: one line per roll of the ball (v8.1.0)      L  record 6 s of raw samples as CSV (v8.1.0)
//   c  print the rail calibrations (every saved rail module, and the one in use)
//   C  start Calibrate (v8.0.0)      X  erase every saved rail calibration (v8.0.0)
//   y  play the Music test scale, to tune the G2 buzzer's Music constants (v8.0.0)
//   m<volts>  VBAT calibration: meter across the junction nuts at rest, type e.g. m3.531
//   k<mOhm>   pack resistance for the IR correction, e.g. k70
//   U  update key self-test (v9.0.0)
//   K  Score Sync signing self-test (v9.1.0)
//   S  sleep now (move the device to wake it)      h  this list
namespace bench {
  bool stats = false, battLog = false, plot = false, scaleRequest = false;
  double sum = 0, sum2 = 0, rsum = 0, rsum2 = 0; uint32_t n = 0;
  float pmin = 1e9f, pmax = -1e9f;
  uint32_t t0 = 0, plotT = 0, gap0 = 0, ring0 = 0, roll0 = 0, rollBad0 = 0;

  void reset() {
    sum = 0; sum2 = 0; rsum = 0; rsum2 = 0; n = 0; pmin = 1e9f; pmax = -1e9f;
    gap0 = gapSamples; ring0 = ringN; roll0 = rollSamples; rollBad0 = rollBad;
  }

  // ---- q: the roll test (v8.1.0). One line for every roll of the ball: how good the
  // contact was while it moved, and how far the reading then moved once the ball rested.
  // A reading that moves after the ball has stopped is the contact bedding in: that
  // distance is how far off the light was while the ball rolled. ----
  bool rollTest = false;
  struct Roll {
    bool on = false; uint32_t startT0 = 0, stopT0 = 0, t0 = 0, n = 0;
    float p0 = 0;
    uint32_t samp0 = 0, bad0 = 0, gapEv0 = 0, sagW0 = 0; float sagSum0 = 0;
    float d1 = 0, d2 = 0; int dn = 0; double noise2 = 0; uint32_t noiseN = 0, decT = 0;
    // after the roll: watching the reading settle
    bool settling = false; uint32_t settleT0 = 0; float pStop = 0; uint32_t num = 0;
    // where the ball was over the last 0.6 s, every 50 ms: a roll starts and stops on how far
    // it has really traveled in that time, so jitter in the reading can't keep a roll "going"
    float hist[12]; int hn = 0; uint32_t histT = 0;
  } roll;
  void rollTick(uint32_t now) {
    if (!rollTest) return;
    if (!present) roll.hn = 0;
    else if (now - roll.histT >= 50) {
      roll.histT = now;
      if (roll.hn < 12) roll.hist[roll.hn++] = ballP;
      else { memmove(roll.hist, roll.hist + 1, 11 * sizeof(float)); roll.hist[11] = ballP; }
    }
    float speed = (present && roll.hn >= 6) ? fabsf(ballP - roll.hist[0]) / (0.05f * (roll.hn - 1)) : 0;   // LEDs per second
    if (roll.settling) {
      // (the reading creeping while the contact beds in is not a new roll: only the ball
      // being lifted, or the reading going 8 LEDs away, ends the wait early)
      if (!present || fabsf(ballP - roll.pStop) > 8.0f) roll.settling = false;
      else if (now - roll.settleT0 >= 2500) {
        roll.settling = false;
        float mv = roll.pStop - ballP;                                // + = the reading moved toward LED 0 (the head end)
        Serial.printf("     roll %lu at rest for 2.5 s: the reading moved %+.2f LED (%+.1f mm; + is toward LED 0), now at LED %.1f\n",
                      (unsigned long)roll.num, mv, mv * MM_PER_PX, ballP);
      }
      if (roll.settling) return;
    }
    if (!roll.on) {
      if (present && speed > 4.0f) { if (!roll.startT0) roll.startT0 = now; } else roll.startT0 = 0;
      if (roll.startT0 && now - roll.startT0 >= 150) {
        roll.on = true; roll.t0 = roll.startT0 - 50 * (roll.hn - 1); roll.startT0 = 0; roll.stopT0 = 0;
        roll.p0 = roll.hist[0];                                          // it began where the ball was 0.6 s ago
        roll.samp0 = rollSamples; roll.bad0 = rollBad; roll.gapEv0 = gapEvents; roll.sagW0 = sagWindows; roll.sagSum0 = sagSum;
        gapLongest = 0; roll.dn = 0; roll.noise2 = 0; roll.noiseN = 0; roll.decT = now;
      }
      return;
    }
    // noise with the motion taken out: the second difference of readings 16 ms apart
    // (a steady or steadily changing speed gives about 0; independent noise gives sqrt(6) x its sd)
    if (present && contact && now - roll.decT >= 16) {
      roll.decT = now;
      if (roll.dn >= 2) { float dd = rawP - 2.0f * roll.d1 + roll.d2; roll.noise2 += (double)dd * dd; roll.noiseN++; }
      roll.d2 = roll.d1; roll.d1 = rawP; if (roll.dn < 2) roll.dn++;
    }
    bool slow = !present || speed < MOVING_LPS;
    if (!slow) { roll.stopT0 = 0; return; }
    if (!roll.stopT0) roll.stopT0 = now;
    if (present && now - roll.stopT0 < 300) return;
    roll.on = false;
    uint32_t ms = roll.stopT0 - roll.t0, sm = rollSamples - roll.samp0, bd = rollBad - roll.bad0, sw = sagWindows - roll.sagW0;
    float net = fabsf(ballP - roll.p0);
    if (ms < 400 || net < 3.0f) return;                              // a twitch, not a roll
    roll.num++;
    float noise = roll.noiseN ? (float)sqrt(roll.noise2 / roll.noiseN) / 2.449f : 0;
    Serial.printf("ROLL %lu: %.1f s, LED %.1f -> %.1f, %.0f LED/s | contact score %.1f %% | gaps of 6 ms+ %lu (longest %lu ms) | "
                  "sag %.1f %% | noise %.2f LED (%.1f mm)\n",
                  (unsigned long)roll.num, ms / 1000.0f, roll.p0, ballP, ms ? net * 1000.0f / ms : 0.0f,
                  contactScore(sm, bd), (unsigned long)(gapEvents - roll.gapEv0), (unsigned long)gapLongest,
                  sw ? 100.0f * (sagSum - roll.sagSum0) / sw : 0.0f, noise, noise * MM_PER_PX);
    if (present) { roll.settling = true; roll.settleT0 = now; roll.pStop = ballP; }
  }

  // ---- L: raw capture (v8.1.0). 6 s of top and wiper samples at 1 kHz, then printed as
  // CSV with the numbers needed to work the position out again on a computer. ----
  const uint32_t CAP_SAMPLES = 6000;
  void captureStart() {
    if (capT) { Serial.println("\n>> a capture is already running"); return; }
    uint16_t* a = (uint16_t*)malloc(CAP_SAMPLES * sizeof(uint16_t));
    uint16_t* b = (uint16_t*)malloc(CAP_SAMPLES * sizeof(uint16_t));
    if (!a || !b) { free(a); free(b); Serial.println("\n>> capture: not enough memory"); return; }
    capN = 0; capLen = CAP_SAMPLES; capW = b; capT = a;               // capT last: it switches the capture on
    Serial.println("\n>> capture: recording 6 s now - roll the ball");
  }
  void captureService() {
    if (!capT || capN < capLen) return;
    guardPause(true);                                                // printing 6,000 lines takes a second or two
    Serial.println("#TILTRAIL-CAPTURE 1");
    Serial.printf("#fw=%s,rate_hz=1000,samples=%lu,ratio=%d,calA=%.1f,calB=%.1f,present_mV=%u,leds=%d,end_rest_over=%.2f,mm_per_led=%.3f\n",
                  FW_VERSION, (unsigned long)capN, (int)cfg.ratio, calA, calB, presentMv, NUM_LEDS, END_REST_OVER, MM_PER_PX);
    Serial.println("#top_mV,wiper_mV");
    uint32_t dumpT0 = millis(); bool cut = false;
    for (uint32_t i = 0; i < capN; i++) {
      Serial.printf("%u,%u\n", capT[i], capW[i]);
      if ((i & 255) == 255) { Serial.flush(); loopBeatMs = millis(); }
      if (millis() - dumpT0 > 15000) { cut = true; break; }          // nobody is reading the port: give up
    }
    Serial.println(cut ? "#CUT SHORT" : "#END");
    uint16_t* a = capT; capT = nullptr; free(a); free(capW); capW = nullptr; capN = capLen = 0;
    guardPause(false);
  }

  void sample() {                     // once per new window
    rollTick(millis());
    if (!present) return;
    sum += ballP; sum2 += (double)ballP * ballP;
    rsum += rawP; rsum2 += (double)rawP * rawP; n++;
    if (rawP < pmin) pmin = rawP;
    if (rawP > pmax) pmax = rawP;
  }

  // ---- t: does lighting the strips move the reading? ----
  bool ledTest = false;
  uint32_t ltT0 = 0, ltFrame = 0; int ltPhase = -1;
  double ltSum[2], ltSum2[2]; uint32_t ltN[2];
  void ledTestStart(uint32_t now) {
    ledTest = true; ltT0 = now; ltFrame = 0; ltPhase = -1;
    memset(ltSum, 0, sizeof ltSum); memset(ltSum2, 0, sizeof ltSum2); memset(ltN, 0, sizeof ltN);
    Serial.println("\n>> LED test: hold the ball still mid-rail. 20 s, dark and white alternating every 2 s");
  }
  void ledTestTick(uint32_t now, bool fresh) {
    uint32_t el = now - ltT0;
    int phase = el / 2000;
    if (phase >= 10) {
      ledTest = false;
      applyBrightness(); strip.clear(); strip.show();
      double m0 = ltN[0] ? ltSum[0] / ltN[0] : 0, m1 = ltN[1] ? ltSum[1] / ltN[1] : 0;
      double v0 = ltN[0] ? ltSum2[0] / ltN[0] - m0 * m0 : 0, v1 = ltN[1] ? ltSum2[1] / ltN[1] - m1 * m1 : 0;
      Serial.printf(">> dark   P=%7.3f  sd=%5.3f px  (n=%lu)\n", m0, v0 > 0 ? sqrt(v0) : 0.0, (unsigned long)ltN[0]);
      Serial.printf(">> white  P=%7.3f  sd=%5.3f px  (n=%lu)\n", m1, v1 > 0 ? sqrt(v1) : 0.0, (unsigned long)ltN[1]);
      if (ltN[0] < 100 || ltN[1] < 100) Serial.println(">> not enough readings - was the ball on the rails the whole time?");
      else Serial.printf(">> white minus dark = %+.3f px = %+.2f mm  (under 0.2 px: the LEDs don't disturb the rail)\n",
                         m1 - m0, (m1 - m0) * MM_PER_PX);
      return;
    }
    bool white = phase & 1;
    if (phase != ltPhase) { ltPhase = phase; Serial.printf(">> %s\n", white ? "white" : "dark"); }
    if (now - ltFrame >= 25) {
      ltFrame = now;
      strip.setBrightness(clampBright(255));          // the brightness cap: the worst case
      strip.clear();
      if (white) for (int i = 0; i < NUM_LEDS; i++) strip.setPixelColor(i, DualStrip::Color(255, 255, 255));
      strip.show();
    }
    if (fresh && present && el % 2000 >= 1000) {      // the settled second half of each phase
      int k = white ? 1 : 0;
      ltSum[k] += rawP; ltSum2[k] += (double)rawP * rawP; ltN[k]++;
    }
  }

  void help() {
    Serial.println("\nTiltRail OS console: d stats | q roll test | L raw capture (6 s) | p plotter | t LED test | "
                   "r ratio/raw | v battery | c calibration | C calibrate | X erase calibrations | y music scale | "
                   "m3.531 VBAT cal | k70 pack mOhm | U update key test | K sync signing test | S sleep | h help");
  }

  void service(uint32_t now) {
    while (Serial.available()) {
      char ch = Serial.read();
      if (ch == 'r') {
        cfg.ratio = cfg.ratio ? 0 : 1; cfgSave(); reset(); t0 = now;
        rails::evaluate(sTop);
        Serial.printf("\n>> %s   cal %.0f -> %.0f%s\n",
          cfg.ratio ? "RATIOMETRIC (wiper / top)" : "RAW (wiper alone)",
          calA, calB, (cfg.ratio && rails::active < 0) ? "   [no saved calibration for these rails]" : "");
      } else if (ch == 'd') {
        stats = !stats; reset(); t0 = now;
        Serial.println(stats ? "\n>> stats ON  (hold the ball still, or roll it)" : "\n>> stats OFF");
      } else if (ch == 'q') {
        rollTest = !rollTest; roll = Roll();
        Serial.println(rollTest ? "\n>> roll test ON: roll the ball, then let it rest 3 s. One line per roll"
                                : "\n>> roll test OFF");
      } else if (ch == 'L') {
        captureStart();
      } else if (ch == 'p') {
        plot = !plot; plotT = now;
        if (!plot) Serial.println("\n>> plot OFF");
      } else if (ch == 't') {
        if (!ledTest) ledTestStart(now);
      } else if (ch == 'v') {
        battLog = !battLog; t0 = now;
        Serial.println(battLog ? "\n>> battery log ON" : "\n>> battery log OFF");
      } else if (ch == 'c') {
        rails::print();
        Serial.printf("  mode %s   VBAT cal %.4f   pack R %.0f mOhm\n",
                      cfg.ratio ? "RATIO" : "RAW", cfg.vbatCal, cfg.rPack);
      } else if (ch == 'C') {
        Serial.println("\n>> starting Calibrate");
        calRequest = true;
      } else if (ch == 'X') {
        eraseRequest = true;
      } else if (ch == 'y') {
        scaleRequest = true;
      } else if (ch == 'm') {
        float volts = Serial.parseFloat();
        if (volts > 2.5f && volts < 4.5f && batt::vPin > 0.5f) {
          cfg.vbatCal = volts / batt::vPin; cfgSave();
          Serial.printf("\n>> VBAT cal = %.4f  (meter %.3f V / pin %.3f V)\n", cfg.vbatCal, volts, batt::vPin);
        } else Serial.println("\n>> usage: m3.531 - your meter across the junction nuts, LEDs dark");
      } else if (ch == 'k') {
        float mo = Serial.parseFloat();
        if (mo >= 10.0f && mo <= 300.0f) { cfg.rPack = mo; cfgSave(); Serial.printf("\n>> pack R = %.0f mOhm\n", mo); }
        else Serial.println("\n>> usage: k70 - milliohms, 10 to 300");
      } else if (ch == 'K') {
        syncTestRequest = true;
      } else if (ch == 'U') {
        keyTestRequest = true;
      } else if (ch == 'S') {
        Serial.println("\n>> going to sleep - move the device to wake it");
        sleepRequest = true;
      } else if (ch == 'h' || ch == '?') {
        help();
      }
    }
    captureService();
    // Serial Plotter: label:value pairs, 100 lines a second
    if (plot && now - plotT >= 10) {
      plotT = now;
      Serial.printf("wiper:%u,wiper_min:%u,wiper_max:%u,top:%u,position_x50:%d,smoothed_x50:%d,present:%d\n",
                    sWip, sWmin, sWmax, sTop, (int)(rawP * 50.0f), (int)(ballP * 50.0f), present ? 2600 : 0);
    }
    if ((!stats && !battLog) || now - t0 < 1000) return;
    t0 = now;
    if (battLog) {
      Serial.printf("BATT pin=%.3f V  cell=%.3f V  Iled=%.2f A  Ibat=%.2f A  ir=+%.3f V  filt=%.3f V  soc=%3d%%%s%s%s",
                    batt::vPin, batt::vRaw, batt::iLed, batt::iBat,
                    batt::iBat * (cfg.rPack / 1000.0f), batt::vFilt, batt::pct,
                    digitalRead(PGOOD_PIN) == LOW ? "  USB" : "",
                    digitalRead(CHG_PIN) == LOW ? "  CHARGING" : "",
                    lowBatt ? "  LOW" : "");
#if USE_MAX17048
      if (maxOK) Serial.printf("   | MAX17048  %.3f V  %.1f%%",
                               maxlipo.cellVoltage(), maxlipo.cellPercent());
#endif
      Serial.println();
    }
    if (!stats) { reset(); return; }
    if (n < 10) { Serial.printf("stats: ball absent  (top %u mV, wiper %u mV)\n", sTop, sWip); reset(); return; }
    double rm = rsum / n, rv = rsum2 / n - rm * rm;
    double fm = sum / n, fv = sum2 / n - fm * fm;
    uint32_t samples = ringN - ring0, gaps = gapSamples - gap0;
    // v8.1.0: "score" is the contact score for the part of this second the ball was rolling
    // ("--" when it was at rest); "contact" is the old figure, kept so runs can be compared
    char sc[12]; uint32_t rs = rollSamples - roll0;
    if (rs >= 100) snprintf(sc, sizeof sc, "%5.1f%%", contactScore(rs, rollBad - rollBad0)); else snprintf(sc, sizeof sc, "   -- ");
    Serial.printf("%-5s top=%4u wiper=%4u mV | P=%6.2f | raw sd=%5.3f px (%4.2f mm) p-p=%5.2f px | "
                  "smoothed sd=%5.3f px | contact %5.1f%% | score %s | LEDs %.2f A | LED stalls %lu%s\n",
      cfg.ratio ? "RATIO" : "RAW", sTop, sWip, rm,
      rv > 0 ? sqrt(rv) : 0.0, (rv > 0 ? sqrt(rv) : 0.0) * MM_PER_PX, pmax - pmin,
      fv > 0 ? sqrt(fv) : 0.0, samples ? 100.0 * (1.0 - (double)gaps / samples) : 0.0, sc, batt::iLed,
      (unsigned long)strip.stalls, !ratioOK ? "  << top under 2,000 mV: sensor off?" : "");
    reset();
  }
}
#if !DEVICE_G2
// ============================================================================
// SOUND, speaker builds (v9.0.0) - a small synthesizer and a sample player
// ============================================================================
// The E2 and the bench board play through the MAX98357 amp and a speaker. A task on
// core 0 mixes four kinds of voice, 22,050 times a second, and streams them over I2S:
//   - SAMPLES: the interface sounds (hover, select, back, error, ...). They are the
//     "Zen" set of UI SFX (uisfx.com; public domain, CC0), kept in src/zen_sounds.h.
//     cue() plays one. Two can overlap, so a quick second sound never cuts the first.
//   - MALLETS: a struck-bar voice for notes with a pitch that matters (Music, Recall,
//     the games' short tunes). Three can ring at once. noteHz() strikes one.
//   - LEAD: one sustained, sliding voice for tones that follow the ball or the game
//     (Rainbow Play, countdown blips). buzz() drives it, as it always has.
//   - NOISE: short filtered bursts (Lava's sizzle). hiss() fires one.
// Game code still calls buzz(), buzzOff(), noteHz() and cue(); a G2 plays the same
// calls on its buzzer (see the G2 section below).
//
// VOICING. The games were written for a buzzer, so their blips ask for 500-1400 Hz. A
// speaker sounds better lower: a timed buzz() and the games' short tunes play one octave
// down here (SPEAKER_DROP). A sustained buzz() (Rainbow Play's slide, which on a speaker
// build runs from 165 to 1320 Hz) and noteHz() (Music and Recall give real note pitches)
// play as asked.
//
// LEVELS. AMP_LEVELS is the volume setting, as before. One voice peaks near a third of
// full scale at Loud, about the loudness the old square wave had, and the mix is
// limited softly above half of full scale, so several voices together can not clip.
I2SClass I2S;
uint32_t buzzOffAt = 0;
// v7.5.0: halved again - the board amp's gain is 15 dB (R20 to GND); the old bench floated it at 9 dB
// v8.0.0: "Whisper" added below Quiet, at half its level (tally #3)
const float AMP_LEVELS[VOL_STEPS] = {0.0f, 0.006f, 0.0125f, 0.08f, 0.25f};  // Mute/Whisper/Quiet/Normal/Loud

namespace synth {
  const int SR = 22050;
  const float LEAD_LEVEL = 0.30f, MALLET_LEVEL = 0.36f, SAMPLE_LEVEL = 0.36f, NOISE_LEVEL = 0.16f;
  const int NMAL = 3, NSMP = 2;
  // what the main loop asks for (the audio task reads these)
  volatile float master = 0.0f;                       // the volume setting: Loud = 1
  volatile float leadHz = 440.0f; volatile bool leadGate = false;
  struct MalletAsk { volatile float hz, level; volatile uint32_t hold, seq; };
  MalletAsk mal[NMAL]; uint8_t malNext = 0;
  volatile uint32_t malLetGo = 0;                     // counts up: every ringing mallet is damped
  struct SampleAsk { const uint8_t* volatile data; volatile uint32_t len, step; volatile float level; volatile uint32_t seq; };
  SampleAsk smp[NSMP]; uint8_t smpNext = 0;
  volatile float noiseLevel = 0, noiseColor = 0.3f; volatile uint32_t noiseLen = 0, noiseSeq = 0;
  volatile uint32_t kicks = 0;                        // counts every request (the simulator watches it)
  int16_t ulaw[256];
  // one cycle of a sine in 1,024 steps (+1 so the reader can interpolate): a table read is
  // many times quicker than sinf(), and the mixer needs up to a dozen of them per sample
  float sinTab[1025];
  inline float fsin(float turns) {                    // the sine of `turns` cycles (any value 0 or above)
    float t = (turns - (float)(int)turns) * 1024.0f;
    int i = (int)t;
    return sinTab[i] + (sinTab[i + 1] - sinTab[i]) * (t - (float)i);
  }

  void begin() {
    for (int i = 0; i <= 1024; i++) sinTab[i] = sinf(i * (6.2831853f / 1024.0f));
    for (int i = 0; i < 256; i++) {                   // 8-bit mu-law -> 16-bit
      float m = (i & 0x7F) / 127.0f;
      float v = (powf(256.0f, m) - 1.0f) / 255.0f;
      ulaw[i] = (int16_t)((i & 0x80) ? -v * 32767.0f : v * 32767.0f);
    }
  }
  void setMaster() { master = AMP_LEVELS[volIdx()] * 4.0f; }

  // Fill out[0..n) with the next n samples. Returns true while anything is still sounding.
  bool render(int16_t* out, int n) {
    static float lPh = 0, lF = 440.0f, lAmp = 0, mst = 0;
    static struct { float ph, amp, bright, hz, k; uint32_t left, seq, age; bool damp; } m[NMAL];
    static struct { const uint8_t* data; uint32_t len, pos, step, seq; float level; } s[NSMP];
    static struct { float lp, level, color; uint32_t left, len, seq; } nz;
    static uint32_t rnd = 0x2545F491UL, letGoSeen = 0;
    bool any = false;
    uint32_t lg = malLetGo;
    if (lg != letGoSeen) { letGoSeen = lg; for (int k = 0; k < NMAL; k++) m[k].damp = true; }
    for (int k = 0; k < NMAL; k++) {
      uint32_t q = mal[k].seq;
      if (q != m[k].seq) {                            // struck
        m[k].seq = q; m[k].hz = mal[k].hz; m[k].amp = mal[k].level; m[k].bright = 1.0f; m[k].ph = 0;
        m[k].left = mal[k].hold; m[k].age = 0; m[k].damp = false;
        float tau = 0.40f * powf(440.0f / (m[k].hz < 60.0f ? 60.0f : m[k].hz), 0.35f);   // high bars ring shorter
        if (tau > 0.9f) tau = 0.9f;
        m[k].k = expf(-1.0f / (tau * SR));
      }
    }
    for (int k = 0; k < NSMP; k++) {
      uint32_t q = smp[k].seq;
      if (q != s[k].seq) { s[k].seq = q; s[k].data = smp[k].data; s[k].len = smp[k].len; s[k].step = smp[k].step; s[k].level = smp[k].level; s[k].pos = 0; }
    }
    { uint32_t q = noiseSeq; if (q != nz.seq) { nz.seq = q; nz.len = nz.left = noiseLen; nz.level = noiseLevel; nz.color = noiseColor; } }
    float tHz = leadHz, tA = leadGate ? LEAD_LEVEL : 0.0f, tM = master;
    for (int i = 0; i < n; i++) {
      mst += (tM - mst) * 0.003f;
      float mix = 0;
      // lead: a warm, round tone (a sine with some of its 2nd and a little of its 3rd harmonic)
      lF += (tHz - lF) * 0.006f;                             // ~8 ms glide between pitches
      lAmp += (tA - lAmp) * (tA > lAmp ? 0.012f : 0.003f);   // 4 ms attack, 15 ms release: no click
      if (lAmp > 0.0002f) {
        lPh += lF / SR; if (lPh >= 1.0f) lPh -= 1.0f;
        float v = fsin(lPh);
        if (lF < 5000.0f) v += 0.32f * fsin(2.0f * lPh);
        if (lF < 3300.0f) v += 0.12f * fsin(3.0f * lPh);
        mix += lAmp * v * 0.74f;
        any = true;
      }
      // mallets: a struck bar - the note, and a bright overtone that dies in 40 ms
      for (int k = 0; k < NMAL; k++) {
        if (m[k].amp < 0.0004f) continue;
        m[k].ph += m[k].hz / SR; if (m[k].ph >= 1.0f) m[k].ph -= 1.0f;
        float v = fsin(m[k].ph) + 0.16f * fsin(2.0f * m[k].ph);                   // the bar, and a little of its octave for warmth
        if (m[k].hz < 2500.0f) v += 0.45f * m[k].bright * fsin(4.0f * m[k].ph);
        float att = m[k].age < 33 ? m[k].age / 33.0f : 1.0f;  // 1.5 ms, so the strike doesn't click
        mix += m[k].amp * att * v * 0.64f;
        m[k].age++;
        m[k].bright *= 0.9989f;
        if (m[k].left) m[k].left--; else m[k].damp = true;
        m[k].amp *= m[k].damp ? 0.9985f : m[k].k;             // damped: gone in about 100 ms
        any = true;
      }
      // samples: mu-law, read at `step` (16.16 fixed point), with linear interpolation
      for (int k = 0; k < NSMP; k++) {
        if (!s[k].data) continue;
        uint32_t ix = s[k].pos >> 16;
        if (ix + 1 >= s[k].len) { s[k].data = nullptr; continue; }
        float f = (s[k].pos & 0xFFFF) / 65536.0f;
        float a = ulaw[s[k].data[ix]], b = ulaw[s[k].data[ix + 1]];
        mix += s[k].level * (a + (b - a) * f) / 32768.0f;
        s[k].pos += s[k].step;
        any = true;
      }
      // noise: white noise through a one-pole low-pass, fading over its length
      if (nz.left) {
        rnd ^= rnd << 13; rnd ^= rnd >> 17; rnd ^= rnd << 5;
        float w = (int32_t)rnd / 2147483648.0f;
        nz.lp += (w - nz.lp) * nz.color;
        uint32_t done = nz.len - nz.left;
        float env = (done < 44 ? done / 44.0f : 1.0f) * ((float)nz.left / (float)nz.len);
        mix += nz.level * env * nz.lp;
        nz.left--;
        any = true;
      }
      mix *= mst;
      float am = fabsf(mix);                                 // soft limit above half of full scale
      if (am > 0.5f) { am = 0.5f + (am - 0.5f) / (1.0f + (am - 0.5f) * 4.0f); mix = mix < 0 ? -am : am; }
      out[i] = (int16_t)(mix * 32767.0f);
    }
    return any;
  }
}

void audioTask(void*) {
  const int N = 128;                                         // 5.8 ms of sound per block
  static int16_t abuf[N];
  for (;;) {
    synth::render(abuf, N);
    I2S.write((uint8_t*)abuf, sizeof(abuf));                 // paced by I2S DMA
  }
}

void audioBegin() {
  synth::begin();
  I2S.setPins(I2S_BCLK, I2S_LRC, I2S_DOUT, -1, -1);
  if (!I2S.begin(I2S_MODE_STD, synth::SR, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO)) {
    Serial.println("I2S init failed - no audio");
    return;
  }
  xTaskCreatePinnedToCore(audioTask, "audio", 4096, nullptr, 2, nullptr, 0);
}

// the lead voice: a pitch, for `ms` (0 = until buzzOff or the next buzz)
const float SPEAKER_DROP = 0.5f;          // timed blips and short tunes: one octave below the buzzer-era pitch
void buzz(uint16_t fq, uint16_t ms = 0) {
  if (cfg.volume == 0 || fq == 0) { synth::leadGate = false; return; }
  synth::setMaster();
  synth::leadHz = (ms && fq >= 400) ? fq * SPEAKER_DROP : (float)fq;
  synth::leadGate = true; synth::kicks = synth::kicks + 1;
  buzzOffAt = ms ? millis() + ms : 0;
}
void toneEnd() { synth::leadGate = false; buzzOffAt = 0; }      // a timed buzz() has run its length
// silence: the lead stops, ringing mallets are damped, noise ends. (A short interface
// sample that has started plays out: it is over in a fraction of a second.)
void buzzOff() { toneEnd(); synth::malLetGo = synth::malLetGo + 1; synth::noiseLen = 0; synth::noiseSeq = synth::noiseSeq + 1; }
// a struck note at an exact pitch, held for `ms`, at a share of the volume setting
void noteHz(float hz, uint16_t ms, float gain) {
  if (cfg.volume == 0 || hz < 20.0f) return;
  if (gain > 1.0f) gain = 1.0f;
  if (hz > 6000.0f) hz = 6000.0f;
  synth::setMaster();
  synth::MalletAsk& a = synth::mal[synth::malNext];
  synth::malNext = (uint8_t)((synth::malNext + 1) % synth::NMAL);
  a.hz = hz; a.level = synth::MALLET_LEVEL * gain;
  a.hold = (uint32_t)(ms ? ms : 60000) * synth::SR / 1000;
  a.seq = a.seq + 1; synth::kicks = synth::kicks + 1;
}
// a burst of noise: `color` 0.05 (a dull rumble) .. 1 (a bright hiss)
void hiss(uint16_t ms, float gain, float color) {
  if (cfg.volume == 0) return;
  synth::setMaster();
  synth::noiseLevel = synth::NOISE_LEVEL * gain; synth::noiseColor = color;
  synth::noiseLen = (uint32_t)ms * synth::SR / 1000;
  synth::noiseSeq = synth::noiseSeq + 1; synth::kicks = synth::kicks + 1;
}
// one of the interface sounds, by its place in ZEN_SOUNDS. rate 1 = as recorded.
void samplePlay(uint8_t which, float rate, float gain) {
  if (cfg.volume == 0 || which >= ZEN_COUNT) return;
  synth::setMaster();
  synth::SampleAsk& a = synth::smp[synth::smpNext];
  synth::smpNext = (uint8_t)((synth::smpNext + 1) % synth::NSMP);
  a.data = ZEN_SOUNDS[which].data; a.len = ZEN_SOUNDS[which].len;
  a.step = (uint32_t)(65536.0f * rate * ZEN_RATE / synth::SR);
  a.level = synth::SAMPLE_LEVEL * gain;
  a.seq = a.seq + 1; synth::kicks = synth::kicks + 1;
}
// The MAX98357's SD pin: INPUT lets the breakout's pull-up switch it on; LOW shuts it down.
// It runs from the 5 V bus, so it's only ever on while the bus is.
void ampEnable(bool on) {
  if (on) pinMode(AMP_SD, INPUT);
  else { pinMode(AMP_SD, OUTPUT); digitalWrite(AMP_SD, LOW); }
}
#else   // DEVICE_G2
// ============================================================================
// SOUND, G2 build (v7.5.3) — the board's buzzer LS1 on IO7. A G2 has no speaker.
// Game code calls buzz()/buzzOff() exactly as before. Here they switch a square wave
// on IO7 (the ESP32's LEDC PWM hardware), which drives LS1 through Q1. There is no I2S
// and no audio task, and the amp stays shut down.
//
// PITCH. LS1 is a small magnetic buzzer, loud only near 2.73 kHz, and the games ask
// for 120-1920 Hz. So every pitch is squeezed toward 2.73 kHz: a game pitch of 760 Hz
// (the middle of the jingles) plays at 2.73 kHz, and each octave above or below that
// moves the buzzer a quarter of an octave (3 semitones). Higher still sounds higher,
// so jingles rise and fall as before and Rainbow Play still slides, but every sound
// lands where the buzzer is loud: the 440-1320 Hz notes come out at 2.4-3.1 kHz, and
// the whole 120-1920 Hz range at 1.7-3.4 kHz. The cost: tunes keep their rhythm and
// their up-and-down shape, not their true notes (the Music game most of all).
// BUZZ_SQUEEZE 1.0 plays the true notes, about two octaves up, but then some notes
// are far quieter than others.
//
// VOLUME is the pulse width. Loud is 50 % duty, the README's rule for the loudest
// beep; Normal, Quiet and Whisper use narrower pulses, which also draw less current.
// The lower numbers are a first estimate: set them by ear on a real board.
// v8.0.0: Whisper (2 %) added below Quiet (tally #3). A 2 % pulse at 2.73 kHz is 7 us
// wide, far longer than Q1 needs to switch.
//
// POWER. LS1 hangs from the switched 5 V bus, so it can only sound while BOOST_EN is
// HIGH: buzz() does nothing with the bus off, and power::busOff() silences it first.
// At 50 % duty it draws about 80 mA (5 V across the 31 ohm coil, half the time). The
// LED cap (RAIL_BUDGET_MA) already leaves 0.3 A of the 3 A rail free, and the amp that
// shared it is shut down here, so the cap stays as it is. IO7 must never rest HIGH:
// that is 160 mA through the coil for as long as it lasts, and the coil is rated for
// 100 mA on average. Every tone ends at duty 0, which is a steady LOW.
// ============================================================================
uint32_t buzzOffAt = 0;
const float BUZZ_PEAK_HZ = 2730.0f;      // where LS1 is loudest (README, "The buzzer")
const float BUZZ_MID_HZ  = 760.0f;       // the game pitch that plays at BUZZ_PEAK_HZ
const float BUZZ_SQUEEZE = 0.25f;        // buzzer octaves per game octave; 1.0 = true notes
const uint16_t BUZZ_DUTY[VOL_STEPS] = {0, 20, 41, 123, 512};   // of 1024: Mute / Whisper 2 % / Quiet 4 % / Normal 12 % / Loud 50 %
bool buzzReady = false;                  // the PWM channel is attached to IO7
uint32_t buzzHz = 0;                     // what LS1 is playing now (0 = silent)
uint16_t buzzDuty = 0;

// A game pitch -> the frequency LS1 plays for it
uint32_t buzzPitch(uint16_t fq) {
  float hz = BUZZ_PEAK_HZ * powf((float)fq / BUZZ_MID_HZ, BUZZ_SQUEEZE);
  if (hz < 300.0f) hz = 300.0f;          // these two limits only matter if BUZZ_SQUEEZE is raised
  if (hz > 6000.0f) hz = 6000.0f;
  return (uint32_t)(hz + 0.5f);
}

void audioBegin() {
  // The amp is fitted but has nothing to drive: setup() left its SD pin LOW (shut down),
  // and its three I2S inputs are held LOW here instead of floating.
  pinMode(I2S_BCLK, OUTPUT); digitalWrite(I2S_BCLK, LOW);
  pinMode(I2S_LRC, OUTPUT);  digitalWrite(I2S_LRC, LOW);
  pinMode(I2S_DOUT, OUTPUT); digitalWrite(I2S_DOUT, LOW);
  // setup() calls this while the 5 V bus is still off, so LS1 has no supply whatever
  // IO7 does in the instant between these two lines.
  buzzReady = ledcAttach(BUZZ, (uint32_t)BUZZ_PEAK_HZ, 10);   // 10-bit PWM on IO7
  if (buzzReady) ledcWrite(BUZZ, 0);                          // duty 0: IO7 stays LOW until a tone
  else {
    pinMode(BUZZ, OUTPUT); digitalWrite(BUZZ, LOW);
    Serial.println("Buzzer PWM init failed - no sound");
  }
}

void buzzOff() {
  buzzOffAt = 0;
  if (buzzReady && buzzHz) ledcWrite(BUZZ, 0);   // duty 0: IO7 LOW, Q1 off, no coil current
  buzzHz = 0;
}
void buzz(uint16_t fq, uint16_t ms = 0) {
  if (cfg.volume == 0 || fq == 0 || !busOn || !buzzReady) { buzzOff(); return; }
  uint32_t hz = buzzPitch(fq);
  uint16_t duty = BUZZ_DUTY[volIdx()];
  // Retune only for a step of 0.3 % or more, about the smallest the ear can tell: each
  // retune restarts the PWM timer, and Rainbow Play calls this 50 times a second.
  uint32_t step = hz > buzzHz ? hz - buzzHz : buzzHz - hz;
  if (!buzzHz || step * 300 >= buzzHz || duty != buzzDuty) {
    ledcChangeFrequency(BUZZ, hz, 10);
    ledcWrite(BUZZ, duty);
    buzzHz = hz; buzzDuty = duty;
  }
  buzzOffAt = ms ? millis() + ms : 0;
}
// v8.0.0: an exact frequency, with the pulse width scaled by `gain` (Music: true notes,
// and wider pulses for the notes LS1 plays more quietly). Never wider than 50 %.
void noteHz(float hz, uint16_t ms, float gain) {
  if (cfg.volume == 0 || hz < 20.0f || !busOn || !buzzReady) { buzzOff(); return; }
  if (hz < 300.0f) hz = 300.0f;
  if (hz > 6000.0f) hz = 6000.0f;
  uint32_t f = (uint32_t)(hz + 0.5f);
  float d = BUZZ_DUTY[volIdx()] * gain;
  uint16_t duty = d > 512.0f ? 512 : d < 1.0f ? 1 : (uint16_t)d;
  ledcChangeFrequency(BUZZ, f, 10);
  ledcWrite(BUZZ, duty);
  buzzHz = f; buzzDuty = duty;
  buzzOffAt = ms ? millis() + ms : 0;
}
// No speaker on a G2: whatever is asked, the amp stays shut down (README: IO18 LOW
// whenever audio is silent, and whenever the 5 V bus is off).
void ampEnable(bool) { pinMode(AMP_SD, OUTPUT); digitalWrite(AMP_SD, LOW); }
#endif  // DEVICE_G2

void applyVolume() { ampEnable(busOn && cfg.volume > 0); }

// ---- v9.0.0: CUES - the interface sounds, by what they mean ----
// A speaker build plays the cue's sample (UI SFX "Zen"). A G2 has only its buzzer, so
// there a cue is the beep the caller passes along (fq, ms): exactly the sound that
// call made before v9.0.0. The order here is the order of ZEN_SOUNDS in zen_sounds.h.
enum : uint8_t { CUE_HOVER, CUE_SELECT, CUE_BACK, CUE_PLACE, CUE_ERROR, CUE_CANCEL, CUE_SUCCESS, CUE_TICK,
                 CUE_GO, CUE_READY, CUE_STEP, CUE_POINT, CUE_BEST, CUE_OVER, CUE_WARN, CUE_WAKE,
                 CUE_SLEEP, CUE_PLUG, CUE_UNPLUG, CUE_ON, CUE_OFF, CUE_VOLUME, CUE_LEVEL, CUE_OPEN, CUE_COUNT };
#if DEVICE_G2
void toneEnd() { buzzOff(); }
namespace sfx { bool busy(); }
void cue(uint8_t, uint16_t fq = 0, uint16_t ms = 0) { if (fq) buzz(fq, ms); }
void cueRate(uint8_t, float, uint16_t fq, uint16_t ms) { if (fq && !sfx::busy()) buzz(fq, ms); }   // (a tick doesn't cut a tune short: there is one buzzer)
void sfxNote(uint16_t fq, uint16_t ms) { buzz(fq, ms); }
void sizzle() { buzz(700 + random(0, 800), 30); }
#else
static_assert(CUE_COUNT == sizeof(ZEN_SOUNDS) / sizeof(ZEN_SOUNDS[0]), "one sample per cue");
// how loud each cue plays beside the others (the hover tick is the one heard most often)
const float CUE_GAIN[CUE_COUNT] = {0.55f, 0.9f, 0.9f, 0.8f, 1.0f, 0.9f, 1.0f, 0.7f,
                                   1.0f, 0.8f, 0.8f, 1.0f, 1.0f, 1.0f, 1.0f, 0.9f,
                                   0.8f, 0.9f, 0.9f, 0.8f, 0.8f, 1.0f, 1.0f, 0.8f};
void cue(uint8_t c, uint16_t = 0, uint16_t = 0) { if (c < CUE_COUNT) samplePlay(c, 1.0f, CUE_GAIN[c]); }
// the same cue a little higher or lower (rate 1.06 is one semitone up)
void cueRate(uint8_t c, float rate, uint16_t, uint16_t) { if (c < CUE_COUNT) samplePlay(c, rate, CUE_GAIN[c]); }
void sfxNote(uint16_t fq, uint16_t ms) { noteHz(fq * SPEAKER_DROP, (uint16_t)(ms + 120), 0.9f); }   // the games' short tunes: struck notes, an octave down
void sizzle() { hiss(60, 0.6f + random(0, 40) / 100.0f, 0.25f + random(0, 50) / 100.0f); }
#endif

// ---- tunes: sfx::play() starts one, and buzzService() plays it step by step from loop() ----
// Nothing waits for a sound: a delay() in loop() would stop the game, the lights and the
// ball's position for as long as it lasts.
namespace sfx {
  typedef void (*Voice)(uint16_t fq, uint16_t ms);    // what plays a step: sfxNote (struck notes) or buzz (plain beeps)
  const SfxStep* seq = nullptr; uint8_t len = 0, pos = 0; uint32_t nextAt = 0; Voice voice = sfxNote;
  void play(const SfxStep* s, uint8_t n, Voice v = sfxNote) { seq = s; len = n; voice = v; pos = 0; nextAt = millis(); }
  void stop() { seq = nullptr; }
  bool busy() { return seq != nullptr; }
}
const SfxStep SFX_WIN[] = {{523, 90}, {659, 90}, {784, 90}, {1046, 170}};
void buzzService(uint32_t now) {
  if (sfx::seq && now >= sfx::nextAt) {
    if (sfx::pos >= sfx::len) sfx::seq = nullptr;
    else {
      const SfxStep& s = sfx::seq[sfx::pos++];
      if (s.fq) sfx::voice(s.fq, s.ms > 20 ? s.ms - 10 : s.ms);
      sfx::nextAt = now + s.ms;
    }
  }
  if (buzzOffAt && now >= buzzOffAt) toneEnd();
}
void silence() { sfx::stop(); buzzOff(); }

// ---- jingles: picked, left, a new best, game over ----
#if DEVICE_G2
const SfxStep SFX_UP[]   = {{660, 80}, {990, 95}};
const SfxStep SFX_DOWN[] = {{660, 80}, {440, 95}};
const SfxStep SFX_HIGH[] = {{523, 100}, {659, 100}, {784, 100}, {1046, 100}, {659, 100}, {784, 100}, {1046, 100}, {1318, 100}};
const SfxStep SFX_OVER[] = {{392, 220}, {262, 350}};
void jingleUp()   { sfx::play(SFX_UP, 2); }
void jingleDown() { sfx::play(SFX_DOWN, 2); }
void jingleHigh() { sfx::play(SFX_HIGH, 8); }
void jingleOver() { sfx::play(SFX_OVER, 2); }
#else
void jingleUp()   { cue(CUE_SELECT); }
void jingleDown() { cue(CUE_BACK); }
void jingleHigh() { cue(CUE_BEST); }
void jingleOver() { cue(CUE_OVER); }
#endif

// ============================================================================
// OLED helpers
// ============================================================================
// v8.0.0: text that always fits. The screen is 128 pixels wide: 21 characters of the
// 6x10 font. Messages longer than that are wrapped at spaces, never left to run off.
// Screen text is plain ASCII only: the "_tr" fonts hold nothing else.
const uint8_t OLED_CONTRAST = 0xCF;          // U8g2's own setting for this display
void oCenter(const char* s, int y) {
  int w = oled.getStrWidth(s);
  oled.drawStr(w >= 128 ? 0 : (128 - w) / 2, y, s);
}
// Break s into lines no wider than maxW pixels in the current font. Returns how many
// lines (at most maxLines); a single word wider than the screen is cut.
int oWrap(const char* s, char out[][26], int maxLines, int maxW) {
  int n = 0; char line[26] = "";
  const char* p = s;
  while (*p && n < maxLines) {
    while (*p == ' ') p++;
    if (!*p) break;
    const char* e = p; while (*e && *e != ' ') e++;
    int wl = (int)(e - p); if (wl > 25) wl = 25;
    char word[26]; memcpy(word, p, wl); word[wl] = 0;
    char trial[54];
    if (line[0]) snprintf(trial, sizeof trial, "%s %s", line, word);
    else snprintf(trial, sizeof trial, "%s", word);
    if (strlen(trial) <= 25 && oled.getStrWidth(trial) <= maxW) { strcpy(line, trial); p = e; }
    else if (line[0]) { strcpy(out[n++], line); line[0] = 0; }      // this word starts the next line
    else {                                                          // one word, too wide: cut it
      while (wl > 1 && oled.getStrWidth(word) > maxW) word[--wl] = 0;
      strcpy(out[n++], word); p += wl;
    }
  }
  if (line[0] && n < maxLines) { strcpy(out[n++], line); line[0] = 0; }
  while (*p == ' ') p++;
  if (*p || line[0]) { SIM_NOTE("text cut", s); }
  return n;
}
// A title in the bold font, or in a narrower bold one when it is too wide.
void oTitle(const char* a, int y) {
  oled.setFont(u8g2_font_ncenB10_tr);
  if (oled.getStrWidth(a) > 126) oled.setFont(u8g2_font_7x13B_tr);
  if (oled.getStrWidth(a) > 126) oled.setFont(u8g2_font_6x10_tr);
  oCenter(a, y);
}
// Up to 3 centered lines of body text, wrapped, laid out below a title.
void oBody(const char* b) {
  oled.setFont(u8g2_font_6x10_tr);
  char ln[3][26]; int n = oWrap(b, ln, 3, 126);
  int y0 = n <= 1 ? 46 : n == 2 ? 42 : 38;
  for (int k = 0; k < n; k++) oCenter(ln[k], y0 + k * 12);
}
void oledMsg2(const char* a, const char* b) {
  oled.clearBuffer();
  oTitle(a, 24);
  oBody(b);
  oled.sendBuffer();
}

// ============================================================================
// POWER - the 5 V bus (v7.5.0)
// ============================================================================
namespace power {
  void busOnNow() {
    if (busOn) return;
    strip.clear();
    digitalWrite(BOOST_EN, HIGH);
    // A WS2812B can power up lit (seen on pixel 20). Send dark frames back to back - one
    // every ~1.6 ms - while the bus charges its ~3,000 uF (~15 ms), so such a pixel is
    // cleared within a couple of ms of it powering up. The 74AHCT125 runs from the same bus,
    // so its output never exceeds the strips' own supply, and its inputs tolerate the ESP32's
    // 3.3 V while its own supply is still rising.
    uint32_t t0 = millis();
    while (millis() - t0 < 100) strip.show();
    busOn = true;
    applyVolume();
  }
  void busOff() {
    if (!busOn) { digitalWrite(BOOST_EN, LOW); return; }     // v8.0.0: already off (the charge screen)
    strip.clear(); strip.show();          // dark first; the data lines then idle LOW
    ampEnable(false);
#if DEVICE_G2
    buzzOff();                            // v7.5.3: IO7 LOW before the buzzer's supply goes
#endif
    digitalWrite(BOOST_EN, LOW);
    busOn = false;
  }
}

// ============================================================================
// LED helpers
// ============================================================================
void glowAt(float p, uint32_t color, float halfw) {
  int base = (int)floorf(p);
  for (int i = base - 2; i <= base + 3; i++) {
    if (i < 0 || i >= NUM_LEDS) continue;
    float w = 1.0f - fabsf((float)i - p) / halfw;
    if (w <= 0) continue;
    uint8_t r = (uint8_t)(((color >> 16) & 0xFF) * w);
    uint8_t g = (uint8_t)(((color >> 8) & 0xFF) * w);
    uint8_t b = (uint8_t)((color & 0xFF) * w);
    strip.setPixelColor(i, strip.gamma32(strip.Color(r, g, b)));
  }
}
void ballGlow(uint32_t color, float halfw) { if (present) glowAt(ballP, color, halfw); }
// light LEDs lo..hi (clipped to the strip) in one color
void fillLeds(int lo, int hi, uint32_t color) {
  if (lo < 0) lo = 0;
  if (hi > NUM_LEDS - 1) hi = NUM_LEDS - 1;
  for (int i = lo; i <= hi; i++) strip.setPixelColor(i, color);
}
uint32_t dimColor(uint32_t c, float k) {
  if (k < 0) k = 0;
  if (k > 1) k = 1;
  return strip.Color((uint8_t)(((c >> 16) & 0xFF) * k), (uint8_t)(((c >> 8) & 0xFF) * k), (uint8_t)((c & 0xFF) * k));
}
// a cheap, repeatable 0..1 noise value for flicker effects
float hashNoise(uint32_t a, uint32_t b) {
  uint32_t h = a * 374761393UL + b * 668265263UL;
  h = (h ^ (h >> 13)) * 1274126177UL;
  return ((h ^ (h >> 16)) & 0xFFFF) / 65535.0f;
}

// stable-hold helper: true once the ball has stayed within tol of target for `need` ms
bool ballStableNear(float target, float tol, uint32_t need, uint32_t now, uint32_t& t0) {
  if (present && fabsf(ballP - target) <= tol) {
    if (!t0) t0 = now;
    return (now - t0) >= need;
  }
  t0 = 0; return false;
}

// per-game best scores
int scoreGet(const char* key, int def) { prefs.begin("scores", true); int v = prefs.getInt(key, def); prefs.end(); return v; }
void scorePut(const char* key, int v)  {
  uint8_t keep = crumb; crumb = CR_SAVE;
  prefs.begin("scores", false); prefs.putInt(key, v); prefs.end();
  crumb = keep;
}
void scoreDel(const char* key) {
  uint8_t keep = crumb; crumb = CR_SAVE;
  prefs.begin("scores", false); prefs.remove(key); prefs.end();
  crumb = keep;
}

// ============================================================================
// SCREENS / dispatcher
// ============================================================================
enum Screen { SCR_MENU, SCR_GAMES, SCR_CHASE, SCR_LAVA, SCR_TRACER, SCR_MUSIC,
              SCR_SUMMIT, SCR_DRAW, SCR_RAINBOW, SCR_SETTINGS, SCR_BRIGHT, SCR_VOLUME,
              SCR_TOOLS, SCR_CAL, SCR_RAILCHECK, SCR_METER, SCR_RESET, SCR_CONFIRM,
              SCR_NAME, SCR_NAMETYPE, SCR_WIFI, SCR_UPDATE, SCR_ABOUT, SCR_CHARGE,
              SCR_RECALL, SCR_ONLINE, SCR_REAR,                       // v9.0.0
              SCR_NETSTAT,                                            // v9.0.1
              SCR_SYNC, SCR_BOARD,                                    // v9.1.0
              SCR_DEVICE,                                             // v9.2.0
              SCR_NOTE, SCR_COUNT };
Screen scr = SCR_MENU;
bool scrEntered = false;            // set false on transitions; screens init on first tick
// (int parameter on purpose: the IDE auto-prototypes functions at the top of the
//  file, before the enum exists — a user-defined type here breaks compilation)
// ---- THE universal exit: ball absent this long -> back to main menu.
// v7.2.4: 4s, from play-testing — "if the ball fell off, you already lost." Snappy quit
// beats stray-ball mercy.
// v8.0.0: a screen that expects the rig to change hands sets absentHoldUntil, and the
// exit waits until then. Changing screen clears it.
const uint32_t ABSENT_EXIT_MS = 4000;
uint8_t driftEvents = 0; bool driftAsked = false;   // readings past an end stop (see driftWatch)
uint32_t absentT0 = 0, absentHoldUntil = 0;
void (*onLeave)() = nullptr;        // a screen with something to put back sets this when it opens
void goScreen(int s) {
  if (onLeave) { void (*tidyUp)() = onLeave; onLeave = nullptr; tidyUp(); }
  scr = (Screen)s; scrEntered = false; absentHoldUntil = 0;
  strip.setRearMode(cfg.rearOff ? DualStrip::REAR_OFF : DualStrip::REAR_MIRROR);   // v9.0.0: a game's own rear picture ends with its screen
  strip.clear();
  if (busOn) strip.show();
}

// ---- a message that goes away by itself ----
namespace note {
  int nextScr; uint32_t t0, showMs;
  void show(const char* title, const char* text, uint32_t ms, int next) {
    goScreen(SCR_NOTE);
    oledMsg2(title, text);
    nextScr = next; showMs = ms; t0 = millis();
  }
  void tick(uint32_t now) { if (now - t0 >= showMs) goScreen(nextScr); }
}

// ---- how a game is played (v8.0.0, tally #9) ----
enum : uint8_t { PS_SOLO, PS_TURNS, PS_LINKED, PS_NONE };
const char* const PS_LINE[] = {"1 player", "2P: pass the rig", "2P: two linked rigs", ""};
// a little person: head and body, 5 x 11 pixels
void drawPerson(int x, int y) { oled.drawDisc(x + 2, y + 2, 2); oled.drawBox(x, y + 6, 5, 5); }
// the play-style icon, in a box 19 wide and 11 high with its top-left corner at (x, y)
void drawStyleIcon(uint8_t ps, int x, int y) {
  if (ps == PS_SOLO) drawPerson(x + 7, y);
  else if (ps == PS_TURNS) {                 // two people and an arrow from one to the other
    drawPerson(x, y); drawPerson(x + 14, y);
    oled.drawHLine(x + 6, y + 5, 7);
    oled.drawLine(x + 12, y + 5, x + 10, y + 3); oled.drawLine(x + 12, y + 5, x + 10, y + 7);
  } else if (ps == PS_LINKED) {              // two rigs with waves between them
    oled.drawBox(x, y + 7, 7, 3); oled.drawBox(x + 12, y + 7, 7, 3);
    oled.drawDisc(x + 3, y + 5, 1); oled.drawDisc(x + 15, y + 5, 1);
    oled.drawPixel(x + 8, y + 3); oled.drawPixel(x + 9, y + 1); oled.drawPixel(x + 10, y + 3);
    oled.drawPixel(x + 9, y + 5);
  }
}

// ---- a game's opening card: its name, how to play in a few words, and the play style ----
void introCard(const char* title, const char* how, uint8_t ps) {
  oled.clearBuffer();
  oTitle(title, 14);
  oled.setFont(u8g2_font_6x10_tr);
  char ln[3][26]; int n = oWrap(how, ln, ps == PS_NONE ? 3 : 2, 126);
  int y0 = (ps == PS_NONE) ? (n <= 1 ? 40 : n == 2 ? 34 : 30) : (n <= 1 ? 34 : 28);
  for (int k = 0; k < n; k++) oCenter(ln[k], y0 + k * 12);
  if (ps != PS_NONE) {
    oled.setFont(u8g2_font_5x7_tr);
    int w = oled.getStrWidth(PS_LINE[ps]) + 23;
    int x = (128 - w) / 2;
    drawStyleIcon(ps, x, 52);
    oled.drawStr(x + 23, 61, PS_LINE[ps]);
  }
  oled.sendBuffer();
}

// ---- generic list menu (position hovers, dwell selects). Returns -1 until pick.
// v8.0.0:
//   - A ball left of the first item takes the first item, as one right of the last
//     always took the last (the left end used to answer "move the ball").
//   - When a menu opens with the ball already resting on an item, that item waits
//     MENU_GRACE_MS before its dwell starts, unless the ball moves first. A menu no
//     longer picks whatever happens to be under a ball nobody has moved yet.
//   - A screen can add an icon beside the hovered item (menuIcon) and a line of its own
//     in place of the title (menuTop), and can shorten the dwell (menuDwellMs).
const uint32_t MENU_DWELL_MS = 3000;        // long enough to actually READ the hovered item first (v9.2.0: 3.0 s, it was 2.5 s)
const uint32_t MENU_GRACE_MS = 1200;
// v8.1.0: an item left for another item for less than MENU_KEEP_MS keeps its dwell: coming
// back carries on from where it stopped. (On rails that need a wipe the reading flicks to
// the next item for a moment; each flick used to send the dwell bar back to zero.)
// Lifting the ball still starts the dwell again: "no ball" already means 250 ms without
// contact, and the 5-tap way into Calibrate must not add up to a menu pick.
const uint32_t MENU_KEEP_MS = 700;
const uint32_t MENU_KEEP_MIN_MS = 200;      // a dwell shorter than this is not worth keeping
typedef void (*MenuIconFn)(int item, int x, int y);      // draws up to 19 x 11 pixels at (x, y)
typedef const char* (*MenuTopFn)(int item);              // nullptr or "" keeps the title
MenuIconFn menuIcon = nullptr;
MenuTopFn  menuTop  = nullptr;
uint32_t   menuDwellMs = MENU_DWELL_MS;
struct ListState { int hover = -1; uint32_t dwellT0 = 0, graceUntil = 0; float entryP = 0; bool fresh = true;
                   int keepItem = -1; uint32_t keepMs = 0, keepUntil = 0; } ls;
void listReset() {
  ls.hover = -1; ls.dwellT0 = 0; ls.graceUntil = 0; ls.fresh = true; ls.keepItem = -1;
  menuIcon = nullptr; menuTop = nullptr; menuDwellMs = MENU_DWELL_MS;
}

// Menu hover with hysteresis (Schmitt behavior, no flicker at a boundary): to move to the
// next item the smoothed position has to go MENU_HYST_LEDS past the boundary.
// v8.0.0: this was 0.30 of a segment (1.8 LEDs in a 7-item menu), so a ball resting on a
// segment's lit LEDs, a little short of its middle, could still select the item before it.
const float MENU_HYST_LEDS = 0.8f;
int hoverWithHyst(int cur, float span, int count) {
  if (!present) return -1;
  // v9.0.0: an item's edges are the edges of its lit LED segment (menuSegment), not the
  // unrounded i * span. With 8 items the two differed by up to 0.9 LED, so the item shown
  // could be the neighbor of the segment under the ball.
  int raw = 0;
  for (int i = 1; i < count; i++) if (uiP >= (float)((int)(i * span)) - 0.5f) raw = i;
  if (cur < 0 || raw == cur) return raw;
  if (abs(raw - cur) >= 2) return raw;                    // deliberate jump: accept
  float hyst = MENU_HYST_LEDS;
  if (hyst > 0.30f * span) hyst = 0.30f * span;
  if (raw > cur && uiP - ((float)((int)((cur + 1) * span)) - 0.5f) < hyst) return cur;
  if (raw < cur && ((float)((int)(cur * span)) - 0.5f) - uiP < hyst) return cur;
  return raw;
}

// one item's LED segment: first and last LED
void menuSegment(int it, int count, int& a, int& b) {
  float span = (float)NUM_LEDS / count;
  a = (int)(it * span); b = (int)((it + 1) * span) - 1;
  if (it == count - 1) b = NUM_LEDS - 1;
}

// A menu neighbor's name, shortened to fit maxW pixels in the current font.
static void menuFit(const char* src, char* out, size_t cap, int maxW) {
  snprintf(out, cap, "%s", src);
  if (oled.getStrWidth(out) <= maxW) return;
  int n = strlen(out);
  while (n > 1) {
    n--;
    if (n + 3 > (int)cap) continue;
    out[n] = '.'; out[n + 1] = '.'; out[n + 2] = 0;
    if (oled.getStrWidth(out) <= maxW) return;
  }
}
int listMenu(uint32_t now, const char* title, const char* const* items, int count) {
  float span = (float)NUM_LEDS / count;
  if (ls.fresh) {
    ls.fresh = false;
    if (present) { ls.graceUntil = now + MENU_GRACE_MS; ls.entryP = uiP; }
  }
  int hover = hoverWithHyst(ls.hover, span, count);

  bool hoverChanged = (hover != ls.hover);
  if (hoverChanged) {
    bool first = (ls.hover < 0 && ls.graceUntil);
    int left = ls.hover;                                                   // the item being left, if any
    uint32_t had = (left >= 0 && !ls.graceUntil && ls.dwellT0) ? now - ls.dwellT0 : 0;
    ls.hover = hover; ls.dwellT0 = now;
    if (!first) ls.graceUntil = 0;
    if (hover < 0) ls.keepItem = -1;                                        // the ball was lifted: nothing is kept
    else if (hover == ls.keepItem && now <= ls.keepUntil) {                 // v8.1.0: back in time - carry on
      ls.dwellT0 = now - ls.keepMs; ls.keepItem = -1;
    } else if (left >= 0 && had >= MENU_KEEP_MIN_MS) {
      ls.keepItem = left; ls.keepMs = had; ls.keepUntil = now + MENU_KEEP_MS;
    }
    if (hover >= 0) cueRate(CUE_HOVER, 0.84f + 0.045f * hover, 500 + hover * 60, 18);
  }
  if (ls.graceUntil) {
    if (!present || fabsf(uiP - ls.entryP) > 1.0f) { ls.graceUntil = 0; ls.dwellT0 = now; }
    else if (now >= ls.graceUntil) { ls.dwellT0 = ls.graceUntil; ls.graceUntil = 0; }
  }
  float frac = (hover >= 0 && present && !ls.graceUntil) ? (float)(now - ls.dwellT0) / menuDwellMs : 0;

  // render throttles (input logic above runs every tick; drawing must not)
  static uint32_t lastStripM = 0, lastOledM = 0;
  bool doStrip = (now - lastStripM >= 25);
  bool doOled  = hoverChanged || (now - lastOledM >= 120);
  if (doStrip) lastStripM = now;
  if (doOled)  lastOledM = now;

  if (doStrip) {
    // LEDs: item segments, hovered glows with dwell fill
    strip.clear();
    for (int it = 0; it < count; it++) {
      int a, b; menuSegment(it, count, a, b);
      uint16_t hue = (uint16_t)((uint32_t)it * 54613UL / (count > 1 ? count - 1 : 1));
      // v8.0.0: the other items were 25, which gamma and the brightness scale turned into 0
      // (black) at every brightness setting. 80 gives 1 at Night .. 6 at Blazing, and the
      // hovered item starts at 170 so it stands out from them even at Night (3 against 1).
      uint8_t v = (it == hover) ? (uint8_t)(170 + 85 * (frac > 1 ? 1 : frac)) : 80;
      for (int i = a; i <= b; i++) strip.setPixelColor(i, strip.gamma32(strip.ColorHSV(hue, 255, v)));
    }
    strip.show();
  }

  if (doOled) {
    // OLED: title (or the screen's own line) + hovered item + neighbors
    oled.clearBuffer();
    const char* top = (hover >= 0 && menuTop) ? menuTop(hover) : nullptr;
    if (!top || !top[0]) top = title;
    oled.setFont(u8g2_font_6x10_tr);
    if (oled.getStrWidth(top) > 126) oled.setFont(u8g2_font_5x7_tr);
    oCenter(top, 10);
    if (hover >= 0) {
      const char* name = items[hover];
      bool icon = (menuIcon != nullptr);
      int room = icon ? 126 - 23 : 126;
      oled.setFont(u8g2_font_ncenB10_tr);
      if (oled.getStrWidth(name) > room) oled.setFont(u8g2_font_7x13B_tr);
      if (oled.getStrWidth(name) > room) oled.setFont(u8g2_font_6x10_tr);
      int w = oled.getStrWidth(name) + (icon ? 23 : 0);
      int x = (128 - w) / 2; if (x < 0) x = 0;
      if (icon) { menuIcon(hover, x, 23); x += 23; }
      oled.drawStr(x, 34, name);
      oled.setFont(u8g2_font_5x7_tr);
      // the two neighbors share the row; a long name borrows room a short one leaves,
      // and a name that still does not fit is cut at a whole letter and ends in ".."
      const char* lf = hover > 0 ? items[hover - 1] : "";
      const char* rt = hover < count - 1 ? items[hover + 1] : "";
      int lw = oled.getStrWidth(lf), rw = oled.getStrWidth(rt);
      int lmax = 116 - rw, rmax = 116 - lw;
      if (lmax < 58) lmax = 58;
      if (rmax < 58) rmax = 58;
      char nb[26];
      if (lf[0]) { menuFit(lf, nb, sizeof nb, lmax); oled.drawStr(2, 50, nb); }
      if (rt[0]) { menuFit(rt, nb, sizeof nb, rmax); oled.drawStr(126 - oled.getStrWidth(nb), 50, nb); }
      if (frac > 0.05f) {
        oled.drawFrame(14, 56, 100, 6);
        oled.drawBox(14, 56, (int)(100 * (frac > 1 ? 1 : frac)), 6);
      }
    } else {
      oled.setFont(u8g2_font_ncenB10_tr);
      oCenter("place the ball", 34);
    }
    oled.sendBuffer();
  }

  if (hover >= 0 && present && frac >= 1.0f) { jingleUp(); int picked = hover; listReset(); return picked; }
  return -1;
}

// ---- "again": after a game, a green pad a little way from the ball. Rolling onto it and
// holding starts another round; a ball left where it stopped never restarts one. ----
struct AgainPad { float c = 21; uint32_t holdT0 = 0; };
AgainPad againPad;
void againPlace() {
  float p = present ? ballP : 21.0f;
  againPad.c = (p < 21.0f) ? p + 12.0f : p - 12.0f;
  if (againPad.c < 3) againPad.c = 3;
  if (againPad.c > NUM_LEDS - 4) againPad.c = NUM_LEDS - 4;
  againPad.holdT0 = 0;
}
// draws the pad into the strip buffer; true once the ball has been held on it
bool againTick(uint32_t now, uint32_t holdMs) {
  bool done = ballStableNear(againPad.c, 2.6f, holdMs, now, againPad.holdT0);
  float fill = againPad.holdT0 ? fminf((float)(now - againPad.holdT0) / holdMs, 1.0f) : 0;
  float pulse = 0.5f + 0.5f * sinf(now * 0.006f);
  float gv = 70.0f + 70.0f * pulse + 115.0f * fill;      // stays clearly green at the low point of the pulse
  uint8_t g = (uint8_t)(gv > 255.0f ? 255.0f : gv);
  fillLeds((int)againPad.c - 2, (int)againPad.c + 2, strip.gamma32(strip.Color(0, g, g / 10)));
  return done;
}


// ============================================================================
// CONFIRM - the guard in front of anything that erases saved data (v8.0.0, tally #7)
// ============================================================================
// Step 1, "are you sure?": YES is a small red zone at a random place in the middle of the
// rail, at least 9 LEDs from the ball. Balancing the ball there for 3 s says yes. Rolling
// to either end and resting there says no, and so do lifting the ball and waiting 15 s.
// (YES is not at an end on purpose: an end stop is where a ball comes to rest when
// somebody just tilts the rig about.)
// Step 2, the reading check: four colored lights appear at random places, and the OLED
// names three of them in words only. Hold the ball on each for 1.5 s, in that order. The
// strip gives no hint of the order, so somebody who can't read the screen can't pass.
// Holding on a wrong color, or 20 s without progress, cancels.
void resetScores(int which);             // defined after the games
namespace calib { void begin(bool force, int backTo); }
namespace confirm {
  enum : uint8_t { A_NONE, A_RESET, A_UNDO_CAL, A_RECAL };
  enum CS : uint8_t { ASK, READ, RESULT };
  uint8_t act = A_NONE; int arg = 0; int backScr = SCR_MENU; bool reading = false;
  char title[22] = "", subject[22] = "";
  CS st; uint32_t t0, lastFrame, lastOled, holdT0, endT0, lastProgress;
  float yesC; bool leftEnds;
  const char* const COLOR_NAME[4] = {"RED", "GREEN", "BLUE", "YELLOW"};
  const uint32_t COLOR_RGB[4] = {0xFF0000, 0x00DC28, 0x0050FF, 0xFFC800};
  const float SPOTS[6] = {4.5f, 11.5f, 18.5f, 24.5f, 31.5f, 37.5f};   // light centers; each light is 4 LEDs
  float lightC[4]; bool lightOn[4]; uint8_t lightCol[4], order[3], step; uint32_t zoneT0[4];
  char resultA[22], resultB[30]; bool didIt;

  // Ask. `ttl` is the question, `subj` what it is about; `readingCheck` adds step 2.
  void ask(uint8_t action, int a, const char* ttl, const char* subj, bool readingCheck, int back) {
    act = action; arg = a; reading = readingCheck; backScr = back;
    snprintf(title, sizeof title, "%s", ttl); snprintf(subject, sizeof subject, "%s", subj);
    goScreen(SCR_CONFIRM);
  }

  void enter() {
    st = ASK; t0 = millis(); lastFrame = lastOled = 0; holdT0 = endT0 = 0;
    float p = present ? ballP : 21.0f;
    yesC = 21.0f;
    for (int k = 0; k < 40; k++) {
      float c = 6.0f + random(0, 31);                    // LED 6 .. 36
      if (fabsf(c - p) >= 9.0f) { yesC = c; break; }
    }
    if (fabsf(yesC - p) < 9.0f) yesC = (p < 21.0f) ? p + 12.0f : p - 12.0f;
    leftEnds = !(present && (ballP <= 2.5f || ballP >= NUM_LEDS - 3.5f));
  }

  void finish(bool yes, const char* a, const char* b) {
    didIt = yes;
    snprintf(resultA, sizeof resultA, "%s", a); snprintf(resultB, sizeof resultB, "%s", b);
    st = RESULT; t0 = millis();
    strip.clear(); strip.show();
    oledMsg2(resultA, resultB);
    if (yes) jingleDown(); else cue(CUE_CANCEL, 300, 150);
  }

  void execute() {
    if (act == A_RESET) { resetScores(arg); finish(true, "SCORES RESET", subject); }
    else if (act == A_UNDO_CAL) {
      bool ok = rails::undo();
      finish(ok, ok ? "CALIBRATION" : "NOTHING TO UNDO", ok ? "the one before is back" : "no earlier calibration");
    }
    else if (act == A_RECAL) { act = A_NONE; calib::begin(false, backScr); }
    else finish(false, "CANCELED", "nothing changed");
  }

  void startReading() {
    st = READ; t0 = millis(); step = 0; lastProgress = t0; lastOled = 0;
    float p = present ? ballP : -99.0f;
    uint8_t pick[6]; int n = 0;
    for (uint8_t i = 0; i < 6; i++) if (fabsf(SPOTS[i] - p) > 5.0f) pick[n++] = i;
    for (int i = n - 1; i > 0; i--) { int j = random(0, i + 1); uint8_t t = pick[i]; pick[i] = pick[j]; pick[j] = t; }
    uint8_t col[4] = {0, 1, 2, 3};
    for (int i = 3; i > 0; i--) { int j = random(0, i + 1); uint8_t t = col[i]; col[i] = col[j]; col[j] = t; }
    for (int i = 0; i < 4; i++) { lightC[i] = SPOTS[pick[i]]; lightCol[i] = col[i]; lightOn[i] = true; zoneT0[i] = 0; }
    // three of the four colors, in a random order of their own (the lights' places are shuffled
    // separately, so neither the places nor the colors give the order away)
    uint8_t ord[4] = {0, 1, 2, 3};
    for (int i = 3; i > 0; i--) { int j = random(0, i + 1); uint8_t t = ord[i]; ord[i] = ord[j]; ord[j] = t; }
    for (int i = 0; i < 3; i++) order[i] = ord[i];
    cue(CUE_READY, 880, 80);
  }

  void tick(uint32_t now) {
    if (st == RESULT) {
      if (now - t0 >= 1700) { act = A_NONE; goScreen(backScr); }
      return;
    }

    if (st == ASK) {
      bool yes = ballStableNear(yesC, 2.6f, 3000, now, holdT0);
      bool atEnd = present && (ballP <= 2.5f || ballP >= NUM_LEDS - 3.5f);
      if (present && !atEnd) leftEnds = true;
      if (atEnd && leftEnds) { if (!endT0) endT0 = now; } else endT0 = 0;
      if (yes) { if (reading) startReading(); else execute(); return; }
      if ((endT0 && now - endT0 >= 1500) || now - t0 >= 15000) { finish(false, "CANCELED", "nothing changed"); return; }

      float fill = holdT0 ? fminf((now - holdT0) / 3000.0f, 1.0f) : 0;
      if (now - lastFrame >= 25) {
        lastFrame = now;
        strip.clear();
        fillLeds(0, 2, strip.Color(40, 40, 40)); fillLeds(NUM_LEDS - 3, NUM_LEDS - 1, strip.Color(40, 40, 40));
        float pulse = 0.5f + 0.5f * sinf(now * 0.008f);
        uint8_t r = (uint8_t)(90 + 60 * pulse + 105 * fill);
        fillLeds((int)yesC - 2, (int)yesC + 2, strip.gamma32(strip.Color(r, 0, 0)));
        ballGlow(0xFFFFFF, 1.8f);
        strip.show();
      }
      if (now - lastOled >= 200) {
        lastOled = now;
        oled.clearBuffer();
        oTitle(title, 13);
        oled.setFont(u8g2_font_6x10_tr);
        oCenter(subject, 26);
        oCenter("YES: hold on RED", 40);
        oCenter("NO: roll to an end", 51);
        if (fill > 0.03f) { oled.drawFrame(14, 56, 100, 6); oled.drawBox(14, 56, (int)(100 * fill), 6); }
        oled.sendBuffer();
      }
      return;
    }

    // READ: hold on the named colors, in order
    for (int i = 0; i < 4; i++) {
      if (!lightOn[i]) continue;
      if (ballStableNear(lightC[i], 2.3f, 1500, now, zoneT0[i])) {
        if (lightCol[i] == order[step]) {
          lightOn[i] = false; zoneT0[i] = 0; step++; lastProgress = now; lastOled = 0;
          cueRate(CUE_STEP, 0.9f + 0.1f * step, 700 + step * 150, 90);
          if (step >= 3) { execute(); return; }
        } else { finish(false, "CANCELED", "wrong color: nothing changed"); return; }
      }
    }
    if (now - lastProgress >= 20000) { finish(false, "CANCELED", "nothing changed"); return; }

    if (now - lastFrame >= 25) {
      lastFrame = now;
      strip.clear();
      for (int i = 0; i < 4; i++) {
        if (!lightOn[i]) continue;
        float k = zoneT0[i] ? 0.55f + 0.45f * fminf((now - zoneT0[i]) / 1500.0f, 1.0f) : 0.55f;
        fillLeds((int)(lightC[i] - 1.5f), (int)(lightC[i] + 1.5f), strip.gamma32(dimColor(COLOR_RGB[lightCol[i]], k)));
      }
      ballGlow(0xFFFFFF, 1.5f);
      strip.show();
    }
    if (now - lastOled >= 250) {
      lastOled = now;
      oled.clearBuffer();
      oTitle(title, 13);
      oled.setFont(u8g2_font_6x10_tr);
      oCenter("hold on, in order:", 30);
      // the three names on one line; the ones already done are struck through
      char line[26]; snprintf(line, sizeof line, "%s, %s, %s", COLOR_NAME[order[0]], COLOR_NAME[order[1]], COLOR_NAME[order[2]]);
      int x = (128 - oled.getStrWidth(line)) / 2; if (x < 0) x = 0;
      for (int k = 0; k < 3; k++) {
        const char* nm = COLOR_NAME[order[k]];
        oled.drawStr(x, 46, nm);
        int w = oled.getStrWidth(nm);
        if (k < step) oled.drawHLine(x, 42, w);
        x += w;
        if (k < 2) { oled.drawStr(x, 46, ","); x += oled.getStrWidth(", "); }
      }
      oled.setFont(u8g2_font_5x7_tr);
      oCenter("a wrong color cancels", 61);
      oled.sendBuffer();
    }
  }
}

// ============================================================================
// APP: LUMEN CHASE (game logic from v6.1, screens fixed, big score font)
// ============================================================================
namespace chase {
  const uint32_t GAME_MS = 70000UL, DWELL_MS = 1000, GRACE_MS = 150;   // 70s game (2026 request)
  const uint32_t SHOW_MS = 3000;
  const int W_START = 7, W_END = 3, MIN_JUMP = 8;                      // difficulty floor: 3-LED zones
  enum CState { ATTRACT, COUNTDOWN, PLAY, GAMEOVER };
  CState st;
  uint32_t stateT0, lastFrame, lastTick, lastOled, enterT;
  int score, high, zoneW, lastSecLeft;
  float zoneC;
  uint32_t dwellStart, lastInZone;
  bool dwelling, newHigh, oledFlash;
  float holdP; uint32_t holdT0;

  // (the saved-data name "lumen" is from the game's first version; keeping it keeps the best)
  void loadHigh()  { prefs.begin("lumen", false); high = prefs.getInt("high", 0); prefs.end(); }
  void saveHigh()  { prefs.begin("lumen", false); prefs.putInt("high", high); prefs.end(); }
  void resetHigh() { high = 0; saveHigh(); }

  void oledAttract(bool blink) {
    char s[24];
    oled.clearBuffer();
    oled.setFont(u8g2_font_ncenB14_tr);
    oCenter("LUMEN", 16); oCenter("CHASE", 34);          // two lines: never clips
    oled.setFont(u8g2_font_6x10_tr);
    snprintf(s, sizeof s, "HIGH %d", high); oCenter(s, 48);
    if (blink) oCenter("hold ball to start", 62);        // 18 chars: fits
    oled.sendBuffer();
  }
  void oledCountdown(int k) {
    oled.clearBuffer();
    if (k > 0) { char s[12]; snprintf(s, sizeof s, "%d", k);
      oled.setFont(u8g2_font_logisoso24_tn); oCenter(s, 44); }
    else { oled.setFont(u8g2_font_ncenB14_tr); oCenter("GO!", 40); }
    oled.sendBuffer();
  }
  void oledPlay(int secLeft) {
    char t[16], s[20];
    snprintf(t, sizeof t, "%d:%02d", secLeft / 60, secLeft % 60);
    oled.clearBuffer();
    oled.setFont(u8g2_font_logisoso24_tn); oCenter(t, 30);
    oled.setFont(u8g2_font_10x20_tr);                    // BIG score (per request)
    snprintf(s, sizeof s, "%d", score); oled.drawStr(0, 62, s);
    oled.setFont(u8g2_font_6x10_tr);
    snprintf(s, sizeof s, "HI %d", high);
    oled.drawStr(128 - oled.getStrWidth(s), 60, s);
    oled.sendBuffer();
  }
  void oledOver(bool flashOn) {
    char s[20];
    oled.clearBuffer();
    if (newHigh && flashOn) { oled.setDrawColor(1); oled.drawBox(0, 0, 128, 64); oled.setDrawColor(0); }
    oled.setFont(u8g2_font_6x10_tr);
    oCenter(newHigh ? "NEW HIGH SCORE!" : "GAME OVER", 10);
    oled.setFont(u8g2_font_logisoso24_tn);
    snprintf(s, sizeof s, "%d", score); oCenter(s, 40);
    oled.setFont(u8g2_font_5x7_tr);
    snprintf(s, sizeof s, "high %d", high); oCenter(s, 52);
    oCenter("again: roll onto GREEN", 62);
    oled.setDrawColor(1);
    oled.sendBuffer();
  }

  int widthFor(uint32_t el) {
    int w = W_START - (int)((uint32_t)(W_START - W_END) * el / GAME_MS);
    return w < W_END ? W_END : w;
  }
  void clampZone() {
    float half = zoneW / 2.0f;
    if (zoneC - half < 0) zoneC = half;                  // full rail (v7.2.3)
    if (zoneC + half > NUM_LEDS - 1) zoneC = NUM_LEDS - 1 - half;
  }
  void spawnZone() {
    for (int t = 0; t < 40; t++) {
      float c = random(0, NUM_LEDS);
      float half = zoneW / 2.0f;
      if (c - half < 0 || c + half > NUM_LEDS - 1) continue;
      if (present && fabsf(c - ballP) < MIN_JUMP) continue;
      zoneC = c; break;
    }
    clampZone(); dwelling = false;
  }
  // a point: two rising beeps, higher for a narrower zone, then the new zone's own
  void pointSound(int pts) {
    static SfxStep tune[3];
    tune[0] = {(uint16_t)(660 + pts * 60), 80};
    tune[1] = {(uint16_t)(990 + pts * 90), 95};
    tune[2] = {523, 70};
    sfx::play(tune, 3, buzz);
  }
  bool inZone() { return present && fabsf(ballP - zoneC) <= zoneW / 2.0f + 0.25f; }

  void renderPlay(uint32_t now, uint32_t elapsed) {
    strip.clear();
    bool lastTen = (GAME_MS - elapsed) <= 10000;
    float pulse = 0.55f + 0.45f * sinf(now * 0.008f);
    int zLo = (int)ceilf(zoneC - zoneW / 2.0f), zHi = (int)floorf(zoneC + zoneW / 2.0f);
    float fill = dwelling ? (float)(now - dwellStart) / DWELL_MS : 0.0f;
    if (fill > 1) fill = 1;
    for (int i = zLo; i <= zHi; i++) {
      if (i < 0 || i >= NUM_LEDS) continue;
      float dEdge = fminf(i - zLo, zHi - i) + 1.0f;
      float need  = (zHi - zLo) / 2.0f + 1.0f;
      bool greened = dwelling && (fill >= dEdge / need * 0.999f);
      uint32_t c = greened ? strip.Color(0, 200, 30)
                 : lastTen ? strip.Color((uint8_t)(255 * pulse), (uint8_t)(60 * pulse), 0)
                           : strip.Color((uint8_t)(255 * pulse), (uint8_t)(160 * pulse), 0);
      strip.setPixelColor(i, strip.gamma32(c));
    }
    ballGlow(0xFFFFFF, 2.0f);
    strip.show();
  }

  void enter() {
    st = ATTRACT; holdP = -1; lastOled = 0; lastFrame = 0; oledFlash = false;
    enterT = millis();
    oledAttract(true);
  }

  void tick(uint32_t now) {
    switch (st) {
    case ATTRACT: {
      if (now - lastFrame >= 12) {
        strip.clear();
        float breathe = 0.35f + 0.30f * sinf(now * 0.002f);
        for (int i = 0; i < NUM_LEDS; i++) {
          uint16_t hue = (uint16_t)((uint32_t)i * 54613UL / (NUM_LEDS - 1) + now * 6);
          strip.setPixelColor(i, strip.gamma32(strip.ColorHSV(hue, 255, (uint8_t)(255 * breathe))));
        }
        ballGlow(0xFFFFFF, 2.5f);
        strip.show();
        lastFrame = now;
      }
      if (now - lastOled >= 800) { oledFlash = !oledFlash; oledAttract(oledFlash); lastOled = now; }
      if (present) {                                     // start-hold anywhere (v7.2.3)
        // v8.0.0: the hold can't start in the first 1.5 s, so the title and high score are seen
        if (holdP < 0 || fabsf(ballP - holdP) > 1.5f || now - enterT < 1500) { holdP = ballP; holdT0 = now; }
        else if (now - holdT0 >= 1000) { st = COUNTDOWN; stateT0 = now; holdP = -1; lastTick = 0; }
      } else holdP = -1;
      break; }

    case COUNTDOWN: {
      uint32_t el = now - stateT0;
      int k = 3 - (int)(el / 800);
      if (now - lastTick >= 800 || lastTick < stateT0) {
        if (k == 0) cue(CUE_GO, 1046, 300); else cue(CUE_TICK, 523, 120);
        oledCountdown(k); lastTick = now;
      }
      strip.clear();
      int bar = (k > 0) ? k * 6 : 0;
      for (int i = 0; i < bar; i++) {
        strip.setPixelColor(i, strip.Color(200, 200, 200));
        strip.setPixelColor(NUM_LEDS - 1 - i, strip.Color(200, 200, 200));
      }
      strip.show();
      if (el >= 2800) {
        st = PLAY; stateT0 = now; score = 0; newHigh = false;
        zoneW = W_START; spawnZone(); buzz(523, 60); lastSecLeft = -1;
      }
      break; }

    case PLAY: {
      uint32_t elapsed = now - stateT0;                  // the clock runs on while the ball is off the rails
      if (elapsed >= GAME_MS) {
        st = GAMEOVER; stateT0 = now; againPlace();
        newHigh = (score > high);
        if (newHigh) { high = score; saveHigh(); }
        oledOver(true);
        if (newHigh) jingleHigh(); else jingleOver();
        break;
      }
      int w = widthFor(elapsed);
      if (w != zoneW) { zoneW = w; clampZone(); }
      if (inZone()) {
        lastInZone = now;
        if (!dwelling) { dwelling = true; dwellStart = now; }
        if (now - dwellStart >= DWELL_MS) {
          int pts = 8 - zoneW; score += pts;
          pointSound(pts);
          spawnZone();
          oledPlay(lastSecLeft < 0 ? (int)((GAME_MS - elapsed) / 1000) : lastSecLeft);
        }
      } else if (dwelling && now - lastInZone > GRACE_MS) dwelling = false;
      int secLeft = (int)((GAME_MS - elapsed) / 1000);
      if (secLeft != lastSecLeft) {
        lastSecLeft = secLeft; oledPlay(secLeft);
        if (secLeft <= 10 && secLeft > 0 && !sfx::busy()) buzz(1200, 25);
      }
      if (now - lastFrame >= 8) { renderPlay(now, elapsed); lastFrame = now; }
      break; }

    case GAMEOVER: {
      bool showing = now - stateT0 < SHOW_MS;            // first the score on the strip, then the "again" pad
      if (now - lastFrame >= (newHigh && showing ? 45 : 25)) {
        strip.clear();
        if (!showing) {
          if (againTick(now, 1200)) { st = COUNTDOWN; stateT0 = now; lastTick = 0; strip.clear(); }
          ballGlow(0xFFFFFF, 1.8f);
        } else if (newHigh) {
          for (int k = 0; k < 12; k++)
            strip.setPixelColor(random(0, NUM_LEDS), strip.gamma32(strip.ColorHSV(random(0, 65535), 255, 255)));
        } else {
          int bar = high > 0 ? (int)((float)score / high * NUM_LEDS) : score;
          if (bar > NUM_LEDS) bar = NUM_LEDS;
          for (int i = 0; i < bar; i++) strip.setPixelColor(i, strip.Color(0, 160, 40));
        }
        strip.show(); lastFrame = now;
      }
      if (newHigh && st == GAMEOVER && now - lastOled >= 300) { oledFlash = !oledFlash; oledOver(oledFlash); lastOled = now; }
      if (st == GAMEOVER && now - stateT0 >= 60000) goScreen(SCR_GAMES);
      break; }
    }
  }
}


// ============================================================================
// APP: RAINBOW PLAY (v5 freeplay: positional rainbow glow + theremin)
// ============================================================================
namespace rainbow {
  uint32_t lastShow = 0, lastTone = 0;
  void enter() { introCard("RAINBOW PLAY", "roll and listen. lift the ball to leave", PS_NONE); }
  void tick(uint32_t now) {
    if (now - lastShow >= 8) {
      strip.clear();
      if (present) {
        int base = (int)floorf(ballP);
        for (int i = base - 2; i <= base + 3; i++) {
          if (i < 0 || i >= NUM_LEDS) continue;
          float w = 1.0f - fabsf((float)i - ballP) / 2.5f;
          if (w <= 0) continue;
          uint16_t hue = (uint16_t)((uint32_t)i * 54613UL / (NUM_LEDS - 1));
          strip.setPixelColor(i, strip.gamma32(strip.ColorHSV(hue, 255, (uint8_t)(255 * w))));
        }
      }
      strip.show(); lastShow = now;
    }
    if (!present) buzzOff();
    else if (now - lastTone >= 20) {
#if DEVICE_G2
      buzz(120.0f * powf(2.0f, rawFilt / 1024.0f));
#else
      buzz(165.0f * powf(2.0f, rawFilt / 1365.0f));     // v9.0.0: three octaves, E3 to E6: lower and rounder on a speaker
#endif
      lastTone = now;
    }
  }
}

// ============================================================================
// APP: TRACER — leader records a 20s run; follower chases the ghost.
// Versus: leader wants max tracking error. Coop: shared score = lead
// difficulty x time-in-lock.
// v8.0.0: after the hand-over the follower first holds the ball on the ghost's starting
// light, so the chase starts fair (it used to start on a timer, wherever the ball was);
// the universal exit waits while the rig changes hands; the result says what it means.
// ============================================================================
namespace tracer {
  enum TS : uint8_t { MODE, INTRO, LEADIN, RECORD, HANDOFF, FOLLOWIN, PLAYBACK, RESULT };
  TS st; bool coop;
  const int NSAMP = 400;                    // 20s @ 20Hz
  uint8_t rec[NSAMP];                       // position * 4 (fixed point)
  int recN; uint32_t t0, lastSamp, lastFrame, lastOled, holdT0;
  float lastLeadP, sumErr, teamPts; int nErr, nLock;

  void enter() { st = MODE; listReset(); }
  const char* modeTop(int i) {
    static const char* const T[3] = {"stay close: team score", "leader shakes follower", ""};
    return T[i < 3 ? i : 2];
  }
  float ghostAt(int idx) { return (rec[idx] - 2.0f) / 4.0f; }

  void tick(uint32_t now) {
    switch (st) {
    case MODE: {
      static const char* m[] = {"Co-op", "Versus", "< Back"};
      menuTop = modeTop;
      int pick = listMenu(now, "TRACER", m, 3);
      if (pick == 2) { goScreen(SCR_GAMES); break; }
      if (pick >= 0) {
        coop = (pick == 0);
        st = INTRO; t0 = now;
        strip.clear(); strip.show();
        introCard("TRACER", "leader rolls a path. follower chases it", PS_TURNS);
      }
      break; }

    case INTRO:
      if (now - t0 >= 2600) { st = LEADIN; t0 = now; oledMsg2("LEADER: READY", "recording in 3 s"); cue(CUE_READY, 523, 100); }
      break;

    case LEADIN:
      if (now - t0 >= 3000) {
        st = RECORD; t0 = now; lastSamp = 0; recN = 0; lastLeadP = present ? ballP : 21;
        cue(CUE_GO, 1046, 200);
      }
      break;

    case RECORD: {
      if (now - lastSamp >= 50 && recN < NSAMP) {
        lastSamp = now;
        float p = present ? ballP : lastLeadP;
        lastLeadP = p;
        rec[recN++] = (uint8_t)(fminf(fmaxf(p, 0), 42.0f) * 4.0f + 2.0f);
      }
      if (now - lastFrame >= 12) {
        lastFrame = now;
        strip.clear();
        int prog = (int)((float)recN / NSAMP * NUM_LEDS);
        for (int i = 0; i < prog; i++) strip.setPixelColor(i, strip.Color(0, 30, 0));
        ballGlow(0x00FFFF, 2.2f);              // leader records in cyan
        strip.show();
      }
      if (now - lastOled >= 500) {
        lastOled = now;
        char b[40]; snprintf(b, sizeof b, "recording: %d s left", (NSAMP - recN) / 20);
        oledMsg2("LEADER", b);
      }
      if (recN >= NSAMP) {
        st = HANDOFF; t0 = now; holdT0 = 0;
        absentHoldUntil = now + 25000;         // the rig is changing hands
        oledMsg2("PASS THE RIG", "follower: hold the ball on the blue light");
        jingleUp();
      }
      break; }

    case HANDOFF:                              // wait for the follower at the ghost's first position
      if (now - lastFrame >= 25) {
        lastFrame = now;
        strip.clear();
        float blink = 0.5f + 0.5f * sinf(now * 0.010f);
        glowAt(ghostAt(0), strip.Color(0, (uint8_t)(255 * blink), (uint8_t)(255 * blink)), 2.2f);
        ballGlow(0xFFFFFF, 2.0f);
        strip.show();
      }
      if (ballStableNear(ghostAt(0), 2.5f, 800, now, holdT0) || now - t0 >= 25000) {
        st = FOLLOWIN; t0 = now; absentHoldUntil = 0;
        oledMsg2("FOLLOW THE GHOST", "starting in 3 s"); cue(CUE_READY, 523, 100);
      }
      break;

    case FOLLOWIN:
      if (now - lastFrame >= 25) {
        lastFrame = now; strip.clear();
        glowAt(ghostAt(0), 0x00FFFF, 2.2f); ballGlow(0xFFFFFF, 2.0f);
        strip.show();
      }
      if (now - t0 >= 3000) {
        st = PLAYBACK; t0 = now; sumErr = 0; nErr = 0; nLock = 0; teamPts = 0; lastSamp = 0;
        cue(CUE_GO, 1046, 200);
      }
      break;

    case PLAYBACK: {
      int idx = (now - t0) / 50;
      if (idx >= NSAMP) {                      // done — score it
        float avgErr = nErr ? sumErr / nErr : 8;
        int sync = nErr ? 100 * nLock / nErr : 0;
        st = RESULT; t0 = now;
        char a[22], b[64];
        if (coop) {
          int sc = (int)teamPts;
          int best = scoreGet("tracer", 0);
          if (sc > best) { scorePut("tracer", sc); best = sc; }
          snprintf(a, sizeof a, "TEAM SCORE %d", sc);
          snprintf(b, sizeof b, "together %d%% of the time. best %d", sync, best);
          oledMsg2(a, b);
        } else {
          snprintf(b, sizeof b, "average gap %.1f LEDs. under 3.0: follower wins", avgErr);
          oledMsg2(avgErr > 3.0f ? "LEADER WINS" : "FOLLOWER WINS", b);
        }
        jingleUp();
        break;
      }
      float pg = ghostAt(idx);
      if (now - lastSamp >= 50) {
        lastSamp = now;
        float e = present ? fabsf(pg - ballP) : 8.0f;
        if (e > 8) e = 8;
        sumErr += e; nErr++;
        if (e < 2.5f) nLock++;
        if (coop && e < 2.5f && idx > 0)
          teamPts += fabsf((rec[idx] - rec[idx - 1]) / 4.0f);   // lead difficulty while locked
      }
      if (now - lastFrame >= 12) {
        lastFrame = now;
        strip.clear();
        glowAt(pg, 0x00FFFF, 2.2f);            // the ghost
        ballGlow(0xFFFFFF, 2.0f);
        strip.show();
      }
      if (now - lastOled >= 500) {
        lastOled = now;
        float e = present ? fabsf(pg - ballP) : 8.0f;
        oled.clearBuffer();
        oled.setFont(u8g2_font_6x10_tr);
        oCenter(coop ? "STAY LOCKED!" : "DON'T LOSE IT!", 12);
        oled.drawFrame(14, 26, 100, 10);
        int w = (int)fminf(e / 8.0f * 100, 100);
        if (w < 100) oled.drawBox(14, 26, 100 - w, 10);      // fuller bar = better tracking
        char b[20]; snprintf(b, sizeof b, "%d s left", (NSAMP - idx) / 20);
        oCenter(b, 56);
        oled.sendBuffer();
      }
      break; }

    case RESULT:
      if (now - t0 >= 6500) goScreen(SCR_GAMES);
      break;
    }
  }
}

// ============================================================================
// APP: SUMMIT PUTT — stop the ball inside the window. 9 holes, golf scoring.
// v8.0.0: the first green is never under the ball; the green stops shrinking at 3 LEDs
// (Lumen Chase's own floor; it used to reach 2); a how-to card; the screen says what a
// stroke is.
// ============================================================================
namespace summit {
  enum SS : uint8_t { INTRO, HOLE, DONE };
  SS st; int hole, strokes, totalStrokes; float pin, tol;
  const float EDGE_MARGIN = 0.8f;      // LEDs. A ball has to go this far off the green before it can come back for another stroke
  bool wasIn; uint32_t settleT0, t0, lastFrame, lastOled;

  void newHole() {
    float from = present ? ballP : pin;
    for (int t = 0; t < 30; t++) { pin = 2 + random(0, NUM_LEDS - 4); if (fabsf(pin - from) >= 8) break; }
    if (fabsf(pin - from) < 8) pin = from < 21 ? from + 10 : from - 10;
    tol = fmaxf(1.5f, 3.0f - hole * 0.25f);
    strokes = 0; wasIn = false; settleT0 = 0;
  }
  void enter() {
    st = INTRO; hole = 0; totalStrokes = 0; pin = 21; t0 = millis(); lastOled = 0;
    introCard("SUMMIT PUTT", "stop on the green. fewest strokes wins", PS_SOLO);
  }

  void tick(uint32_t now) {
    if (st == INTRO) { if (now - t0 >= 2600) { st = HOLE; newHole(); } return; }
    if (st == DONE) { if (now - t0 >= 6500) goScreen(SCR_GAMES); return; }

    bool in = present && fabsf(ballP - pin) <= tol + (wasIn ? EDGE_MARGIN : 0);
    if (in && !wasIn) { strokes++; settleT0 = now; buzz(700, 30); }
    if (!in) settleT0 = 0;
    wasIn = in;

    if (settleT0 && now - settleT0 >= 1200) {    // HOLED
      totalStrokes += strokes;
      jingleUp();
      hole++;
      if (hole >= 9) {
        st = DONE; t0 = now;
        int par = 18, diff = totalStrokes - par;
        int best = scoreGet("summit", 99);
        if (totalStrokes < best) { scorePut("summit", totalStrokes); best = totalStrokes; }
        char b[48]; snprintf(b, sizeof b, "%d strokes, par %d (%+d). best %d", totalStrokes, par, diff, best);
        oledMsg2("ROUND DONE", b);
        return;
      }
      newHole();
    }

    if (now - lastFrame >= 12) {
      lastFrame = now;
      strip.clear();
      float fill = settleT0 ? fminf((now - settleT0) / 1200.0f, 1.0f) : 0;
      for (int i = (int)ceilf(pin - tol); i <= (int)floorf(pin + tol); i++)
        if (i >= 0 && i < NUM_LEDS)
          strip.setPixelColor(i, strip.gamma32(strip.Color(0, (uint8_t)(80 + 175 * fill), 20)));
      if ((int)pin >= 0 && (int)pin < NUM_LEDS)
        strip.setPixelColor((int)pin, strip.gamma32(strip.Color(255, 180, 0)));
      ballGlow(0xFFFFFF, 1.8f);
      strip.show();
    }
    if (now - lastOled >= 400) {
      lastOled = now;
      oled.clearBuffer();
      oled.setFont(u8g2_font_6x10_tr);
      char b[28];
      snprintf(b, sizeof b, "HOLE %d/9   par 2", hole + 1); oCenter(b, 10);
      oled.setFont(u8g2_font_10x20_tr);
      snprintf(b, sizeof b, "%d", strokes); oCenter(b, 33);
      oled.setFont(u8g2_font_6x10_tr);
      snprintf(b, sizeof b, "strokes   total %d", totalStrokes); oCenter(b, 48);
      oled.setFont(u8g2_font_5x7_tr);
      oCenter("entering green = 1 stroke", 62);
      oled.sendBuffer();
    }
  }
}

// ============================================================================
// APP: QUICK DRAW — turn-based reaction duel. 5 rounds each; lowest total wins.
// ============================================================================
namespace draw {
  enum DS : uint8_t { INTRO, PROMPT, ARM, FALSE_START, FIRE, RESULT, OVER };
  DS st; int player, round; uint32_t totals[2];
  float target; uint32_t t0, fireAt, lastOled, holdT0v, lastFrame;

  void enter() {
    player = 0; round = 0; totals[0] = totals[1] = 0; st = INTRO; holdT0v = 0; t0 = millis(); lastOled = 0;
    introCard("QUICK DRAW", "wait for the flash, then race to it", PS_TURNS);
  }
  void toPrompt(uint32_t now) { st = PROMPT; holdT0v = 0; lastOled = 0; absentHoldUntil = now + 15000; }
  void falseStart(uint32_t now) {
    totals[player] += 1500; cue(CUE_ERROR, 150, 300);
    strip.clear(); strip.show();
    oledMsg2("FALSE START", "+1.5 s penalty");
    st = FALSE_START; t0 = now;
  }

  void tick(uint32_t now) {
    switch (st) {
    case INTRO:
      if (now - t0 >= 2600) toPrompt(now);
      break;

    case PROMPT: {
      if (now - lastOled >= 1000 || !lastOled) {
        lastOled = now;
        char a[24], b[72];
        snprintf(a, sizeof a, "PLAYER %d", player + 1);
        snprintf(b, sizeof b, "round %d of 5: hold the ball at the center light", round + 1);
        oledMsg2(a, b);
      }
      if (now - lastFrame >= 25) {
        lastFrame = now;
        strip.clear();
        strip.setPixelColor(21, strip.Color(60, 60, 60));
        ballGlow(0xFFFF00, 1.5f);
        strip.show();
      }
      if (ballStableNear(21, 2.5f, 900, now, holdT0v)) {
        st = ARM; t0 = now; fireAt = now + random(1200, 3500); absentHoldUntil = 0;
        oledMsg2("STEADY...", "wait for the flash");
      }
      break; }

    case ARM:
      if (now - lastFrame >= 25) { lastFrame = now; strip.clear(); strip.show(); }
      if (!present || fabsf(ballP - 21) > 3.0f) { falseStart(now); break; }     // rolled off or lifted too early
      if (now >= fireAt) {
        target = (random(0, 2) ? 21 + random(9, 17) : 21 - random(9, 15));
        if (target < 2) target = 2;
        st = FIRE; t0 = now; buzz(1400, 120);
      }
      break;

    case FALSE_START:
      if (now - t0 >= 900) toPrompt(now);
      break;

    case FIRE: {
      // "no ball" shows LEAVE_MS after the lift, so a lift seen this soon came before the flash
      if (!present && now - t0 < LEAVE_MS) { falseStart(now); break; }
      if (now - lastFrame >= 12) {
        lastFrame = now;
        strip.clear();
        for (int i = (int)target - 1; i <= (int)target + 1; i++)
          if (i >= 0 && i < NUM_LEDS) strip.setPixelColor(i, strip.Color(255, 255, 255));
        ballGlow(0xFFFF00, 1.8f);
        strip.show();
      }
      uint32_t ms = now - t0;
      bool got = present && fabsf(ballP - target) <= 1.7f;
      if (got || ms >= 5000) {
        uint32_t score = got ? ms : 5000;
        totals[player] += score;
        char b[24]; snprintf(b, sizeof b, "%lu ms", (unsigned long)score);
        oledMsg2(got ? "HIT!" : "TIMEOUT", b);
        if (got) cue(CUE_POINT, 990, 150); else cue(CUE_ERROR, 200, 150);
        st = RESULT; t0 = now;
      }
      break; }

    case RESULT:
      if (now - t0 >= 1400) {
        player = 1 - player;
        if (player == 0) round++;
        if (round >= 5) {
          st = OVER; t0 = now;
          char b[48];
          snprintf(b, sizeof b, "P1 %.1f s   P2 %.1f s. lowest time wins", totals[0] / 1000.0f, totals[1] / 1000.0f);
          oledMsg2(totals[0] < totals[1] ? "PLAYER 1 WINS" : (totals[1] < totals[0] ? "PLAYER 2 WINS" : "DEAD HEAT"), b);
          jingleHigh();
        } else toPrompt(now);
      }
      break;

    case OVER:
      if (now - t0 >= 6500) goScreen(SCR_GAMES);
      break;
    }
  }
}

// ============================================================================
// APP: LAVA (v8.0.0 rebuild, tally #5 and #6) — the floor is lava: stay on the dark ground
// ============================================================================
// The round starts with safe ground built round wherever the ball is. Lava (red) covers
// the rest. It does not kill on touch: it heats the ball, and ground cools it. At 100
// heat the ball burns up. Every 20 s a new wave makes it harder:
//   Shift     the next ground's edges blink green, the ground that will be lost shimmers
//             orange, then a path opens and lava pours in from the far side. Race it.
//   Creep     (wave 2) between shifts the ground's edges inch inward.
//   Eruption  (wave 3) a spot of ground bubbles, bursts for 2 s, then cools.
//   Leap      (wave 4) a shift with no path: 2-3 LEDs of lava to dash across.
//   Embers    gold sparks worth 5 points; from wave 5 some sit 1 LED inside the lava.
//   Wave 6+   narrower ground, shorter warnings, faster lava, hazards overlap; from wave 7
//             shorter rests between shifts, hotter lava, and ground that cools the ball
//             less and less (not at all from wave 16), so every round does end.
// Where and when things happen is drawn at random as the round plays; only the
// difficulty table is fixed. Fairness rules the code keeps at every wave:
//   1. the first ground is built round the ball
//   2. no ground turns to lava without a visible warning of at least the wave's warning
//      time (never under 1.2 s); creep is the one slow, always-visible exception
//   3. a shift shows where it is going when its warning starts, and moves at most 28 LEDs
//   4. lava flows at 25 LEDs/s at most
//   5. a leap's band is 3 LEDs at most
//   6. an eruption leaves 6 LEDs of ground in one piece
//   7. the ball's center may sit half an LED into lava for free, the same at both ends
namespace lava {
  // ---- numbers to tune by feel ----
  const uint32_t WAVE_MS = 20000, EMBER_LIFE_MS = 5000, ERUPT_HOT_MS = 2000, INTRO_MS = 1500;
  const float MIN_SAFE = 6.0f;
  const float HEAT_EARLY = 50.0f, HEAT_LATE = 70.0f, COOL = 20.0f;   // heat per second
  const float HEAT_STEP = 6.0f, HEAT_MAX = 130.0f;      // from wave 6 lava heats a little more each wave
  const int   LATE_GAP_STEP_MS = 300, LATE_GAP_MIN_MS = 1500;
  const float COOL_STEP = 2.0f;         // from wave 7 the ground cools the ball less each wave (none from wave 16)
  const int   LEAP_PCT = 35, LEAP_PCT_LATE = 50;        // how often a shift is a leap (late = wave 9 on)
  const int   EMBER_PTS = 5;
  const float CREEP = 0.20f;            // LEDs per second per side, jittered +/- 25 %
  const float EDGE_GRACE = 0.5f;
  struct Wave { float width, warnS, flow; uint16_t gapLo, gapHi; };
  const Wave WAVES[5] = {{16, 2.5f, 10, 7000, 9000}, {14, 2.2f, 12, 6000, 8000}, {12, 2.0f, 14, 6000, 8000},
                         {11, 1.8f, 16, 5000, 7000}, {10, 1.6f, 18, 5000, 7000}};
  Wave waveSpec(int n) {
    if (n <= 5) return WAVES[n < 1 ? 0 : n - 1];
    Wave w = WAVES[4]; int k = n - 5;
    w.width = fmaxf(7.0f, 10.0f - k); w.warnS = fmaxf(1.2f, 1.6f - 0.1f * k);
    w.flow = fminf(25.0f, 18.0f + 2.0f * k);
    int lo = 4000 - LATE_GAP_STEP_MS * (k - 1);          // from wave 7 the rests between shifts shorten,
    if (lo < LATE_GAP_MIN_MS) lo = LATE_GAP_MIN_MS;      // so every round does end
    w.gapLo = (uint16_t)lo; w.gapHi = (uint16_t)(lo + 2000);
    return w;
  }
  float heatRate(int n) {                                // heat per second while in lava
    if (n <= 2) return HEAT_EARLY;
    if (n <= 5) return HEAT_LATE;
    return fminf(HEAT_MAX, HEAT_LATE + HEAT_STEP * (n - 5));
  }
  float coolRate(int n) {                                // heat lost per second on safe ground
    if (n <= 6) return COOL;
    return fmaxf(0.0f, COOL - COOL_STEP * (n - 6));
  }

  enum LS : uint8_t { PAD, COUNT, PLAY, BURN, OVER };
  enum : uint8_t { S_IDLE, S_WARN, S_FLOW };
  enum : uint8_t { E_IDLE, E_WARN, E_HOT };
  LS st; uint32_t t0, playT0, lastTick, lastFrame, lastOled, lastSizzle, bannerUntil;
  float gA, gB;                         // the safe ground, from LED position gA to gB
  uint8_t sh; bool leap, lastLeap; int dir, lastDir, sameDir;
  float nA, nB, fA, fB; uint32_t shT0, nextShift; float prevC[2];
  uint8_t er; float eA, eB; uint32_t erT0, nextErupt;
  float creepRate;
  bool emberOn; float emberP; uint32_t emberT0, nextEmber;
  float heat, padC, holdP; uint32_t holdT0;
  int score, embers, wave, best; bool newBest;

  const SfxStep SFX_SHIFT[] = {{880, 90}, {0, 60}, {880, 90}};
  const SfxStep SFX_WAVE[]  = {{523, 70}, {659, 70}, {784, 70}, {1046, 120}};
  const SfxStep SFX_EMBER[] = {{1318, 45}, {1568, 70}};
  const SfxStep SFX_BURN[]  = {{440, 120}, {330, 120}, {220, 160}, {150, 320}};

  // Is position p safe ground right now?
  bool safeAt(float p) {
    if (sh == S_FLOW) {
      if (leap) { if (!((p >= fA && p <= fB) || (p >= nA && p <= nB))) return false; }
      else if (p < fA || p > fB) return false;
    } else if (p < gA || p > gB) return false;
    if (er == E_HOT && p >= eA && p <= eB) return false;
    return true;
  }
  bool ballInLava() {
    if (!present) return true;          // a lifted ball heats like lava: no lifting it over a shift
    return !(safeAt(ballP) || safeAt(ballP - EDGE_GRACE) || safeAt(ballP + EDGE_GRACE));
  }
  // Is LED i showing a warning (ground that is about to become lava)?
  bool warnAt(int i) {
    float p = (float)i;
    if (sh == S_WARN && p >= gA && p <= gB && (leap || p < nA || p > nB)) return true;
    if (er == E_WARN && p >= eA && p <= eB) return true;
    return false;
  }

  void startRound(float c) {
    Wave w = waveSpec(1);
    gA = c - w.width / 2; gB = c + w.width / 2;
    if (gA < 0) { gB -= gA; gA = 0; }
    if (gB > NUM_LEDS - 1) { gA -= gB - (NUM_LEDS - 1); gB = NUM_LEDS - 1; }
    sh = S_IDLE; er = E_IDLE; leap = lastLeap = false; dir = lastDir = 0; sameDir = 0;
    prevC[0] = (gA + gB) / 2; prevC[1] = -99;
    emberOn = false; heat = 0; score = 0; embers = 0; wave = 1; newBest = false;
    creepRate = CREEP; bannerUntil = 0;
    st = COUNT; t0 = millis(); lastOled = 0;
  }

  void enter() {
    st = PAD; t0 = millis(); lastFrame = lastOled = lastTick = 0; holdP = -99; holdT0 = 0; padC = 21;
    best = scoreGet("lava2", 0);
    sh = S_IDLE; er = E_IDLE; emberOn = false; heat = 0;
    introCard("LAVA", "keep off the red! hold still to start", PS_SOLO);
  }

  void planShift(uint32_t now) {
    Wave w = waveSpec(wave);
    float width = w.width, half = width / 2, curC = (gA + gB) / 2;
    leap = false;
    if (wave >= 4 && !lastLeap && random(0, 100) < (wave >= 9 ? LEAP_PCT_LATE : LEAP_PCT)) {
      float band = (float)random(2, 4);                  // 2 or 3 LEDs of lava to cross
      bool canR = gB + band + width <= NUM_LEDS - 1, canL = gA - band - width >= 0;
      int d = 0;
      if (canR && canL) d = random(0, 2) ? 1 : -1;
      else if (canR) d = 1;
      else if (canL) d = -1;
      if (d && sameDir >= 2 && d == lastDir && (d > 0 ? canL : canR)) d = -d;
      if (d > 0) { leap = true; dir = 1; nA = gB + band; nB = nA + width; }
      if (d < 0) { leap = true; dir = -1; nB = gA - band; nA = nB - width; }
    }
    if (!leap) {
      float c = curC, need = fmaxf(6.0f, width * 0.6f); bool found = false;
      for (int t = 0; t < 60 && !found; t++) {
        c = half + random(0, (int)((NUM_LEDS - 1 - width) * 10.0f) + 1) / 10.0f;
        float d = c - curC;
        if (fabsf(d) < need || fabsf(d) > 28.0f) continue;       // you always have to move; never too far
        if (fabsf(c - prevC[1]) < 3.0f) continue;                // not back onto the ground before this one
        if (sameDir >= 2 && (d > 0 ? 1 : -1) == lastDir && t < 40) continue;   // no third shift the same way
        found = true;
      }
      if (!found) {
        c = (curC < (NUM_LEDS - 1) / 2.0f) ? curC + need + 2.0f : curC - need - 2.0f;
        if (c < half) c = half;
        if (c > NUM_LEDS - 1 - half) c = NUM_LEDS - 1 - half;
      }
      dir = c > curC ? 1 : -1; nA = c - half; nB = c + half;
    }
    sameDir = (dir == lastDir) ? sameDir + 1 : 1; lastDir = dir; lastLeap = leap;
    prevC[1] = prevC[0]; prevC[0] = (nA + nB) / 2;
    sh = S_WARN; shT0 = now;
    sfx::play(SFX_SHIFT, 3);
  }

  void planEruption(uint32_t now) {
    float gw = gB - gA;
    float size = (float)random(2, 4);
    if (gw < size + MIN_SAFE + 1.0f) size = 2.0f;
    if (gw < size + MIN_SAFE + 1.0f) { nextErupt = now + 3000; return; }    // the ground is too small for one
    float lo = gA + size / 2 + 1.0f, hi = gB - size / 2 - 1.0f, c;
    if (present && random(0, 2)) c = ballP;                                  // half the time: right under the ball
    else c = lo + random(0, (int)((hi - lo) * 10.0f) + 1) / 10.0f;
    if (c < lo) c = lo;
    if (c > hi) c = hi;
    float left = (c - size / 2) - gA, right = gB - (c + size / 2);
    if (fmaxf(left, right) < MIN_SAFE) {                                     // keep 6 LEDs in one piece
      if (left >= right) c = gA + MIN_SAFE + size / 2; else c = gB - MIN_SAFE - size / 2;
    }
    eA = c - size / 2; eB = c + size / 2;
    er = E_WARN; erT0 = now;
  }

  void gameOver(uint32_t now) {
    score = (int)((now - playT0) / 1000) + EMBER_PTS * embers;
    newBest = score > best;
    if (newBest) { best = score; scorePut("lava2", best); }
    st = BURN; t0 = now; buzzOff();
    sfx::play(SFX_BURN, 4);
  }

  void step(uint32_t now, float dt) {
    Wave w = waveSpec(wave);
    int wv = 1 + (int)((now - playT0) / WAVE_MS);
    if (wv != wave) { wave = wv; w = waveSpec(wave); bannerUntil = now + 1300; lastOled = 0; sfx::play(SFX_WAVE, 4); }

    // ---- shifts ----
    if (sh == S_IDLE) {
      bool eruptBusy = (er != E_IDLE) && wave < 6;       // from wave 6 hazards may overlap
      if (now >= nextShift && !eruptBusy) planShift(now);
    } else if (sh == S_WARN) {
      if (now - shT0 >= (uint32_t)(w.warnS * 1000)) {
        sh = S_FLOW; er = E_IDLE; emberOn = false;
        if (leap) { fA = gA; fB = gB; }                  // the old ground, shrinking from its far side
        else { fA = fminf(gA, nA); fB = fmaxf(gB, nB); } // old + path + new, closing onto the new ground
      }
    } else {
      float d = w.flow * dt; bool done;
      if (leap) {
        if (dir > 0) fA += d; else fB -= d;
        done = fA >= fB;
      } else {
        if (fA < nA) fA = fminf(nA, fA + d);
        if (fB > nB) fB = fmaxf(nB, fB - d);
        done = fA >= nA && fB <= nB;
      }
      if (done) {
        gA = nA; gB = nB; sh = S_IDLE;
        nextShift = now + random(w.gapLo, w.gapHi + 1);
        creepRate = CREEP * (0.75f + random(0, 51) / 100.0f);
        nextErupt = now + random(1200, 2500);
      }
    }

    // ---- creep ----
    if (sh == S_IDLE && wave >= 2) {
      float floorW = fmaxf(MIN_SAFE, w.width - 3.0f);
      if (gB - gA > floorW) {
        if (gA > 0.01f) gA += creepRate * dt;            // an edge at the end of the strip has no lava to creep
        if (gB < NUM_LEDS - 1.01f) gB -= creepRate * dt;
      }
    }

    // ---- eruptions ----
    if (wave >= 3) {
      if (er == E_IDLE) {
        bool room = (wave >= 6) ? (sh != S_FLOW)
                                : (sh == S_IDLE && nextShift > now + (uint32_t)(w.warnS * 1000) + ERUPT_HOT_MS + 300);
        if (room && now >= nextErupt) planEruption(now);
      } else if (er == E_WARN) {
        if (now - erT0 >= (uint32_t)(w.warnS * 1000)) { er = E_HOT; erT0 = now; }
      } else if (now - erT0 >= ERUPT_HOT_MS) { er = E_IDLE; nextErupt = now + random(5000, 9001); }
    }

    // ---- embers ----
    if (emberOn) {
      if (present && fabsf(ballP - emberP) <= 1.2f) { emberOn = false; embers++; sfx::play(SFX_EMBER, 2); nextEmber = now + random(6000, 10001); }
      else if (now - emberT0 >= EMBER_LIFE_MS) { emberOn = false; nextEmber = now + random(6000, 10001); }
    } else if (sh == S_IDLE && now >= nextEmber && gB - gA >= 5.0f) {
      float p = -1;
      bool edge = wave >= 5 && random(0, 100) < 40;
      if (edge) {                                         // 1 LED inside the lava, where there is lava
        bool canL = gA >= 1.5f, canR = gB <= NUM_LEDS - 2.5f;
        if (canL && (!canR || random(0, 2))) p = gA - 1.0f;
        else if (canR) p = gB + 1.0f;
      }
      if (p < 0) {
        for (int t = 0; t < 12 && p < 0; t++) {
          float c = gA + 1.5f + random(0, (int)((gB - gA - 3.0f) * 10.0f) + 1) / 10.0f;
          if (present && fabsf(c - ballP) < 4.0f) continue;
          if (er != E_IDLE && c >= eA - 1 && c <= eB + 1) continue;
          p = c;
        }
      }
      if (p >= 0) { emberOn = true; emberP = p; emberT0 = now; }
      else nextEmber = now + 1500;
    }

    // ---- heat ----
    bool hot = ballInLava() && now - playT0 >= 1000;      // the first second is free
    if (hot) heat += heatRate(wave) * dt;
    else     heat -= coolRate(wave) * dt;
    if (heat < 0) heat = 0;
    if (hot && present && !sfx::busy() && now - lastSizzle >= 45) { lastSizzle = now; sizzle(); }
    if (er == E_WARN && !hot && !sfx::busy() && now - lastSizzle >= 120) {
      lastSizzle = now;
      float k = (now - erT0) / (w.warnS * 1000.0f);
      buzz((uint16_t)(300 + 900 * k), 40);
    }
    if (heat >= 100.0f) { heat = 100.0f; gameOver(now); }
  }

  uint32_t heatColor() {                                  // white -> yellow -> orange -> red
    float h = heat / 100.0f;
    uint8_t g = (uint8_t)(255 - 215 * h), b = (uint8_t)(h < 0.33f ? 255 * (1 - h * 3) : 0);
    return strip.Color(255, g, b);
  }

  void render(uint32_t now, float fade) {
    Wave w = waveSpec(wave);
    strip.clear();
    uint32_t tick90 = now / 90;
    for (int i = 0; i < NUM_LEDS; i++) {
      float p = (float)i;
      uint32_t c = 0;
      if (!safeAt(p)) {                                   // lava: each pixel boils on its own
        float f = 0.50f + 0.50f * hashNoise(i, tick90);
        float o = hashNoise(i + 77, now / 140);
        bool edge = safeAt(p - 1.0f) || safeAt(p + 1.0f);
        if (er == E_HOT && p >= eA && p <= eB) c = strip.Color(255, (uint8_t)(150 + 90 * f), (uint8_t)(40 * f));
        else if (edge) c = strip.Color(255, (uint8_t)(120 + 60 * f), 0);
        else c = strip.Color((uint8_t)(230 * f), (uint8_t)((18 + 60 * o) * f), 0);
        c = dimColor(c, fade);
      } else if (warnAt(i)) {
        if (er == E_WARN && p >= eA && p <= eB) {         // bubbling: faster and brighter as it nears
          float k = (now - erT0) / (w.warnS * 1000.0f);
          float f = hashNoise(i, now / (uint32_t)(70 - 40 * (k > 1 ? 1 : k)));
          c = strip.Color((uint8_t)(110 + 145 * k * f), (uint8_t)((50 + 80 * k) * f), 0);
        } else {                                          // ground that is about to be lost
          float f = 0.5f + 0.5f * hashNoise(i, now / 110);
          c = strip.Color((uint8_t)(110 * f), (uint8_t)(38 * f), 0);
        }
      }
      if (c) strip.setPixelColor(i, strip.gamma32(c));
    }
    if (sh == S_WARN && ((now / 120) & 1)) {              // the next ground: its two edges blink green
      uint32_t g = strip.gamma32(strip.Color(0, 255, 40));
      fillLeds((int)ceilf(nA), (int)ceilf(nA) + 1, g);
      fillLeds((int)floorf(nB) - 1, (int)floorf(nB), g);
    }
    if (emberOn) {
      float tw = 0.45f + 0.55f * hashNoise(3, now / 60);
      strip.setPixelColor((int)lroundf(emberP), strip.gamma32(strip.Color((uint8_t)(255 * tw), (uint8_t)(175 * tw), (uint8_t)(20 * tw))));
    }
    ballGlow(heatColor(), 2.0f);
    strip.show();
  }

  void drawPlay(uint32_t now) {
    char b[16];
    oled.clearBuffer();
    oled.setFont(u8g2_font_6x10_tr);
    snprintf(b, sizeof b, "wave %d", wave); oled.drawStr(0, 9, b);
    snprintf(b, sizeof b, "best %d", best); oled.drawStr(128 - oled.getStrWidth(b), 9, b);
    int live = (int)((now - playT0) / 1000) + EMBER_PTS * embers;
    if (now < bannerUntil) { oled.setFont(u8g2_font_ncenB14_tr); snprintf(b, sizeof b, "WAVE %d", wave); oCenter(b, 40); }
    else { oled.setFont(u8g2_font_logisoso24_tn); snprintf(b, sizeof b, "%d", live); oCenter(b, 42); }
    oled.setFont(u8g2_font_5x7_tr);
    oled.drawStr(0, 62, "HEAT");
    oled.drawFrame(24, 54, 104, 9);
    int hw = (int)heat;
    if (hw > 100) hw = 100;
    if (hw > 0) oled.drawBox(26, 56, hw, 5);
    oled.sendBuffer();
  }

  void tick(uint32_t now) {
    float dt = lastTick ? (now - lastTick) / 1000.0f : 0.002f;
    if (dt > 0.05f) dt = 0.05f;                           // a slow OLED frame never makes lava jump
    lastTick = now;

    switch (st) {
    case PAD: {
      // the ground will be built round the ball: hold still for a second to begin
      if (present) {
        padC = fminf(fmaxf(ballP, 3.0f), (float)NUM_LEDS - 4.0f);
        if (holdP < -50 || fabsf(ballP - holdP) > 1.5f || now - t0 < INTRO_MS) { holdP = ballP; holdT0 = now; }
        else if (now - holdT0 >= 1000) { startRound(padC); break; }
      } else holdP = -99;
      if (now - lastFrame >= 25) {
        lastFrame = now;
        strip.clear();
        float fill = (present && holdP > -50 && now - t0 >= INTRO_MS) ? fminf((now - holdT0) / 1000.0f, 1.0f) : 0;
        if (present) fillLeds((int)lroundf(padC) - 3, (int)lroundf(padC) + 3, strip.gamma32(strip.Color(0, (uint8_t)(90 + 165 * fill), 25)));
        ballGlow(0xFFFFFF, 2.0f);
        strip.show();
      }
      break; }

    case COUNT: {
      uint32_t el = now - t0;
      int k = 3 - (int)(el / 800);
      if (now - lastOled >= 800 || !lastOled) {
        lastOled = now;
        oled.clearBuffer();
        if (k > 0) { char s[12]; snprintf(s, sizeof s, "%d", k); oled.setFont(u8g2_font_logisoso24_tn); oCenter(s, 44); }
        else { oled.setFont(u8g2_font_ncenB14_tr); oCenter("GO!", 40); }
        oled.sendBuffer();
        if (k <= 0) cue(CUE_GO, 1046, 300); else cue(CUE_TICK, 523, 120);
      }
      if (now - lastFrame >= 12) { lastFrame = now; render(now, fminf(el / 2400.0f, 1.0f)); }
      if (el >= 2800) {
        st = PLAY; playT0 = now; lastOled = 0; lastSizzle = 0;
        Wave w = waveSpec(1);
        nextShift = now + random(w.gapLo, w.gapHi + 1) - 2500;       // the first shift comes a little sooner
        nextErupt = now + 4000; nextEmber = now + random(3000, 6001);
      }
      break; }

    case PLAY:
      step(now, dt);
      if (st != PLAY) break;
      if (now - lastFrame >= 12) { lastFrame = now; render(now, 1.0f); }
      if (now - lastOled >= 250) { lastOled = now; drawPlay(now); }
      break;

    case BURN: {                                           // the lava takes the whole strip, then fades
      uint32_t el = now - t0;
      if (now - lastFrame >= 12) {
        lastFrame = now;
        float k = el < 700 ? 1.0f : fmaxf(0.0f, 1.0f - (el - 700) / 600.0f);
        strip.clear();
        for (int i = 0; i < NUM_LEDS; i++) {
          float f = 0.5f + 0.5f * hashNoise(i, now / 70);
          strip.setPixelColor(i, strip.gamma32(strip.Color((uint8_t)(255 * f * k), (uint8_t)(70 * f * k), 0)));
        }
        strip.show();
      }
      if (el >= 1300) {
        st = OVER; t0 = now; againPlace();
        char b[26];
        oled.clearBuffer();
        oled.setFont(u8g2_font_6x10_tr);
        oCenter(newBest ? "NEW BEST!" : "BURNED UP", 9);
        oled.setFont(u8g2_font_logisoso24_tn);
        snprintf(b, sizeof b, "%d", score); oCenter(b, 38);
        oled.setFont(u8g2_font_6x10_tr);
        snprintf(b, sizeof b, "wave %d   best %d", wave, best); oCenter(b, 51);
        oled.setFont(u8g2_font_5x7_tr);
        oCenter("again: roll onto GREEN", 62);
        oled.sendBuffer();
      }
      break; }

    case OVER:
      if (now - lastFrame >= 25) {
        lastFrame = now;
        strip.clear();
        bool again = againTick(now, 1500);
        ballGlow(0xFFFFFF, 1.8f);
        strip.show();
        if (again) { startRound(againPad.c); break; }
      }
      if (now - t0 >= 60000) goScreen(SCR_GAMES);
      break;
    }
  }
}

// ============================================================================
// APP: MUSIC (v8.0.0 rebuild, tally #13) — the rail is a xylophone
// ============================================================================
// Each note of the song has a colored lane, low notes on the left. Only the notes the
// song uses get a lane, so a lane is 7 LEDs or more: wider than the ball. The lanes
// always glow faintly, so the "keys" can be seen.
//   Play Along  the song waits: roll to the bright lane and its note plays as the ball
//               arrives. Notes on the same lane in a row play by staying put. The score
//               is the time against a par; then the rig plays the song back at tempo.
//   Echo        the rig plays a phrase, you copy it; each round adds to it. A lane counts
//               when the ball settles in it, so rolling through lanes on the way is free,
//               and staying where you are is never wrong. 3 strikes.
//   Rhythm      the song always plays, slowly at first. Be in each note's lane at any time
//               while it sounds. The score is the share of notes you were in tune for.
// Bests are kept per song and per mode (keys "mp0".."mp5", "me..", "mr..").
// The tunes are traditional (public domain), written as semitones above middle C and
// lengths in eighth notes.
#if DEVICE_G2
// LS1 is loud only near 2.73 kHz. Sound effects squeeze every pitch toward it (see SOUND),
// which flattens a melody into one note. Music keeps true intervals instead: the song's
// range is centered on MUSIC_CENTER_HZ, and a note further from the center gets a wider
// pulse to make up for the buzzer being quieter there. Both numbers are first estimates:
// set them by ear on a G2 (console 'y' plays the test scale).
const float MUSIC_CENTER_HZ = 2730.0f;
const float MUSIC_TRIM = 0.30f;          // extra pulse width per semitone away from the center
#endif
namespace music {
  struct Nt { int8_t s; uint8_t d; };
  const Nt HCB[] = {{4,2},{2,2},{0,4}, {4,2},{2,2},{0,4}, {0,1},{0,1},{0,1},{0,1},{2,1},{2,1},{2,1},{2,1}, {4,2},{2,2},{0,4}};
  const Nt MRY[] = {{4,2},{2,2},{0,2},{2,2}, {4,2},{4,2},{4,4}, {2,2},{2,2},{2,4}, {4,2},{7,2},{7,4},
                    {4,2},{2,2},{0,2},{2,2}, {4,2},{4,2},{4,2},{4,2}, {2,2},{2,2},{4,2},{2,2}, {0,8}};
  const Nt TWK[] = {{0,2},{0,2},{7,2},{7,2},{9,2},{9,2},{7,4}, {5,2},{5,2},{4,2},{4,2},{2,2},{2,2},{0,4},
                    {7,2},{7,2},{5,2},{5,2},{4,2},{4,2},{2,4}, {7,2},{7,2},{5,2},{5,2},{4,2},{4,2},{2,4},
                    {0,2},{0,2},{7,2},{7,2},{9,2},{9,2},{7,4}, {5,2},{5,2},{4,2},{4,2},{2,2},{2,2},{0,4}};
  const Nt ODE[] = {{4,2},{4,2},{5,2},{7,2}, {7,2},{5,2},{4,2},{2,2}, {0,2},{0,2},{2,2},{4,2}, {4,3},{2,1},{2,4},
                    {4,2},{4,2},{5,2},{7,2}, {7,2},{5,2},{4,2},{2,2}, {0,2},{0,2},{2,2},{4,2}, {2,3},{0,1},{0,4},
                    {2,2},{2,2},{4,2},{0,2}, {2,2},{4,1},{5,1},{4,2},{0,2}, {2,2},{4,1},{5,1},{4,2},{2,2}, {0,2},{2,2},{-5,4},
                    {4,2},{4,2},{5,2},{7,2}, {7,2},{5,2},{4,2},{2,2}, {0,2},{0,2},{2,2},{4,2}, {2,3},{0,1},{0,4}};
  const Nt LBR[] = {{7,3},{9,1},{7,2},{5,2}, {4,2},{5,2},{7,4}, {2,2},{4,2},{5,4}, {4,2},{5,2},{7,4},
                    {7,3},{9,1},{7,2},{5,2}, {4,2},{5,2},{7,4}, {2,4},{7,4}, {4,2},{0,6}};
  const Nt JNG[] = {{4,2},{4,2},{4,4}, {4,2},{4,2},{4,4}, {4,2},{7,2},{0,3},{2,1}, {4,8},
                    {5,2},{5,2},{5,3},{5,1}, {5,2},{4,2},{4,2},{4,1},{4,1}, {4,2},{2,2},{2,2},{4,2}, {2,4},{7,4},
                    {4,2},{4,2},{4,4}, {4,2},{4,2},{4,4}, {4,2},{7,2},{0,3},{2,1}, {4,8},
                    {5,2},{5,2},{5,3},{5,1}, {5,2},{4,2},{4,2},{4,1},{4,1}, {7,2},{7,2},{5,2},{2,2}, {0,8}};
  struct Song { const char* name; const Nt* n; uint8_t len; uint16_t eighthMs; };
  const int NSONG = 6;
  const Song SONGS[NSONG] = {
    {"Hot Cross Buns", HCB, sizeof(HCB) / sizeof(Nt), 250}, {"Mary's Lamb", MRY, sizeof(MRY) / sizeof(Nt), 215},
    {"Twinkle", TWK, sizeof(TWK) / sizeof(Nt), 230},        {"Ode to Joy", ODE, sizeof(ODE) / sizeof(Nt), 240},
    {"London Bridge", LBR, sizeof(LBR) / sizeof(Nt), 220},  {"Jingle Bells", JNG, sizeof(JNG) / sizeof(Nt), 200}};
  // v9.2.0: two pages, so that no list has more than 6 items
  const char* const SONG_ITEMS1[6] = {"Hot Cross Buns", "Mary's Lamb", "Twinkle", "Ode to Joy", "More Songs", "< Back"};
  const char* const SONG_ITEMS2[3] = {"London Bridge", "Jingle Bells", "< Back"};
  static_assert(NSONG == 6, "the two song pages hold 4 + 2 songs");
  uint8_t songPage = 0;
  const char* const MODE_ITEMS[4] = {"Play Along", "Echo", "Rhythm", "< Back"};
  const char* const MODE_HOW[3] = {"roll to the bright key. no hurry",
                                   "watch, then copy it. 3 strikes = out",
                                   "be on the bright key while its note plays"};
  enum : uint8_t { MD_ALONG, MD_ECHO, MD_RHYTHM };
  const int ECHO_MAX = 16;              // Echo uses the song's first 16 notes
  const uint32_t NOTE_GAP_MS = 40;      // silence between notes, so repeats sound apart

  enum MS : uint8_t { M_MODE, M_SONG, M_INTRO, M_ALONG, M_ENCORE, M_ECHO_DEMO, M_ECHO_IN, M_ECHO_MISS,
                      M_RHYTHM_COUNT, M_RHYTHM, M_RESULT };
  MS st; uint8_t mode; int songI;
  uint32_t t0, lastFrame, lastOled, flashUntil; int flashLane;
  int8_t laneS[8]; int nLane; float laneW; int8_t loS, hiS;
  int curLane, lastCl; float vel, velP; uint32_t velT;
  int bestOf[NSONG]; char topBuf[26];
  // Play Along
  int idx; uint32_t tStart, repeatAt, lastNoteAt, endAt; int timeT, parT, stars; bool newBest;
  // Echo
  int eLen, eN, ePos, eDone, strikes, lastReg, inLaneK; bool away; uint32_t eNext, inLaneT0, lastAcceptT;
  // Rhythm
  int rI, hits, rLevel; uint32_t noteStart, noteEnd; bool hit, leveled; uint16_t rEighth; int clicks;

  // ---- lanes ----
  void buildLanes() {
    const Song& S = SONGS[songI];
    nLane = 0;
    for (int i = 0; i < S.len; i++) {
      int8_t s = S.n[i].s; bool have = false;
      for (int k = 0; k < nLane; k++) if (laneS[k] == s) have = true;
      if (!have && nLane < 8) laneS[nLane++] = s;
    }
    for (int i = 1; i < nLane; i++) {                     // low notes on the left
      int8_t v = laneS[i]; int j = i - 1;
      while (j >= 0 && laneS[j] > v) { laneS[j + 1] = laneS[j]; j--; }
      laneS[j + 1] = v;
    }
    laneW = (float)NUM_LEDS / nLane; loS = laneS[0]; hiS = laneS[nLane - 1];
  }
  int laneOf(int8_t s) { for (int k = 0; k < nLane; k++) if (laneS[k] == s) return k; return 0; }
  // one color per note name, as on a child's xylophone: C red, D orange, E yellow,
  // F green, G blue, A purple, B pink, and the C above white
  uint32_t noteColor(int8_t s) {
    if (s == 12) return 0xFFFFFF;
    switch (((s % 12) + 12) % 12) {
      case 0: return 0xFF0000; case 2: return 0xFF5A00; case 4: return 0xFFC800; case 5: return 0x00DC28;
      case 7: return 0x0050FF; case 9: return 0x9600FF; case 11: return 0xFF3C96; default: return 0x808080;
    }
  }
  // the lane the ball is in (0.6 LED of hysteresis at a lane edge), or -1
  int laneNow() {
    if (!present) { curLane = -1; return -1; }
    float f = (ballP + 0.5f) / laneW; int raw = (int)floorf(f);
    if (raw < 0) raw = 0;
    if (raw >= nLane) raw = nLane - 1;
    if (curLane >= 0 && abs(raw - curLane) == 1) {
      float edge = (raw > curLane) ? (float)(curLane + 1) : (float)curLane;
      if (fabsf(f - edge) * laneW < 0.6f) raw = curLane;
    }
    curLane = raw; return raw;
  }
  void play(int8_t s, uint32_t ms, float gain) {
    if (ms > 60000) ms = 60000;
#if DEVICE_G2
    float off = s - (loS + hiS) / 2.0f;
    noteHz(MUSIC_CENTER_HZ * powf(2.0f, off / 12.0f), (uint16_t)ms, gain * (1.0f + MUSIC_TRIM * fabsf(off)));
#else
    noteHz(261.63f * powf(2.0f, s / 12.0f), (uint16_t)ms, gain);
#endif
  }
  uint32_t durMs(const Nt& n, uint16_t eighth) { return (uint32_t)n.d * eighth; }
  uint32_t soundMs(uint32_t d) { return d > NOTE_GAP_MS + 60 ? d - NOTE_GAP_MS : d; }
  void flash(int lane, uint32_t now, uint32_t ms) { flashLane = lane; flashUntil = now + ms; }

  // Draw the keyboard: every lane faint, `bright` pulsing, `medium` steady, a lane that has
  // just sounded in white. A dark LED separates neighboring lanes.
  void drawLanes(uint32_t now, int bright, int medium, float mediumLevel) {
    strip.clear();
    for (int k = 0; k < nLane; k++) {
      int a, b; menuSegment(k, nLane, a, b);
      if (k < nLane - 1) b--;
      uint32_t c = noteColor(laneS[k]), out;
      if (k == flashLane && now < flashUntil) out = strip.gamma32(dimColor(0xFFFFFF, 0.9f));
      else if (k == bright) out = strip.gamma32(dimColor(c, 0.60f + 0.40f * (0.5f + 0.5f * sinf(now * 0.010f))));
      else if (k == medium) out = strip.gamma32(dimColor(c, mediumLevel));
      else out = dimColor(strip.gamma32(c), 0.05f);
      fillLeds(a, b, out);
    }
    if (present) glowAt(ballP, 0xFFFFFF, 1.6f);
  }

  // ---- bests ----
  void bestKey(char* k, uint8_t md, int song) { snprintf(k, 8, "m%c%d", "per"[md], song); }
  int bestGet(uint8_t md, int song) { char k[8]; bestKey(k, md, song); return scoreGet(k, 0); }
  void bestPut(uint8_t md, int song, int v) { char k[8]; bestKey(k, md, song); scorePut(k, v); }
  void resetBests() { char k[8]; for (uint8_t m = 0; m < 3; m++) for (int s = 0; s < NSONG; s++) { bestKey(k, m, s); scoreDel(k); } }
  void fmtTime(char* b, int n, int tenths) { snprintf(b, n, "%d:%02d", tenths / 600, (tenths / 10) % 60); }
  const char* modeTop(int i) {
    static const char* const T[4] = {"the song waits", "copy it from memory", "keep up with it", ""};
    return T[i < 4 ? i : 3];
  }
  const char* songTop(int item) {
    int i = songPage ? (item < 2 ? 4 + item : NSONG) : (item < 4 ? item : NSONG);   // the item's song
    if (i >= NSONG) return "";
    if (!bestOf[i]) return "not played yet";
    if (mode == MD_ALONG) { char t[8]; fmtTime(t, sizeof t, bestOf[i]); snprintf(topBuf, sizeof topBuf, "best time %s", t); }
    else if (mode == MD_ECHO) snprintf(topBuf, sizeof topBuf, "best: %d notes", bestOf[i]);
    else snprintf(topBuf, sizeof topBuf, "best: %d%% in tune", bestOf[i]);
    return topBuf;
  }

  // a 5-point star, center (cx, cy), filled or outline
  void drawStar(int cx, int cy, bool filled) {
    int px[10], py[10];
    for (int k = 0; k < 10; k++) {
      float a = -1.5708f + k * 0.62832f, r = (k & 1) ? 3.6f : 9.0f;
      px[k] = cx + (int)lroundf(r * cosf(a)); py[k] = cy + (int)lroundf(r * sinf(a));
    }
    for (int k = 0; k < 10; k++) {
      int j = (k + 1) % 10;
      if (filled) oled.drawTriangle(cx, cy, px[k], py[k], px[j], py[j]);
      oled.drawLine(px[k], py[k], px[j], py[j]);
    }
  }

  // The par for Play Along: a fair time for a practiced player. A note on the same lane
  // as the one before costs its own length; a lane change costs 0.55 s plus 0.045 s per LED.
  int parTenths() {
    const Song& S = SONGS[songI]; float t = 0;
    for (int i = 1; i < S.len; i++) {
      int a = laneOf(S.n[i - 1].s), b = laneOf(S.n[i].s);
      if (a == b) t += durMs(S.n[i - 1], S.eighthMs) / 1000.0f;
      else t += 0.55f + 0.045f * abs(a - b) * laneW;
    }
    return (int)(t * 10.0f + 0.5f);
  }

  void drawResult(const char* foot) {
    char b[28], t1[8], t2[8];
    oled.clearBuffer();
    if (mode == MD_ALONG) {
      for (int k = 0; k < 3; k++) drawStar(40 + k * 24, 11, k < stars);
      oled.setFont(u8g2_font_6x10_tr);
      fmtTime(t1, sizeof t1, timeT); fmtTime(t2, sizeof t2, parT);
      snprintf(b, sizeof b, "time %s  par %s", t1, t2); oCenter(b, 34);
      if (newBest) oCenter("NEW BEST TIME!", 46);
      else { fmtTime(t1, sizeof t1, bestOf[songI]); snprintf(b, sizeof b, "best %s", t1); oCenter(b, 46); }
    } else if (mode == MD_ECHO) {
      oTitle(eDone >= eN ? "PERFECT ECHO!" : "ECHO", 14);
      oled.setFont(u8g2_font_6x10_tr);
      snprintf(b, sizeof b, "you copied %d of %d", eDone, eN); oCenter(b, 32);
      if (newBest) oCenter("NEW BEST!", 46);
      else { snprintf(b, sizeof b, "best %d notes", bestOf[songI]); oCenter(b, 46); }
    } else {
      int pct = 100 * hits / SONGS[songI].len;
      snprintf(b, sizeof b, "IN TUNE %d%%", pct); oTitle(b, 14);
      oled.setFont(u8g2_font_6x10_tr);
      snprintf(b, sizeof b, "%d of %d notes", hits, SONGS[songI].len); oCenter(b, 32);
      if (newBest) oCenter("NEW BEST!", 46);
      else { snprintf(b, sizeof b, "best %d%%", bestOf[songI]); oCenter(b, 46); }
    }
    oled.setFont(u8g2_font_5x7_tr);
    oCenter(foot, 62);
    oled.sendBuffer();
  }

  void drawStatus(const char* big, const char* small) {
    oled.clearBuffer();
    oled.setFont(u8g2_font_6x10_tr); oCenter(SONGS[songI].name, 10);
    oTitle(big, 34);
    oled.setFont(u8g2_font_6x10_tr); oCenter(small, 56);
    oled.sendBuffer();
  }

  void toResult(uint32_t now, const char* foot) {
    st = M_RESULT; t0 = now; againPlace(); flashLane = -1;
    drawResult(foot);
  }

  // ---- starting each mode ----
  void startMode(uint32_t now) {
    curLane = lastCl = -1; flashLane = -1; lastOled = 0; vel = 0; velP = present ? ballP : 0; velT = now;
    if (mode == MD_ALONG) {
      st = M_ALONG; idx = 0; tStart = 0; repeatAt = now + 700; lastNoteAt = 0; endAt = 0; parT = parTenths();
    } else if (mode == MD_ECHO) {
      eN = SONGS[songI].len < ECHO_MAX ? SONGS[songI].len : ECHO_MAX;
      eLen = 2; eDone = 0; strikes = 0; ePos = 0; eNext = now + 600; st = M_ECHO_DEMO;
    } else {
      uint32_t e = 450; for (int k = 0; k < rLevel; k++) e = e * 10 / 11;      // 10 % faster each level
      if (e < SONGS[songI].eighthMs) e = SONGS[songI].eighthMs;                // never faster than the real tempo
      rEighth = (uint16_t)e; st = M_RHYTHM_COUNT; t0 = now; clicks = 0; hits = 0; rI = -1; leveled = false;
    }
  }
  void startSong(int s, uint32_t now) {
    songI = s; buildLanes();
    st = M_INTRO; t0 = now; flashLane = -1; idx = -1;
    static const char* const TITLE[3] = {"PLAY ALONG", "ECHO", "RHYTHM"};
    introCard(TITLE[mode], MODE_HOW[mode], PS_SOLO);
  }

  void enter() { st = M_MODE; rLevel = 0; listReset(); }

  // ---- Echo helpers ----
  void echoAccept(uint32_t now) {
    const Song& S = SONGS[songI];
    play(S.n[ePos].s, 330, 1.0f); flash(laneOf(S.n[ePos].s), now, 220);
    lastReg = curLane; away = false; lastAcceptT = now; inLaneT0 = now;
    ePos++; lastOled = 0;
    if (ePos >= eLen) {                                   // the round is done
      eDone = eLen;
      if (eLen >= eN) {
        newBest = eDone > bestOf[songI];
        if (newBest) { bestOf[songI] = eDone; bestPut(MD_ECHO, songI, eDone); }
        sfx::play(SFX_WIN, 4); toResult(now, "again: roll onto GREEN");
        return;
      }
      eLen += (eLen < 6) ? 1 : 2;
      if (eLen > eN) eLen = eN;
      ePos = 0; eNext = now + 900; st = M_ECHO_DEMO;
    }
  }
  void echoStrike(uint32_t now) {
    strikes++; cue(CUE_ERROR, 170, 260); flashLane = -1;
    st = M_ECHO_MISS; t0 = now; lastOled = 0;
  }

  void tick(uint32_t now) {
    if (now - velT >= 40) {                               // the ball's speed, LEDs per second
      float dt = (now - velT) / 1000.0f;
      if (present) { vel += 0.5f * ((ballP - velP) / dt - vel); velP = ballP; } else vel = 0;
      velT = now;
    }
    const Song& S = SONGS[songI];

    switch (st) {
    case M_MODE: {
      menuTop = modeTop;
      int pick = listMenu(now, "MUSIC", MODE_ITEMS, 4);
      if (pick == 3) { goScreen(SCR_GAMES); break; }
      if (pick >= 0) {
        mode = (uint8_t)pick; st = M_SONG; songPage = 0; listReset();
        for (int i = 0; i < NSONG; i++) bestOf[i] = bestGet(mode, i);
      }
      break; }

    case M_SONG: {
      menuTop = songTop;
      if (!songPage) {
        int pick = listMenu(now, "pick a song", SONG_ITEMS1, 6);
        if (pick == 5) { st = M_MODE; listReset(); }
        else if (pick == 4) { songPage = 1; listReset(); }
        else if (pick >= 0) startSong(pick, now);
      } else {
        int pick = listMenu(now, "more songs", SONG_ITEMS2, 3);
        if (pick == 2) { songPage = 0; listReset(); }
        else if (pick >= 0) startSong(4 + pick, now);
      }
      break; }

    case M_INTRO: {                                       // the how-to card, while the keys light up one by one
      uint32_t el = now - t0;
      int k = el < 700 ? -1 : (int)((el - 700) / 240);
      if (k >= 0 && k < nLane && k != idx) { idx = k; play(laneS[k], 200, 1.0f); flash(k, now, 200); }
      if (now - lastFrame >= 25) { lastFrame = now; drawLanes(now, -1, -1, 0); strip.show(); }
      if (el >= 700 + (uint32_t)nLane * 240 + 900) startMode(now);
      break; }

    case M_ALONG: {
      int cl = laneNow();
      if (idx < S.len) {
        int L = laneOf(S.n[idx].s);
        bool trigger = false;
        if (cl == L) {
          if (lastCl != L && now - lastNoteAt >= 90) trigger = true;          // the ball has just arrived
          else if (now >= repeatAt) trigger = true;                           // it stayed: the next note on this lane
        }
        if (trigger) {
          uint32_t d = durMs(S.n[idx], S.eighthMs);
          play(S.n[idx].s, soundMs(d), 1.0f); flash(L, now, 130);
          if (!tStart) tStart = now;
          lastNoteAt = now; repeatAt = now + d; idx++;
          if (idx >= S.len) endAt = now + d;
        }
      } else if (now >= endAt) {                          // the last note has rung out: score it
        timeT = (int)((endAt - tStart) / 100);
        stars = timeT <= parT ? 3 : (timeT <= parT * 3 / 2 ? 2 : 1);
        newBest = !bestOf[songI] || timeT < bestOf[songI];
        if (newBest) { bestOf[songI] = timeT; bestPut(MD_ALONG, songI, timeT); }
        st = M_ENCORE; t0 = now + 700; idx = -1; noteEnd = t0; flashLane = -1;
        drawResult("now listen: your song!");
        break;
      }
      lastCl = cl;
      if (now - lastFrame >= 16) {
        lastFrame = now;
        int L = idx < S.len ? laneOf(S.n[idx].s) : -1;
        int L2 = idx + 1 < S.len ? laneOf(S.n[idx + 1].s) : -1;
        drawLanes(now, L, L2 == L ? -1 : L2, 0.22f);
        strip.show();
      }
      if (now - lastOled >= 300) {
        lastOled = now;
        char big[12], sm[24];
        if (tStart) fmtTime(big, sizeof big, (int)((now - tStart) / 100)); else snprintf(big, sizeof big, "0:00");
        snprintf(sm, sizeof sm, "note %d of %d", idx < S.len ? idx + 1 : S.len, S.len);
        drawStatus(big, sm);
      }
      break; }

    case M_ENCORE: {                                      // the whole song at its real tempo, as a light show
      if (now >= noteEnd && now >= t0) {
        idx++;
        if (idx >= S.len) { toResult(now, "again: roll onto GREEN"); break; }
        uint32_t d = durMs(S.n[idx], S.eighthMs);
        play(S.n[idx].s, soundMs(d), 1.0f); flash(laneOf(S.n[idx].s), now, soundMs(d));
        noteEnd = now + d;
      }
      if (now - lastFrame >= 16) { lastFrame = now; drawLanes(now, -1, -1, 0); strip.show(); }
      break; }

    case M_ECHO_DEMO: {
      if (now >= eNext) {
        if (ePos < eLen) {
          uint32_t d = durMs(S.n[ePos], S.eighthMs) * 13 / 10;    // a little slower than the real tempo
          play(S.n[ePos].s, soundMs(d), 1.0f); flash(laneOf(S.n[ePos].s), now, soundMs(d));
          eNext = now + d; ePos++;
        } else {                                          // your turn
          st = M_ECHO_IN; ePos = 0; lastOled = 0; t0 = now;
          lastReg = laneNow(); away = false; inLaneK = lastReg; inLaneT0 = now; lastAcceptT = now;
          cue(CUE_READY, 1200, 40);
          break;                                          // "YOUR TURN" is drawn on the very next pass
        }
      }
      if (now - lastFrame >= 16) { lastFrame = now; drawLanes(now, -1, -1, 0); strip.show(); }
      if (now - lastOled >= 400) { lastOled = now; char sm[24]; snprintf(sm, sizeof sm, "%d notes", eLen); drawStatus("WATCH", sm); }
      break; }

    case M_ECHO_IN: {
      int cl = laneNow();
      if (cl != inLaneK) { inLaneK = cl; inLaneT0 = now; }
      if (cl >= 0 && cl != lastReg) away = true;
      int E = laneOf(S.n[ePos].s);
      bool settled = cl >= 0 && now - inLaneT0 >= 450 && fabsf(vel) < 8.0f;
      if (settled && (cl != lastReg || away)) { if (cl == E) echoAccept(now); else echoStrike(now); }
      else if (settled && cl == E && now - lastAcceptT >= 650) echoAccept(now);       // staying put repeats the note
      else if (now - lastAcceptT >= 15000) echoStrike(now);
      if (st != M_ECHO_IN) break;
      if (now - lastFrame >= 16) { lastFrame = now; drawLanes(now, -1, -1, 0); strip.show(); }
      if (now - lastOled >= 300) {
        lastOled = now;
        char sm[24]; snprintf(sm, sizeof sm, "%d of %d  strikes %d/3", ePos, eLen, strikes);
        drawStatus("YOUR TURN", sm);
      }
      break; }

    case M_ECHO_MISS: {                                   // show and play the note it should have been
      uint32_t el = now - t0;
      int E = laneOf(S.n[ePos].s);
      if (el >= 350 && flashLane != E) { play(S.n[ePos].s, 420, 1.0f); flash(E, now, 500); }
      if (now - lastFrame >= 16) { lastFrame = now; drawLanes(now, -1, -1, 0); strip.show(); }
      if (now - lastOled >= 400) { lastOled = now; char sm[24]; snprintf(sm, sizeof sm, "strike %d of 3", strikes); drawStatus("NOT QUITE", sm); }
      if (el >= 1400) {
        if (strikes >= 3) {
          newBest = eDone > bestOf[songI];
          if (newBest) { bestOf[songI] = eDone; bestPut(MD_ECHO, songI, eDone); }
          toResult(now, "again: roll onto GREEN");
        } else { ePos = 0; eNext = now + 300; st = M_ECHO_DEMO; flashLane = -1; lastOled = 0; }
      }
      break; }

    case M_RHYTHM_COUNT: {                                // four clicks, then the song starts
      uint32_t beat = (uint32_t)rEighth * 2;
      if (clicks < 4 && now - t0 >= (uint32_t)clicks * beat) { clicks++; buzz(1300, 35); lastOled = 0; }
      if (now - t0 >= 4 * beat) { st = M_RHYTHM; rI = -1; noteEnd = now; lastOled = 0; break; }
      if (now - lastFrame >= 16) { lastFrame = now; drawLanes(now, -1, laneOf(S.n[0].s), 0.30f); strip.show(); }
      if (now - lastOled >= 400) { lastOled = now; char sm[24]; snprintf(sm, sizeof sm, "%d ...", 5 - (clicks ? clicks : 1)); drawStatus("GET READY", sm); }
      break; }

    case M_RHYTHM: {
      int cl = laneNow();
      if (now >= noteEnd) {
        rI++;
        if (rI >= S.len) {
          int pct = 100 * hits / S.len;
          newBest = pct > bestOf[songI];
          if (newBest) { bestOf[songI] = pct; bestPut(MD_RHYTHM, songI, pct); }
          leveled = pct >= 70 && rEighth > S.eighthMs;
          if (leveled) rLevel++;
          toResult(now, leveled ? "again (faster): GREEN" : "again: roll onto GREEN");
          break;
        }
        uint32_t d = durMs(S.n[rI], rEighth);
        noteStart = now; noteEnd = now + d;
        hit = (cl == laneOf(S.n[rI].s));
        if (hit) { hits++; flash(cl, now, 150); }
        play(S.n[rI].s, soundMs(d), hit ? 1.0f : 0.35f);  // out of its lane the note still plays, softly
      } else if (!hit && cl == laneOf(S.n[rI].s)) {       // arrived while it sounds: it rings out in full
        hit = true; hits++; flash(cl, now, 150);
        if (noteEnd - now > 120) play(S.n[rI].s, soundMs(noteEnd - now), 1.0f);
      }
      if (now - lastFrame >= 16) {
        lastFrame = now;
        int L = laneOf(S.n[rI].s), L2 = rI + 1 < S.len ? laneOf(S.n[rI + 1].s) : -1;
        float near = (float)(now - noteStart) / (float)(noteEnd - noteStart);     // the next lane brightens as its turn nears
        drawLanes(now, L, L2 == L ? -1 : L2, 0.12f + 0.38f * (near > 1 ? 1 : near));
        strip.show();
      }
      if (now - lastOled >= 400) {
        lastOled = now;
        char big[28], sm[48];
        snprintf(big, sizeof big, "%d/%d", hits, rI + 1);
        snprintf(sm, sizeof sm, "in tune   note %d/%d", rI + 1, S.len);
        drawStatus(big, sm);
      }
      break; }

    case M_RESULT:
      if (now - lastFrame >= 25) {
        lastFrame = now;
        strip.clear();
        bool again = againTick(now, 1200);
        ballGlow(0xFFFFFF, 1.8f);
        strip.show();
        if (again) { cue(CUE_STEP, 880, 80); startMode(now); break; }
      }
      if (now - t0 >= 30000) {                            // nobody came back: the song list
        st = M_SONG; listReset();
        for (int i = 0; i < NSONG; i++) bestOf[i] = bestGet(mode, i);
      }
      break;
    }
  }
}

// ============================================================================
// APP: CALIBRATE (v8.0.0, tally #11) — rest the ball at each end, try it, save it
// ============================================================================
// 1. "roll the ball to the GREEN end and wait": the left end glows green. Tilt the rig and let the
//    ball rest against the end stop. Gravity puts it in the same place every time, which
//    holding it "at the first LED" by eye never did. 1.5 s of steady reading is taken.
//    A steady reading that isn't near an end of the rail is refused (a ball left in the
//    middle can't calibrate anything).
// 2. The same at the right end. The two readings must be at least half the range apart.
// 3. Checks from the board's README: rail top at most 2.8 V, low end at least 0.15 V.
//    A miss shows what to look at, and calibration carries on.
// 4. "TRY IT": the new calibration is live, not yet saved. The light follows the ball.
// 5. Save by using it: hold the ball on the green zone in the middle. A calibration that
//    maps the rail wrongly can't put the ball there, so it can't be saved. The orange
//    zone at the left end starts again.
// When Calibrate was required (no calibration for these rails) there is no way out except
// a saved calibration; after 3 failed tries the estimate is used for this session, so a
// rail the checks don't suit can never lock the device. Started from Tools, lifting the
// ball or a timeout keeps the old calibration.
// On a G2 the ball's center at an end stop is 0.65 mm past the end LED (END_REST_OVER).
namespace calib {
  enum CS : uint8_t { WHY, END_A, END_B, WARN, TRY, PICK, DONE };
  CS st; bool forced = false, saved = false; int backScr = SCR_TOOLS, doneScr = SCR_MENU; uint8_t fails = 0;
  uint32_t t0, lastFrame, lastOled, stableT0, zoneT0[2]; bool hintMid;
  const uint32_t HOLD_MS = 1500, DOUBT_HOLD_MS = 6000;
  float lastC, acc, cA, cB, oldA, oldB; uint32_t mvAcc; int nAcc;
  uint16_t oldPresent, mvA, mvB, lowMv, topAtCal; char warn[64];

  void begin(bool force, int backTo) { goScreen(SCR_CAL); forced = force; backScr = backTo; fails = 0; }
  void toEnd(CS which, uint32_t now) { st = which; t0 = now; stableT0 = 0; hintMid = false; lastOled = 0; }
  // put the calibration back as it was (leaving without saving)
  void leave() { if (!saved) { calA = oldA; calB = oldB; presentMv = oldPresent; } forced = false; }
  void enter() {
    onLeave = leave;
    st = WHY; t0 = millis(); saved = false; lastFrame = lastOled = 0;
    oldA = calA; oldB = calB; oldPresent = presentMv;
    oledMsg2("CALIBRATE", !forced ? "two quick steps" : rails::firstEver ? "first run: two quick steps" : "new rails: two quick steps");
  }

  void finish(const char* a, const char* b, int next) {
    st = DONE; t0 = millis(); doneScr = next;
    strip.clear(); strip.show();
    oledMsg2(a, b);
  }
  void fail(uint32_t now) {
    calA = oldA; calB = oldB; presentMv = oldPresent;
    fails++;
    if (!forced) { finish("NOT SAVED", "the old calibration stays", backScr); return; }
    if (fails >= 3) {                                     // never lock the device: fall back to the estimate
      rails::state = rails::ST_ESTIMATE; rails::active = -1; rails::apply();
      oldA = calA; oldB = calB; oldPresent = presentMv;
      finish("USING AN ESTIMATE", "calibrate later: Settings, Tools", SCR_MENU);
      return;
    }
    cue(CUE_ERROR, 200, 200); toEnd(END_A, now);
  }

  // true once the raw reading has held within +/-30 counts for `need` ms
  bool steady(uint32_t now, uint32_t need, float& avg, uint16_t& mv) {
    if (!present) { stableT0 = 0; return false; }
    if (!stableT0 || fabsf((float)rawFilt - lastC) > 30.0f) { stableT0 = now; lastC = rawFilt; acc = 0; mvAcc = 0; nAcc = 0; }
    acc += rawFilt; mvAcc += sWip; nAcc++;
    if (now - stableT0 >= need && nAcc > 100) { avg = acc / nAcc; mv = (uint16_t)(mvAcc / nAcc); return true; }
    return false;
  }

  void save(uint32_t now) {
    if (cfg.ratio) rails::store(topAtCal, cA, cB, lowMv);
    else { cfg.c0 = cA; cfg.c1 = cB; cfgSave(); rails::apply(); }
    driftEvents = 0; driftAsked = false;                   // a fresh calibration: start the drift watch again
    saved = true; forced = false;
    Serial.printf("\n>> calibrated: left %.0f  right %.0f  top %u mV  low end %u mV\n", cA, cB, topAtCal, lowMv);
    jingleUp();
    finish("CALIBRATED", cfg.ratio ? "saved for these rails" : "saved (RAW mode)", backScr);
    (void)now;
  }

  // the picture for steps 1 and 2: a tilted beam, the ball rolling to its low end
  void drawEnd(uint32_t now, bool left, bool doubt, float prog) {
    oled.clearBuffer();
    oled.setFont(u8g2_font_6x10_tr);
    oCenter(doubt ? "is the ball at the" : "roll the ball to the", 9);
    oCenter(doubt ? "GREEN end?" : "GREEN end and wait", 20);
    int xl = 14, xr = 114, yl = left ? 50 : 36, yr = left ? 36 : 50;
    oled.drawLine(xl, yl, xr, yr); oled.drawLine(xl, yl + 1, xr, yr + 1);
    oled.drawBox(left ? xl - 4 : xr + 1, (left ? yl : yr) - 9, 4, 11);            // the end stop
    float k = fminf((now % 1600) / 1100.0f, 1.0f); k = k * k;                     // the ball speeds up down the slope
    float bx = left ? 64 - 40 * k : 64 + 40 * k;
    float by = yl + (yr - yl) * (bx - xl) / (float)(xr - xl) - 7;
    oled.drawDisc((int)bx, (int)by, 6);
    oled.setFont(u8g2_font_5x7_tr);
    if (prog > 0.02f) { oled.drawFrame(14, 57, 100, 6); oled.drawBox(14, 57, 1 + (int)(99 * prog), 6); }
    else if (hintMid) oCenter("all the way to the end", 63);
    oled.sendBuffer();
  }
  void stripEnd(uint32_t now, bool left) {
    strip.clear();
    uint32_t t = now / 70;
    for (int i = 4; i < NUM_LEDS - 4; i++)                                         // dots that run toward the end
      if ((left ? (i + t) : (i + 8000 - t)) % 8 == 0) strip.setPixelColor(i, strip.Color(30, 30, 30));
    float pulse = 0.55f + 0.45f * sinf(now * 0.008f);
    uint32_t g = strip.gamma32(strip.Color(0, (uint8_t)(255 * pulse), 30));
    if (left) fillLeds(0, 2, g); else fillLeds(NUM_LEDS - 3, NUM_LEDS - 1, g);
    strip.show();
  }

  void tick(uint32_t now) {
    switch (st) {
    case WHY:
      if (now - t0 >= 1600) toEnd(END_A, now);
      break;

    case END_A:
    case END_B: {
      bool first = (st == END_A);
      const float full = 4095.0f;
      const float hiEnd = (cfg.ratio ? 0.80f : 0.68f) * full, loEnd = 0.30f * full, farEnough = (cfg.ratio ? 0.50f : 0.45f) * full;
      // could the reading be an end stop at all? A ball resting mid-rail is not, and its
      // "hold still" bar must not fill: the hint shows in its place.
      bool plausible = present && (first ? (rawFilt > hiEnd || rawFilt < loEnd) : (fabsf((float)rawFilt - cA) >= farEnough));
      if (plausible) hintMid = false;
      // The left end reads high on a TiltRail. A low reading there nearly always means the ball
      // is at the other end, and saving it would mirror every light. So the screen asks, and only
      // a long hold is accepted: rails that really are wired the other way round still work.
      bool doubt = first && present && rawFilt < loEnd;
      uint32_t need = doubt ? DOUBT_HOLD_MS : HOLD_MS;
      float c; uint16_t mv;
      if (steady(now, need, c, mv)) {
        bool ok = first ? (c > hiEnd || c < loEnd) : (fabsf(c - cA) >= farEnough);
        if (!ok) { hintMid = true; stableT0 = 0; lastOled = 0; }
        else if (first) { cA = c; mvA = mv; cue(CUE_STEP, 880, 90); toEnd(END_B, now); }
        else {
          cB = c; mvB = mv; topAtCal = sTop; lowMv = mvA < mvB ? mvA : mvB;
          cueRate(CUE_STEP, 1.12f, 1175, 90);
          warn[0] = 0;
          if (cfg.ratio && topAtCal > 2800)
            snprintf(warn, sizeof warn, "rail top reads %u mV (2800 max). see README R8/R9 table", topAtCal);
          else if (cfg.ratio && lowMv < 150)
            snprintf(warn, sizeof warn, "low end reads %u mV (150 min). see README R8/R9 table", lowMv);
          if (cfg.ratio && lowMv > 0)
            Serial.printf("\n>> rail A is about %.0f ohm if R8/R9 are the factory 1.47k/480 (README jumper table)\n",
                          480.0f * (topAtCal - lowMv) / lowMv);
          calA = cA; calB = cB; presentMv = cfg.ratio ? rails::presenceFor(lowMv) : PRESENT_MV;   // live, not saved yet
          if (warn[0]) { st = WARN; t0 = now; strip.clear(); strip.show(); oledMsg2("CHECK JUMPERS", warn); }
          else { st = TRY; t0 = now; oledMsg2("TRY IT", "the light should follow the ball"); }
        }
        break;
      }
      if (now - t0 >= 60000) { fail(now); break; }
      if (now - lastFrame >= 25) { lastFrame = now; stripEnd(now, first); }
      if (now - lastOled >= 120) {
        lastOled = now;
        drawEnd(now, first, doubt, (plausible && stableT0) ? fminf((float)(now - stableT0) / need, 1.0f) : 0);
      }
      break; }

    case WARN:
      if (now - t0 >= 4500) { st = TRY; t0 = now; oledMsg2("TRY IT", "the light should follow the ball"); }
      break;

    case TRY:
      if (now - lastFrame >= 16) {
        lastFrame = now; strip.clear();
        strip.setPixelColor(0, strip.Color(0, 40, 0)); strip.setPixelColor(NUM_LEDS - 1, strip.Color(0, 40, 0));
        ballGlow(0xFFFFFF, 2.5f);
        strip.show();
      }
      if (now - t0 >= 4000) {
        st = PICK; t0 = now; zoneT0[0] = zoneT0[1] = 0;
        oledMsg2("SAVE IT?", "hold on GREEN to save. ORANGE = do again");
      }
      break;

    case PICK: {
      bool yes = ballStableNear(21.0f, 3.2f, 1200, now, zoneT0[0]);
      bool redo = ballStableNear(2.0f, 2.6f, 1500, now, zoneT0[1]);
      if (yes) { save(now); break; }
      if (redo) { cue(CUE_CANCEL, 440, 120); toEnd(END_A, now); calA = oldA; calB = oldB; presentMv = oldPresent; break; }
      if (now - t0 >= 30000) { fail(now); break; }
      if (now - lastFrame >= 16) {
        lastFrame = now; strip.clear();
        float f0 = zoneT0[0] ? fminf((now - zoneT0[0]) / 1200.0f, 1.0f) : 0;
        float f1 = zoneT0[1] ? fminf((now - zoneT0[1]) / 1500.0f, 1.0f) : 0;
        fillLeds(18, 24, strip.gamma32(strip.Color(0, (uint8_t)(110 + 145 * f0), 25)));
        fillLeds(0, 4, strip.gamma32(strip.Color((uint8_t)(150 + 105 * f1), (uint8_t)(55 + 40 * f1), 0)));
        ballGlow(0xFFFFFF, 2.0f);
        strip.show();
      }
      break; }

    case DONE:
      if (now - t0 >= 1800) goScreen(doneScr);
      break;
    }
  }
}

// v8.1.0: what a contact score means (first estimates from the first G2: about 99 % and up
// just after an alcohol wipe; the device was hard to use when the old "contact" figure read
// 87-98 %). Tune them once more units have been measured.
const float CONTACT_GOOD = 97.0f;      // at or above: clean
const float CONTACT_FAIR = 90.0f;      // below: wipe the rails and ball now

// ============================================================================
// APP: RAIL CHECK — guided self-diagnosis. The user follows a green pacer
// end-to-end 4 times at steady speed; the firmware logs micro-dropouts and
// position glitches per LED bin, then paints a defect map on the strip.
// (The FDC concept as a user routine: the track inspects itself.)
// ============================================================================
namespace railcheck {
  enum RS { INTRO, ALIGN, COUNT, PASS, RESULT };
  RS st; int passN; bool fwd;
  float pacer, lastP;
  bool wasPresent;
  uint32_t lastGaps;                // v7.5.1: gapEvents at the previous 20 Hz sample
  uint32_t t0, lastFrame, lastOled, lastSamp, lastMove, holdT0v;
  uint16_t visits[43]; uint8_t drops[43]; uint8_t stut[43];
  int worstBin, worstScore, binsBad;
  uint32_t rs0, rb0; float score;   // v8.1.0: the contact score over the four passes
  const int PASSES = 4;
  const float SPEED = 7.0f;      // pacer speed, LEDs/second (~steady slow roll)

  int binOf(float p) { int b = (int)(p + 0.5f); if (b < 0) b = 0; if (b > 42) b = 42; return b; }
  float startP() { return fwd ? 1.0f : (float)(NUM_LEDS - 2); }
  float endP()   { return fwd ? (float)(NUM_LEDS - 2) : 1.0f; }

  void enter() {
    st = INTRO; t0 = millis(); holdT0v = 0; passN = 0; fwd = true;
    rs0 = rollSamples; rb0 = rollBad; score = 100.0f;
    memset(visits, 0, sizeof visits); memset(drops, 0, sizeof drops); memset(stut, 0, sizeof stut);
    oledMsg2("RAIL CHECK", "follow the green pacer");
  }

  void tick(uint32_t now) {

    switch (st) {
    case INTRO:
      if (now - t0 >= 2600) {
        st = ALIGN; holdT0v = 0;
        oledMsg2("ALIGN", fwd ? "ball to the LEFT end" : "ball to the RIGHT end");
      }
      break;

    case ALIGN:
      if (now - lastFrame >= 25) {
        lastFrame = now;
        strip.clear();
        float blink = 0.5f + 0.5f * sinf(now * 0.012f);
        strip.setPixelColor((int)startP(), strip.gamma32(strip.Color(0, (uint8_t)(200 * blink), 0)));
        ballGlow(0xFFFFFF, 2.0f);
        strip.show();
      }
      if (ballStableNear(startP(), 3.0f, 800, now, holdT0v)) { st = COUNT; t0 = now; cue(CUE_READY, 523, 120); }
      break;

    case COUNT:
      if (now - t0 >= 1200) {
        st = PASS; pacer = startP(); t0 = now; lastSamp = lastMove = now;
        lastP = present ? rawP : pacer; wasPresent = present; lastGaps = gapEvents;
        cue(CUE_GO, 1046, 150);
      }
      break;

    case PASS: {
      // pacer advances only while the user keeps up (pace guidance, not a test of speed)
      float lag = present ? (fwd ? pacer - ballP : ballP - pacer) : 99.0f;
      if (lag < 5.0f) pacer += (fwd ? 1.0f : -1.0f) * SPEED * (now - lastMove) / 1000.0f;
      lastMove = now;
      bool done = fwd ? (pacer >= endP()) : (pacer <= endP());

      if (now - lastSamp >= 50) {                        // data collection @ 20Hz
        lastSamp = now;
        if (present) {
          int b = binOf(rawP);
          if (visits[b] < 60000) visits[b]++;
          // v7.5.1: presence now rides through short gaps, so count the gaps themselves -
          // 6 ms or longer, the size the August tests tied to track defects
          if (gapEvents != lastGaps && drops[b] < 250) drops[b]++;
          if (fabsf(rawP - lastP) > 2.0f && stut[b] < 250) stut[b]++;           // position jump glitch
          lastP = rawP;
        }
        lastGaps = gapEvents;
        wasPresent = present;
      }

      if (now - lastFrame >= 12) {
        lastFrame = now;
        strip.clear();
        glowAt(pacer, 0x00C832, 2.0f);                   // the green pacer
        ballGlow(0xFFFFFF, 1.8f);
        strip.show();
      }
      if (now - lastOled >= 600) {
        lastOled = now;
        char b[40]; snprintf(b, sizeof b, "pass %d of %d: nice and steady", passN + 1, PASSES);
        oledMsg2("FOLLOW THE PACER", b);
      }

      if (done) {
        passN++; fwd = !fwd;
        if (passN >= PASSES) {                           // analyze
          worstBin = -1; worstScore = 0; binsBad = 0;
          for (int b = 1; b <= NUM_LEDS - 2; b++) {
            int s = drops[b] * 3 + stut[b];
            if (s > 0) binsBad++;
            if (s > worstScore) { worstScore = s; worstBin = b; }
          }
          // v8.1.0: the contact score first (dirt on the rails or ball shows up here long
          // before it shows as a bad spot), then the worst spot, if there is one
          score = contactScore(rollSamples - rs0, rollBad - rb0);
          char ttl[24], b[64];
          snprintf(ttl, sizeof ttl, "CONTACT %d%%", (int)(score + 0.5f));
          bool good = score >= CONTACT_GOOD;
          if (score < CONTACT_FAIR)  snprintf(b, sizeof b, "wipe the rails and ball with alcohol");
          else if (!good)            snprintf(b, sizeof b, "fair: wipe the rails and ball soon");
          else if (worstScore == 0)  snprintf(b, sizeof b, "rails clean, no bad spots");
          else                       snprintf(b, sizeof b, "rails clean. look near LED %d", worstBin);
          oledMsg2(ttl, b);
          Serial.printf("\n>> Rail Check: contact score %.1f %%, worst spot %s%d, %d LEDs flagged\n",
                        score, worstScore ? "near LED " : "none ", worstScore ? worstBin : 0, binsBad);
          if (good && worstScore == 0) jingleUp(); else jingleDown();
          st = RESULT; t0 = now;
        } else {
          st = ALIGN; holdT0v = 0; cue(CUE_STEP, 880, 100);
          oledMsg2("GOOD PASS", fwd ? "now: ball to LEFT end" : "now: ball to RIGHT end");
        }
      }
      break; }

    case RESULT:                                          // defect map on the strip
      if (now - lastFrame >= 40) {
        lastFrame = now;
        strip.clear();
        for (int b = 1; b <= NUM_LEDS - 2; b++) {
          int s = drops[b] * 3 + stut[b];
          strip.setPixelColor(b, s == 0 ? strip.Color(0, 55, 0)
                              : s < 3  ? strip.gamma32(strip.Color(200, 130, 0))
                                       : strip.gamma32(strip.Color(230, 0, 0)));
        }
        strip.show();
      }
      if (now - t0 >= 15000) goScreen(SCR_TOOLS);
      break;
    }
  }
}

// ============================================================================
// APP: CONTACT METER (v8.1.0) - the contact score, live. Roll the ball end to end and
// watch the number: it covers the last 3 seconds the ball was rolling. The ball's light
// is green, amber or red by the last quarter second. Lift the ball to leave.
// ============================================================================
namespace meter {
  const int BUCKETS = 12;                       // 12 x 250 ms
  uint32_t bN[BUCKETS], bBad[BUCKETS]; int bi; uint32_t s0, b0, lastBucket, lastFrame, lastOled;
  float shown; bool any;
  void enter() {
    memset(bN, 0, sizeof bN); memset(bBad, 0, sizeof bBad); bi = 0;
    s0 = rollSamples; b0 = rollBad; lastBucket = millis(); lastFrame = lastOled = 0; shown = 100.0f; any = false;
    oledMsg2("CONTACT METER", "roll the ball end to end");
  }
  void tick(uint32_t now) {
    if (now - lastBucket >= 250) {
      lastBucket = now;
      uint32_t n = rollSamples - s0, bad = rollBad - b0; s0 = rollSamples; b0 = rollBad;
      if (n >= 50) { bN[bi] = n; bBad[bi] = bad; bi = (bi + 1) % BUCKETS; any = true; }   // only time spent rolling counts
      uint32_t tn = 0, tb = 0;
      for (int k = 0; k < BUCKETS; k++) { tn += bN[k]; tb += bBad[k]; }
      shown = contactScore(tn, tb);
    }
    if (now - lastFrame >= 25) {
      lastFrame = now;
      int last = (bi + BUCKETS - 1) % BUCKETS;
      float q = contactScore(bN[last], bBad[last]);
      strip.clear();
      ballGlow(!any ? 0xFFFFFF : q >= CONTACT_GOOD ? 0x00FF30 : q >= CONTACT_FAIR ? 0xFFA000 : 0xFF0000, 2.2f);
      strip.show();
    }
    if (now - lastOled >= 250) {
      lastOled = now;
      oled.clearBuffer();
      oled.setFont(u8g2_font_6x10_tr); oCenter("CONTACT METER", 10);
      if (!any) { oCenter("roll the ball", 28); oCenter("end to end", 40); }
      else {
        oled.setFont(u8g2_font_logisoso24_tn);
        char num[8]; snprintf(num, sizeof num, "%d", (int)(shown + 0.5f));
        int w = oled.getStrWidth(num);
        oled.drawStr((128 - w - 12) / 2, 38, num);
        oled.setFont(u8g2_font_ncenB10_tr); oled.drawStr((128 - w - 12) / 2 + w + 2, 38, "%");
        oled.setFont(u8g2_font_6x10_tr);
        oCenter(shown >= CONTACT_GOOD ? "clean" : shown >= CONTACT_FAIR ? "fair: wipe soon" : "wipe rails and ball", 50);
      }
      oled.setFont(u8g2_font_5x7_tr); oCenter("lift the ball to leave", 62);
      oled.sendBuffer();
    }
  }
}

// ============================================================================
// WIFI SETUP - Settings > Online > WiFi Setup
// ============================================================================
// Join the saved network, if there is one. Connecting goes on in the background.
void wifiTryConnect() {
  if (!cfg.ssid[0]) return;
  char host[sizeof cfg.name];                      // a network allows letters, digits and hyphens: "MY RAIL" joins as MY-RAIL
  snprintf(host, sizeof host, "%s", cfg.name);
  for (char* c = host; *c; c++) if (!isalnum((unsigned char)*c)) *c = '-';
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(host);
  WiFi.begin(cfg.ssid, cfg.pass);
}
// ---- v9.0.1: the WiFi Setup page, made for a phone ----
// "viewport" tells the phone that the page is as wide as its screen. Without that line a
// phone lays the page out about 980 pixels wide and shrinks it to fit, so plain text
// comes out at about 40 % of its size. WIFI_PAGE_PX is the text size in CSS pixels on
// top of that: 38 is about six times what the v9.0.0 page showed on a phone.
#define WIFI_PAGE_PX "38"
#define WIFI_PAGE_HEAD \
  "<!DOCTYPE html><html><head><meta charset='utf-8'>" \
  "<meta name='viewport' content='width=device-width,initial-scale=1'>" \
  "<title>TiltRail WiFi Setup</title><style>" \
  "body{font:" WIFI_PAGE_PX "px/1.25 -apple-system,Roboto,Arial,sans-serif;margin:18px;background:#fff;color:#111}" \
  "h1{font-size:1.15em;margin:0 0 .6em}" \
  "label{display:block;margin:.7em 0 .15em}" \
  "input{font:inherit;width:100%;box-sizing:border-box;padding:.3em;border:3px solid #777;border-radius:10px}" \
  "input[type=checkbox]{width:1em;height:1em;margin:0 .35em 0 0;vertical-align:-.12em}" \
  "input[type=submit]{margin-top:1em;padding:.5em;border:0;background:#1a7f4b;color:#fff;font-weight:bold}" \
  "</style></head><body>"
const char WIFI_PAGE[] = WIFI_PAGE_HEAD
  "<h1>TiltRail WiFi Setup</h1><form method='POST' action='/save'>"
  "<label for='s'>WiFi name</label>"
  "<input id='s' name='s' required maxlength='32' autocapitalize='none' autocorrect='off' autocomplete='off' spellcheck='false'>"
  "<label for='p'>Password</label>"
  "<input id='p' name='p' type='password' minlength='8' maxlength='64' autocapitalize='none' autocorrect='off' autocomplete='off' spellcheck='false'>"
  "<label><input type='checkbox' onclick=\"document.getElementById('p').type=this.checked?'text':'password'\">Show password</label>"
  "<input type='submit' value='Save and restart'></form></body></html>";
const char WIFI_SAVED_PAGE[] = WIFI_PAGE_HEAD
  "<h1>Saved</h1><p>TiltRail is restarting. Its screen then shows whether it could join your WiFi.</p><p>You can close this page.</p></body></html>";

// TiltRail opens a network of its own, TILTRAIL-SETUP. A phone joins it, opens 192.168.4.1
// and fills in the page above. After the restart WiFi Status says whether the login works.
namespace wifiSetup {
  const uint32_t OPEN_MS = 10UL * 60UL * 1000UL;     // anyone nearby can join TILTRAIL-SETUP, so it closes by itself
  const uint32_t SHOW_STATUS = 0x57494649;           // "WIFI"
  RTC_NOINIT_ATTR uint32_t afterRestart;             // (a restart leaves it alone) SHOW_STATUS: open WiFi Status
  WebServer server(80);
  bool open = false;
  uint32_t openT0, savedT0, lastDraw;

  void sendForm() { server.send(200, "text/html", WIFI_PAGE); }
  void save() {
    String name = server.arg("s"), password = server.arg("p");
    bool tooShort = password.length() > 0 && password.length() < 8;       // (an open network has no password)
    if (!name.length() || tooShort) { sendForm(); return; }               // the page refuses these too
    snprintf(cfg.ssid, sizeof cfg.ssid, "%s", name.c_str());
    snprintf(cfg.pass, sizeof cfg.pass, "%s", password.c_str());
    cfgSave();
    server.send(200, "text/html", WIFI_SAVED_PAGE);
    savedT0 = millis();
    oledMsg2("SAVED", "restarting to join your WiFi");
  }
  void close() {
    server.stop();
    WiFi.softAPdisconnect(true);
    open = false;
    wifiTryConnect();
  }
  void enter() {
    static bool pagesReady = false;
    if (!pagesReady) { server.on("/", sendForm); server.on("/save", HTTP_POST, save); pagesReady = true; }
    open = true; openT0 = millis(); savedT0 = lastDraw = 0;
    onLeave = close;
    WiFi.mode(WIFI_AP);
    WiFi.softAP("TILTRAIL-SETUP");
    server.begin();
  }
  void tick(uint32_t now) {
    server.handleClient();
    if (savedT0) {
      if (millis() - savedT0 >= 800) { afterRestart = SHOW_STATUS; ESP.restart(); }       // (the phone has its page by now)
      return;
    }
    if (now - openT0 >= OPEN_MS) { goScreen(SCR_ONLINE); return; }
    bool phone = WiFi.softAPgetStationNum() > 0;
    if (phone) absentHoldUntil = now + 2000;         // somebody is typing: TiltRail can be put down without its ball
    if (lastDraw && now - lastDraw < 500) return;
    lastDraw = now;
    oled.clearBuffer();
    oled.setFont(u8g2_font_6x10_tr);
    oCenter("WIFI SETUP", 12);
    oCenter(phone ? "phone connected" : "join: TILTRAIL-SETUP", 30);
    oCenter("open: 192.168.4.1", 46);
    oled.setFont(u8g2_font_5x7_tr);
    oCenter(phone ? "you can put TiltRail down" : "lift the ball to cancel", 62);
    oled.sendBuffer();
    strip.show();
  }
  // setup() asks this once: did WiFi Setup restart the device?
  bool justSaved() { bool yes = afterRestart == SHOW_STATUS; afterRestart = 0; return yes; }
}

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
  oled.setFont(u8g2_font_6x10_tr); oCenter("downloading update", 20);
  oled.drawFrame(14, 30, 100, 8);
  if (total > 0) oled.drawBox(14, 30, (int)(100ULL * cur / total), 8);
  oCenter("do not power off", 54);
  oled.sendBuffer();
}
}   // namespace fw


// ============================================================================
// APP: RECALL (v9.0.0) - watch the colors, then roll into each one in order
// ============================================================================
// A memory game in the family of the classic "repeat the growing sequence" toys, made
// for a rolling ball. Four colored pads fill the rail. The rig plays a sequence: each
// pad lights and sounds its own note. Then the player copies it by rolling the ball into
// each pad in order and letting it settle there. Every round adds one step.
//   - The sequence is drawn at random for every game, one step at a time, from all four
//     pads with equal odds. So the same color can come up several times in a row.
//   - A step counts when the ball ROLLS INTO a pad and settles there. A ball that is
//     already resting on a pad does not count: to repeat a color, or to play the pad
//     the ball starts on, roll out of the pad and back in.
//   - Rolling THROUGH a pad on the way to another one is free: only settling counts.
//   - Classic rules: the first mistake ends the game. Settling on the wrong pad is a
//     mistake, and so is taking longer than STEP_MS for one step.
//   - The score is the longest sequence copied. The best is saved (key "recall").
// One mistake ends the game, so a sensing error must never look like a mistake:
//   - a pad counts only well inside it (EDGE_IN LEDs from its inner edges; the dark LED
//     between two pads belongs to neither), and only after the ball has been there for
//     SETTLE_MS and nearly still for STILL_MS;
//   - if the rails have read poorly since power-up, the game says so before it starts.
// Each pad keeps its place and its note, so the game can be played by place and by ear,
// without telling the colors apart.
// Numbers to tune by play-testing are the constants just below.
namespace recall {
  const int NPAD = 4, PAD_W = 10, PAD_PITCH = 11;        // 10 lit LEDs, then 1 dark LED: 4 pads fill 43 LEDs
  const int MAXLEN = 64;
  const float EDGE_IN   = 1.5f;       // a pad counts this far inside its inner edges, LEDs
  const float EDGE_OUT  = 0.5f;       // "rolled out": the ball's center this far past the pad's last LED
  const uint32_t SETTLE_MS = 550;     // in the pad this long...
  const uint32_t STILL_MS  = 350;     // ...and slower than STILL_LPS for this long
  const float STILL_LPS = 6.0f;       // LEDs per second (about 42 mm/s)
  const uint32_t STEP_MS = 9000;      // time allowed for one step
  const uint32_t SHOW_MS_START = 620, SHOW_MS_MIN = 340, SHOW_MS_STEP = 20;   // how long each pad shows in the playback; shorter as the sequence grows
  const uint32_t SHOW_GAP_MS = 130;   // dark time between two pads of the playback
  const uint32_t INTRO_MS = 2600;
  const uint32_t PAD_RGB[NPAD] = {0x00C8FF, 0xFF6E00, 0xFF00A0, 0x78FF00};   // cyan, orange, magenta, lime
  enum RS : uint8_t { R_INTRO, R_WIPE, R_WATCH, R_INPUT, R_ROUND, R_FAIL, R_RESULT };
  RS st;
  uint8_t seq[MAXLEN]; int len, pos, shown, score, best; bool newBest, slow;
  uint32_t t0, lastFrame, lastOled, nextAt, stepT0, zoneT0, stillT0, flashUntil;
  int zone, flashPad, showPad; bool armed; int outOf;     // outOf: the pad the ball must leave before any pad can count

  int padLo(int k) { return k * PAD_PITCH; }
  int padHi(int k) { return k * PAD_PITCH + PAD_W - 1; }
  // the pad the ball is well inside, or -1 (an end pad reaches to its end stop)
  int zoneOf(float p) {
    for (int k = 0; k < NPAD; k++) {
      float lo = (k == 0) ? -99.0f : padLo(k) + EDGE_IN - 0.5f;
      float hi = (k == NPAD - 1) ? 999.0f : padHi(k) - EDGE_IN + 0.5f;
      if (p >= lo && p <= hi) return k;
    }
    return -1;
  }
  // has the ball's center left pad k altogether?
  bool outside(int k, float p) { return p < padLo(k) - 0.5f - EDGE_OUT || p > padHi(k) + 0.5f + EDGE_OUT; }
  uint32_t showMs() { int v = (int)SHOW_MS_START - (int)SHOW_MS_STEP * (len - 1); return (uint32_t)(v < (int)SHOW_MS_MIN ? (int)SHOW_MS_MIN : v); }

  void padNote(int k, uint16_t ms) {
#if DEVICE_G2
    static const float OFF[NPAD] = {-4.0f, -1.0f, 2.0f, 5.0f};       // semitones round the buzzer's loud spot
    noteHz(MUSIC_CENTER_HZ * powf(2.0f, OFF[k] / 12.0f), ms, 1.0f + MUSIC_TRIM * fabsf(OFF[k]));
#else
    static const float HZ[NPAD] = {261.63f, 329.63f, 392.00f, 523.25f};   // C4 E4 G4 C5: low, warm notes for the speaker
    noteHz(HZ[k], ms, 1.0f);
#endif
  }

  // the pads: every pad at `base` (0..1), pad `lit` at full, and the ball's glow
  void drawPads(uint32_t now, float base, int lit, bool ballToo) {
    strip.clear();
    for (int k = 0; k < NPAD; k++) {
      uint32_t c;
      if (k == lit || (k == flashPad && now < flashUntil)) c = strip.gamma32(PAD_RGB[k]);
      else c = strip.gamma32(dimColor(PAD_RGB[k], base));
      fillLeds(padLo(k), padHi(k), c);
    }
    if (ballToo && present) glowAt(ballP, 0xFFFFFF, 1.6f);
  }
  void drawStatus(const char* head, const char* line, int dots, int filled) {
    oled.clearBuffer();
    oled.setFont(u8g2_font_5x7_tr);
    char b[26]; snprintf(b, sizeof b, "RECALL   best %d", best); oCenter(b, 8);
    oTitle(head, 30);
    oled.setFont(u8g2_font_6x10_tr); oCenter(line, 44);
    if (dots > 0 && dots <= 20) {                          // one dot per step; done ones are filled
      int x0 = (128 - (dots * 6 - 2)) / 2;
      for (int i = 0; i < dots; i++) { if (i < filled) oled.drawBox(x0 + i * 6, 54, 4, 4); else oled.drawFrame(x0 + i * 6, 54, 4, 4); }
    } else if (dots > 20) { snprintf(b, sizeof b, "%d of %d", filled, dots); oCenter(b, 60); }
    oled.sendBuffer();
  }

  void startWatch(uint32_t now) { st = R_WATCH; shown = 0; showPad = -1; nextAt = now + 700; lastOled = 0; flashPad = -1; }
  void newGame(uint32_t now) {
    len = 1; score = 0; newBest = false; slow = false;
    seq[0] = (uint8_t)random(0, NPAD);
    startWatch(now);
  }
  void enter() {
    best = scoreGet("recall", 0);
    introCard("RECALL", "watch, then roll into each color in order", PS_SOLO);
    st = R_INTRO; t0 = millis(); lastFrame = lastOled = 0; flashPad = -1; flashUntil = 0; showPad = -1;
  }
  void fail(uint32_t now, bool tooSlow) {
    slow = tooSlow; st = R_FAIL; t0 = now; lastOled = 0; flashPad = -1;
    cue(CUE_ERROR, 170, 300);
  }

  void tick(uint32_t now) {
    switch (st) {
    case R_INTRO: {
      if (now - lastFrame >= 25) { lastFrame = now; drawPads(now, 0.10f, (int)((now - t0) / 300) % NPAD, true); strip.show(); }
      if (now - t0 >= INTRO_MS) {
        // v8.1.0's contact score, since power-up: poor contact makes the reading wander
        if (rollSamples >= 5000 && contactScore(rollSamples, rollBad) < CONTACT_FAIR) {
          char b[64]; snprintf(b, sizeof b, "rail contact %d%%. wipe the rails for a fair game", (int)(contactScore(rollSamples, rollBad) + 0.5f));
          oledMsg2("WIPE THE RAILS?", b); cue(CUE_WARN, 300, 150);
          st = R_WIPE; t0 = now;
        } else newGame(now);
      }
      break; }

    case R_WIPE:
      if (now - lastFrame >= 25) { lastFrame = now; drawPads(now, 0.10f, -1, true); strip.show(); }
      if (now - t0 >= 3000) newGame(now);
      break;

    case R_WATCH: {
      if (now >= nextAt) {
        if (showPad >= 0) { showPad = -1; nextAt = now + SHOW_GAP_MS; }            // the dark gap after a pad
        else if (shown < len) {
          showPad = seq[shown++]; uint32_t d = showMs();
          padNote(showPad, (uint16_t)d); nextAt = now + d;
        } else {                                                                    // your turn
          st = R_INPUT; pos = 0; stepT0 = now; lastOled = 0;
          zone = present ? zoneOf(ballP) : -1; zoneT0 = now; stillT0 = now;
          outOf = -1; armed = true;
          if (zone >= 0) { outOf = zone; armed = false; }  // a ball resting well inside a pad has to roll out first
          cue(CUE_READY, 1200, 40);
          break;
        }
      }
      if (now - lastFrame >= 16) { lastFrame = now; drawPads(now, 0.05f, showPad, false); strip.show(); }
      if (now - lastOled >= 400) {
        lastOled = now; char b[26]; snprintf(b, sizeof b, "round %d", len);
        drawStatus("WATCH", b, len, 0);
      }
      break; }

    case R_INPUT: {
      int z = present ? zoneOf(ballP) : -1;
      if (z != zone) { zone = z; zoneT0 = now; }
      if (!present || fabsf(ballV) >= STILL_LPS) stillT0 = now;
      if (!armed && (!present || outOf < 0 || outside(outOf, ballP))) { armed = true; outOf = -1; }
      bool settled = armed && z >= 0 && now - zoneT0 >= SETTLE_MS && now - stillT0 >= STILL_MS;
      if (settled) {
        if (z != seq[pos]) { fail(now, false); break; }
        padNote(z, 300); flashPad = z; flashUntil = now + 240;
        armed = false; outOf = z;                          // this pad has to be left before anything counts again
        pos++; stepT0 = now; lastOled = 0;
        if (pos >= len) {                                  // the whole sequence copied
          score = len;
          if (score > best) { best = score; newBest = true; scorePut("recall", best); }
          st = R_ROUND; t0 = now;
          break;
        }
      } else if (now - stepT0 >= STEP_MS) { fail(now, true); break; }
      if (now - lastFrame >= 16) { lastFrame = now; drawPads(now, 0.22f, -1, true); strip.show(); }
      if (now - lastOled >= 300) {
        lastOled = now;
        const char* hint = (!armed && outOf >= 0 && pos < len && present) ? "roll out, then in" : "roll into each color";
        drawStatus("YOUR TURN", hint, len, pos);
      }
      break; }

    case R_ROUND: {                                        // a short breath, then one step more
      uint32_t el = now - t0;
      if (now - lastFrame >= 16) { lastFrame = now; drawPads(now, 0.22f, -1, true); strip.show(); }
      if (now - lastOled >= 400) { lastOled = now; char b[26]; snprintf(b, sizeof b, "%d in a row", score); drawStatus("GOOD!", b, len, len); }
      if (el >= 350 && el < 380 && !sfx::busy()) sfx::play(SFX_WIN, 2);
      if (el >= 1100) {
        if (len >= MAXLEN) { st = R_RESULT; t0 = now; againPlace(); lastOled = 0; jingleHigh(); break; }
        seq[len++] = (uint8_t)random(0, NPAD);
        startWatch(now);
      }
      break; }

    case R_FAIL: {                                         // show and play the step it should have been
      uint32_t el = now - t0;
      int want = seq[pos];
      if (el >= 500 && flashPad != want) { padNote(want, 500); flashPad = want; flashUntil = now + 900; }
      if (now - lastFrame >= 16) { lastFrame = now; drawPads(now, 0.05f, -1, true); strip.show(); }
      if (now - lastOled >= 400) { lastOled = now; drawStatus(slow ? "TOO SLOW" : "NOT QUITE", "it was this one", len, pos); }
      if (el >= 1900) {
        st = R_RESULT; t0 = now; againPlace(); lastOled = 0; flashPad = -1;
        strip.clear(); strip.show();
        if (newBest) jingleHigh(); else jingleOver();
      }
      break; }

    case R_RESULT: {
      if (now - lastFrame >= 25) {
        lastFrame = now; strip.clear();
        bool again = againTick(now, 1500);
        ballGlow(0xFFFFFF, 1.8f);
        strip.show();
        if (again) { cue(CUE_STEP, 880, 80); newGame(now); break; }
      }
      if (now - lastOled >= 500) {
        lastOled = now;
        oled.clearBuffer();
        oled.setFont(u8g2_font_6x10_tr);
        oCenter(newBest ? "NEW BEST!" : "RECALL", 10);
        char b[30]; snprintf(b, sizeof b, "%d", score);
        oled.setFont(u8g2_font_logisoso24_tn); oCenter(b, 40);
        oled.setFont(u8g2_font_5x7_tr);
        snprintf(b, sizeof b, "steps in a row   best %d", best); oCenter(b, 52);
        oCenter("again: roll onto GREEN", 62);
        oled.sendBuffer();
      }
      if (now - t0 >= 60000) goScreen(SCR_GAMES);
      break; }
    }
  }
}

// ============================================================================
// MENUS, SETTINGS + small screens
// ============================================================================
// v8.0.0 (tally #10): the main menu is four wide items. Calibrate and Rail Check live in
// Settings > Tools with Reset Scores, one level further from small hands. No list has
// more than 7 items, so every item's LED segment stays wider than the ball (4.2 LEDs).
// v9.2.0: NO LIST HAS MORE THAN 6 ITEMS (7.2 LEDs each). Longer lists are split in two pages.
const char* MENU_ITEMS[]  = {"Games", "Leaderboard", "Settings", "About"};
const int N_GAMES = 6, N_GAMES2 = 5;
const char* GAMES_ITEMS[]  = {"Lumen Chase", "Lava", "Recall", "Summit Putt", "More Games", "< Back"};
const char* GAMES2_ITEMS[] = {"Music", "Tracer", "Quick Draw", "Rainbow Play", "< Back"};
const uint8_t GAME_STYLE[]  = {PS_SOLO, PS_SOLO, PS_SOLO, PS_SOLO, PS_NONE, PS_NONE};
const uint8_t GAME2_STYLE[] = {PS_SOLO, PS_TURNS, PS_TURNS, PS_NONE, PS_NONE};
uint8_t gamesPage = 0;                   // 0 = Games, 1 = More Games. A game that ends comes back to its own page
const char* SET_ITEMS[]   = {"Brightness", "Volume", "Online", "Device", "Tools", "< Back"};
const char* ONLINE_ITEMS[] = {"WiFi Setup", "WiFi Status", "Check Update", "Score Sync", "< Back"};   // v9.0.1: WiFi Status. v9.1.0: Score Sync
const char* DEVICE_ITEMS[] = {"Device Name", "Rear Strip", "< Back"};   // v9.2.0
const char* REAR_ITEMS[]  = {"Mirror", "Off"};
const char* TOOLS_ITEMS[] = {"Calibrate", "Rail Check", "Contact Meter", "Undo Calibrate", "Reset Scores", "< Back"};   // v8.1.0: 6 items
const char* RESET_ITEMS[]  = {"Lumen Chase", "Lava", "Recall", "Summit Putt", "More", "< Back"};
const char* RESET2_ITEMS[] = {"Music", "Tracer", "All games", "< Back"};
const int8_t RESET_ARG[]  = {0, 1, 5, 4};        // the item's number for resetScores()
const int8_t RESET2_ARG[] = {3, 2, 6};
uint8_t resetPage = 0;
const char* BR_ITEMS[]    = {"Night", "Dim", "Low", "Medium", "High", "Blazing"};
const uint8_t BR_VALS[]   = {10, 20, 40, 60, 100, 160};      // "Blazing" is held to BRIGHT_MAX by clampBright()
const char* VOL_ITEMS[]   = {"Mute", "Whisper", "Quiet", "Normal", "Loud"};
const char* NAME_ITEMS[]  = {"Random Name", "Type Custom", "Keep Current", "< Back"};
// v9.2.0: the rule, checked by the compiler. (Music's song lists and the name entry's lists are declared with their sizes.)
const int MENU_MAX_ITEMS = 6;
#define MENU_FITS(a) static_assert(sizeof(a) / sizeof(a[0]) <= MENU_MAX_ITEMS, #a " has more than 6 items")
MENU_FITS(MENU_ITEMS); MENU_FITS(GAMES_ITEMS); MENU_FITS(GAMES2_ITEMS); MENU_FITS(SET_ITEMS); MENU_FITS(ONLINE_ITEMS); MENU_FITS(DEVICE_ITEMS);
MENU_FITS(REAR_ITEMS); MENU_FITS(TOOLS_ITEMS); MENU_FITS(RESET_ITEMS); MENU_FITS(RESET2_ITEMS); MENU_FITS(BR_ITEMS); MENU_FITS(VOL_ITEMS); MENU_FITS(NAME_ITEMS);
const char* ADJ[] = {"TURBO","ZIPPY","PIXEL","ROLLY","MAGNA","SPARK","QUARK","GONZO","PLASMA","VOLT","COMET","LUCKY"};
const char* NOUN[] = {"OTTER","BADGER","FALCON","MARBLE","WOMBAT","PHOTON","GECKO","YETI","DYNAMO","ORBIT","PINION","NEWTON"};

uint8_t gameStyle(int item) { return gamesPage ? (item < N_GAMES2 ? GAME2_STYLE[item] : (uint8_t)PS_NONE) : (item < N_GAMES ? GAME_STYLE[item] : (uint8_t)PS_NONE); }
void gamesIcon(int item, int x, int y) { drawStyleIcon(gameStyle(item), x, y); }
const char* gamesTop(int item) { return PS_LINE[gameStyle(item)]; }
const char* rearTop(int item) { return item == 0 ? "same as the front" : item == 1 ? "dark: saves battery" : ""; }
// main-menu pictures, for players who can't read yet
void mainIcon(int item, int x, int y) {
  if (item == 0) {                         // Games: a ball on the rails
    oled.drawDisc(x + 9, y + 4, 4); oled.drawHLine(x, y + 9, 19); oled.drawHLine(x, y + 10, 19);
  } else if (item == 1) {                  // Leaderboard: a winners' stand
    oled.drawBox(x + 1, y + 5, 5, 6); oled.drawBox(x + 7, y + 1, 5, 10); oled.drawBox(x + 13, y + 7, 5, 4);
  } else if (item == 2) {                  // Settings: a gear
    oled.drawCircle(x + 9, y + 5, 3);
    oled.drawVLine(x + 9, y, 2); oled.drawVLine(x + 9, y + 9, 2); oled.drawHLine(x + 4, y + 5, 2); oled.drawHLine(x + 13, y + 5, 2);
    oled.drawPixel(x + 5, y + 1); oled.drawPixel(x + 13, y + 1); oled.drawPixel(x + 5, y + 9); oled.drawPixel(x + 13, y + 9);
  } else if (item == 3) {                  // About: an "i" in a circle
    oled.drawCircle(x + 9, y + 5, 5); oled.drawPixel(x + 9, y + 2); oled.drawVLine(x + 9, y + 4, 4);
  }
}

// which: 0 Lumen Chase, 1 Lava, 2 Tracer, 3 Music, 4 Summit Putt, 5 Recall, 6 all of them
void resetScores(int which) {
  const int ALL = 6;
  if (which == 0 || which == ALL) chase::resetHigh();
  if (which == 1 || which == ALL) scoreDel("lava2");
  if (which == 2 || which == ALL) scoreDel("tracer");
  if (which == 3 || which == ALL) music::resetBests();
  if (which == 4 || which == ALL) scoreDel("summit");
  if (which == 5 || which == ALL) scoreDel("recall");
}

// ---- text entry (v8.0.0): pick a group of letters, then the letter ----
// It used to be one bar of 40 symbols, about 1 LED each: far narrower than the ball.
// Two menus of 8 items give every choice more than 5 LEDs.
// ============================================================================
// SCORE SYNC (v9.1.0) - Settings > Online > Score Sync
// ============================================================================
// Sends this device's best scores to the public leaderboard, and shows the leaderboard.
//
//   device --POST SYNC_RELAY--> the relay (a Cloudflare Worker) --> docs/scores.json in the
//   GitHub repo Andy-Hale/TiltRail-scores  <--GET SYNC_BOARDS-- device, and the web page
//
// The relay's source is in that repo (relay/src/index.js). The two sides must agree on:
//   - the game ids, rules numbers and limits (GAMES below = GAMES in the relay);
//   - the text that is signed (message(), = messageOf in the relay);
//   - the layout of scores.json, one entry on each line (readBoards() = serialize in the relay).
// OFF by default. Nothing is sent before the owner turns it on and picks a tag.
// A score is sent once: `sent` remembers what the relay has for each game.
#define SYNC_RELAY  "https://tiltrail-scores.tiltrail.workers.dev/v1/score"
#define SYNC_BOARDS "https://raw.githubusercontent.com/Andy-Hale/TiltRail-scores/main/docs/scores.json"
#if RAILS_G2_GEOM
#define SYNC_GEOM "g2"             // rails of one length share a board: the G2 and the E2
#else
#define SYNC_GEOM "bench"
#endif
#if DEVICE == DEV_G2
#define SYNC_HW "G2"
#elif DEVICE == DEV_E2
#define SYNC_HW "E2"
#else
#define SYNC_HW "BENCH"
#endif
namespace scoresync {
  struct Game { const char* id; const char* title; uint8_t rules; bool lower; int lo, hi; bool tenths; };
  const int NG = 11;
  const Game GAMES[NG] = {
    {"chase",  "LUMEN CHASE", 1, false, 1, 99999, false},
    {"lava",   "LAVA",        1, false, 1, 99999, false},
    {"recall", "RECALL",      1, false, 1, 999,   false},
    {"summit", "SUMMIT PUTT", 1, true,  9, 98,    false},
    {"tracer", "TRACER",      1, false, 1, 99999, false},
    {"along0", "ALONG: Hot Cross Buns", 1, true, 20, 9999, true},
    {"along1", "ALONG: Mary's Lamb",    1, true, 20, 9999, true},
    {"along2", "ALONG: Twinkle",        1, true, 20, 9999, true},
    {"along3", "ALONG: Ode to Joy",     1, true, 20, 9999, true},
    {"along4", "ALONG: London Bridge",  1, true, 20, 9999, true},
    {"along5", "ALONG: Jingle Bells",   1, true, 20, 9999, true}};
  // this device's best in game g, or 0 when there is none
  int localBest(int g) {
    switch (g) {
      case 0: return chase::high;
      case 1: return scoreGet("lava2", 0);
      case 2: return scoreGet("recall", 0);
      case 3: { int v = scoreGet("summit", 99); return v >= 99 ? 0 : v; }
      case 4: return scoreGet("tracer", 0);
      default: return music::bestGet(music::MD_ALONG, g - 5);
    }
  }
  void fmtScore(char* out, size_t n, int g, int v) {
    if (GAMES[g].tenths) snprintf(out, n, "%d.%d s", v / 10, v % 10); else snprintf(out, n, "%d", v);
  }

  // ---- what is kept (NVS "sync") ----
  bool on = false, haveKey = false, tagDirty = false, tagEntry = false, wantOn = false;
  char tag[4] = "", dev[13] = "";
  uint8_t priv[32], pub[65];
  int sent[NG];                       // what the relay has for each game (0 = nothing yet)
  static bool unhex(const char* h, uint8_t* out, int n) {
    if ((int)strlen(h) != 2 * n) return false;
    for (int i = 0; i < n; i++) { unsigned v; if (sscanf(h + 2 * i, "%2x", &v) != 1) return false; out[i] = (uint8_t)v; }
    return true;
  }
  void load() {
    char hp[65 * 2 + 2] = "", hs[32 * 2 + 2] = "";
    prefs.begin("sync", false);
    on = prefs.getUChar("on", 0) != 0; tagDirty = prefs.getUChar("tagd", 0) != 0;
    prefs.getString("tag", tag, sizeof tag);
    prefs.getString("priv", hs, sizeof hs); prefs.getString("pub", hp, sizeof hp);
    for (int g = 0; g < NG; g++) sent[g] = prefs.getInt(GAMES[g].id, 0);
    prefs.end();
    haveKey = unhex(hs, priv, 32) && unhex(hp, pub, 65) && pub[0] == 4;
    if (haveKey) fw::syncDevId(pub, dev);
    if (strlen(tag) != 3) { tag[0] = 0; on = false; }
  }
  void saveState() {
    prefs.begin("sync", false);
    prefs.putUChar("on", on ? 1 : 0); prefs.putUChar("tagd", tagDirty ? 1 : 0); prefs.putString("tag", tag);
    prefs.end();
  }
  // the key pair is made once, the first time Score Sync is turned on
  bool ensureKey() {
    if (haveKey) return true;
    guardPause(true); bool ok = fw::syncKeyMake(priv, pub); guardPause(false);
    if (!ok || pub[0] != 4) return false;
    char hp[65 * 2 + 1], hs[32 * 2 + 1];
    for (int i = 0; i < 32; i++) snprintf(hs + 2 * i, 3, "%02x", priv[i]);
    for (int i = 0; i < 65; i++) snprintf(hp + 2 * i, 3, "%02x", pub[i]);
    prefs.begin("sync", false); prefs.putString("priv", hs); prefs.putString("pub", hp); prefs.end();
    fw::syncDevId(pub, dev); haveKey = true;
    return true;
  }
  void setTag(const char* t) {                       // from the tag entry screen: three letters
    if (strlen(t) != 3) return;
    if (strcmp(t, tag)) { memcpy(tag, t, 4); tagDirty = true; }
    if (wantOn && ensureKey()) on = true;
    wantOn = false;
    saveState();
  }

  // ---- what is waiting to be sent ----
  bool pending(int g) {
    int b = localBest(g);
    if (b < GAMES[g].lo || b > GAMES[g].hi) return false;
    if (tagDirty || !sent[g]) return true;           // a new tag is sent with every score, so the boards show it
    return GAMES[g].lower ? b < sent[g] : b > sent[g];
  }
  bool anyPending() { for (int g = 0; g < NG; g++) if (pending(g)) return true; return false; }

  void b64(const uint8_t* in, int n, char* out) {    // base64, with padding
    static const char T[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    int o = 0;
    for (int i = 0; i < n; i += 3) {
      uint32_t v = in[i] << 16 | (i + 1 < n ? in[i + 1] << 8 : 0) | (i + 2 < n ? in[i + 2] : 0);
      out[o++] = T[v >> 18 & 63]; out[o++] = T[v >> 12 & 63];
      out[o++] = i + 1 < n ? T[v >> 6 & 63] : '='; out[o++] = i + 2 < n ? T[v & 63] : '=';
    }
    out[o] = 0;
  }

  // ---- sending ----
  enum : uint8_t { SR_OK, SR_NOTHING, SR_NO_WIFI, SR_NO_NET, SR_REFUSED, SR_KEY };
  char refusal[40];                   // the relay's reason, when it refuses
  int rank[NG], boardN[NG]; bool wasSent[NG], oldRules[NG]; int nSent = 0;   // the last answer
  int value[NG];                      // the scores that went out

  // The text that is signed, and the request. `list` is "id:rules:score,id:rules:score".
  String message(const String& list) { return String("tiltrail-score-v1|") + tag + "|" SYNC_HW "|" FW_NUMBER "|" SYNC_GEOM "|" + list; }
  uint8_t send() {
    if (WiFi.status() != WL_CONNECTED) return SR_NO_WIFI;
    if (!ensureKey()) return SR_KEY;
    String list, arr; nSent = 0;
    for (int g = 0; g < NG; g++) {
      wasSent[g] = oldRules[g] = false; rank[g] = boardN[g] = 0;
      if (!pending(g)) continue;
      value[g] = localBest(g); wasSent[g] = true;
      char one[40];
      snprintf(one, sizeof one, "%s%s:%d:%d", nSent ? "," : "", GAMES[g].id, GAMES[g].rules, value[g]); list += one;
      snprintf(one, sizeof one, "%s[\"%s\",%d,%d]", nSent ? "," : "", GAMES[g].id, GAMES[g].rules, value[g]); arr += one;
      nSent++;
    }
    if (!nSent) return SR_NOTHING;
    uint8_t sig[64]; char sig64[92], pub64[92];
    guardPause(true); bool ok = fw::syncSign(priv, message(list).c_str(), sig); guardPause(false);
    if (!ok) return SR_KEY;
    b64(sig, 64, sig64); b64(pub, 65, pub64);
    String body = String("{\"v\":1,\"tag\":\"") + tag + "\",\"hw\":\"" SYNC_HW "\",\"fw\":\"" FW_NUMBER "\",\"geom\":\"" SYNC_GEOM "\",\"scores\":[" + arr +
                  "],\"pub\":\"" + pub64 + "\",\"sig\":\"" + sig64 + "\"}";
    String out;
    guardPause(true); int code = fw::httpPostText(SYNC_RELAY, body, out); guardPause(false);
    if (code == 200 && out.startsWith("ok")) {
      // the answer: "ok", then one line for each game: "<id> <rank> <entries> <top score> <top tag>" or "<id> old"
      int at = out.indexOf('\n');
      while (at >= 0 && at + 1 < (int)out.length()) {
        int end = out.indexOf('\n', at + 1); if (end < 0) end = out.length();
        String line = out.substring(at + 1, end); at = end;
        int sp = line.indexOf(' '); if (sp < 0) continue;
        String id = line.substring(0, sp), rest = line.substring(sp + 1);
        for (int g = 0; g < NG; g++) if (wasSent[g] && id == GAMES[g].id) {
          if (rest.startsWith("old")) oldRules[g] = true;
          else { int r = 0, n = 0; sscanf(rest.c_str(), "%d %d", &r, &n); rank[g] = r; boardN[g] = n; }
          sent[g] = value[g];                        // the relay has seen this score: do not send it again
        }
      }
      tagDirty = false;
      prefs.begin("sync", false);
      for (int g = 0; g < NG; g++) if (wasSent[g] && sent[g] == value[g]) prefs.putInt(GAMES[g].id, sent[g]);
      prefs.putUChar("tagd", 0);
      prefs.end();
      return SR_OK;
    }
    if (code >= 400 && out.startsWith("err ")) {     // "err <code> <reason>"
      int sp = out.indexOf(' ', 4), end = out.indexOf('\n');
      String why = sp > 0 ? out.substring(sp + 1, end < 0 ? out.length() : end) : String("refused");
      snprintf(refusal, sizeof refusal, "%s", why.c_str());
      return SR_REFUSED;
    }
    return SR_NO_NET;
  }

  // ---- the leaderboard, read from SYNC_BOARDS ----
  const int ROWS = 4;
  struct Row { char tag[4]; int score; };
  Row top[NG][ROWS]; uint8_t entries[NG]; uint8_t myRank[NG]; int myScore[NG];
  // scores.json has one entry on each line:
  //   "chase.g2":[
  //   {"tag":"AJH","score":1840,"dev":"0123456789ab","hw":"G2","fw":"v9.1.0","t":"2026-12-11T10:00:00Z"},
  //   ],
  // Only the boards of this device's rails are kept. Returns the number of boards found.
  int readBoards(const String& text) {
    for (int g = 0; g < NG; g++) entries[g] = myRank[g] = 0;
    int cur = -1, found = 0, at = 0, len = text.length();
    while (at < len) {
      int end = text.indexOf('\n', at); if (end < 0) end = len;
      const char* L = text.c_str() + at; int n = end - at; at = end + 1;
      if (n > 3 && L[0] == '"' && L[n - 1] == '[') {                // a board's first line
        cur = -1;
        for (int g = 0; g < NG; g++) {
          char key[32]; int k = snprintf(key, sizeof key, "\"%s." SYNC_GEOM "\":[", GAMES[g].id);
          if (k == n && !strncmp(L, key, n)) { cur = g; found++; }
        }
      } else if (cur >= 0 && n > 30 && !strncmp(L, "{\"tag\":\"", 8)) {
        const char* sc = (const char*)memmem(L, n, "\"score\":", 8);
        const char* dv = (const char*)memmem(L, n, "\"dev\":\"", 7);
        if (!sc || entries[cur] >= 250) continue;
        int e = entries[cur]++, v = atoi(sc + 8);
        if (e < ROWS) {
          for (int i = 0; i < 3; i++) { char ch = L[8 + i]; top[cur][e].tag[i] = (ch >= 'A' && ch <= 'Z') ? ch : '?'; }
          top[cur][e].tag[3] = 0; top[cur][e].score = v;
        }
        if (dv && dev[0] && dv + 7 + 12 <= L + n && !strncmp(dv + 7, dev, 12)) { myRank[cur] = e + 1; myScore[cur] = v; }
      } else if (n >= 1 && L[0] == ']') cur = -1;
    }
    return found;
  }

  // ---- the Score Sync screen ----
  enum : uint8_t { PH_MENU, PH_SEND, PH_DONE };
  uint8_t phase = PH_MENU; uint32_t doneT0 = 0, autoAfter = 0;
  bool autoMode = false, runAuto = false; int backTo = SCR_MENU;   // autoMode: the main loop asks for a send. runAuto: this visit is that send
  char itemBuf[2][20]; const char* items[4];
  void done(const char* a, const char* b) { oledMsg2(a, b); phase = PH_DONE; doneT0 = millis(); }
  // a game ended with a new best: send it when the menu comes back (the main loop asks this)
  bool autoDue() {
    return on && tag[0] && WiFi.status() == WL_CONNECTED && (int32_t)(millis() - autoAfter) >= 0 && anyPending();
  }
  void startSend() { oledMsg2("SCORE SYNC", "sending your best scores"); strip.clear(); strip.show(); phase = PH_SEND; }
  void enter() {
    runAuto = autoMode; autoMode = false;
    if (runAuto) startSend(); else phase = PH_MENU;
  }
  void leave() { if (runAuto) { runAuto = false; goScreen(backTo); } else { phase = PH_MENU; listReset(); } }
  void report(uint8_t r) {
    // never send in a loop: after a refusal wait an hour, after no answer (or an answer that left something waiting) 15 minutes
    autoAfter = millis() + (r == SR_REFUSED ? 3600000UL : (r == SR_OK && !anyPending()) ? 0UL : 900000UL);
    if (r == SR_OK) {
      int best = -1;                                // the game with the best rank
      for (int g = 0; g < NG; g++) if (wasSent[g] && rank[g] > 0 && (best < 0 || rank[g] < rank[best])) best = g;
      char b[70];
      if (best >= 0 && nSent == 1) snprintf(b, sizeof b, "%s: rank %d of %d", GAMES[best].title, rank[best], boardN[best]);
      else if (best >= 0)          snprintf(b, sizeof b, "%d scores. %s: rank %d of %d", nSent, GAMES[best].title, rank[best], boardN[best]);
      else if (nSent == 1)         snprintf(b, sizeof b, "not in the top 20 yet");
      else                         snprintf(b, sizeof b, "%d scores. none in the top 20 yet", nSent);
      cue(CUE_SUCCESS, 990, 150);
      done("SCORES SENT", b);
    }
    else if (r == SR_NOTHING) done("NOTHING NEW", "your best scores are already sent");
    else if (r == SR_NO_WIFI) done("NO WIFI", "run WiFi Setup first");
    else if (r == SR_REFUSED) { cue(CUE_ERROR, 200, 200); done("NOT ACCEPTED", refusal); }
    else if (r == SR_KEY)     done("SYNC ERROR", "could not sign the scores");
    else if (runAuto)        leave();               // no answer after a game: say nothing, try again later
    else                     done("NOT SENT", "no answer. try again later");
  }
  void tick(uint32_t now) {
    if (phase == PH_SEND) { if (!sfx::busy()) report(send()); return; }
    if (phase == PH_DONE) { if (now - doneT0 >= 3500) leave(); return; }
    snprintf(itemBuf[0], sizeof itemBuf[0], "Sync: %s", on ? "On" : "Off");
    snprintf(itemBuf[1], sizeof itemBuf[1], "Tag: %s", tag[0] ? tag : "(none)");
    items[0] = itemBuf[0]; items[1] = itemBuf[1]; items[2] = "Send Now"; items[3] = "< Back";   // v9.2.0: Leaderboard is on the main menu
    int pick = listMenu(now, "SCORE SYNC", items, 4);
    if (pick == 0) {
      if (on) { on = false; saveState(); }
      else if (!tag[0]) { wantOn = true; tagEntry = true; goScreen(SCR_NAMETYPE); }   // a tag first
      else if (ensureKey()) { on = true; saveState(); }
      else done("SYNC ERROR", "could not make this device's key");
    }
    else if (pick == 1) { wantOn = false; tagEntry = true; goScreen(SCR_NAMETYPE); }
    else if (pick == 2) {
      if (!on) done("SYNC IS OFF", "turn it on first");
      else if (WiFi.status() != WL_CONNECTED) done("NO WIFI", "run WiFi Setup first");
      else if (!anyPending()) done("NOTHING NEW", "your best scores are already sent");
      else startSend();
    }
    else if (pick == 3) goScreen(SCR_ONLINE);
  }

  // ---- the Leaderboard screen: roll to change the game, lift the ball to leave ----
  namespace board {
    bool loaded = false, failed = false, shown = false; int game = -1, drawn = -2; uint32_t failT0 = 0, lastFrame = 0;
    void enter() { loaded = failed = shown = false; game = -1; drawn = -2; lastFrame = 0; }
    void draw(int g) {
      char line[26], sc[14];
      oled.clearBuffer();
      oled.setFont(u8g2_font_6x10_tr); oCenter(GAMES[g].title, 9);
      oled.drawHLine(0, 11, 128);
      int n = entries[g] < ROWS ? entries[g] : ROWS;
      if (!n) oCenter("no scores yet", 34);
      for (int i = 0; i < n; i++) {
        bool mineBelow = i == ROWS - 1 && myRank[g] > ROWS;        // this device is further down: show it in the last row
        int r = mineBelow ? myRank[g] : i + 1;
        fmtScore(sc, sizeof sc, g, mineBelow ? myScore[g] : top[g][i].score);
        snprintf(line, sizeof line, "%c%2d %s %12s", r == myRank[g] ? '>' : ' ', r, mineBelow ? tag : top[g][i].tag, sc);
        oled.drawStr(4, 22 + 10 * i, line);
      }
      oled.setFont(u8g2_font_5x7_tr); oCenter("roll: games   lift: leave", 63);
      oled.sendBuffer();
    }
    void tick(uint32_t now) {
      if (failed) { if (now - failT0 >= 3500) goScreen(SCR_MENU); return; }
      if (!shown) {                                  // show "loading" before the download holds the loop
        shown = true;
        if (WiFi.status() != WL_CONNECTED) { oledMsg2("NO WIFI", "run WiFi Setup first"); failed = true; failT0 = now; return; }
        oledMsg2("LEADERBOARD", "loading the scores");
        return;
      }
      if (!loaded) {
        if (sfx::busy()) return;
        String text;
        guardPause(true); int code = fw::httpGetText(SYNC_BOARDS, text, 60000); guardPause(false);
        if (code != 200 || text.indexOf("\"boards\"") < 0) { oledMsg2("NOT LOADED", "no answer. try again later"); failed = true; failT0 = millis(); return; }
        readBoards(text);
        loaded = true;
      }
      int g = present ? hoverWithHyst(game, (float)NUM_LEDS / NG, NG) : game;
      if (g < 0) g = 0;
      game = g;
      if (game != drawn) { if (drawn >= 0) cue(CUE_HOVER, 1568, 10); drawn = game; draw(game); }
      if (now - lastFrame >= 25) {
        lastFrame = now; strip.clear();
        for (int i = 0; i < NG; i++) {
          int a, b; menuSegment(i, NG, a, b); if (i < NG - 1) b--;
          fillLeds(a, b, strip.gamma32(i == game ? 0x00C8C8 : entries[i] ? 0x004878 : 0x3A3A3A));   // this game, a board with scores, an empty board
        }
        ballGlow(0xFFFFFF, 1.2f);
        strip.show();
      }
    }
  }
}

// ============================================================================
// TYPING A NAME OR A TAG (v9.2.0: lists of at most 6 items, with the menus' own timing)
// ============================================================================
// Two list menus: pick a group of up to 5 letters, then the letter. The groups are on two
// pages ("More"), so no list has more than 6 items:
//   name:  ABCDE · FGHIJ · KLMNO · PQRST · More · DONE     UVWXY · Z0123 · 45678 · 9 - space · DELETE · < Back
//   tag:   ABCDE · FGHIJ · KLMNO · PQRST · More · DONE     UVWXY · Z · DELETE · < Back
// Before v9.2.0 the lists had up to 8 items and picked after 1.0 s, and the letters list
// carried on the dwell of the group just picked. Andy found it "wildly difficult": it
// picked a group, and then that group's first letter, before he could move the ball away.
// Now every list starts fresh (listReset: the pause on entry, then the full MENU_DWELL_MS).
namespace nameEntry {
  const char* const NAME_P1[6] = {"ABCDE", "FGHIJ", "KLMNO", "PQRST", "More", "DONE"};
  const char* const NAME_P2[6] = {"UVWXY", "Z0123", "45678", "9 - space", "DELETE", "< Back"};
  const char* const TAG_P1[6]  = {"ABCDE", "FGHIJ", "KLMNO", "PQRST", "More", "DONE"};
  const char* const TAG_P2[4]  = {"UVWXY", "Z", "DELETE", "< Back"};
  char buf[16]; int len; uint8_t page; const char* grp; bool forTag = false;   // grp: the letters of the open group, or nullptr
  char itemBuf[6][8]; const char* itemPtr[6]; char title[26];
  const char* groupChars(const char* item) { return !strcmp(item, "9 - space") ? "9- " : item; }
  void enter() { buf[0] = 0; len = 0; page = 0; grp = nullptr; forTag = scoresync::tagEntry; scoresync::tagEntry = false; }
  void add(char c) { if (len < (forTag ? 3 : 15)) { buf[len++] = c; buf[len] = 0; } }
  void tick(uint32_t now) {
    snprintf(title, sizeof title, forTag ? "tag: %s_" : "name: %s_", buf);
    if (!grp) {
      const char* const* items = page ? (forTag ? TAG_P2 : NAME_P2) : (forTag ? TAG_P1 : NAME_P1);
      int pick = listMenu(now, title, items, page ? (forTag ? 4 : 6) : 6);
      if (pick < 0) return;
      const char* w = items[pick];
      if (!strcmp(w, "DONE")) {
        if (forTag) { if (len == 3) scoresync::setTag(buf); else scoresync::wantOn = false; goScreen(SCR_SYNC); return; }
        if (len) { strncpy(cfg.name, buf, sizeof(cfg.name) - 1); cfg.name[15] = 0; cfgSave(); }
        goScreen(SCR_DEVICE);
      }
      else if (!strcmp(w, "More")) { page = 1; listReset(); }
      else if (!strcmp(w, "< Back")) { page = 0; listReset(); }
      else if (!strcmp(w, "DELETE")) { if (len) buf[--len] = 0; listReset(); }
      else {
        const char* cs = groupChars(w);
        int n = strlen(cs);
        if (n == 1) { add(cs[0]); page = 0; listReset(); return; }               // a group of one letter (Z)
        for (int i = 0; i < n; i++) {
          if (cs[i] == ' ') strcpy(itemBuf[i], "space"); else { itemBuf[i][0] = cs[i]; itemBuf[i][1] = 0; }
          itemPtr[i] = itemBuf[i];
        }
        strcpy(itemBuf[n], "< back"); itemPtr[n] = itemBuf[n];
        grp = cs; listReset();
      }
    } else {
      int n = strlen(grp);
      int pick = listMenu(now, title, itemPtr, n + 1);
      if (pick >= 0) { if (pick < n) add(grp[pick]); grp = nullptr; page = 0; listReset(); }
    }
  }
}

// ---- update screen state ----
namespace upd {
  int phase; UpdInfo info; uint32_t doneT0;
  void done(const char* a, const char* b) { oledMsg2(a, b); phase = 9; doneT0 = millis(); }
  void enter() {
    phase = 0;
    if (WiFi.status() != WL_CONNECTED) { done("NO WIFI", "run WiFi Setup first"); return; }
    oledMsg2("CHECKING...", "GitHub: latest release");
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
    phase = 1; listReset();
  }
  void tick(uint32_t now) {
    if (phase == 9) { if (now - doneT0 >= 3500) goScreen(SCR_ONLINE); return; }
    if (phase == 0 && !sfx::busy()) { check(); return; }
    if (phase == 1) {
      char title[40]; snprintf(title, sizeof title, "found %s - install?", info.version.c_str());
      static const char* opts[] = {"Install", "Cancel"};
      int pick = listMenu(now, title, opts, 2);
      if (pick == 0) {
        int pct = batt::pctShown();
        if (!usbPresent() && pct >= 0 && pct < UPDATE_MIN_PCT) { done("PLUG IN USB", "the battery is too low to update"); return; }
        phase = 2; oledMsg2("UPDATING", "do not power off");
        strip.clear(); strip.show();
        char url[200]; snprintf(url, sizeof url, GH_FILE_FMT, info.version.c_str(), info.file.c_str());
        guardPause(true); const char* err = fw::fwInstall(url, info, fw::updProgress); guardPause(false);
        if (err) { cue(CUE_ERROR, 200, 200); done("UPDATE FAILED", err); return; }
        oledMsg2("UPDATED", "restarting"); cue(CUE_SUCCESS, 990, 150); delay(1200);
        power::busOff();
        ESP.restart();
      }
      else if (pick == 1) goScreen(SCR_ONLINE);
    }
  }
}

// ============================================================================
// IMU + SLEEP (v7.5.0) - wake on motion
// ============================================================================
// ============================================================================
// WIFI STATUS (v9.0.1) - Settings > Online > WiFi Status
// ============================================================================
// Shows the saved network, whether the device is connected to it and how strong the
// signal is, the device's address, and whether the internet answers. The internet check
// is fw::netReachable(): it runs when the screen opens and every NET_RECHECK_MS after,
// and the main loop waits while it runs (a few seconds at most), like Check Update.
// The strips show the signal as a bar: green when the internet answers, amber when only
// the WiFi is there, a short red bar when the device is not connected.
// Lift the ball to leave, as on About.
namespace netstat {
  const uint32_t NET_RECHECK_MS = 20000;
  int8_t net = -1;                    // -1 not checked yet, 0 no answer, 1 the internet answers
  bool shown = false;                 // the screen has been drawn once since it opened
  uint32_t lastDraw = 0, lastCheck = 0, lastFrame = 0, t0 = 0;

  const char* signalWord(int rssi) { return rssi >= -60 ? "strong" : rssi >= -72 ? "good" : rssi >= -82 ? "weak" : "poor"; }
  // why the saved network isn't connected, as far as the ESP32 can tell
  const char* problem() {
    int s = WiFi.status();
    if (s == WL_NO_SSID_AVAIL) return "network not found";
    if (s == WL_CONNECT_FAILED || s == WL_CONNECTION_LOST) return "wrong password?";
    return millis() - t0 < 12000 ? "connecting..." : "not connected";
  }
  void draw(uint32_t now) {
    bool up = WiFi.status() == WL_CONNECTED;
    char name[24], l2[30], l3[30], l4[30];
    if (!cfg.ssid[0]) snprintf(name, sizeof name, "no network saved");
    else {                                           // the font holds plain ASCII only; a long name is cut
      size_t n = strlen(cfg.ssid); if (n > 21) n = 21;
      for (size_t i = 0; i < n; i++) { char ch = cfg.ssid[i]; name[i] = (ch >= 32 && ch < 127) ? ch : '?'; }
      name[n] = 0;
      if (strlen(cfg.ssid) > 21) { name[19] = '.'; name[20] = '.'; }
    }
    if (up) snprintf(l2, sizeof l2, "signal: %s (%d)", signalWord(WiFi.RSSI()), (int)WiFi.RSSI());
    else    snprintf(l2, sizeof l2, "%s", cfg.ssid[0] ? problem() : "use WiFi Setup");
    if (!up)          snprintf(l3, sizeof l3, "internet: no");
    else if (net < 0) snprintf(l3, sizeof l3, "internet: checking");
    else              snprintf(l3, sizeof l3, "%s", net ? "internet: yes" : "internet: no");
    if (up && ((now - t0) / 3000) % 2 == 0) snprintf(l4, sizeof l4, "%s", WiFi.localIP().toString().c_str());
    else snprintf(l4, sizeof l4, "lift the ball to leave");
    oled.clearBuffer();
    oled.setFont(u8g2_font_7x13B_tr); oCenter("WIFI STATUS", 12);
    oled.setFont(u8g2_font_6x10_tr);
    oCenter(name, 26); oCenter(l2, 38); oCenter(l3, 50);
    oled.setFont(u8g2_font_5x7_tr); oCenter(l4, 62);
    oled.sendBuffer();
  }
  void enter() { net = -1; shown = false; lastDraw = lastCheck = lastFrame = 0; t0 = millis(); }
  void tick(uint32_t now) {
    bool up = WiFi.status() == WL_CONNECTED;
    if (present) absentHoldUntil = 0;
    if (!shown) { draw(now); shown = true; lastDraw = now; return; }      // show the screen before the first check
    if (up && !sfx::busy() && (net < 0 || now - lastCheck >= NET_RECHECK_MS)) {
      guardPause(true);
      net = fw::netReachable() ? 1 : 0;
      guardPause(false);
      now = millis(); lastCheck = now; lastDraw = 0;
    }
    if (!up) net = -1;
    if (now - lastDraw >= 500) { lastDraw = now; draw(now); }
    if (now - lastFrame >= 25) {
      lastFrame = now; strip.clear();
      if (up) {
        float v = ((float)WiFi.RSSI() + 90.0f) / 50.0f;                    // -90 dBm: nothing, -40 dBm: the whole strip
        int n = (int)(NUM_LEDS * (v < 0.05f ? 0.05f : v > 1.0f ? 1.0f : v) + 0.5f);
        fillLeds(0, n - 1, strip.gamma32(net == 1 ? 0x00B43C : 0xC88200));
      } else fillLeds(0, 1, strip.gamma32(0xB40000));
      ballGlow(0xFFFFFF, 1.6f);
      strip.show();
    }
  }
}

namespace imu {
  uint8_t addr = 0; bool isLsm = false;
  bool wr(uint8_t reg, uint8_t val) {
    Wire.beginTransmission(addr); Wire.write(reg); Wire.write(val);
    return Wire.endTransmission() == 0;
  }
  int rd(uint8_t reg) {
    Wire.beginTransmission(addr); Wire.write(reg);
    if (Wire.endTransmission(false) != 0) return -1;
    if (Wire.requestFrom((int)addr, 1) != 1) return -1;
    return Wire.read();
  }
  int whoAt(uint8_t a, uint8_t reg) { uint8_t keep = addr; addr = a; int w = rd(reg); addr = keep; return w; }

  // Prefer the 4503's LSM6DS3TR-C (the PCB's part: 0x6A, WHO_AM_I 0x6A at 0x0F), else the
  // GY-521's MPU-6050 (0x68, WHO_AM_I 0x68 at 0x75). Either drives IO8.
  void begin() {
    const uint8_t lsmA[] = {0x6A, 0x6B}, mpuA[] = {0x68, 0x69};
    for (uint8_t a : lsmA) if (!addr && whoAt(a, 0x0F) == 0x6A) { addr = a; isLsm = true; }
    for (uint8_t a : mpuA) if (!addr && whoAt(a, 0x75) == 0x68) { addr = a; isLsm = false; }
    if (!addr) { Serial.println("IMU: none found - auto-sleep is off (nothing could wake it)"); return; }
    if (isLsm) {
      rd(0x1B);                         // WAKE_UP_SRC: clear a latched wake-up
      wr(0x5E, 0x00);                   // MD1_CFG: nothing routed to INT1 while awake
      wr(0x12, 0x44);                   // CTRL3_C: block data update, auto-increment
      wr(0x15, 0x00);                   // CTRL6_C: high-performance accelerometer
      wr(0x10, 0x40);                   // CTRL1_XL: 104 Hz, +/-2 g
    } else {
      wr(0x6B, 0x00);                   // PWR_MGMT_1: awake, cycle mode off
      wr(0x6C, 0x00);                   // PWR_MGMT_2: every axis on
      wr(0x38, 0x00);                   // INT_ENABLE: nothing while awake
      rd(0x3A);                         // INT_STATUS: clear the latched wake
      wr(0x1C, 0x00);                   // ACCEL_CONFIG: +/-2 g, no high-pass
    }
    Serial.printf("IMU: %s at 0x%02X\n", isLsm ? "LSM6DS3TR-C (Adafruit 4503)" : "MPU-6050 (GY-521)", addr);
  }

  // Arm the motion interrupt and drop to low power, ready for deep sleep. IO8 goes HIGH on
  // motion and stays there (latched) until the next begin() reads it clear.
  void armWake() {
    if (!addr) return;
    if (isLsm) {
      wr(0x10, 0x20);                   // CTRL1_XL: 26 Hz, +/-2 g
      wr(0x11, 0x00);                   // CTRL2_G: gyro off
      wr(0x15, 0x10);                   // CTRL6_C: XL_HM_MODE - low-power accelerometer
      wr(0x5B, 0x02);                   // WAKE_UP_THS: 2 x 31 mg, about 62 mg
      wr(0x5C, 0x00);                   // WAKE_UP_DUR: one sample
      wr(0x58, 0x81);                   // TAP_CFG: interrupts on, latched (LIR)
      wr(0x5E, 0x20);                   // MD1_CFG: wake-up -> INT1
    } else {
      wr(0x6B, 0x00);                   // awake while configuring
      wr(0x1C, 0x01);                   // ACCEL_CONFIG: +/-2 g, 5 Hz high-pass for motion detection
      wr(0x1F, 20);                     // MOT_THR: about 40 mg
      wr(0x20, 1);                      // MOT_DUR: one sample
      wr(0x37, 0x20);                   // INT_PIN_CFG: active high, push-pull, latched until read
      wr(0x38, 0x40);                   // INT_ENABLE: motion
      delay(50);                        // let the high-pass filter settle
      wr(0x6C, 0x47);                   // PWR_MGMT_2: wake 5 times a second, gyros in standby
      wr(0x6B, 0x28);                   // PWR_MGMT_1: CYCLE, temperature sensor off
    }
    // Clear anything latched while arming. IO8 must be LOW going into sleep, or the chip
    // wakes at once; if the device is still being moved after a second, that's correct anyway.
    for (int k = 0; k < 4; k++) {
      delay(250);
      rd(isLsm ? 0x1B : 0x3A);          // reading the source register releases the latch
      if (digitalRead(IMU_INT) == LOW) break;
    }
  }

  // Off until the next begin(): about 0.15 mA less in sleep.
  void powerDown() {
    if (!addr) return;
    if (isLsm) { wr(0x10, 0x00); wr(0x11, 0x00); }    // CTRL1_XL, CTRL2_G: accelerometer and gyro off
    else wr(0x6B, 0x40);                              // PWR_MGMT_1: SLEEP
  }

  // v8.0.0: the three accelerometer axes while awake, about 16,384 counts per g on either
  // part. The charge screen uses it to notice the device being picked up.
  bool readAccel(int16_t a[3]) {
    if (!addr) return false;
    uint8_t raw[6];
    Wire.beginTransmission(addr); Wire.write(isLsm ? 0x28 : 0x3B);     // OUTX_L_XL / ACCEL_XOUT_H
    if (Wire.endTransmission(false) != 0) return false;
    if (Wire.requestFrom((int)addr, 6) != 6) return false;
    for (int i = 0; i < 6; i++) raw[i] = (uint8_t)Wire.read();
    for (int k = 0; k < 3; k++)                                         // LSM: low byte first; MPU: high byte first
      a[k] = isLsm ? (int16_t)(raw[2 * k] | (raw[2 * k + 1] << 8)) : (int16_t)((raw[2 * k] << 8) | raw[2 * k + 1]);
    return true;
  }
}

// small status marks for the top corners: USB power at the right, low battery at the left
void drawBadges() {
  if (usbPresent()) {                      // a plug
    oled.drawBox(120, 2, 5, 5); oled.drawVLine(121, 0, 2); oled.drawVLine(123, 0, 2); oled.drawVLine(122, 7, 2);
  }
  if (lowBatt) {                           // an empty battery
    oled.drawFrame(0, 1, 11, 6); oled.drawVLine(11, 3, 2); oled.drawVLine(2, 3, 2);
  }
}

namespace sleepmgr {
  const uint32_t IDLE_MS = 5UL * 60UL * 1000UL;     // 5 minutes without the ball moving
  const uint32_t BUMP_MS = 30000;                   // woken by a movement and still no ball: perhaps it's in a bag
  uint32_t idleLimit = IDLE_MS;
  RTC_DATA_ATTR bool bumpWake = false;              // (kept through sleep) a movement woke it, and no ball was placed since
  uint32_t lastAct = 0; float lastP = -99.0f; bool lastPresent = false;

  // setup() calls this after a movement woke the device. True when it should say hello:
  // only the first time, or it would chime at every bump of a car ride.
  bool wokenByMotion() {
    bool hello = !bumpWake;
    bumpWake = true; idleLimit = BUMP_MS;
    return hello;
  }

  void touch(uint32_t now) { lastAct = now; }

  // motionWake: the IMU wakes it. Otherwise (battery empty) only USB power returning does.
  void sleepNow(const char* why, bool motionWake) {
    if (motionWake && !imu::addr) {        // nothing could wake it but the reset button
      note::show("CAN'T SLEEP", "no IMU found to wake it", 1500, SCR_MENU);
      Serial.println("Sleep refused: no IMU answered at boot (check the I2C scan)");
      return;
    }
    guardPause(true);                      // v7.5.2: the next wake is a fresh boot
    oled.setContrast(OLED_CONTRAST);
    oledMsg2("SLEEPING", why);
    if (motionWake) cue(CUE_SLEEP);        // v9.0.0 (speaker builds)
    delay(1200);
    power::busOff();                       // LEDs dark, amp off, then the 5 V bus off
    digitalWrite(SENSE_EN, HIGH);          // rail sensor off (R37 keeps it off in sleep)
    oled.setPowerSave(1);
    WiFi.disconnect(true); WiFi.mode(WIFI_OFF);
    if (motionWake) {
      imu::armWake();
      esp_sleep_enable_ext0_wakeup((gpio_num_t)IMU_INT, 1);
    } else imu::powerDown();
    // USB power wakes it. With USB plugged in already that would wake it at once, so a normal
    // sleep leaves it out. An empty battery never does: USB is then the only way back.
    if (!motionWake || !usbPresent())
      esp_sleep_enable_ext1_wakeup(1ULL << PGOOD_PIN, ESP_EXT1_WAKEUP_ANY_LOW);
    Serial.println(motionWake ? "Deep sleep - move the device to wake it" : "Deep sleep - plug in USB to wake it");
    Serial.flush(); delay(50);
    esp_deep_sleep_start();
  }

  void service(uint32_t now) {
    bool moved = present && (lastP < -50.0f || fabsf(ballP - lastP) > 1.0f);
    if (moved || present != lastPresent || lastAct == 0) { lastAct = now; if (present) lastP = ballP; }
    lastPresent = present;
    if (present) { idleLimit = IDLE_MS; bumpWake = false; }
    if (sleepRequest) { sleepRequest = false; sleepNow("tilt or lift to wake", true); }
    // v8.0.0 (tally #1): idle on USB power shows the charge screen instead of sleeping
    if (scr != SCR_WIFI && scr != SCR_UPDATE && scr != SCR_CHARGE && now - lastAct >= idleLimit) {
      if (usbPresent()) goScreen(SCR_CHARGE);
      else if (imu::addr) sleepNow("idle - tilt to wake", true);
    }
    // battery empty: under 3.00 V for 10 s and not on USB - protect the cell
    if (batt::emptyT0 && now - batt::emptyT0 >= 10000 && digitalRead(PGOOD_PIN) == HIGH)
      sleepNow("battery empty - charge me", false);
  }
}

// ============================================================================
// CHARGE SCREEN (v8.0.0, tally #1; v9.0.0: sooner, and animated) — on USB power, no ball
// ============================================================================
// v9.0.0: whenever the device is on USB power with a battery fitted and no ball on the
// rails, the main menu gives way to this screen after 1.5 s (it used to take 5 idle
// minutes). A ball on the rails always brings the normal OS straight back.
//   - LIVE, the first LIVE_MS (3 minutes): the OLED shows CHARGING with a battery that
//     fills, and the strips show the level as a soft gauge with a light running up it.
//   - REST, after that: the 5 V bus and the LEDs go off, so the charger can finish and
//     a charging rig does not light a dark room all night. The OLED dims and its picture
//     drifts slowly. Picking the device up (IMU) starts the 3 minutes again.
//   - The ESP32 stays awake, because the OLED can't be driven from deep sleep; the board
//     runs from USB here.
//   - USB unplugged: back to the menu during LIVE (somebody is here), the normal sleep
//     from REST.
//   - The level shown while charging has the charge current's lift taken off, and stops at
//     99 % until the charger says it has finished (batt::pctShown).
//   - CHG blinking about twice a second is the charger's fault signal: it is shown.
//   - 30 minutes after the charge finishes the device sleeps with the screen off.
namespace chargeui {
  const uint32_t FULL_SHOW_MS = 30UL * 60UL * 1000UL;
  const uint32_t LIVE_MS = 3UL * 60UL * 1000UL;
  const int16_t MOTION_LSB = 1300;         // about 80 mg on either IMU at +/-2 g
  uint32_t enterT, liveT0, lastDraw, lastStrip, fullT0, lastImu, edgeT0; uint8_t edges;
  bool lastChg, fault, haveBase, live; int16_t base[3];

  void goLive(uint32_t now) {
    live = true; liveT0 = now; lastDraw = 0; lastStrip = 0;
    oled.setContrast(OLED_CONTRAST);
    power::busOnNow();
  }
  void goRest() {
    live = false; lastDraw = 0; haveBase = false; lastImu = millis();
    silence();
    power::busOff();
    oled.setContrast(40);
  }
  void enter() {
    enterT = millis(); fullT0 = 0; lastImu = enterT; edgeT0 = enterT; edges = 0;
    lastChg = chargingNow(); fault = false; haveBase = false;
    // after 5 idle minutes nobody is watching: straight to the dim screen
    if (enterT - sleepmgr::lastAct >= sleepmgr::IDLE_MS) goRest(); else goLive(enterT);
  }
  void wake() {
    oled.setContrast(OLED_CONTRAST);
    power::busOnNow();
    sleepmgr::touch(millis());
    goScreen(SCR_MENU);
  }
  int shownPct(int pct, bool chg) { return chg ? ((pct + 2) / 5 * 5 > 99 ? 99 : (pct + 2) / 5 * 5) : pct; }
  void draw(uint32_t now) {
    bool chg = chargingNow();
    int pct = batt::pctShown();
    int dx = live ? 0 : (int)lroundf(6.0f * sinf(now / 47000.0f)), dy = live ? 0 : (int)lroundf(3.0f * sinf(now / 31000.0f));
    oled.clearBuffer();
    oled.setFont(u8g2_font_ncenB10_tr);
    const char* head = fault ? "CHARGER FAULT" : pct < 0 ? "USB POWER" : chg ? "CHARGING" : "CHARGED";
    if (oled.getStrWidth(head) > 114) oled.setFont(u8g2_font_7x13B_tr);
    oled.drawStr((128 - oled.getStrWidth(head)) / 2 + dx, 14 + dy, head);
    int bx = 36 + dx, by = (live ? 19 : 22) + dy;      // the battery: 52 x 20 with a nub
    oled.drawFrame(bx, by, 52, 20); oled.drawBox(bx + 52, by + 6, 3, 8);
    if (pct >= 0) {
      int w = 48 * pct / 100;
      if (w > 0) oled.drawBox(bx + 2, by + 2, w, 16);
      if (chg && live) {                                // stripes march through the empty part, toward full
        int ph = (int)((now / 90) % 8);
        for (int x = w; x < 48; x++) if (((x - ph) % 8 + 8) % 8 < 3) oled.drawVLine(bx + 2 + x, by + 5, 10);
      } else if (chg && ((now / 1000) & 1) && w < 44) oled.drawBox(bx + 2 + w, by + 2, 4, 16);   // REST: a slow blink
    }
    oled.setFont(u8g2_font_6x10_tr);
    char b[26];
    if (fault) snprintf(b, sizeof b, "unplug USB to clear");
    else if (pct < 0) snprintf(b, sizeof b, "no battery found");
    else if (chg) snprintf(b, sizeof b, "about %d%%", shownPct(pct, true));
    else if (pct >= 95) snprintf(b, sizeof b, "full");
    else snprintf(b, sizeof b, "%d%%", pct);
    oled.drawStr((128 - oled.getStrWidth(b)) / 2 + dx, (live ? 50 : 52) + dy, b);
    if (live) { oled.setFont(u8g2_font_5x7_tr); oCenter("place the ball to play", 62); }
    oled.sendBuffer();
  }
  // the strips as a gauge: lit up to the level, with a light running up it while charging
  void drawStrip(uint32_t now) {
    strip.clear();
    int pct = batt::pctShown();
    if (pct >= 0 && !fault) {
      bool chg = chargingNow();
      float top = shownPct(pct, chg) * (NUM_LEDS - 1) / 100.0f;
      uint32_t col = pct < 20 ? 0xFF2000 : pct < 50 ? 0xFFA000 : 0x00FF40;
      float breathe = 0.5f + 0.5f * sinf(now * 0.0021f);
      for (int i = 0; i <= (int)top; i++) strip.setPixelColor(i, strip.gamma32(dimColor(col, 0.30f)));
      glowAt(top, dimColor(col, 0.55f + 0.45f * breathe), 1.6f);                    // the level itself breathes
      if (chg) {
        float run = fmodf(now / 2400.0f, 1.0f) * (top + 3.0f) - 1.5f;
        if (run < top - 0.5f) glowAt(run, 0xFFFFFF, 1.4f);
      }
    } else if (fault) {
      if ((now / 400) & 1) fillLeds(0, 2, strip.Color(120, 0, 0));
    }
    strip.show();
  }
  void tick(uint32_t now) {
    if (!usbPresent()) {                    // unplugged
      cue(CUE_UNPLUG);
      if (!live && imu::addr) sleepmgr::sleepNow("idle - tilt to wake", true);   // nobody about: the normal sleep
      wake(); return;                       // somebody is here (or it can't sleep): back to the menu
    }
    if (sleepmgr::lastAct > enterT + 300) { wake(); return; }     // the ball was placed or moved
    if (live && now - liveT0 >= LIVE_MS) goRest();
    if (!live && imu::addr && now - lastImu >= 200) {             // picked up? show the level again
      lastImu = now;
      int16_t a[3];
      if (imu::readAccel(a)) {
        if (!haveBase) { if (now - enterT >= 1500) { memcpy(base, a, sizeof base); haveBase = true; } }
        else {
          bool moved = false;
          for (int k = 0; k < 3; k++) if (abs(a[k] - base[k]) > MOTION_LSB) moved = true;
          if (moved) { goLive(now); return; }
          for (int k = 0; k < 3; k++) base[k] += (a[k] - base[k]) / 8;    // follow slow drift
        }
      }
    }
    bool chg = chargingNow();
    if (chg != lastChg) {
      if (lastChg && !chg && !fault && now - edgeT0 > 1000 && edges == 0) cue(CUE_SUCCESS);   // the charge has finished
      lastChg = chg; edges++;
    }
    if (now - edgeT0 >= 3000) { if (edges >= 4) fault = true; edges = 0; edgeT0 = now; }
    if (chg || fault) fullT0 = 0;
    else if (!fullT0) fullT0 = now;
    else if (now - fullT0 >= FULL_SHOW_MS && imu::addr) sleepmgr::sleepNow("charged - tilt to wake", true);
    if (now - lastDraw >= (live ? 180u : 1000u) || !lastDraw) { lastDraw = now; draw(now); }
    if (live && now - lastStrip >= 30) { lastStrip = now; drawStrip(now); }
  }
}

// ============================================================================
// ATTRACT MODE (v8.0.0, tally #12) — the main menu with no ball on the rails
// ============================================================================
// Short scenes on the OLED, in random order, each ending on a line that asks for the
// ball; on the strip a dim "ghost ball" rolls about with a fading rainbow trail. Silent.
// It ends the moment a ball touches the rails. The idle timer is untouched: after
// 5 minutes the device sleeps (or shows the charge screen) exactly as before.
// The ghost lights a handful of pixels, where the old no-ball menu lit all 86.
namespace attract {
  const int NSCENE = 5;
  const float SCENE_S[NSCENE] = {5.6f, 5.2f, 5.6f, 5.2f, 6.0f};
  const char* const LINE[NSCENE] = {"put me on the rails!", "ready to roll?", "tilt to play", "roll with me", "drop the ball in!"};
  bool on = false; int scene = -1;
  uint32_t sceneT0, lastOled, lastStrip, nextTilt, nextSpark, sparkT0;
  float gp, gv, ga, sparkP, trail[NUM_LEDS];

  void line(const char* s, int y) { oled.setFont(u8g2_font_6x10_tr); oCenter(s, y); }

  void sceneDrop(float t) {               // a ball drops onto the rail, bounces, and rolls as the beam tips
    float s = t < 2.2f ? 0 : 0.12f * sinf((t - 2.2f) * 1.9f);
    float X = t < 2.2f ? 0 : 36.0f * sinf((t - 2.2f) * 1.9f - 1.0f) * fminf((t - 2.2f) / 0.8f, 1.0f);
    oled.drawLine(14, (int)(44 - 50 * s), 114, (int)(44 + 50 * s));
    oled.drawLine(14, (int)(45 - 50 * s), 114, (int)(45 + 50 * s));
    float by = 44 + s * X - 8;             // resting on the beam
    int rx = 7, ry = 7;
    if (t < 0.55f) by = -9 + (by + 9) * (t / 0.55f) * (t / 0.55f);
    else if (t < 0.66f) { rx = 8; ry = 5; by += 2; }                 // squash
    else if (t < 1.06f) by -= 10 * sinf(3.1416f * (t - 0.66f) / 0.40f);
    else if (t < 1.30f) by -= 3 * sinf(3.1416f * (t - 1.06f) / 0.24f);
    oled.drawFilledEllipse(64 + (int)X, (int)by, rx, ry);
    if (t > 1.4f) line(LINE[0], 62);
  }
  void scenePeek(float t) {               // the ball pops up from its pocket and looks around
    oled.drawHLine(0, 55, 48); oled.drawHLine(80, 55, 48); oled.drawVLine(48, 55, 9); oled.drawVLine(80, 55, 9);
    float rise = t < 0.8f ? 1 - (1 - t / 0.8f) * (1 - t / 0.8f) : 1;
    if (t > 4.4f) rise = fmaxf(0, 1 - (t - 4.4f) / 0.5f);
    float by = 76 - 40 * rise;
    if (t > 2.8f && t < 3.2f) by -= 7 * sinf(3.1416f * (t - 2.8f) / 0.4f);
    if (t > 3.3f && t < 3.7f) by -= 7 * sinf(3.1416f * (t - 3.3f) / 0.4f);
    int ex = (t > 1.0f && t < 1.8f) ? -3 : (t > 1.8f && t < 2.6f) ? 3 : 0;
    oled.drawDisc(64, (int)by, 11);
    oled.setDrawColor(0);
    oled.drawBox(64 - 6 + ex, (int)by - 4, 3, 3); oled.drawBox(64 + 3 + ex, (int)by - 4, 3, 3);   // eyes
    oled.drawHLine(64 - 3 + ex, (int)by + 4, 7);                                                 // a small smile
    oled.drawBox(49, 56, 31, 8);            // the part of the ball still inside the pocket is hidden
    oled.setDrawColor(1);
    if (t > 0.9f) line(LINE[1], 11);
  }
  void sceneTilt(float t) {               // a see-saw: tip it and the ball follows
    float a = 0.17f * sinf(t * 1.8f);
    float X = 40.0f * sinf(t * 1.8f - 0.9f);
    int dy = (int)(50 * a);
    oled.drawLine(14, 42 - dy, 114, 42 + dy); oled.drawLine(14, 43 - dy, 114, 43 + dy);
    oled.drawTriangle(64, 45, 56, 58, 72, 58);
    oled.drawDisc(64 + (int)X, (int)(42 + a * X - 7), 6);
    int ax = a > 0 ? 8 : 120, ay = 36;      // an arrow at the end that is going down
    oled.drawVLine(ax, ay - 12, 9); oled.drawLine(ax, ay - 3, ax - 3, ay - 6); oled.drawLine(ax, ay - 3, ax + 3, ay - 6);
    line(LINE[2], 11);
  }
  void sceneRun(float t) {                // rails running into the distance, a ball rolling up to the viewer
    oled.drawLine(64, 10, 24, 63); oled.drawLine(64, 10, 104, 63);
    for (int k = 0; k < 6; k++) {
      float d = fmodf(k / 6.0f + t * 0.5f, 1.0f); d = d * d;
      int y = 10 + (int)(53 * d), hw = (int)(40 * d);
      if (hw > 1) oled.drawHLine(64 - hw, y, 2 * hw);
    }
    float u = fminf(t / 3.0f, 1.0f); u = u * u;
    float by = 13 + 22 * u, r = 1 + 13 * u;
    if (t > 3.0f && t < 3.5f) by -= 5 * sinf(3.1416f * (t - 3.0f) / 0.5f);
    oled.setDrawColor(0); oled.drawDisc(64, (int)by, (int)r + 1); oled.setDrawColor(1);
    oled.drawDisc(64, (int)by, (int)r);
    if (t > 3.2f) {
      oled.setDrawColor(0); oled.drawBox(0, 52, 128, 12); oled.setDrawColor(1);
      line(LINE[3], 62);
    }
  }
  void sceneLogo(float t) {               // eight balls drop in and turn into the letters of TiltRail
    static const char* const L[8] = {"T", "i", "l", "t", "R", "a", "i", "l"};
    const int N = 8;
    oled.setFont(u8g2_font_ncenB14_tr);
    int w[N], total = 0;
    for (int i = 0; i < N; i++) { w[i] = oled.getStrWidth(L[i]) + 3; if (w[i] < 9) w[i] = 9; total += w[i]; }
    int x = (128 - total) / 2;
    float fall = t > 4.8f ? 90 * (t - 4.8f) * (t - 4.8f) : 0;
    for (int i = 0; i < N; i++) {
      float ti = 0.3f + 0.27f * i, land = ti + 0.45f;    // the last letter lands at 2.6 s; the word then rests 2 s
      int cx = x + w[i] / 2;
      int ly = 36 + (int)(fall * (1 + 0.16f * i));
      if (t >= land) { if (ly < 82) oled.drawStr(cx - oled.getStrWidth(L[i]) / 2, ly, L[i]); }
      else if (t >= ti) { float k = (t - ti) / 0.45f; oled.drawDisc(cx, (int)(-8 + 37 * k * k), 4); }
      x += w[i];
    }
    if (t > 2.6f && t < 4.8f) line(LINE[4], 58);
  }

  void start(uint32_t now) {
    on = true; scene = -1; sceneT0 = now; lastOled = lastStrip = 0;
    gp = 21; gv = 0; ga = 0; nextTilt = now; nextSpark = now + random(5000, 9000); sparkT0 = 0;
    memset(trail, 0, sizeof trail);
  }
  void stop() { on = false; strip.clear(); strip.show(); }

  void tick(uint32_t now) {
    // ---- the strip: a ghost ball with a rainbow trail ----
    if (now - lastStrip >= 25) {
      float dt = lastStrip ? fminf((now - lastStrip) / 1000.0f, 0.06f) : 0.025f;
      lastStrip = now;
      if (now >= nextTilt) { ga = (float)random(-60, 61); nextTilt = now + random(1200, 2800); }
      gv = (gv + ga * dt) * 0.992f;
      if (gv > 45) gv = 45;
      if (gv < -45) gv = -45;
      gp += gv * dt;
      if (gp < 0) { gp = 0; gv = -gv * 0.35f; ga = fabsf(ga); }
      if (gp > NUM_LEDS - 1) { gp = NUM_LEDS - 1; gv = -gv * 0.35f; ga = -fabsf(ga); }
      if (now >= nextSpark) {             // now and then it "drops in" somewhere new, with a sparkle
        sparkP = gp = (float)random(4, NUM_LEDS - 4); gv = 0; sparkT0 = now;
        nextSpark = now + random(6000, 10000);
      }
      strip.clear();
      for (int i = 0; i < NUM_LEDS; i++) {
        trail[i] *= 0.90f;
        float w = 1.0f - fabsf((float)i - gp) / 1.6f;
        if (w > trail[i]) trail[i] = w;
        if (trail[i] < 0.04f) continue;
        uint16_t hue = (uint16_t)((uint32_t)i * 54613UL / (NUM_LEDS - 1));
        strip.setPixelColor(i, strip.gamma32(strip.ColorHSV(hue, 255, (uint8_t)(170 * trail[i]))));
      }
      if (sparkT0 && now - sparkT0 < 450) {
        float k = 1.0f - (now - sparkT0) / 450.0f;
        glowAt(sparkP, dimColor(0xFFFFFF, k), 2.5f);
      }
      strip.show();
    }

    // ---- the OLED: one scene after another, about 15 frames a second ----
    bool railsOdd = (rails::state == rails::ST_OPEN || rails::state == rails::ST_SENSOR_OFF);
    if (now - lastOled < (railsOdd ? 1000u : 66u)) return;
    lastOled = now;
    if (railsOdd) {                       // no rail module answers: say so instead of asking for the ball
      if (rails::state == rails::ST_OPEN) oledMsg2("NO RAILS FOUND", "plug in a rail module, or check the R8/R9 jumpers");
      else oledMsg2("RAIL SENSOR OFF", "rail A's top reads under 2 V");
      return;
    }
    float t = (now - sceneT0) / 1000.0f;
    if (scene < 0 || t >= SCENE_S[scene]) {
      int nx = random(0, NSCENE);
      if (nx == scene) nx = (nx + 1 + random(0, NSCENE - 1)) % NSCENE;
      scene = nx; sceneT0 = now; t = 0;
    }
    oled.clearBuffer();
    switch (scene) {
      case 0: sceneDrop(t); break;
      case 1: scenePeek(t); break;
      case 2: sceneTilt(t); break;
      case 3: sceneRun(t);  break;
      default: sceneLogo(t); break;
    }
    drawBadges();
    oled.sendBuffer();
  }
}

// ============================================================================
// HANG GUARD (v7.5.2)
// ============================================================================
// A small task on core 0 (the main loop runs on core 1) checks four times a second that
// the main loop and the rail sampler are still making progress. If the loop stops for 8 s
// (or the sampler for 3 s) it notes where the loop was and restarts the ESP32. setup()
// then shows "RECOVERED" and that place, so a freeze becomes a few-second restart that
// says what went wrong. Downloads, WiFi Setup and sleep pause it.
const uint32_t GUARD_LOOP_MS = 8000, GUARD_SAMPLER_MS = 3000;
const char* const SCREEN_NAMES[] = {"menu", "games", "Lumen Chase", "Lava", "Tracer", "Music",
  "Summit Putt", "Quick Draw", "Rainbow", "Settings", "Brightness", "Volume",
  "Tools", "Calibrate", "Rail Check", "Contact Meter", "Reset Scores", "confirm",
  "Device Name", "name entry", "WiFi setup", "Update", "About", "charging",
  "Recall", "Online", "Rear Strip", "WiFi Status", "Score Sync", "Leaderboard", "Device", "message"};
static_assert(sizeof(SCREEN_NAMES) / sizeof(SCREEN_NAMES[0]) == SCR_COUNT, "one name per screen");
const char* scrName(uint8_t s) {
  return s < sizeof(SCREEN_NAMES) / sizeof(SCREEN_NAMES[0]) ? SCREEN_NAMES[s] : "?";
}
const char* crName(uint8_t c)  { return c < CR_COUNT ? CR_NAME[c] : "?"; }

void guardTask(void*) {
  uint32_t lastRing = ringN, ringT0 = millis();
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(250));
    // The loop runs on the other core, so the order matters: guardPause(false) sets the
    // heartbeat first and then ends the pause. Read them the other way round.
    bool paused = guardPaused;
    uint32_t beat = loopBeatMs;
    uint32_t now = millis(), rn = ringN;
    if (rn != lastRing) { lastRing = rn; ringT0 = now; }
    if (paused || wifiSetup::open) { ringT0 = now; continue; }
    uint8_t kind = 0;                           // signed differences: a beat newer than now is fine
    if ((int32_t)(now - beat) > (int32_t)GUARD_LOOP_MS) kind = 1;          // the main loop stopped
    else if ((int32_t)(now - ringT0) > (int32_t)GUARD_SAMPLER_MS) kind = 2;  // the sampler stopped
    if (!kind) continue;
    uint8_t c = crumb, sc = crumbScr;
    hangInfo = (uint32_t)c | ((uint32_t)sc << 8) | ((uint32_t)kind << 16);
    hangUptimeS = now / 1000;
    hangMagic = HANG_MAGIC;
    Serial.printf("\n!! %s stopped (in: %s, screen: %s) - restarting\n",
                  kind == 1 ? "The main loop" : "The rail sampler", crName(c), scrName(sc));
    Serial.flush();
    delay(50);
    esp_restart();
  }
}

// Why did the last run end? A guard restart, a crash, a watchdog or a supply dip each get
// a 3-second note on the OLED (and the About screen keeps a short version).
char bootNote[28] = "";
uint8_t bootCrumb = 0, bootScr = 0; bool bootCrumbOk = false;   // copied before setup overwrites them
const char* resetName(esp_reset_reason_t r) {
  switch (r) {
    case ESP_RST_POWERON:   return "power-on";
    case ESP_RST_EXT:       return "reset pin";
    case ESP_RST_SW:        return "software restart";
    case ESP_RST_PANIC:     return "crash (panic)";
    case ESP_RST_INT_WDT:   return "interrupt watchdog";
    case ESP_RST_TASK_WDT:  return "task watchdog";
    case ESP_RST_WDT:       return "other watchdog";
    case ESP_RST_DEEPSLEEP: return "wake from deep sleep";
    case ESP_RST_BROWNOUT:  return "brownout (supply dipped)";
    case ESP_RST_USB:       return "USB (upload)";
    case ESP_RST_PWR_GLITCH: return "power glitch";
    case ESP_RST_CPU_LOCKUP: return "crash (CPU lock-up)";
    default:                return "other";
  }
}
void bootReport() {
  esp_reset_reason_t rr = esp_reset_reason();
  Serial.printf("\n%s %s - reset reason: %s\n", OS_NAME, FW_VERSION, resetName(rr));
  char l1[24] = "", l2[28] = "", l3[28] = "";
  if (rr == ESP_RST_SW && hangMagic == HANG_MAGIC) {
    uint8_t c = hangInfo & 0xFF, sc = (hangInfo >> 8) & 0xFF, kind = (hangInfo >> 16) & 0xFF;
    strcpy(l1, "RECOVERED");
    if (kind == 2) strcpy(l2, "rail sampler stopped");
    else snprintf(l2, sizeof l2, "froze in: %s", crName(c));
    snprintf(l3, sizeof l3, "%s @ %lus", scrName(sc), (unsigned long)hangUptimeS);
    if (kind == 2) snprintf(bootNote, sizeof bootNote, "sampler stopped");
    else snprintf(bootNote, sizeof bootNote, "froze in %s", crName(c));
    Serial.printf("!! The last run froze (%s) in %s on the %s screen, %lu s after boot.\n"
                  "!! The hang guard restarted it. Please report this line.\n",
                  kind == 2 ? "rail sampler" : "main loop", crName(c), scrName(sc),
                  (unsigned long)hangUptimeS);
  } else if (rr == ESP_RST_PANIC || rr == ESP_RST_CPU_LOCKUP || rr == ESP_RST_INT_WDT ||
             rr == ESP_RST_TASK_WDT || rr == ESP_RST_WDT || rr == ESP_RST_BROWNOUT ||
             rr == ESP_RST_PWR_GLITCH) {
    bool supply = (rr == ESP_RST_BROWNOUT || rr == ESP_RST_PWR_GLITCH);
    bool crash  = (rr == ESP_RST_PANIC || rr == ESP_RST_CPU_LOCKUP);
    strcpy(l1, "RESTARTED");
    strcpy(l2, supply ? "the supply dipped" : crash ? "after a crash" : "by a watchdog");
    if (bootCrumbOk && !supply) snprintf(l3, sizeof l3, "in: %s", crName(bootCrumb));
    if (supply) strcpy(bootNote, "supply dipped");
    else snprintf(bootNote, sizeof bootNote, "%s in %s", crash ? "crashed" : "watchdog",
                  bootCrumbOk ? crName(bootCrumb) : "?");
    Serial.printf("!! The last run ended: %s%s%s (screen: %s). Please report this line.\n",
                  resetName(rr), bootCrumbOk ? " while in: " : "", bootCrumbOk ? crName(bootCrumb) : "",
                  bootCrumbOk ? scrName(bootScr) : "?");
  }
  hangMagic = 0;
  if (!l1[0]) return;
  oled.clearBuffer();
  oled.setFont(u8g2_font_ncenB10_tr); oCenter(l1, 16);
  oled.setFont(u8g2_font_6x10_tr);    oCenter(l2, 38);
  oled.setFont(u8g2_font_5x7_tr);     oCenter(l3, 56);
  oled.sendBuffer();
  delay(3000);
}


// ---- v8.0.0: watching for a calibration that has gone off ----
// The end stops are where the ball's travel ends, so a reading well past either end means
// the calibration no longer fits. After 3 such moments in a session the main menu asks
// once whether to recalibrate.
void driftWatch(uint32_t now) {
  static uint32_t t0 = 0; static bool counted = false;
  bool beyond = present && (ballP < -1.2f || ballP > (float)(NUM_LEDS - 1) + 1.2f);
  if (!beyond) { t0 = 0; counted = false; return; }
  if (!t0) t0 = now;
  else if (!counted && now - t0 >= 1000) { counted = true; if (driftEvents < 250) driftEvents++; }
}

// ---- v8.0.0: the way into Calibrate that needs no menu: tap the ball on the rails
// 5 times within 8 seconds at the main menu ----
bool tapRescue(uint32_t now) {
  static bool was = false; static uint32_t taps[5] = {0, 0, 0, 0, 0};
  bool hit = false;
  if (present && !was) {
    for (int k = 0; k < 4; k++) taps[k] = taps[k + 1];
    taps[4] = now;
    hit = taps[0] && now - taps[0] <= 8000;
    if (hit) for (int k = 0; k < 5; k++) taps[k] = 0;
  }
  was = present;
  return hit;
}

uint32_t bootMs = 0; bool trialDone = false;      // v9.0.0: for the trial run of a new firmware (see UPDATES)
void setup() {
  bootMs = millis(); trialDone = false;
  // v7.5.2: keep the last run's breadcrumb for bootReport(), then start this run's
  bootCrumbOk = (crumbMagic == HANG_MAGIC); bootCrumb = crumb; bootScr = crumbScr;
  crumbMagic = HANG_MAGIC; crumb = CR_BOOT; crumbScr = 0;
  // safe state first: 5 V bus off, amp muted, buzzer quiet, rail sensor on
  pinMode(BOOST_EN, OUTPUT); digitalWrite(BOOST_EN, LOW);
  pinMode(AMP_SD, OUTPUT);   digitalWrite(AMP_SD, LOW);
  pinMode(BUZZ, OUTPUT);     digitalWrite(BUZZ, LOW);
  pinMode(SENSE_EN, OUTPUT); digitalWrite(SENSE_EN, LOW);
  pinMode(CHG_PIN, INPUT);   pinMode(PGOOD_PIN, INPUT);   // open drain, pulled up by R23 / R24
  pinMode(IMU_INT, INPUT);
  strip.begin();                      // both data lines LOW while the bus is still off
  Serial.begin(115200);
  Serial.setTimeout(100);             // console m / k numbers arrive with the line
  esp_sleep_wakeup_cause_t wake = esp_sleep_get_wakeup_cause();
  analogReadResolution(12);
  analogSetPinAttenuation(SENSE, ADC_11db);
  analogSetPinAttenuation(SENSE_TOP, ADC_11db);
  analogSetPinAttenuation(VBAT, ADC_11db);
  samplerBegin();                     // v7.5.1: core 0 samples the rail at 1 kHz from here on
  loopBeatMs = millis();              // v7.5.2: the hang guard watches setup() too
  xTaskCreatePinnedToCore(guardTask, "guard", 4096, nullptr, 5, nullptr, 0);
  randomSeed(esp_random());
  cfgLoad();
  scoresync::load();                 // v9.1.0
  rails::load();
  chase::loadHigh();
  applyBrightness();
  strip.setRearMode(cfg.rearOff ? DualStrip::REAR_OFF : DualStrip::REAR_MIRROR);
  Wire.begin(PIN_SDA, PIN_SCL);
  oled.begin(); oled.setBusClock(400000);
  bootReport();                       // v7.5.2: RECOVERED / RESTARTED, if the last run ended badly
  loopBeatMs = millis();              // (its 3 s note doesn't count against the guard)
  if (strip.isOk()) {
    Serial.printf("LEDs: ESP-IDF RMT driver, %u + %u symbol buffers\n", strip.bufSymbols(0), strip.bufSymbols(1));
    esp_log_level_set("rmt", ESP_LOG_NONE);   // stalls are reported by TiltRail OS itself
  } else Serial.println("LEDs: RMT channels failed to start - the strips stay dark");
  imu::begin();
#if USE_MAX17048
  maxOK = maxlipo.begin();
  Serial.println(maxOK ? "MAX17048 found (calibration mode)" : "MAX17048 NOT found");
#endif
  oledMsg2(wake == ESP_SLEEP_WAKEUP_EXT0 ? "GOOD MORNING" : OS_NAME, FW_VERSION);
  audioBegin();                       // I2S runs from here on; the amp stays muted until the bus is up
                                      // (DEVICE_G2: sets up the buzzer's PWM instead; the amp stays off)
  power::busOnNow();
  bool hello = wake == ESP_SLEEP_WAKEUP_EXT0 ? sleepmgr::wokenByMotion() : wake != ESP_SLEEP_WAKEUP_EXT1;
  if (hello) cue(CUE_WAKE);           // a speaker build says hello (woken by the charger: quiet)
  wifiTryConnect();
  delay(900);
  // v8.0.0: which rails are fitted? This picks their calibration, or asks for one.
  rails::bootCheck();
  rails::print();
  listReset();
  sleepmgr::touch(millis());
  bench::help();
  bool newLogin = wifiSetup::justSaved();
  if (rails::state == rails::ST_NEED_CAL) calib::begin(true, SCR_MENU);
  else if (newLogin) { goScreen(SCR_NETSTAT); absentHoldUntil = millis() + 60000; }        // the ball may still be off
  else if (wake == ESP_SLEEP_WAKEUP_EXT1 && !present) goScreen(SCR_CHARGE);   // woken by USB being plugged in
  loopBeatMs = millis();
}

void loop() {
  // v7.5.1: the sampler task reads the ADC; the apps run at a steady 500 Hz, the rate
  // they were written for (v6's "every 4th pass of a 2 kHz loop")
  static uint32_t nextUs = 0;
  int32_t wait = (int32_t)(nextUs - micros());
  if (wait > 0) { if (wait > 1100) delay(1); return; }
  nextUs = micros() + 2000;
  {
    crumbScr = (uint8_t)scr;                                       // v7.5.2: breadcrumbs
    crumb = CR_SENSE;   bool fresh = updateSense();
    uint32_t now = millis();
    if (fresh) bench::sample();
    crumb = CR_BATT;    batt::tick(now);
    crumb = CR_CONSOLE; bench::service(now);
    { static int8_t usbWas = -1; int8_t u = usbPresent() ? 1 : 0;      // v9.0.0: USB plugged in: a cue (speaker builds)
      if (usbWas == 0 && u == 1) cue(CUE_PLUG);
      usbWas = u; }
    crumb = CR_SLEEP;   sleepmgr::service(now);
    crumb = CR_SOUND;   buzzService(now);
    {                                              // v9.0.0: a new firmware is confirmed once it has run a while
      if (!trialDone && now - bootMs >= UPDATE_TRIAL_MS && strip.isOk() && ringN > 1000) {
        trialDone = true;
        if (fw::fwOnTrial()) { fw::fwConfirm(); Serial.println("update: this firmware is confirmed"); }
      } }
    crumb = CR_APP;

    // console requests (v8.0.0): C = calibrate, X = forget every rail calibration
    if (calRequest) { calRequest = false; calib::begin(false, SCR_MENU); }
    if (keyTestRequest) {                          // v9.0.0: 'U' - does this firmware accept a file signed with the update key?
      keyTestRequest = false;
      Serial.printf("\n>> update key self-test: %s\n", fw::fwSelfTest() ? "PASS - updates signed with the TiltRail key will be accepted" : "FAIL - this firmware would refuse every update");
    }
    if (syncTestRequest) {                         // v9.1.0: 'K' - can this firmware make a key pair and sign?
      syncTestRequest = false;
      Serial.printf("\n>> score sync signing self-test: %s\n", fw::syncSelfTest() ? "PASS" : "FAIL - Score Sync can not sign on this board");
    }
    if (eraseRequest) {
      eraseRequest = false; rails::eraseAll(); rails::evaluate(sTop);
      Serial.println("\n>> every rail calibration erased");
    }

    static int scaleNote = -1; static uint32_t scaleNext = 0;
    if (bench::scaleRequest) {                     // 'y': every lane's note for the song last opened in Music
      bench::scaleRequest = false; music::buildLanes();
      Serial.printf("\n>> Music test scale: %s, %d notes\n", music::SONGS[music::songI].name, music::nLane);
      scaleNote = 0; scaleNext = now;
    }
    if (scaleNote >= 0 && now >= scaleNext) {
      music::play(music::laneS[scaleNote], 380, 1.0f);
      scaleNext = now + 450;
      if (++scaleNote >= music::nLane) scaleNote = -1;
    }
    if (scr != SCR_CAL && scr != SCR_CONFIRM && scr != SCR_CHARGE) driftWatch(now);

    // abandonment fallback: prolonged ball absence returns to the main menu
    // (not while Calibrate is required, on the charge screen, or while a game has asked
    // for time to hand the rig over)
    if (present) absentT0 = 0;
    else if (!absentT0) absentT0 = now;
    else if (now - absentT0 >= ABSENT_EXIT_MS && now >= absentHoldUntil && scr != SCR_MENU &&
             scr != SCR_CHARGE && !(scr == SCR_CAL && calib::forced)) {
      absentT0 = 0; silence();
      jingleDown(); goScreen(SCR_MENU);
    }

    // v9.1.0: back at a menu with a new best score and Score Sync on: send it first
    if (!scrEntered && (scr == SCR_MENU || scr == SCR_GAMES) && scoresync::autoDue()) {
      scoresync::backTo = scr; scoresync::autoMode = true; goScreen(SCR_SYNC);
    }
    if (!scrEntered) {
      scrEntered = true; listReset();
      if (scr != SCR_MENU) attract::on = false;
      switch (scr) {
        case SCR_CHASE:    chase::enter();  break;
        case SCR_LAVA:     lava::enter();   break;
        case SCR_TRACER:   tracer::enter(); break;
        case SCR_MUSIC:    music::enter();  break;
        case SCR_RECALL:   recall::enter(); break;
        case SCR_SUMMIT:   summit::enter(); break;
        case SCR_DRAW:     draw::enter();   break;
        case SCR_RAILCHECK: railcheck::enter(); break;
        case SCR_METER:    meter::enter();  break;
        case SCR_RAINBOW:  rainbow::enter(); break;
        case SCR_CAL:      calib::enter();  break;
        case SCR_CONFIRM:  confirm::enter(); break;
        case SCR_CHARGE:   chargeui::enter(); break;
        case SCR_NAMETYPE: nameEntry::enter(); break;
        case SCR_WIFI:     wifiSetup::enter(); break;
        case SCR_BRIGHT:   onLeave = applyBrightness; break;
        case SCR_VOLUME:   onLeave = applyVolume; break;
        case SCR_UPDATE:   upd::enter();    break;
        case SCR_NETSTAT:  netstat::enter(); break;
        case SCR_SYNC:     scoresync::enter(); break;
        case SCR_BOARD:    scoresync::board::enter(); break;
        default: break;
      }
      now = millis();     // an enter() can draw, play a jingle or use the network: the screen's
                          // first tick must not run on a clock older than the times enter() saved
    }

    if (bench::ledTest) bench::ledTestTick(now, fresh);    // v7.5.1: the console's LED test owns the strips
    else switch (scr) {
    case SCR_MENU: {
      rails::watch(now);
      if (rails::state == rails::ST_NEED_CAL) { attract::on = false; calib::begin(true, SCR_MENU); break; }
      if (tapRescue(now)) { attract::on = false; calib::begin(false, SCR_MENU); break; }
      // v9.0.0: on USB power with a battery and no ball, the charge screen takes over
      if (!present && absentT0 && now - absentT0 >= 1500 && usbPresent() && batt::valid) {
        attract::on = false; goScreen(SCR_CHARGE); break;
      }
      if (!present && (attract::on || (absentT0 && now - absentT0 >= 1500))) {
        if (!attract::on) attract::start(now);            // v8.0.0: no ball -> the attract scenes
        attract::tick(now);
        break;
      }
      if (attract::on) { attract::stop(); cue(CUE_PLACE, 880, 60); listReset(); }
      if (present && driftEvents >= 3 && !driftAsked && rails::state == rails::ST_OK) {
        driftAsked = true;
        confirm::ask(confirm::A_RECAL, 0, "RECALIBRATE?", "the reading looks off", false, SCR_MENU);
        break;
      }
      menuIcon = mainIcon;
      int pick = listMenu(now, OS_NAME, MENU_ITEMS, 4);
      if (pick == 0) { gamesPage = 0; goScreen(SCR_GAMES); }
      else if (pick == 1) goScreen(SCR_BOARD);          // v9.2.0: the leaderboard (Rainbow Play is in More Games)
      else if (pick == 2) goScreen(SCR_SETTINGS);
      else if (pick == 3) goScreen(SCR_ABOUT);
      break; }

    case SCR_GAMES: {
      menuIcon = gamesIcon; menuTop = gamesTop;
      if (!gamesPage) {
        int pick = listMenu(now, "GAMES", GAMES_ITEMS, N_GAMES);
        if (pick == 0) goScreen(SCR_CHASE);
        else if (pick == 1) goScreen(SCR_LAVA);
        else if (pick == 2) goScreen(SCR_RECALL);
        else if (pick == 3) goScreen(SCR_SUMMIT);
        else if (pick == 4) { gamesPage = 1; listReset(); }
        else if (pick == 5) goScreen(SCR_MENU);
      } else {
        int pick = listMenu(now, "MORE GAMES", GAMES2_ITEMS, N_GAMES2);
        if (pick == 0) goScreen(SCR_MUSIC);
        else if (pick == 1) goScreen(SCR_TRACER);
        else if (pick == 2) goScreen(SCR_DRAW);
        else if (pick == 3) goScreen(SCR_RAINBOW);
        else if (pick == 4) { gamesPage = 0; listReset(); }
      }
      break; }

    case SCR_RECALL: recall::tick(now); break;

    case SCR_LAVA:   lava::tick(now);   break;
    case SCR_TRACER: tracer::tick(now); break;
    case SCR_MUSIC:  music::tick(now);  break;
    case SCR_SUMMIT: summit::tick(now); break;
    case SCR_DRAW:   draw::tick(now);   break;
    case SCR_CHASE:   chase::tick(now);   break;
    case SCR_RAINBOW: rainbow::tick(now); break;
    case SCR_CAL:     calib::tick(now);   break;
    case SCR_RAILCHECK: railcheck::tick(now); break;
    case SCR_METER:   meter::tick(now);   break;
    case SCR_CONFIRM: confirm::tick(now); break;
    case SCR_CHARGE:  chargeui::tick(now); break;

    case SCR_SETTINGS: {
      int pick = listMenu(now, "SETTINGS", SET_ITEMS, 6);
      if (pick == 0) goScreen(SCR_BRIGHT);
      else if (pick == 1) goScreen(SCR_VOLUME);
      else if (pick == 2) goScreen(SCR_ONLINE);
      else if (pick == 3) goScreen(SCR_DEVICE);
      else if (pick == 4) goScreen(SCR_TOOLS);
      else if (pick == 5) goScreen(SCR_MENU);
      break; }

    case SCR_DEVICE: {                             // v9.2.0: the device's name and its rear strip
      int pick = listMenu(now, "DEVICE", DEVICE_ITEMS, 3);
      if (pick == 0) goScreen(SCR_NAME);
      else if (pick == 1) goScreen(SCR_REAR);
      else if (pick == 2) goScreen(SCR_SETTINGS);
      break; }

    case SCR_ONLINE: {                             // v9.0.0: everything that needs the internet
      int pick = listMenu(now, "ONLINE", ONLINE_ITEMS, 5);
      if (pick == 0) goScreen(SCR_WIFI);
      else if (pick == 1) goScreen(SCR_NETSTAT);
      else if (pick == 2) goScreen(SCR_UPDATE);
      else if (pick == 3) goScreen(SCR_SYNC);
      else if (pick == 4) goScreen(SCR_SETTINGS);
      break; }

    case SCR_REAR: {                               // v9.0.0: the rear strip, shown live as the ball hovers
      menuTop = rearTop;
      int pick = listMenu(now, "REAR STRIP", REAR_ITEMS, 2);
      if (ls.hover >= 0) strip.setRearMode(ls.hover == 1 ? DualStrip::REAR_OFF : DualStrip::REAR_MIRROR);
      if (pick >= 0) {
        cfg.rearOff = (pick == 1) ? 1 : 0; cfgSave();
        cue(cfg.rearOff ? CUE_OFF : CUE_ON);
        goScreen(SCR_DEVICE);
      }
      break; }

    case SCR_TOOLS: {
      int pick = listMenu(now, "TOOLS", TOOLS_ITEMS, 6);
      if (pick == 0) calib::begin(false, SCR_TOOLS);
      else if (pick == 1) goScreen(SCR_RAILCHECK);
      else if (pick == 2) goScreen(SCR_METER);
      else if (pick == 3) {
        if (rails::canUndo()) confirm::ask(confirm::A_UNDO_CAL, 0, "UNDO CALIBRATE?", "use the one before", false, SCR_TOOLS);
        else { note::show("NOTHING TO UNDO", "no earlier calibration for these rails", 1600, SCR_TOOLS); cue(CUE_ERROR, 300, 150); }
      }
      else if (pick == 4) { resetPage = 0; goScreen(SCR_RESET); }
      else if (pick == 5) goScreen(SCR_SETTINGS);
      break; }

    case SCR_RESET: {                              // v8.0.0 (tally #7): one game at a time, then the two-step check
      if (!resetPage) {
        int pick = listMenu(now, "RESET WHICH SCORES?", RESET_ITEMS, 6);
        if (pick == 5) goScreen(SCR_TOOLS);
        else if (pick == 4) { resetPage = 1; listReset(); }
        else if (pick >= 0) confirm::ask(confirm::A_RESET, RESET_ARG[pick], "RESET SCORES?", RESET_ITEMS[pick], true, SCR_TOOLS);
      } else {
        int pick = listMenu(now, "RESET WHICH SCORES?", RESET2_ITEMS, 4);
        if (pick == 3) { resetPage = 0; listReset(); }
        else if (pick >= 0) confirm::ask(confirm::A_RESET, RESET2_ARG[pick], "RESET SCORES?", RESET2_ITEMS[pick], true, SCR_TOOLS);
      }
      break; }

    case SCR_BRIGHT: {
      int pick = listMenu(now, "BRIGHTNESS", BR_ITEMS, 6);
      // live preview: hovering changes brightness immediately
      if (ls.hover >= 0) strip.setBrightness(clampBright(BR_VALS[ls.hover]));
      if (pick >= 0) { cfg.bright = BR_VALS[pick]; cfgSave(); goScreen(SCR_SETTINGS); }
      break; }

    case SCR_VOLUME: {
      static int heard = -1;
      int pick = listMenu(now, "VOLUME", VOL_ITEMS, VOL_STEPS);
      if (pick >= 0) {
        cfg.volume = pick; cfgSave(); applyVolume(); cue(CUE_VOLUME, 880, 120); heard = -1;
        goScreen(SCR_SETTINGS);
      } else if (ls.hover != heard) {              // v8.0.0: hear each step as the ball reaches it
        heard = ls.hover;
        if (heard >= 0) {
          uint8_t keep = cfg.volume; cfg.volume = (uint8_t)heard;
          ampEnable(busOn && heard > 0); cue(CUE_VOLUME, 880, 160);
          cfg.volume = keep;
        }
      }
      break; }

    case SCR_NAME: {
      int pick = listMenu(now, cfg.name, NAME_ITEMS, 4);
      if (pick == 0) {
        snprintf(cfg.name, sizeof(cfg.name), "%s-%s", ADJ[random(0, 12)], NOUN[random(0, 12)]);
        cfg.name[15] = 0; cfgSave();
      }
      else if (pick == 1) goScreen(SCR_NAMETYPE);
      else if (pick == 2 || pick == 3) goScreen(SCR_DEVICE);
      break; }

    case SCR_NAMETYPE: nameEntry::tick(now); break;
    case SCR_NOTE: note::tick(now); break;

    case SCR_WIFI: wifiSetup::tick(now); break;

    case SCR_UPDATE: upd::tick(now); break;
    case SCR_NETSTAT: netstat::tick(now); break;
    case SCR_SYNC:  scoresync::tick(now); break;
    case SCR_BOARD: scoresync::board::tick(now); break;

    case SCR_ABOUT: {
      static uint32_t lastAbout = 0, lfA = 0;
      if (now - lfA >= 25) { lfA = now; strip.show(); }
      if (now - lastAbout >= 1000) {
        lastAbout = now;
        char ip[20], l3[40], rl[56], osl[40];
        snprintf(ip, sizeof ip, "%s", WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString().c_str() : "no wifi");
        int pct = batt::pctShown();
        if (pct >= 0) snprintf(l3, sizeof l3, "battery %d%%%s", pct, chargingNow() ? " charging" : usbPresent() ? " on USB" : "");
        else          snprintf(l3, sizeof l3, "no battery found");
        if (!cfg.ratio) snprintf(rl, sizeof rl, "rails: RAW mode");
        else if (rails::active >= 0) snprintf(rl, sizeof rl, "rails: set %d of %d saved", rails::active + 1, rails::used());
        else if (rails::state == rails::ST_OPEN) snprintf(rl, sizeof rl, "rails: none found");
        else snprintf(rl, sizeof rl, "rails: not calibrated");
        oled.clearBuffer();
        oled.setFont(u8g2_font_6x10_tr);
        oCenter(cfg.name, 10);
        snprintf(osl, sizeof osl, "%s %s", OS_NAME, FW_VERSION);      // "TiltRail OS v8.0.1 G2" is 21 letters:
        oCenter(oled.getStrWidth(osl) <= 128 ? osl : FW_VERSION, 22);  // a full line. Longer: the version alone
        oCenter(ip, 34);
        oCenter(l3, 46);
        oled.setFont(u8g2_font_5x7_tr);
        const char* foot[7]; int nf = 0; char sb[28], cb[28];
        foot[nf++] = "lift the ball to leave";
        foot[nf++] = rl;
        if (rollSamples >= 5000) {                       // v8.1.0: since power-up, once there is 5 s of rolling
          snprintf(cb, sizeof cb, "rail contact %d%%", (int)(contactScore(rollSamples, rollBad) + 0.5f));
          foot[nf++] = cb;
        }
        foot[nf++] = "github.com/Andy-Hale";
        foot[nf++] = "repo: TiltRail";
        if (strip.stalls) { snprintf(sb, sizeof sb, "LED recoveries: %lu", (unsigned long)strip.stalls); foot[nf++] = sb; }
        if (bootNote[0]) foot[nf++] = bootNote;          // v7.5.2: why the last run ended
        oCenter(foot[(now / 2500) % nf], 62);
        oled.sendBuffer();
      }
      break; }

    default: break;
    }
  }
  nS++;
  crumb = CR_IDLE;
  loopBeatMs = millis();                                           // v7.5.2: the guard's heartbeat
  delayMicroseconds(500);
}
