# TiltRail

It is a handheld electronic balance game. A steel ball rolls on two 3D-printed rails that sense its position. LEDs beside the rails and a small screen turn that into games. You play by holding the handle at each end and tilting the system to roll the ball.

![A TiltRail G2 with its steel ball](docs/images/tiltrail-g2.jpg)

**Status:** The G2 (buzzer version of TiltRail) hardware is complete and is fun to play, but the buzzer audio is a bit unpleasant. The E2 (speaker version of TiltRail) prototype is being developed and built. TiltRail OS v9.0.0 was recently developed to support both versions. My goal is to finish E2 hardware development soon, so that I can produce several E2 as holiday gifts.

## What makes TiltRail special?
There is no camera or row of sensors to judge the ball's position, the 3D printed rails ARE the sensor. 

## Games
- Lumen Chase: Move the ball to an illuminated section of track and dwell within it to earn points. Sections get smaller and worth more points as the timer ticks away!
- Lava: Keep the ball away from the lava! The track lights up red/orange in molten areas, and stays green or unlit in safe areas.
- Music: Each section of the track plays a note. Move the ball to the illuminated notes at the right time to play a song.
- Summit Putt: Move the ball to a graceful stop in the middle of an illuminated section of rail. Passing the center incurs strokes, so this game is about smooth control instead of speed!
- Recall: Sections of the rail illuminate in order. Move the ball to the same locations, in the same order, without guidance. Each round, one additional section is added to the sequence.
- Tracer: Record a ball movement pattern, pass the TiltRail rig to your buddy, and the LED's play back your recording. Can your buddy match it? Score based on quality of tracing!
- Quick Draw: Hold the rail absolutely still, as soon as one side lights up, get the ball there as fast as possible!
- Rainbow Play: It's all about vibes and colors! There's no goal or scoring, just roll the ball for a light and sound show.

## What is here

| Folder | What it holds |
|---|---|
| [`firmware/`](firmware/TiltRailOS) | TiltRail OS: one Arduino sketch for every device |
| [`hardware/G2/`](hardware/G2) | The G2 handheld (buzzer sound): print files, CAD and parts list |
| [`hardware/pcb/`](hardware/pcb) | The control board: KiCad project, Gerbers and ordering guide |
| [`docs/`](docs) | The G2 assembly guide |

The E2 (speaker version of TiltRail) hardware is still in development. Its files will be added when it is final.

## Build a G2

1. **Order the board.** Follow [`hardware/pcb/jlcpcb/ORDERING.md`](hardware/pcb/jlcpcb/ORDERING.md).
2. **Print the parts and buy the rest.** See [`hardware/G2/README.md`](hardware/G2/README.md) and the parts list: [`BOM.md`](hardware/G2/BOM.md), or [`BOM.xlsx`](hardware/G2/BOM.xlsx) as a spreadsheet.
3. **Assemble it.** Follow the [G2 assembly guide](https://andy-hale.github.io/TiltRail/g2-assembly/): 37 steps, each with a 3D view you can turn.
4. **Load the firmware.** This is step 20 of the guide. The settings are below.

[![The G2 assembly guide](docs/images/g2-assembly-guide.png)](https://andy-hale.github.io/TiltRail/g2-assembly/)

## Firmware

Open `firmware/TiltRailOS/TiltRailOS.ino` in the Arduino IDE. Keep the `src` folder beside it.

- Boards Manager: **esp32 by Espressif Systems**, version 3.x (built with 3.3.12).
- Library Manager: **U8g2** (built with 2.36.19).
- Near the top of the sketch, set `#define DEVICE` to `DEV_G2` for a G2. `DEV_BENCH` is a bare board on the bench.
- Tools menu: Board **ESP32S3 Dev Module**, USB CDC On Boot **Enabled**, Flash Size **16MB**, Partition Scheme **16M Flash (3MB APP/9.9MB FATFS)**, PSRAM **OPI PSRAM**.

A new device asks you to calibrate the rails the first time it starts.

## How the sensing works

The rails are printed in conductive plastic, and the ball joins them like the wiper of a volume knob. The method is published in [Ball-Sweep Rails](https://github.com/Andy-Hale/ball-sweep-rails).

## Cleaning

If the ball or rails get dirty (especially finger oils or dust), the ball detection accuracy becomes poor. The ball and rails must be cleaned with alcohol periodically. TiltRail OS includes a Tool that can detect dirty rails and prompt the user to clean them.

## How it got here

| First test | With an LED strip | The whole circuit on a breadboard |
|---|---|---|
| ![Two printed rails, a ball and alligator clips](docs/images/history-1-first-test.jpg) | ![Rails with an LED strip and an ESP32](docs/images/history-2-led-strip.jpg) | ![Breadboard, battery, speaker and rails with two strips](docs/images/history-3-breadboard.jpg) |

## Credits

- Built by Andrew Hale, with AI assistance (Claude, by Anthropic).
- Interface sounds on speaker devices: the "Zen" set of [UI SFX](https://uisfx.com), public domain (CC0).
- The 3D view in the assembly guide uses [three.js](https://threejs.org) (MIT).

## License

| Content | Licence | File |
|---|---|---|
| Firmware and other code (`firmware/`) | MIT | [LICENSE](LICENSE) |
| Hardware: printed parts, CAD, circuit board (`hardware/`) | CERN Open Hardware Licence v2, Permissive (CERN-OHL-P-2.0) | [LICENSE-HARDWARE](LICENSE-HARDWARE) |
| Documents and pictures (`docs/`, the README files) | MIT or CERN-OHL-P-2.0, as you prefer | both |

Copyright (c) 2026 Andrew Hale.
