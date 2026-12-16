# TiltRail OS simulator

Runs the real firmware on a computer, with a pretend TiltRail around it: the rails, the steel ball, a player's hands, the battery, the charger and the clock. The display is drawn by the real U8g2 library, so every text is where it is on the device.

## Run it

You need arduino-cli with the U8g2 library, a C++ compiler and python3. A Mac or Linux will do.

```
./build.sh                  # compile the E2's firmware for this computer
./run.sh e2                 # play every scenario (a few minutes)
./run.sh e2 recall          # play one
build/sim_e2                # list them
```

For the G2, use `./build.sh g2` and `./run.sh g2`. `s3` is the bare board on a workbench.

After a run of every scenario, open `build/out_e2/index.html`: it shows each screen they stopped at. The E2's sounds are there as WAV files.

## Read the result

Each scenario prints a line like this:

```
recall: 36 checks, 0 failed, 0 findings | ...
```

- **failed:** something the scenario expects didn't happen.
- **findings:** mistakes that every scenario watches for, such as text that runs off the display, or a `loop()` so slow that the game stands still.

## Write a scenario

A scenario plays like a person and checks what happens:

```cpp
SCENARIO(chase) {
  bootCalibrated(21);                                  // start with the ball on LED 21
  check(openGame(LUMEN_CHASE), "Lumen Chase opens");   // roll to it in the menus
  ...
}
```

Put it in the `test_*.h` file it fits. `player.h` has the functions to play with: `place`, `lift`, `tilt`, `goTo`, `pick`, `run`, `runUntil`, `drew` and `snap`.

## The files

| File | What it holds |
|---|---|
| `world.h` | The pretend TiltRail and its clock. The [web version](../../web) uses it too |
| `mock/` | Stand-ins for the Arduino and ESP32 libraries |
| `player.h` | Plays the firmware, checks it, takes pictures |
| `test_*.h` | The scenarios |

## What it can't tell you

- **WiFi, updates, Score Sync:** the scenarios set the answers of GitHub and the leaderboard (`world::manifest`, `world::postAnswer`, `world::boardsText`). Downloading and signing are not run here. `tests/crypto` checks how scores are signed.
- **Dirty rails:** `world::rail.dirt` goes from 0 (clean) to 1 (the first G2 before its first wipe with alcohol). The numbers come from that one device.
- **Real hands:** the simulated player is steadier than a person.
- **Brightness, heat and loudness** need the real device.
