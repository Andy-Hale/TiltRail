# TiltRail OS simulator

Runs the real firmware on a computer. The simulator supplies what is missing: the rails, the steel ball, a player's hands, the battery, the charger and the clock. The screen is drawn by the real U8g2 library, so text position is exact.

## Run it

You need arduino-cli with the esp32 core and the U8g2 library, a C++ compiler and python3. A Mac or Linux will do.

```
./build.sh e2                          # compile the E2's firmware for this computer
./run.sh e2                            # play every scenario (about 4 minutes)
./run.sh e2 recall                     # play one scenario
build/sim_e2                           # list the scenarios
python3 sheet.py build/out_e2 recall   # one picture with every screen of that scenario (needs Pillow)
```

Use `g2` for the G2 and `s3` for a bare board on the bench.

## Read the result

Each scenario prints one line:

```
lava_good: 2713 checks, 0 failed, 0 findings | ...
```

- **failed:** something a scenario expects did not happen.
- **findings:** text runs off the screen, or a shape has no size.

## Write a scenario

A scenario is a short function that plays like a person and checks what happens:

```cpp
static void sc_chase() {
  bootCalibrated(21);                                  // start up with the ball on LED 21
  check(openGame(0, SCR_CHASE), "Lumen Chase opens");  // roll to it in the menus
  ...
}
```

Add it to the list in `more_scenarios.inc`. `sim_core.h` holds the world and the player (`place`, `lift`, `tilt`, `goTo`, `run`, `runUntil`, `snap`).

## What is pretend

- **Dirty rails:** `simw::rail.dirt` goes from 0 (clean) to 1 (the first G2 before its first alcohol wipe). The numbers come from that one device, so they are a guide.
- **Updates and Score Sync:** the scenario supplies GitHub's and the leaderboard's answers (`simw::manifest`, `simw::postAnswer`, `simw::boardsText`). Downloading, checking and signing are not run here.
- **Sound:** the `sounds` scenario saves each of the E2's sounds as a WAV file. The real speaker plays the low notes more softly.
- **Not modeled:** LED brightness, WiFi and the charger chip. The simulated player is also steadier than a person.
