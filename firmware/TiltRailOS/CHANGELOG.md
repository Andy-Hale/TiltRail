# Changes

## v9.3.0

**New**

- **Ship Mode** (Settings > Device) gets TiltRail ready for a parcel. It uses up the battery's extra charge with a light show, erases your scores, names and WiFi, and then sleeps until USB power comes. Nothing else wakes it.
- TiltRail can be [played in a browser](https://andy-hale.github.io/TiltRail/play/).

**Games**

- Sounds no longer stop the lights and the ball for a moment.
- Lumen Chase: the clock goes on while the ball is lifted.
- Quick Draw: lifting the ball before the light appears is a false start.
- Summit Putt: a ball that trembles on the edge of the green counts as one stroke.
- Music, Echo: 15 seconds without a note count as a mistake, also when the ball rests.
- After a round, hold the ball on the green light to play again. A ball that is left on the rails no longer starts a new round.

**More reliable**

- With an empty battery, plugging in USB always wakes the device. Once it could fail.
- A bump in a bag wakes it for 30 seconds instead of 5 minutes, and only the first one makes a sound.
- Calibrate asks again when the ball is at the wrong end. It used to save a mirrored calibration.
- WiFi Setup says whether the password was right. On bad WiFi the device stands still for about 10 seconds at most. It could be two minutes.

**Removed**

- Uploading from the Arduino IDE over WiFi, because it had no password. USB and Check Update still work.
- The old sensing mode "RAW" and the code for a fuel gauge chip that the board doesn't have.

**For makers**

- The sketch is now split into files by topic. [README.md](README.md) lists them and tells how to add a game.
- The simulator, the tests and the release tools are in the repository.
- `DEVICE` is `DEV_E2` unless you change it. For a G2 set `DEV_G2`.

Earlier versions are on the [releases page](https://github.com/Andy-Hale/TiltRail/releases).
