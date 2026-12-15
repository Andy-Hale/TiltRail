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
#ifndef DEVICE
#define DEVICE DEV_E2
#endif

const char* OS_NAME    = "TiltRail OS";   // v8.0.1: shown at boot, on the main menu and in About
#define FW_NUMBER "v9.3.0"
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

#include "board.h"
#include "hang_guard.h"
#include "display.h"
#include "leds.h"
#include "settings.h"
#include "sound.h"
#include "power.h"
#include "ball_sensing.h"
#include "rail_calibration.h"
#include "screens.h"
#include "list_menu.h"
#include "game_kit.h"
#include "confirm.h"
#include "game_lumen_chase.h"
#include "game_rainbow_play.h"
#include "game_tracer.h"
#include "game_summit_putt.h"
#include "game_quick_draw.h"
#include "game_lava.h"
#include "game_music.h"
#include "tool_calibrate.h"
#include "tool_rail_check.h"
#include "tool_contact_meter.h"
#include "wifi_setup.h"
#include "updates.h"
#include "game_recall.h"
#include "menus.h"
#include "score_sync.h"
#include "text_entry.h"
#include "wifi_status.h"
#include "motion_sensor.h"
#include "auto_sleep.h"
#include "charge_screen.h"
#include "idle_scenes.h"
#include "console.h"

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
const char* crName(uint8_t c)  { return c < JOB_COUNT ? JOB_NAMES[c] : "?"; }

void guardTask(void*) {
  uint32_t lastRing = samplesTaken, ringT0 = millis();
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(250));
    // The loop runs on the other core, so the order matters: guardPause(false) sets the
    // heartbeat first and then ends the pause. Read them the other way round.
    bool paused = guardPaused;
    uint32_t beat = loopBeatMs;
    uint32_t now = millis(), rn = samplesTaken;
    if (rn != lastRing) { lastRing = rn; ringT0 = now; }
    if (paused || wifiSetup::open) { ringT0 = now; continue; }
    uint8_t kind = 0;                           // signed differences: a beat newer than now is fine
    if ((int32_t)(now - beat) > (int32_t)GUARD_LOOP_MS) kind = 1;          // the main loop stopped
    else if ((int32_t)(now - ringT0) > (int32_t)GUARD_SAMPLER_MS) kind = 2;  // the sampler stopped
    if (!kind) continue;
    uint8_t c = currentJob, sc = crumbScr;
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
  oled.setFont(u8g2_font_ncenB10_tr); drawCentered(l1, 16);
  oled.setFont(u8g2_font_6x10_tr);    drawCentered(l2, 38);
  oled.setFont(u8g2_font_5x7_tr);     drawCentered(l3, 56);
  oled.sendBuffer();
  delay(3000);
}


// ---- v8.0.0: watching for a calibration that has gone off ----
// The end stops are where the ball's travel ends, so a reading well past either end means
// the calibration no longer fits. After 3 such moments in a session the main menu asks
// once whether to recalibrate.
void driftWatch(uint32_t now) {
  static uint32_t t0 = 0; static bool counted = false;
  bool beyond = present && (ballPos < -1.2f || ballPos > (float)(NUM_LEDS - 1) + 1.2f);
  if (!beyond) { t0 = 0; counted = false; return; }
  if (!t0) t0 = now;
  else if (!counted && now - t0 >= 1000) { counted = true; if (offEndCount < 250) offEndCount++; }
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
  bootCrumbOk = (crumbMagic == HANG_MAGIC); bootCrumb = currentJob; bootScr = crumbScr;
  crumbMagic = HANG_MAGIC; currentJob = JOB_STARTUP; crumbScr = 0;
  // safe state first: 5 V bus off, amp muted, buzzer quiet, rail sensor on
  pinMode(PIN_5V_ON, OUTPUT); digitalWrite(PIN_5V_ON, LOW);
  pinMode(PIN_AMP, OUTPUT);   digitalWrite(PIN_AMP, LOW);
  pinMode(PIN_BUZZER, OUTPUT);     digitalWrite(PIN_BUZZER, LOW);
  pinMode(PIN_SENSOR_OFF, OUTPUT); digitalWrite(PIN_SENSOR_OFF, LOW);
  pinMode(PIN_CHARGING, INPUT);   pinMode(PIN_USB_POWER, INPUT);   // open drain, pulled up by R23 / R24
  pinMode(PIN_MOTION, INPUT);
  strip.begin();                      // both data lines LOW while the bus is still off
  Serial.begin(115200);
  Serial.setTimeout(100);             // console m / k numbers arrive with the line
  esp_sleep_wakeup_cause_t wake = esp_sleep_get_wakeup_cause();
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_WIPER, ADC_11db);
  analogSetPinAttenuation(PIN_RAIL_TOP, ADC_11db);
  analogSetPinAttenuation(PIN_BATTERY, ADC_11db);
  startSampler();                     // v7.5.1: core 0 samples the rail at 1 kHz from here on
  loopBeatMs = millis();              // v7.5.2: the hang guard watches setup() too
  xTaskCreatePinnedToCore(guardTask, "guard", 4096, nullptr, 5, nullptr, 0);
  randomSeed(esp_random());
  loadSettings();
  scoreSync::load();                 // v9.1.0
  rails::load();
  lumenChase::loadHigh();
  applyBrightness();
  strip.setRearMode(settings.rearStripOff ? LedStrips::REAR_OFF : LedStrips::REAR_MIRROR);
  Wire.begin(PIN_SDA, PIN_SCL);
  oled.begin(); oled.setBusClock(400000);
  bootReport();                       // v7.5.2: RECOVERED / RESTARTED, if the last run ended badly
  loopBeatMs = millis();              // (its 3 s note doesn't count against the guard)
  if (strip.isOk()) {
    Serial.printf("LEDs: ESP-IDF RMT driver, %u + %u symbol buffers\n", strip.bufSymbols(0), strip.bufSymbols(1));
    esp_log_level_set("rmt", ESP_LOG_NONE);   // stalls are reported by TiltRail OS itself
  } else Serial.println("LEDs: RMT channels failed to start - the strips stay dark");
  motionSensor::begin();
  showMessage(wake == ESP_SLEEP_WAKEUP_EXT0 ? "GOOD MORNING" : OS_NAME, FW_VERSION);
  startSound();                       // I2S runs from here on; the amp stays muted until the bus is up
                                      // (DEVICE_G2: sets up the buzzer's PWM instead; the amp stays off)
  power::busOnNow();
  bool hello = wake == ESP_SLEEP_WAKEUP_EXT0 ? autoSleep::wokenByMotion() : wake != ESP_SLEEP_WAKEUP_EXT1;
  if (hello) cue(CUE_WAKE);           // a speaker build says hello (woken by the charger: quiet)
  wifiTryConnect();
  delay(900);
  // v8.0.0: which rails are fitted? This picks their calibration, or asks for one.
  rails::bootCheck();
  rails::print();
  restartList();
  autoSleep::touch(millis());
  console::help();
  bool newLogin = wifiSetup::justSaved();
  if (rails::state == rails::ST_NEED_CAL) calibrate::begin(true, SCR_MENU);
  else if (newLogin) { goScreen(SCR_NETSTAT); ballMayBeOffUntil = millis() + 60000; }        // the ball may still be off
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
    currentJob = JOB_SENSING;   bool fresh = updateBall();
    uint32_t now = millis();
    if (fresh) console::sample();
    currentJob = JOB_BATTERY;    battery::tick(now);
    currentJob = JOB_CONSOLE; console::service(now);
    { static int8_t usbWas = -1; int8_t u = usbConnected() ? 1 : 0;      // v9.0.0: USB plugged in: a cue (speaker builds)
      if (usbWas == 0 && u == 1) cue(CUE_PLUG);
      usbWas = u; }
    currentJob = JOB_SLEEP;   autoSleep::service(now);
    currentJob = JOB_SOUND;   updateSound(now);
    {                                              // v9.0.0: a new firmware is confirmed once it has run a while
      if (!trialDone && now - bootMs >= UPDATE_TRIAL_MS && strip.isOk() && samplesTaken > 1000) {
        trialDone = true;
        if (fw::fwOnTrial()) { fw::fwConfirm(); Serial.println("update: this firmware is confirmed"); }
      } }
    currentJob = JOB_SCREEN;

    // console requests (v8.0.0): C = calibrate, X = forget every rail calibration
    if (calRequest) { calRequest = false; calibrate::begin(false, SCR_MENU); }
    if (keyTestRequest) {                          // v9.0.0: 'U' - does this firmware accept a file signed with the update key?
      keyTestRequest = false;
      Serial.printf("\n>> update key self-test: %s\n", fw::fwSelfTest() ? "PASS - updates signed with the TiltRail key will be accepted" : "FAIL - this firmware would refuse every update");
    }
    if (syncTestRequest) {                         // v9.1.0: 'K' - can this firmware make a key pair and sign?
      syncTestRequest = false;
      Serial.printf("\n>> score sync signing self-test: %s\n", fw::syncSelfTest() ? "PASS" : "FAIL - Score Sync can not sign on this board");
    }
    if (eraseRequest) {
      eraseRequest = false; rails::eraseAll(); rails::evaluate(railTopMv);
      Serial.println("\n>> every rail calibration erased");
    }

    static int scaleNote = -1; static uint32_t scaleNext = 0;
    if (console::scaleRequest) {                     // 'y': every lane's note for the song last opened in Music
      console::scaleRequest = false; music::buildLanes();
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
    if (present) ballOffSince = 0;
    else if (!ballOffSince) ballOffSince = now;
    else if (now - ballOffSince >= ABSENT_EXIT_MS && now >= ballMayBeOffUntil && scr != SCR_MENU &&
             scr != SCR_CHARGE && !(scr == SCR_CAL && calibrate::forced)) {
      ballOffSince = 0; silence();
      jingleDown(); goScreen(SCR_MENU);
    }

    // v9.1.0: back at a menu with a new best score and Score Sync on: send it first
    if (!scrEntered && (scr == SCR_MENU || scr == SCR_GAMES) && scoreSync::autoDue()) {
      scoreSync::backTo = scr; scoreSync::autoMode = true; goScreen(SCR_SYNC);
    }
    if (!scrEntered) {
      scrEntered = true; restartList();
      if (scr != SCR_MENU) idleScenes::on = false;
      switch (scr) {
        case SCR_CHASE:    lumenChase::enter();  break;
        case SCR_LAVA:     lava::enter();   break;
        case SCR_TRACER:   tracer::enter(); break;
        case SCR_MUSIC:    music::enter();  break;
        case SCR_RECALL:   recall::enter(); break;
        case SCR_SUMMIT:   summitPutt::enter(); break;
        case SCR_DRAW:     quickDraw::enter();   break;
        case SCR_RAILCHECK: railCheck::enter(); break;
        case SCR_METER:    contactMeter::enter();  break;
        case SCR_RAINBOW:  rainbowPlay::enter(); break;
        case SCR_CAL:      calibrate::enter();  break;
        case SCR_CONFIRM:  confirm::enter(); break;
        case SCR_CHARGE:   chargeScreen::enter(); break;
        case SCR_NAMETYPE: textEntry::enter(); break;
        case SCR_WIFI:     wifiSetup::enter(); break;
        case SCR_BRIGHT:   onLeave = applyBrightness; break;
        case SCR_VOLUME:   onLeave = applyVolume; break;
        case SCR_UPDATE:   upd::enter();    break;
        case SCR_NETSTAT:  wifiStatus::enter(); break;
        case SCR_SYNC:     scoreSync::enter(); break;
        case SCR_BOARD:    scoreSync::board::enter(); break;
        default: break;
      }
      now = millis();     // an enter() can draw, play a jingle or use the network: the screen's
                          // first tick must not run on a clock older than the times enter() saved
    }

    if (console::ledTest) console::ledTestTick(now, fresh);    // v7.5.1: the console's LED test owns the strips
    else switch (scr) {
    case SCR_MENU: {
      rails::watch(now);
      if (rails::state == rails::ST_NEED_CAL) { idleScenes::on = false; calibrate::begin(true, SCR_MENU); break; }
      if (tapRescue(now)) { idleScenes::on = false; calibrate::begin(false, SCR_MENU); break; }
      // v9.0.0: on USB power with a battery and no ball, the charge screen takes over
      if (!present && ballOffSince && now - ballOffSince >= 1500 && usbConnected() && battery::valid) {
        idleScenes::on = false; goScreen(SCR_CHARGE); break;
      }
      if (!present && (idleScenes::on || (ballOffSince && now - ballOffSince >= 1500))) {
        if (!idleScenes::on) idleScenes::start(now);            // v8.0.0: no ball -> the attract scenes
        idleScenes::tick(now);
        break;
      }
      if (idleScenes::on) { idleScenes::stop(); cue(CUE_PLACE, 880, 60); restartList(); }
      if (present && offEndCount >= 3 && !askedToRecalibrate && rails::state == rails::ST_OK) {
        askedToRecalibrate = true;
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
        else if (pick == 4) { gamesPage = 1; restartList(); }
        else if (pick == 5) goScreen(SCR_MENU);
      } else {
        int pick = listMenu(now, "MORE GAMES", GAMES2_ITEMS, N_GAMES2);
        if (pick == 0) goScreen(SCR_MUSIC);
        else if (pick == 1) goScreen(SCR_TRACER);
        else if (pick == 2) goScreen(SCR_DRAW);
        else if (pick == 3) goScreen(SCR_RAINBOW);
        else if (pick == 4) { gamesPage = 0; restartList(); }
      }
      break; }

    case SCR_RECALL: recall::tick(now); break;

    case SCR_LAVA:   lava::tick(now);   break;
    case SCR_TRACER: tracer::tick(now); break;
    case SCR_MUSIC:  music::tick(now);  break;
    case SCR_SUMMIT: summitPutt::tick(now); break;
    case SCR_DRAW:   quickDraw::tick(now);   break;
    case SCR_CHASE:   lumenChase::tick(now);   break;
    case SCR_RAINBOW: rainbowPlay::tick(now); break;
    case SCR_CAL:     calibrate::tick(now);   break;
    case SCR_RAILCHECK: railCheck::tick(now); break;
    case SCR_METER:   contactMeter::tick(now);   break;
    case SCR_CONFIRM: confirm::tick(now); break;
    case SCR_CHARGE:  chargeScreen::tick(now); break;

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
      if (ls.hover >= 0) strip.setRearMode(ls.hover == 1 ? LedStrips::REAR_OFF : LedStrips::REAR_MIRROR);
      if (pick >= 0) {
        settings.rearStripOff = (pick == 1) ? 1 : 0; saveSettings();
        cue(settings.rearStripOff ? CUE_OFF : CUE_ON);
        goScreen(SCR_DEVICE);
      }
      break; }

    case SCR_TOOLS: {
      int pick = listMenu(now, "TOOLS", TOOLS_ITEMS, 6);
      if (pick == 0) calibrate::begin(false, SCR_TOOLS);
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
        else if (pick == 4) { resetPage = 1; restartList(); }
        else if (pick >= 0) confirm::ask(confirm::A_RESET, RESET_ARG[pick], "RESET SCORES?", RESET_ITEMS[pick], true, SCR_TOOLS);
      } else {
        int pick = listMenu(now, "RESET WHICH SCORES?", RESET2_ITEMS, 4);
        if (pick == 3) { resetPage = 0; restartList(); }
        else if (pick >= 0) confirm::ask(confirm::A_RESET, RESET2_ARG[pick], "RESET SCORES?", RESET2_ITEMS[pick], true, SCR_TOOLS);
      }
      break; }

    case SCR_BRIGHT: {
      int pick = listMenu(now, "BRIGHTNESS", BR_ITEMS, 6);
      // live preview: hovering changes brightness immediately
      if (ls.hover >= 0) strip.setBrightness(allowedBrightness(BR_VALS[ls.hover]));
      if (pick >= 0) { settings.brightness = BR_VALS[pick]; saveSettings(); goScreen(SCR_SETTINGS); }
      break; }

    case SCR_VOLUME: {
      static int heard = -1;
      int pick = listMenu(now, "VOLUME", VOL_ITEMS, VOLUME_STEPS);
      if (pick >= 0) {
        settings.volume = pick; saveSettings(); applyVolume(); cue(CUE_VOLUME, 880, 120); heard = -1;
        goScreen(SCR_SETTINGS);
      } else if (ls.hover != heard) {              // v8.0.0: hear each step as the ball reaches it
        heard = ls.hover;
        if (heard >= 0) {
          uint8_t keep = settings.volume; settings.volume = (uint8_t)heard;
          ampEnable(bus5V && heard > 0); cue(CUE_VOLUME, 880, 160);
          settings.volume = keep;
        }
      }
      break; }

    case SCR_NAME: {
      int pick = listMenu(now, settings.name, NAME_ITEMS, 4);
      if (pick == 0) {
        snprintf(settings.name, sizeof(settings.name), "%s-%s", ADJ[random(0, 12)], NOUN[random(0, 12)]);
        settings.name[15] = 0; saveSettings();
      }
      else if (pick == 1) goScreen(SCR_NAMETYPE);
      else if (pick == 2 || pick == 3) goScreen(SCR_DEVICE);
      break; }

    case SCR_NAMETYPE: textEntry::tick(now); break;
    case SCR_NOTE: note::tick(now); break;

    case SCR_WIFI: wifiSetup::tick(now); break;

    case SCR_UPDATE: upd::tick(now); break;
    case SCR_NETSTAT: wifiStatus::tick(now); break;
    case SCR_SYNC:  scoreSync::tick(now); break;
    case SCR_BOARD: scoreSync::board::tick(now); break;

    case SCR_ABOUT: {
      static uint32_t lastAbout = 0, lfA = 0;
      if (now - lfA >= 25) { lfA = now; strip.show(); }
      if (now - lastAbout >= 1000) {
        lastAbout = now;
        char ip[20], l3[40], rl[56], osl[40];
        snprintf(ip, sizeof ip, "%s", WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString().c_str() : "no wifi");
        int pct = battery::pctShown();
        if (pct >= 0) snprintf(l3, sizeof l3, "battery %d%%%s", pct, charging() ? " charging" : usbConnected() ? " on USB" : "");
        else          snprintf(l3, sizeof l3, "no battery found");
        if (rails::active >= 0) snprintf(rl, sizeof rl, "rails: set %d of %d saved", rails::active + 1, rails::used());
        else if (rails::state == rails::ST_OPEN) snprintf(rl, sizeof rl, "rails: none found");
        else snprintf(rl, sizeof rl, "rails: not calibrated");
        oled.clearBuffer();
        oled.setFont(u8g2_font_6x10_tr);
        drawCentered(settings.name, 10);
        snprintf(osl, sizeof osl, "%s %s", OS_NAME, FW_VERSION);      // "TiltRail OS v8.0.1 G2" is 21 letters:
        drawCentered(oled.getStrWidth(osl) <= 128 ? osl : FW_VERSION, 22);  // a full line. Longer: the version alone
        drawCentered(ip, 34);
        drawCentered(l3, 46);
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
        drawCentered(foot[(now / 2500) % nf], 62);
        oled.sendBuffer();
      }
      break; }

    default: break;
    }
  }
  currentJob = JOB_IDLE;
  loopBeatMs = millis();                                           // v7.5.2: the guard's heartbeat
  delayMicroseconds(500);
}
