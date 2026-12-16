# Changes

## v9.3.0

**New**

- **Ship Mode** (Settings > Device) gets TiltRail ready for a parcel. It uses up the battery's extra charge with a light show, erases your scores, names, WiFi and settings, and then sleeps until USB power comes. Nothing else wakes it.
- TiltRail can be [played in a browser](https://andy-hale.github.io/TiltRail/play/).

**Games**

- Sounds no longer stop the lights and the ball for a moment.
- Lumen Chase: the clock goes on while the ball is lifted. Zones of 6 and 4 LEDs are no longer lit one LED too wide.
- Quick Draw: lifting the ball before the light appears is a false start.
- Summit Putt: a ball that trembles on the edge of the green counts as one stroke.
- Music, Echo: 15 seconds without a note count as a mistake, also when the ball rests.
- Music, Rhythm: another song starts at the slowest speed again.
- Tracer: the follower has at least 3 seconds to take over the device.
- After a round of Lumen Chase, Lava, Recall or Music, hold the ball on the green light to play again. A ball that is left on the rails no longer starts a new round.
- On a G2, Rainbow Play and Recall now play the same notes as on an E2.

**More reliable**

- With an empty battery, plugging in USB always wakes the device. Once it could fail.
- A bump in a bag wakes it for 30 seconds instead of 5 minutes, and only the first one makes a sound.
- Calibrate asks again when the ball is at the wrong end. It used to save a mirrored calibration.
- WiFi Setup says whether the password was right, and the router now shows the device's name.
- On bad WiFi a request gives up after a few seconds. It could hold the device for two minutes.
- Rail Check no longer counts it as a fault when you lift the ball.

**Removed**

- Uploading from the Arduino IDE over WiFi, because it had no password. USB and Check Update still work.
- The old sensing mode "RAW" and the code for a fuel gauge chip that the board doesn't have.

**For makers**

- The sketch is now split into files by topic. [README.md](README.md) lists them and tells how to add a game.
- The simulator, the tests and the release tools are in the repository.
- `DEVICE` is `DEV_E2` unless you change it. For a G2 set `DEV_G2`.

Earlier versions are on the [releases page](https://github.com/Andy-Hale/TiltRail/releases).
