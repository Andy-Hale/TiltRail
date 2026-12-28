# TiltRail

TiltRail is a handheld electronic balance game. A steel ball rolls on two 3D-printed rails that sense its position. LEDs beside the rails and a small screen turn that into games. You hold a handle at each end and tilt the game to roll the ball.

<!-- To show a photo of the E2 here: save it as docs/images/tiltrail-e2.jpg, then delete this line and the line with the arrow below.
![A TiltRail E2 with its steel ball](docs/images/tiltrail-e2.jpg)
-->

**Status:** The TiltRail E2 hardware has been released and is the best way to experience TiltRail. It adds a speaker in a sealed box for much improved audio. Its print files, model source and parts list are in [`hardware/E2`](hardware/E2). The [E2 assembly guide](https://andy-hale.github.io/TiltRail/e2-assembly/) takes you through the build with 3D pictures and photos. The earlier [G2](#g2-the-lighter-model-with-a-buzzer) uses a buzzer; it is finished and stays here, but it is no longer developed. TiltRail OS runs on both.

## Play it in your browser

[![TiltRail in the browser: two hands hold it in the air and tilt it, playing Lumen Chase](docs/images/play.jpg)](https://andy-hale.github.io/TiltRail/play/)

**[Try it here](https://andy-hale.github.io/TiltRail/play/)**, with nothing to install. The page runs the real firmware, with its lights and sounds. Lift TiltRail with both hands to wake it, then tilt it in the air to roll the ball.

## What makes TiltRail special?

There's no camera and no row of sensors watching the ball: the 3D-printed rails *are* the sensor. They're printed in conductive plastic, and the steel ball connects them like the wiper in a volume knob, so the voltage on one rail tells exactly where the ball is. The method is published in [Ball-Sweep Rails](https://github.com/Andy-Hale/ball-sweep-rails). There are no buttons or other ways to interact with TiltRail; all user input is via ball positioning along the rails or by lifting the ball.

![The steel ball joins the two rails like the wiper of a potentiometer](docs/images/how-it-senses.png)

## Games

- **Lumen Chase** (1 player): Roll the ball into the lit section and hold it there for a second to score. Sections get smaller and worth more points as the 70-second clock runs down!
- **Lava** (1 player): Keep the ball off the lava! Red and orange sections are molten; the dark ground is safe. The ground keeps shifting, and every 20 seconds a new wave makes it harder.
- **Music** (1 player): Each lit section of the rail is a note. Roll to the bright note to play the song. Six traditional songs and three ways to play: Play Along, Echo and Rhythm.
- **Summit Putt** (1 player): Stop the ball on the green. Every time the ball rolls onto the green counts as a stroke, so rolling past it costs you. Nine holes: smooth control beats speed!
- **Recall** (1 player): Four colored pads light up in a sequence, each with its own note. Roll the ball into them in the same order. Each round adds one step, and the first mistake ends the game.
- **Tracer** (2 players): Roll a 20-second path, then pass TiltRail to your buddy, who follows it as the LEDs replay it. Play as a team or against each other.
- **Quick Draw** (2 players): Hold the ball still on the center light. As soon as a light appears on one side, race the ball to it. Take turns; the fastest total over five rounds wins.
- **Rainbow Play**: No goal and no score. Just roll the ball for a light and sound show.

## What is here

| Folder | What it holds |
|---|---|
| [`firmware/`](firmware/TiltRailOS) | TiltRail OS: one Arduino sketch for every device, with a guide for makers, a simulator and tests |
| [`hardware/E2/`](hardware/E2) | The E2 handheld (speaker sound): print files, model source and parts list |
| [`hardware/G2/`](hardware/G2) | The G2 handheld (buzzer sound), the earlier model: print files, CAD and parts list |
| [`hardware/pcb/`](hardware/pcb) | The control board: KiCad project, Gerbers and ordering guide |
| [`docs/`](docs) | The assembly guides for the E2 and the G2, and the version for the browser |

## Before you build

An E2 is a big project. Check these first:

- **A large printer that prints two materials at once.** The rail module is one print: conductive PLA rails inside a PLA or HTPLA body. The rail module, the body and the pan each need a bed of about 300 × 290 mm. Most hobby printers are 256 mm or smaller. The other parts fit on about 250 × 250 mm.
- **A battery pack.** The E2 uses a ready-made, protected 21700 pack with its wires already attached. You solder an XT30 plug onto it: see [Battery](hardware/E2/README.md#battery). If you have a battery spot welder, you can [weld the pack yourself](hardware/E2/README.md#option-weld-the-pack-yourself) instead.
- **A board order.** JLCPCB makes and assembles the board. Delivered to Oregon in November 2026, 5 boards cost about $391 ($78 each) and 10 about $527 ($53 each). Sharing an order with friends or your makerspace saves a lot ([prices](hardware/pcb/jlcpcb/ORDERING.md#5-what-it-should-cost)).
- **Time.** About 58 hours of printing in five jobs, at slow settings, and about 10 hours of hands-on work, spread over at least two days so that glue can dry.
- **Skills.** Soldering small wires, pressing in heat-set inserts and crimping JST connectors.
- **Battery care.** Work on the pack on a non-flammable surface, away from metal, and never charge a damaged or swollen cell.

## Build an E2

1. **Order the board.** Follow [`hardware/pcb/jlcpcb/ORDERING.md`](hardware/pcb/jlcpcb/ORDERING.md).
2. **Print the parts and buy the rest.** See [`hardware/E2/README.md`](hardware/E2/README.md) and the parts list: [`BOM.md`](hardware/E2/BOM.md), or [`BOM.xlsx`](hardware/E2/BOM.xlsx) as a spreadsheet.
3. **Assemble it.** Follow the [E2 assembly guide](https://andy-hale.github.io/TiltRail/e2-assembly/): 38 steps with moving 3D pictures and photos, from cleaning up the prints to the first game. It runs in your browser, on a computer or a phone.
4. **Load the firmware.** The guide does this in step 19, on the bare board. The settings are also below.

[![The E2 assembly guide: a 3D picture of an LED strip being soldered, with photos of the same step](docs/images/e2-assembly-guide.png)](https://andy-hale.github.io/TiltRail/e2-assembly/)

## Firmware

Open `firmware/TiltRailOS/TiltRailOS.ino` in the Arduino IDE. Keep the other files of that folder beside it.

- Boards Manager: **esp32 by Espressif Systems**, version 3.x (built with 3.3.12).
- Library Manager: **U8g2** (built with 2.36.19).
- Near the top of the sketch, set `#define DEVICE` to `DEV_G2` for a G2. It is `DEV_E2` at first.
- Tools menu: Board **ESP32S3 Dev Module**, USB CDC On Boot **Enabled**, Flash Size **16MB**, Partition Scheme **16M Flash (3MB APP/9.9MB FATFS)**, PSRAM **OPI PSRAM**.

A new device asks you to calibrate the rails the first time it starts. Later versions come over WiFi: **Settings > Online > Check Update**.

Would you like to change something, or add a game of your own? The [guide for makers](firmware/TiltRailOS/README.md) shows where things are. What is new in each version is in the [list of changes](firmware/TiltRailOS/CHANGELOG.md).

## Cleaning

Increased contact resistance between the ball and rails will cause the ball position detection to drift.  It can be recovered by cleaning the ball and rails with alcohol. There are two causes of increased contact resistance: Gameplay (rail friction) and environmental (mostly oil transferred from skin via the ball). Wipe the ball and rails with isopropyl alcohol every 15-30 minutes of gameplay, or when ball position detection is affecting gameplay. **Settings > Tools > Rail Check** tests the rails and tells you when they need wiping.

## Next Development Work

The focus is on improved ball position detection over time. Proposed tests include adjusting layer height of the conductive filament rails during FDM printing, adding a resistor to the pickup rail to reduce the contact resistance component of the overall position signal, and testing graphene based conductive rail material ().

## Sending TiltRail by parcel

**Settings > Device > Ship Mode** gets a TiltRail ready for a courier. It uses up the battery's extra charge with a slow light show, because lithium batteries should travel about a quarter full. From a full battery that takes about 4 hours. Then it erases your scores, names, WiFi and settings, and sleeps until somebody plugs in USB power. No bump on the way can switch it on.

## G2: the lighter model with a buzzer

![A TiltRail G2 with its steel ball](docs/images/tiltrail-g2.jpg)

The G2 came before the E2. It plays the same games on the same board, rail module, end blocks and handles, but it has no speaker: its sound comes from the board's buzzer, which is a bit harsh. In return it is lighter, quicker to print and cheaper to build, because it has a small belly under the rails in place of the E2's deep pan and speaker box.

The G2 is finished, and its files stay here, but it is no longer developed.

- Print files, CAD and parts list: [`hardware/G2`](hardware/G2)
- [G2 assembly guide](https://andy-hale.github.io/TiltRail/g2-assembly/): 37 steps, each with a 3D view you can turn
- Firmware: set `#define DEVICE` to `DEV_G2`

[![The G2 assembly guide](docs/images/g2-assembly-guide.png)](https://andy-hale.github.io/TiltRail/g2-assembly/)

## How it got here

| First test | With an LED strip | The whole circuit on a breadboard |
|---|---|---|
| ![Two printed rails, a ball and alligator clips](docs/images/history-1-first-test.jpg) | ![Rails with an LED strip and an ESP32](docs/images/history-2-led-strip.jpg) | ![Breadboard, battery, speaker and rails with two strips](docs/images/history-3-breadboard.jpg) |

## Credits

- Built by Andrew Hale, with AI assistance (Claude, by Anthropic).
- Interface sounds on speaker devices: the "Zen" set of [UI SFX](https://uisfx.com), public domain (CC0).
- The text on the display is drawn by [U8g2](https://github.com/olikraus/u8g2) (BSD).
- The 3D views in the assembly guides use [three.js](https://threejs.org) (MIT).
- The hands in the browser version are a model from [WebXR Input Profiles](https://github.com/immersive-web/webxr-input-profiles) (MIT).

## License

| Content | License | File |
|---|---|---|
| Firmware and other code (`firmware/`) | MIT | [LICENSE](LICENSE) |
| Hardware: printed parts, CAD, circuit board (`hardware/`) | CERN Open Hardware Licence v2, Permissive (CERN-OHL-P-2.0) | [LICENSE-HARDWARE](LICENSE-HARDWARE) |
| Documents and pictures (`docs/`, the README files) | MIT or CERN-OHL-P-2.0, as you prefer | both |

Copyright (c) 2026 Andrew Hale.
