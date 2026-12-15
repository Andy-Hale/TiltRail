# TiltRail OS

The firmware of TiltRail, as one Arduino sketch. You can [try it in your browser](https://andy-hale.github.io/TiltRail/play/): that page runs this code.

## Put it on your TiltRail

1. Install the [Arduino IDE](https://www.arduino.cc/en/software). In its Boards Manager install **esp32 by Espressif Systems** (3.3.12 works), and in its Library Manager **U8g2** (2.36.19 works).
2. Open `TiltRailOS.ino`. Keep the other files of this folder beside it.
3. Near the top, choose your device: `#define DEVICE DEV_E2`.

   | `DEVICE` | For |
   |---|---|
   | `DEV_E2` | The E2, with a speaker |
   | `DEV_G2` | The G2, with a buzzer |
   | `DEV_BENCH` | A bare board on a workbench, with a speaker |

4. In the Tools menu set: Board **ESP32S3 Dev Module**, USB CDC On Boot **Enabled**, Flash Size **16MB**, Partition Scheme **16M Flash (3MB APP/9.9MB FATFS)**, PSRAM **OPI PSRAM**.
5. Upload. At its first start the device asks you to calibrate the rails.

Later versions come over WiFi: **Settings > Online > Check Update** installs the newest [release](https://github.com/Andy-Hale/TiltRail/releases).

## How it works

- **The ball.** A small task reads the rails 1,000 times a second. The rest of the code uses two values: `present` (is the ball on the rails?) and `ballPos` (where, from 0 at the left end to 42 at the right, the same numbers as the LEDs).
- **Screens.** A menu, a game or a message is a `Screen`: a name and up to three functions. `enter()` runs once when it opens, `tick()` 500 times a second, and `leave()` when another one opens. `goScreen()` opens one.
- **Nothing waits.** A `tick()` does a little and returns. If it waited, the ball, the lights and the sound would stand still.
- **Lights, display, sound.** Draw into `strip` and `oled`. `cue()` plays a sound, `beep()` a tone.

## The files

| | |
|---|---|
| **The device** | |
| `TiltRailOS.ino` | Starts everything and keeps it going |
| `board.h` | What is wired to which pin |
| `ball_sensing.h` | Where is the ball? |
| `rail_calibration.h` | Which rails are fitted, and what they read at their ends |
| `leds.h`, `display.h` | The two LED strips and the display |
| `sound.h`, `sound_speaker.h`, `sound_buzzer.h` | Sounds, for the speaker and for the buzzer |
| `src/zen_sounds.h` | Recordings for the speaker |
| `power.h`, `auto_sleep.h`, `motion_sensor.h` | Battery and charger, falling asleep, waking up |
| `settings.h` | What stays after power off |
| `hang_guard.h` | Restarts a program that has stopped, and says where it stopped |
| **What screens are made of** | |
| `screens.h` | Opening and closing them |
| `list_menu.h`, `confirm.h`, `text_entry.h` | Picking from a list, "are you sure?", and typing, all with the ball |
| `game_kit.h` | What several games share |
| **The screens** | |
| `games.h`, `game_*.h` | The games |
| `menus.h` | The menus |
| `idle_scenes.h`, `charge_screen.h` | What shows while nobody plays |
| `tool_*.h` | Calibrate, Rail Check and Contact Meter |
| `ship_mode.h`, `ship_lights.h` | Gets the device ready for a parcel |
| **Online** | |
| `internet.h` | Requests, downloads and signatures |
| `wifi_setup.h`, `wifi_status.h`, `updates.h` | WiFi and Check Update |
| `score_sync.h`, `leaderboard.h` | The public leaderboard |
| **For makers** | |
| `console.h`, `measurements.h` | Commands for the Serial Monitor |
| `tests/` | [A simulator](tests/sim) that plays the firmware on a computer |
| `web/` | The version for the browser |
| `tools/` | Scripts that make a release |

## Change something

Most numbers worth changing are at the top of their file, with their unit. A few examples:

| To change | Look at |
|---|---|
| How long a game of Lumen Chase takes | `GAME_MS` in `game_lumen_chase.h` |
| The songs | The notes at the top of `game_music.h` |
| How long to hold the ball to pick something | `PICK_MS` in `list_menu.h` |
| When the device falls asleep | `IDLE_MS` in `auto_sleep.h` |
| The choices of brightness and volume | `menus.h` |
| Pins, for your own board | `board.h` |

Then play all of it on your computer before you upload: see [the simulator](tests/sim).

### Add a game

1. Copy `game_rainbow_play.h`, the shortest one, to `game_my_game.h`. In the copy rename `rainbowPlay` to `myGame`, `RAINBOW_PLAY` to `MY_GAME`, and the two texts.
2. In `games.h`, include the new file and give it a line in `GAMES`:

   ```cpp
   {MY_GAME, ONE_PLAYER, nullptr},
   ```
3. Upload. Your game is under **Games > More Games**.

To keep a best score, pick a short key for it:

```cpp
if (score > bestScore("mygame", 0)) saveBestScore("mygame", score);      // 0: there is none yet
```

The third value in `GAMES` is a function that erases it, for **Reset Scores**.

If you change how an existing game gives points, also add a higher `rules` number to its line in `BOARDS` (`score_sync.h`). Your scores then stay out of the public leaderboard, where they wouldn't compare.

### Update the web version

`web/build.sh` compiles the sketch for the browser and puts the page into `docs/play`. It needs [Emscripten](https://emscripten.org).

### Release updates of your own

A device installs an update only if its signature fits the key in `internet.h`. To release your own version, make a pair of keys:

```bash
mkdir keys
openssl ecparam -name prime256v1 -genkey -noout -out keys/tiltrail_update_private_key.pem
openssl ec -in keys/tiltrail_update_private_key.pem -pubout -out keys/tiltrail_update_public_key.pem
```

Put the text of the public key into `UPDATE_KEY` in `internet.h` and the address of your repository into `RELEASES` in `updates.h`. Load that version over USB once. From then on:

1. Raise `FW_NUMBER` in `TiltRailOS.ino`.
2. Run `tools/build_all.sh v9.4.0`, with your number. Needs arduino-cli.
3. Run `tools/make_release.command v9.4.0`. It signs the files.
4. On GitHub make a release with the tag `v9.4.0`, and attach the files from `builds/v9.4.0/release`.

Never publish the private key. Git ignores the `keys` folder.

## When something is wrong

- **Serial Monitor:** at 115200 baud, type `h`. It lists commands for the rails, the battery, the LEDs, the sound and more.
- **CHECK JUMPERS while calibrating:** your rails have an unusual resistance. Set the board's jumpers by [this table](../../hardware/pcb/README.md#rail-excitation--r8-and-r9-are-jumper-chains).
- **The light isn't under the ball:** clean the ball and the rails with alcohol, then use **Settings > Tools > Calibrate**. If you can't pick anything, put the ball on the rails five times within 8 seconds while the main menu is open. That starts Calibrate too.
