// TiltRail in the browser. This is the real firmware for the E2, on the pretend device that the tests
// use (tests/sim/world.h), compiled to WebAssembly. index.html is the page around it: it draws the
// device, plays its sounds, and has the controls. build.sh builds it.
#include "../TiltRailOS.ino"
#include <emscripten.h>
#include "../tests/sim/world.h"

// What the page tells the device before every picture.
struct Controls {
  double passedMs;                            // since the last picture
  double tilt;                                // in degrees, to the right
  double ballOn, dropAt;                      // dropAt: the LED where the ball is put on
  double usb;
} controls;

EM_ASYNC_JS(void, nextPicture, (Controls* controls, const uint8_t* dots, int contrast, const uint8_t* strip, double tilt,
                                double ballAt, const int16_t* sound, int samples), {
  const answer = await Module.nextPicture({
    dots: HEAPU8.subarray(dots, dots + 128 * 64),
    contrast,
    strip: HEAPU8.subarray(strip, strip + 43 * 3),
    tilt,
    ballAt,
    sound: HEAP16.subarray(sound >> 1, (sound >> 1) + samples)
  });
  HEAPF64.set([answer.passedMs, answer.tilt, answer.ballOn, answer.dropAt, answer.usb], controls >> 3);
});
EM_JS_DEPS(page, "$UTF8ToString,$stringToNewUTF8");
EM_JS(void, keepSaved, (const char* text), { Module.keepSaved(UTF8ToString(text)); });
EM_JS(char*, savedBefore, (), { return stringToNewUTF8(Module.saved || ""); });
EM_JS(int, wokenBy, (), { return Module.wokenBy; });

// After this the page drops the device, and starts a new one with the same saved data.
EM_ASYNC_JS(void, sayGoodbye, (bool asleep, bool motionWakes), {
  Module.ended(asleep, motionWakes);
  await new Promise(() => {});
});
void world::fallAsleep(bool motionWakes) { for (;;) sayGoodbye(true, motionWakes); }
void world::restart() { for (;;) sayGoodbye(false, false); }
void world::problem(const char*, const char*) {}
void world::textDrawn(const char*, int, int, int, bool) {}

void showPicture() {
  const double PER_DEGREE = 13;               // how a tilt speeds up the ball, in LEDs per second squared
  static const uint8_t DARK[NUM_LEDS * 3] = {0};
  nextPicture(&controls, world::oledDots[0], world::oledOn ? world::oledContrast : 0,
              world::busLive ? strip.frontPixels() : DARK, world::tiltNow / PER_DEGREE, world::ball.x,
              world::sound.data(), (int)world::sound.size());
  world::sound.clear();
  world::serialLog.clear();

  world::hands.tilt = controls.tilt * PER_DEGREE;
  if (controls.ballOn && !world::ball.on) world::ball = {true, controls.dropAt, 0};
  if (!controls.ballOn) world::ball.on = false;
  world::usb = controls.usb;
  world::chg = world::usb && world::cell.percent < 100;

  static int writesSeen = 0;
  if (world::nvsWrites != writesSeen) keepSaved(world::savedText().c_str());
  writesSeen = world::nvsWrites;
}

// The firmware computes much faster than a TiltRail. So whenever it's ahead of the real time, it waits here.
void keepPace() {
  static double msAllowed = 0;
  while (world::us / 1000 >= msAllowed) {
    showPicture();
    msAllowed += controls.passedMs;
  }
}

int main() {
  // The rails are calibrated already, so that visitors can play at once.
  world::loadText("rails\tfp0\t2621\nrails\tmv0\t324\nrails\ta0\t3952.4\nrails\tb0\t506.7\nrails\tst0\t1\nrails\tact\t0\n");
  char* saved = savedBefore();
  world::loadText(saved);
  free(saved);

  const esp_sleep_wakeup_cause_t CAUSES[] = {ESP_SLEEP_WAKEUP_UNDEFINED, ESP_SLEEP_WAKEUP_EXT0, ESP_SLEEP_WAKEUP_EXT1};
  world::wakeCause = CAUSES[wokenBy()];
  world::rng.seed((uint32_t)(emscripten_random() * 4e9));
  world::cell.ampHours = 5;
  world::drag = 1.8;                          // it rolls less freely, because a mouse is clumsier than two hands
  world::recordSound = true;
  world::everyMs = keepPace;

  showPicture();                              // is USB plugged in, and the ball on?
  setup();
  for (;;) loop();
}
