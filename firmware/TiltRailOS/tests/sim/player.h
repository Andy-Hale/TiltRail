// Plays the firmware the way a person does, and checks what happens. The scenarios in the test_*.h
// files are written with these functions: put the ball on, tilt, roll to a menu item, look at the
// screen.
#pragma once
#include <fstream>
#include <set>
#include "world.h"
using world::ball;
using world::hands;

// SCENARIO(name) { ... } in one of the test files adds a scenario.
std::map<std::string, void (*)()> scenarios;
struct AddScenario {
  AddScenario(const char* name, void (*play)()) { scenarios[name] = play; }
};
#define SCENARIO(name) void scenario_##name(); AddScenario add_##name(#name, scenario_##name); void scenario_##name()
std::string scenarioName;

// ---- checks ----
int checks = 0, failed = 0;
void fail(const std::string& what) {
  failed++;
  printf("    FAIL: %s\n", what.c_str());
}
void check(bool ok, const std::string& what) {
  checks++;
  if (!ok) fail(what);
}

// Findings are mistakes that every scenario watches for: text that runs off the screen, a shape
// without a size, a loop() that takes so long that the game stands still. Each is reported once.
std::set<std::string> findings;
void finding(const std::string& what) {
  if (!findings.insert(what).second) return;
  printf("    FINDING: %s (screen: %s, at %.1f s)\n", what.c_str(), screen->name, world::us / 1e6);
}

std::set<std::string> drawnTexts;                        // "screen<tab>text", for drew()
bool drew(const char* text) {
  for (auto& drawn : drawnTexts) if (drawn.find(text) != std::string::npos) return true;
  return false;
}
void forgetTexts(const std::string& screenName) {        // so that drew() tells what the screen shows now
  for (auto it = drawnTexts.begin(); it != drawnTexts.end();) {
    if (it->rfind(screenName + "\t", 0) == 0) it = drawnTexts.erase(it);
    else ++it;
  }
}

namespace world {
  void problem(const char* kind, const char* detail) { finding(std::string(kind) + ": " + detail); }
  void textDrawn(const char* text, int x, int y, int width, bool clipped) {
    drawnTexts.insert(std::string(screen->name) + "\t" + text);
    for (const char* c = text; *c; c++) {
      if (*c < 32 || *c > 126) problem("not an ASCII text", text);
    }
    bool lettersFall = idleScenes::on && idleScenes::scene == 4;       // off the screen, on purpose
    if (clipped || lettersFall) return;
    if (x < 0 || x + width > 128 || y < 6 || y > 64) problem("text runs off the screen", text);
  }
}

// Sleep and restart end the firmware's run. A scenario catches them, and starts it again with boot().
struct Sleep { bool motionWakes; };
struct Restart {};
void world::fallAsleep(bool motionWakes) { throw Sleep{motionWakes}; }
void world::restart() { throw Restart(); }

// ---- running the firmware ----
std::function<void()> perLoop;                           // a scenario's own code, after every loop()
uint32_t loops = 0;
uint64_t longestLoopUs = 0;
float mostAmps = 0;

void oneLoop() {
  const uint32_t TOO_LONG_MS = 130;                      // (switching on the strips takes 100, drawing a message 25)
  const Screen* before = screen;
  uint64_t start = world::us;
  world::longJob = false;
  loop();
  uint64_t took = world::us - start;
  if (took > TOO_LONG_MS * 1000 && !world::longJob) {
    finding(std::string("everything stood still: ") + before->name + " to " + screen->name);
  }
  longestLoopUs = std::max(longestLoopUs, took);
  if (world::busLive) mostAmps = std::max(mostAmps, battery::ledAmps);
  loops++;
  if (perLoop) perLoop();
}
void run(uint32_t ms) {
  uint64_t end = world::us + (uint64_t)ms * 1000;
  while (world::us < end) oneLoop();
}
bool runUntil(const std::function<bool()>& done, uint32_t limitMs) {
  uint64_t end = world::us + (uint64_t)limitMs * 1000;
  while (world::us < end) {
    oneLoop();
    if (done()) return true;
  }
  return false;
}
void boot(esp_sleep_wakeup_cause_t cause = ESP_SLEEP_WAKEUP_UNDEFINED) {
  world::wakeCause = cause;
  world::releasePins();
  bus5V = false;                                         // a real start clears the whole memory
  ballOffSince = 0;
  setup();
}

// ---- the player's hands ----
void place(double x) {
  ball = {true, x, 0};
  world::tiltNow = 0;
  hands.seek = false;
  hands.tilt = 0;
}
void lift() { ball.on = false; }
void tilt(double a) { hands.seek = false; hands.tilt = a; }
void level() { tilt(0); }
void goTo(double x) { hands.seek = true; hands.goal = x; }

// ---- menus: item `item` of `count` ----
double itemCenter(int item, int count) {
  LedRange leds = itemLeds(item, count);
  return (leds.first + leds.last) / 2.0;
}
// Rolls to an item and waits until it is picked. True if `opened` is then true.
bool pick(int item, int count, const std::function<bool()>& opened, uint32_t limitMs = 9000) {
  goTo(itemCenter(item, count));
  bool picked = runUntil(opened, limitMs);
  while (picked && !entered) oneLoop();                  // the new screen opens in the next loop
  return picked;
}

// The places of the items in each menu, from left to right, and how many there are.
const int SET_IN_MAIN = 2;
enum { SET_DEVICE, SET_ONLINE, SET_BRIGHT, SET_TOOLS, SET_VOLUME, SET_BACK, SET_N };
enum { ONL_SYNC, ONL_UPDATE, ONL_STATUS, ONL_WIFI, ONL_BACK, ONL_N };
enum { TOOL_RESET, TOOL_UNDO, TOOL_CALIBRATE, TOOL_CHECK, TOOL_METER, TOOL_BACK, TOOL_N };
enum { DVC_REAR, DVC_NAME, DVC_SHIP, DVC_BACK, DVC_N };
enum { NAME_KEEP, NAME_CUSTOM, NAME_RANDOM, NAME_BACK, NAME_N };
enum { SYN_SEND, SYN_TAG, SYN_SWITCH, SYN_BACK, SYN_N };
int modePlace(int mode) {                                // of a way to play Music, in its menu
  int place = 0;
  while (place < 3 && music::MENU_MODES[place] != mode) place++;
  return place;
}
const int N_GAMES = 6;                                   // the items on the first page of the Games menu

int itemsOnPage(const LongList& list) {                  // with "More" and "< Back"
  int items = list.isLastPage() ? 1 : 2;
  for (int place = 0; list.itemAt(place) >= 0; place++) items++;
  return items;
}

bool openOnline(int item, const std::function<bool()>& opened) {       // from Settings or from Online
  if (isOpen(SETTINGS_MENU) && !pick(SET_ONLINE, SET_N, [] { return isOpen(ONLINE_MENU); })) return false;
  return pick(item, ONL_N, opened);
}
bool openGame(const Screen& game) {
  int number = 0;
  while (number < GAME_COUNT && &GAMES[number].screen != &game) number++;
  if (!pick(0, 4, [] { return isOpen(GAMES_MENU); })) return false;
  const LongList& list = gamesMenu::list;
  while (number >= 4 * (list.page + 1) && !list.isLastPage()) {
    int page = list.page;
    if (!pick(4, 6, [&] { return list.page == page + 1; })) return false;       // More Games
    run(1300);
  }
  return pick(number - 4 * list.page, itemsOnPage(list), [&] { return isOpen(game); });
}
// For perLoop: answers "are you sure?" as somebody who can read.
void confirmReader() {
  using namespace confirm;
  if (!isOpen(CONFIRM)) return;
  if (phase == ASK) goTo(yesPlace);
  else for (const Light& light : lights) if (light.on && light.color == order[step]) goTo(light.place);
}

// ---- what the strips show ----
int litPixels() {
  const uint8_t* levels = strip.frontPixels();
  int lit = 0;
  for (int i = 0; i < NUM_LEDS; i++) if (levels[i * 3] | levels[i * 3 + 1] | levels[i * 3 + 2]) lit++;
  return lit;
}

// ---- pictures and files, in the output folder ----
std::string outDir = "build/out";
void saveText(const std::string& name, const std::string& text) { std::ofstream(outDir + "/" + name) << text; }

// A picture of the display, the front strip and the ball. All pictures of a scenario are in <scenario>.html.
void snap(const std::string& label) {
  const int WIDTH = 264, HEIGHT = 158;
  static uint8_t image[HEIGHT][WIDTH][3];
  memset(image, 18, sizeof image);
  auto paint = [&](int x, int y, int w, int h, uint8_t red, uint8_t green, uint8_t blue) {
    for (int py = y; py < y + h; py++) {
      for (int px = std::max(x, 0); px < std::min(x + w, WIDTH); px++) {
        image[py][px][0] = blue;
        image[py][px][1] = green;
        image[py][px][2] = red;
      }
    }
  };
  paint(3, 2, 256, 128, 0, 0, 0);
  for (int y = 0; y < 64 && world::oledOn; y++) {
    for (int x = 0; x < 128; x++) if (world::oledDots[y][x]) paint(3 + x * 2, 2 + y * 2, 2, 2, 120, 215, 255);
  }
  const uint8_t* levels = strip.frontPixels();
  auto visible = [](uint8_t level) {                     // a camera's view: even level 1 shows
    return (uint8_t)(world::busLive && level ? 255 * std::pow(level / 255.0, 0.38) : 0);
  };
  for (int i = 0; i < NUM_LEDS; i++) {
    paint(2 + i * 6, 136, 5, 12, visible(levels[i * 3 + 1]), visible(levels[i * 3]), visible(levels[i * 3 + 2]));
  }
  if (ball.on) {
    int x = 4 + (int)(ball.x * 6 + 0.5);
    paint(x - 3, 150, 7, 6, 230, 230, 230);
    paint(x - 5, 151, 11, 4, 230, 230, 230);
  }

  static int number = 0;
  char name[200];
  snprintf(name, sizeof name, "%s_%03d.bmp", scenarioName.c_str(), number);
  struct __attribute__((packed)) {
    char type[2] = {'B', 'M'};
    uint32_t size = 54 + sizeof image, reserved = 0, start = 54, headerSize = 40;
    int32_t width = WIDTH, height = -HEIGHT;             // (below 0: the top row comes first)
    uint16_t planes = 1, bits = 24;
    uint32_t rest[6] = {0};
  } header;
  std::ofstream file(outDir + "/" + name, std::ios::binary);
  file.write((const char*)&header, sizeof header);
  file.write((const char*)image, sizeof image);

  std::ofstream page(outDir + "/" + scenarioName + ".html", number ? std::ios::app : std::ios::trunc);
  if (!number) {
    page << "<style>figure { display: inline-block; margin: 8px; font: 13px sans-serif }</style>\n"
         << "<h2>" << scenarioName << "</h2>\n";
  }
  page << "<figure><img src='" << name << "'><figcaption>" << label << "</figcaption></figure>\n";
  number++;
}

void saveSound(const std::string& name, const std::vector<int16_t>& samples) {           // as a WAV file
  struct __attribute__((packed)) {
    char riff[4] = {'R', 'I', 'F', 'F'};
    uint32_t size;
    char wave[8] = {'W', 'A', 'V', 'E', 'f', 'm', 't', ' '};
    uint32_t formatSize = 16;
    uint16_t format = 1, channels = 1;
    uint32_t rate = 22050, bytesPerSecond = 44100;
    uint16_t bytesPerSample = 2, bits = 16;
    char data[4] = {'d', 'a', 't', 'a'};
    uint32_t dataSize;
  } header;
  header.dataSize = (uint32_t)samples.size() * 2;
  header.size = header.dataSize + 36;
  std::ofstream file(outDir + "/" + name + ".wav", std::ios::binary);
  file.write((const char*)&header, sizeof header);
  file.write((const char*)samples.data(), header.dataSize);
}

// ---- what is saved in the device ----
// first_boot calibrates the rails and leaves the result in a file. The other scenarios start from it.
const char* const CALIBRATED = "nvs_calibrated.txt";
void saveNvs(const char* file) { saveText(file, world::savedText()); }
void loadNvs(const char* file) {
  std::ifstream in(outDir + "/" + file);
  world::loadText(std::string(std::istreambuf_iterator<char>(in), {}));
}
void bootCalibrated(double ballAt = 21, bool withBall = true) {
  loadNvs(CALIBRATED);
  if (withBall) place(ballAt);
  boot();
  check(isOpen(MAIN_MENU) && rails::state == rails::READY, "boots to the menu, calibrated");
  if (withBall) run(400);
}
