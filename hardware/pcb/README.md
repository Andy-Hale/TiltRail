# TiltRail control board

The board inside every TiltRail device. Its KiCad project is named `railgame-pro`, the board's working name.

- ESP32-S3-WROOM-1 (16 MB flash), USB-C for charging and programming.
- BQ24073 charger for one protected Li-ion cell (XT30 plug), and a 5 V boost that the firmware switches off in sleep.
- Rail sensor for conductive rails from about 0.6 to 140 kΩ, set with solder jumpers.
- Two WS2812-type LED strip outputs, SH1106 OLED and IMU on I2C, buzzer, and an I2S amplifier for a speaker.
- 110 × 45 mm, 2 layers, five M3 holes.
- Test pads: `TP1` GND, `TP2` 3V3, `TP3` 5V, `TP4` VBAT.

**Revision 0.0.** Boards of this revision are built and running. The text on the back of the board points to the Ball-Sweep Rails repository, which holds the sensing method.

![Top of the board](exports/railgame-pro_top.png)

## Files

| File or folder | What it is |
|---|---|
| `railgame-pro.kicad_pro`, `.kicad_sch`, `.kicad_pcb` | The KiCad 10 project: schematic and board |
| `lib/` | The few symbols and footprints KiCad does not ship |
| `jlcpcb/` | Gerbers, parts list and placement file for JLCPCB, with [`ORDERING.md`](jlcpcb/ORDERING.md) |
| `BOM.csv` | Every part, with the reason it is there |
| `exports/` | Pictures, a 3D model (STEP), the outline (DXF) and a dimension drawing (PDF) |

The rest of this page is the design notes.

## Power architecture

```
USB-C ──► bq24073 IN
          bq24073 OUT, 3.0–4.4 V ──► U2 AP2112K ──► +3V3   MCU, rail sensor, IMU, OLED
          bq24073 BAT ──┬── 21700 cell, XT30 plug (J7)
                        └──► U5 TPS61236P boost, enabled by IO5 ──► +5V   strips, amp, buzzer, level shifters
```

- **3.3 V is always on** while there is a cell or USB. The S3 runs from it, so
  it can sleep and wake on its own.
- **5 V exists only while firmware holds `IO5` HIGH.** In sleep the boost is
  off, and everything on the 5 V side — both strips, the amp, the buzzer, the
  level shifters — draws nothing. This replaced a separate seven-part LED power
  switch.
- **`R38` holds the boost off** at power-up and through deep sleep, when the
  S3's pins float.
- **One 3.3 V source, so USB can go in any time.** Charging and programming both
  come through `J1` into the charger, and `U2` is the only 3.3 V regulator. The
  bench's "one supply at a time" rule doesn't apply here. The one way to break
  that is the serial header `J5`: its 3V3 pin is an output, so connect only TX,
  RX and GND from a USB-serial adapter.

### Why the boost connects to the cell, not to the charger's OUT

The charger's internal switch between the cell and OUT is rated 4.5 A, and it
protects itself: if OUT sags more than about 250 mV below the cell for 250 µs,
it turns OUT off for 60 ms. That switch drops 50–100 mV per amp, and the boost
pulls ~4.3 A from the cell at the brightness cap — enough to trip it. Every
trip would cut the 3.3 V rail and reset the S3.

Wiring the boost to the cell keeps its current out of the charger entirely. The
bench rig has always been wired this way.

### Carrying the current

At the brightness cap the cell supplies up to ~4.8 A (at a low cell) and the
boost delivers ~3 A at 5 V. Three things are sized for that:

- **`J7` is an XT30**, the same plug already fitted to the KeepPower 21700 for
  the bench, so the cell moves between bench and board unchanged. Male half on
  the board, recessed female on the cell. It replaced a JST-PH, which is rated
  2 A. In KiCad's footprint **pad 2 is +**, matching the silkscreen.
- **The boost's switch node, `BOOST_SW`, carries the inductor current** — about
  6 A on average and 7 A at the peak, from a flat cell at the brightness cap.
  Keep it a short, wide patch of copper between `L1` and `U5` pin 2, not a track.
- **`+VBAT`, `+5V` and `BOOST_SW` are in a `HighCurrent` net class** with 2.0 mm tracks,
  about 15 °C of temperature rise at 4.8 A on standard 1 oz copper. Pouring
  them as copper zones is better still. `VSYS`, `VBUS_PROT` and `+5V_USB` are
  in `Power` (0.6 mm), which suits their 1.5 A or less.

### What this arrangement costs

- **The strips can't be powered down separately while audio plays** — the
  boost feeds both. Awake with the strips dark costs ~86 mA. In this game the
  strips are lit whenever it is awake, so this rarely matters.
- **The 3.3 V rail follows the cell at the very bottom.** At the ~100 mA the S3
  draws without WiFi, `U2` holds 3.3 V down to a ~3.35 V cell; below that the
  rail sags with the cell, and the S3 runs to ~3.0 V. The rail sensor is
  ratiometric, so position readings don't drift. Firmware should treat ~3.4 V
  on `VBAT_SENSE` as empty and go to sleep (read it with the strips dim — a
  4 A load pulls the cell down a few hundred millivolts).
- **The 5 V side needs a cell fitted.** USB alone runs the 3.3 V side, which is
  enough to program and debug, but the boost takes its power from the battery
  terminal.
- **Playing while plugged in, the charger can't tell the boost from the
  battery.** The boost's draw looks like charge current, so charging doesn't
  finish until the device sleeps. That is harmless — the charger still holds
  the cell at 4.2 V — and `R39` lengthens the charge safety timer so it doesn't
  trip a fault in normal use.

## Firmware rules

| When | Rule | Why |
|---|---|---|
| Boot | Drive `IO14` LOW before reading position | Powers the rail sensor. Without it every reading is 0 V, which looks exactly like the ball being lifted off |
| Turning the 5 V side on | Set `IO5` HIGH, wait **100 ms**, then send LED data or enable the amp | The boost first charges ~2.7 mF of capacitors (both harness 1000 µF caps plus the board's bulk) at a limited current. Estimated ~15 ms; TI publish no maximum, so 100 ms leaves margin. Measure it on the bench |
| Whenever 5 V is on | Budget the **whole 5 V rail** at about **3.0 A**: both strips, the amp and the buzzer together. For example, lower the strips' cap by the amp's share while loud audio plays | `R28` limits the boost to ~3.8 A, but only 3.2 A on a board at the low end of its tolerance. The strips' ~2.9 A cap alone leaves no room for the amp (peaks of roughly 0.6 A into 8 Ω, 1.2 A into 4 Ω) or the buzzer (up to 0.1 A). Past the limit the boost holds the current and 5 V sags: the strips dim or shift colour, and the amp distorts. Check 5 V at `TP3` on the first board with everything at full: it should stay above about 4.75 V |
| Turning the amp on | Set `IO18` to an input. **Never drive it HIGH** | `R40` (1 MΩ to +5V) against the amp's internal 100 kΩ pull-down holds `SD_MODE` at ~0.45 V, which selects (L+R)/2 mono, as on Adafruit's breakout. A HIGH selects one channel instead, and back-powers the amp if the boost is off. `IO18` LOW mutes it |
| Whenever `IO5` is LOW | **`IO18` LOW** | The amp's `SD_MODE` pin is rated only to its supply + 0.3 V. A HIGH into the unpowered amp pushes current through its protection diode into the dead 5 V rail |
| While `IO5` is LOW or the rail is rising | `IO6` and `IO10` LOW | The pixels power up dark on an idle line. TI's 74AHCT1G125 inputs tolerate a HIGH while unpowered, so this is tidiness, not protection |
| Whenever audio is silent | `IO18` LOW | The amp draws 2.75 mA enabled and silent, 0.6 µA shut down |
| Going to sleep | Blank the strips and set `IO18` LOW, then `IO5` LOW, then arm the IMU wake on `IO8` | In deep sleep the pins float and the pull resistors hold everything off on their own: `R38` the boost, `R37` the sensor, `R35`/`R36` the data lines, the amp's internal pulldown its `SD_MODE` (`R40` hangs from +5V, which is off) |
| `IO9` blinking at ~2 Hz | Charger fault — usually the safety timer | Unplugging USB clears it |
| Beeping (`IO7`) | Drive the buzzer at about **2.7 kHz**, 50 % duty | `LS1` (KLJ-8530-5027, since 1 Nov) is loudest near 2.73 kHz; the old CMT-8504 peaked at 4 kHz, where the new one is quieter |
| Calibrating (ball at each end) | Check top ≤ 2.8 V, bottom ≥ 0.15 V, top − bottom ≥ half the supply; if not, show the fix on the OLED | Catches a rail the R8/R9 jumpers aren't set for. On the factory setting, with the ball parked at the bottom end, rail ≈ 480 Ω × (top − bottom) ÷ bottom, which names the right row of the jumper table |

## The LED strips

Two strips, `J3` and `J10`, both JST-XH 3-pin (`5V · DATA · GND`), polarised so
they cannot go on backwards. Each has its own level shifter (`U4`, `U9`) and its
own on-board 220 µF.

**Each strip's harness carries two parts at the strip end**, exactly as on the
bench build:

- a **330 Ω** resistor in series with the data wire, 20–25 mm from the strip
- a **1000 µF** electrolytic across 5 V and GND, stripe to GND

Adafruit are explicit that the damping resistor belongs at the pixel end of the
wire, not the driver end, which is why it is not on the board.

**Strips used (16 Nov 2026): WS2812E.** Worldsemi's WS2812E is the same 5050
pixel as the WS2812B: the same pins, the same 3.7–5.3 V supply and the same data
timing (datasheet). They were checked on this board on 16 Nov 2026, so
nothing on the board or in the firmware changes. They are bought as SEZO
"WS2812B ECO" reels (the chip is the WS2812E): 1 m, 144 LEDs per metre, IP30
(bare, 12 mm wide), cut into three 43-LED strips per reel. The WS2812E datasheet
gives no rated LED current (its brightness figures are at 16 mA per colour), so
do the TP3 check in *Firmware rules* once with these strips at the brightness
cap, full white.

A WS2812B draws just under **1 mA per pixel with every colour off** — measured,
not datasheet (the WS2812E datasheet gives 0.7 mA). Two strips is ~86 mA idle, which would flatten the 5000 mAh cell
in about two days with the game doing nothing. Switching the boost off in sleep
is what prevents that.

## Why the rail sensor is switched

A test rig measured the ProtoPasta rail at **4,960 Ω** end to end. Excited
from 3.3 V through the factory R8/R9 that is **~0.5 mA continuously**, and the
MCP6002 adds another **0.2 mA** — together roughly six times everything else on
the sleeping board.

`Q4` cuts both. `IO14` LOW powers the sensor; `R37` holds it off while `IO14`
floats in deep sleep. The ratiometric design means the small voltage drop
across `Q4` costs no accuracy — firmware divides by the measured rail-top
voltage, not by an assumed 3.3 V.

## Rail excitation — R8 and R9 are jumper chains

Rail A is driven from both ends: 3.3 V through **R8** at the top, ground through
**R9** at the bottom. Their only job is to land both ends of travel where the
ESP32 reads well — top below ~2.8 V, bottom above ~0.15 V — and the right
values scale with the rail:

    R8 ≈ rail × 0.3        R9 ≈ rail × 0.1

That puts the top near 2.6 V and the bottom near 0.24 V, and anything within
about ±30 % of those values still works. Rails vary a lot — two
ProtoPasta rails measured 4.96 and 6.61 kΩ, two Amolen rails 17 and 27 kΩ, and
longer rails or a ring scale up from there — so instead of one resistor each,
**R8 and R9 are each a chain of six resistors in series, with a solder jumper
across every one**:

```
R8:  +3V3_SENSE ── RT1 ── RT2 ── RT3 ── RT4 ── RT5 ── RT6 ── RAIL_A_TOP
                   470R   1k     2k2    3k9    8k2    15k
                   JPT1   JPT2   JPT3   JPT4   JPT5   JPT6   (one across each)

R9:  RAIL_A_BOT ── RB1 ── RB2 ── RB3 ── RB4 ── RB5 ── RB6 ── GND
                   150R   330R   680R   1k2    2k2    4k7
                   JPB1   JPB2   JPB3   JPB4   JPB5   JPB6
```

- **A closed jumper shorts its resistor out; an open jumper puts it in.**
- **The values roughly double along each chain**, so six jumpers give **64
  settings per end**, the same trick as counting in binary. Together they cover
  rails from about **0.6 to 140 kΩ**.
- **As shipped:** `JPT1`, `JPT2`, `JPB1` and `JPB2` are normally-*open*
  jumpers; the other eight are *bridged* — closed by a thin copper trace. So
  R8 = 470 + 1k = **1.47 kΩ** and R9 = 150 + 330 = **480 Ω**, right for
  ProtoPasta rails from 2.2 to 7 kΩ with nothing to do.
- **To change a setting:** cut a bridged jumper's trace with a craft knife to
  add its resistor; put a blob of solder across any jumper to take its resistor
  out. Both are reversible.
- **Cost and space:** the jumpers are bare copper — nothing to buy. The twelve
  resistors are common 0805 values costing cents, and each chain needs roughly
  20 × 6 mm.

| Rail A, end to end | Open these R8 jumpers | R8 | Open these R9 jumpers | R9 |
|---|---|---|---|---|
| 1.0–2.2 kΩ | JPT1 | 470 Ω | JPB1 | 150 Ω |
| **2.2–7 kΩ** — ProtoPasta, **as shipped** | JPT1, JPT2 | 1.47 kΩ | JPB1, JPB2 | 480 Ω |
| 7–11 kΩ | JPT1, JPT3 | 2.67 kΩ | JPB1, JPB3 | 830 Ω |
| 11–17 kΩ | JPT4 | 3.9 kΩ | JPB1, JPB4 | 1.35 kΩ |
| 17–27 kΩ — Amolen | JPT1, JPT3, JPT4 | 6.57 kΩ | JPB5 | 2.2 kΩ |
| 27–40 kΩ | JPT1, JPT2, JPT5 | 9.67 kΩ | JPB1, JPB2, JPB3, JPB5 | 3.36 kΩ |
| 40–60 kΩ | JPT1, JPT3, JPT4, JPT5 | 14.8 kΩ | JPB1, JPB6 | 4.85 kΩ |
| 60–90 kΩ | JPT2, JPT3, JPT4, JPT6 | 22.1 kΩ | JPB1, JPB2, JPB5, JPB6 | 7.38 kΩ |
| 90–130 kΩ | all six | 30.8 kΩ | all six | 9.26 kΩ |

Every jumper not listed in your row is closed. Each row was checked across its
whole range: the top stays at or below 2.76 V, the bottom at or above 0.17 V, and
the usable span at least half the supply.

**Outside the table.** Below 1 kΩ (graphene-type filaments) the first row still
works down to ~0.6 kΩ; below that, fit smaller values in `RT1` and `RB1`. Above
~30 kΩ, `R11`'s 1 MΩ bleed starts to bow the middle of travel (about 1 % of
travel at 100 kΩ) — fit 10 MΩ for `R11` there. **For a ring track**, rail A
needs a break somewhere, like the track in a volume knob, because a closed loop
has no ends to drive: the two sides of the break go to pin 1 of `J2` (RAIL HEAD,
rail A's top end) and pin 1 of `J11` (RAIL TAIL, its bottom end), and rail B can
stay a full loop on both connectors' pin 2.

## Sleep budget

Modelled from datasheet figures and the measured rail resistance. The OLED,
ULP overhead, LDO quiescent and electrolytic leakage are estimates — measure
them on the built board.

| Wake method | Cell draw asleep | Standby, circuit only | With self-discharge |
|---|---|---|---|
| Ball wake, sensor always on | ~1.1 mA | 6.2 months | 5.3 months |
| IMU wake, sensor *not* switched off | ~0.8 mA | 8.6 months | 7.1 months |
| Ball wake, ULP pulses the sensor 1 ms in 200 | **~0.12 mA** | 4.9 years | 2.0 years |
| **IMU wake, sensor switched off — the design** | **~0.12 mA** | 4.9 years | 2.0 years |

For comparison, the previous arrangement — 3.3 V made from the boost's output,
so the boost could never switch off — managed ~0.22 mA at best, 1.5 years with
self-discharge.

The wake *method* barely matters. Switching the sensor off is what matters, and
once it is, a Li-ion cell's own self-discharge (~2.5 %/month, roughly 170 µA
equivalent) is a bigger drain than the whole circuit.

Ball wake *can* match IMU wake — but only if the ULP coprocessor powers the
sensor up for a millisecond, samples, and powers it down again, five times a
second, while the main CPU sleeps. That is real low-level firmware. IMU wake
reaches the same number with an interrupt pin that is already wired.

A dropped 80 g steel ball is a sharp jolt, so the IMU will very likely catch a
ball placed on a resting device too, not just a device being picked up.

Where the ~116 µA goes: `U2` quiescent ~55 (estimate), IMU in wake mode 24,
charger + battery divider + cell protection ~19, OLED ~10 (estimate), S3 deep
sleep 7, boost shut down under 1.

## The buzzer

`LS1` is a **KELIKING KLJ-8530-5027** (LCSC C556938, since 1 Nov 2026): a passive magnetic
buzzer, deliberately quieter than the CMT-8504-100 it replaced.

| | KLJ-8530-5027 | CMT-8504-100 (before) |
|---|---|---|
| Rated voltage | 5 V (4.5–6.5 V) | 5 V |
| Coil | 31 Ω | 15 Ω |
| Current | 100 mA mean at most | 150 mA |
| Sound | 85 dBA minimum at 10 cm | 100 dB at 10 cm |
| Loudest at | ~2.73 kHz | 4 kHz |
| Size | 8.5 × 8.5 × 3.0 mm | 8.5 × 8.5 × 4.0 mm |
| Sound port | a slot on one side face, ~2.2 mm up | on top, at the centre |

It keeps the CMT-8504's footprint: its four corner terminals (+, −, a dummy and a strip on its
cut corner) land on the four pads, + on pad 1 by the "+" mark, as the maker's own land pattern
has them. Its underside also has four small metal tabs at the middle of two edges, which the
maker's land pattern gives no pads; here two of them sit over tented ground vias, under solder
mask. `Q1`, `R16`, `R17` and `D3` drive it as before.

**Where the sound comes out.** The datasheet doesn't settle which side face has the port. Read
as a first-angle drawing, it's the face shared by the cut corner and +, which here faces edge A
(3.45 mm from the board edge). The triangle mark on its top and the photos suggest the face
looking toward the tail end, at the `J4` header 4.5 mm away. The housing drawing marks both;
check a sample before cutting a hole. The circle at `LS1`'s centre on the drawing is the
footprint's mark for the old part's top port, not a port.

## The maker socket (J6)

`J6` is a **female 2 × 4 socket** at 2.54 mm pitch, **8.5 mm tall** (Hong Cheng
HC-PM254-8.5H-2x4PZ-02A, LCSC C22373909, since 1 Nov 2026; it was a male header). Makers plug in
**male jumper wires** (Dupont-style), so there are no bare pins to short. The silkscreen labels
each pin:

| | | |
|---|---|---|
| 1 | 3V3 | Output from `U2`. Don't feed power in |
| 2 | 5V | Output, switched: live only while the boost is on (`IO5`). Don't feed power in |
| 3, 4 | IO21, IO38 | Free GPIOs; IO21 can wake the S3 from deep sleep |
| 5, 6 | IO47, IO48 | Free GPIOs |
| 7, 8 | GND | |

## Choosing a battery

- **One rechargeable Li-ion or LiPo cell:** 3.6–3.7 V nominal, 4.2 V full. An 18650, 21700 or
  14500, or a LiPo pouch.
- **It must have a protection circuit.** The board has no fuse on the battery side; the cell's
  own protection is what stops a short. Protected 18650/21700 cells have one. RC and drone LiPos
  usually don't: add a 1S protection board rated 5–10 A.
- **It must deliver at least 5 A continuous.** For a LiPo, C rating × capacity in Ah ≥ 5 (for
  example 5C × 1 Ah). A weaker pack needs a lower LED brightness cap in firmware.
- **About 1,000–6,000 mAh.** The charger's ~1 A is too fast for smaller packs, and a larger one
  may run past the charger's 6.8–11 h safety timer before it's full.
- **Plug: XT30 female, + to the board's + mark.** If you adapt a pack with a JST-PH plug, check
  the polarity with a meter: sellers wire them both ways.
- **Never:**
  - alkaline or any other non-rechargeable cell (whenever USB is plugged in, the board charges
    whatever is connected);
  - NiMH or NiCd, LiFePO4, or sodium-ion;
  - packs of 2 or more cells in series.
- **LiHV cells (4.35 V) work**, but only charge to 4.2 V.
- **The board can't sense battery temperature.** Charge between about 0 and 45 °C, and never
  charge a swollen pack.

## Charger configuration

The bench uses Adafruit's 4755 breakout, which is a TI bq24074 chip on a small
board. This PCB uses its sibling, the **bq24073** (`U6`, BQ24073RGTR, since 1 Nov 2026: the
bq24074 ran out at JLCPCB). TI's one datasheet covers both, so it is the authority — with
Adafruit's board as the proven reference for how to set it up. The two chips differ in only
two ways here: pin 15 is `TD` instead of `ITERM` (below), and the input over-voltage cut-off is
6.6 V instead of 10.5 V, which makes no difference on this board's 5 V-only USB-C input. Every
other setting in this table (the resistor-set values), and the 4.4 V limit on `OUT`, is the same
on both.

| Pin | Setting | Why |
|---|---|---|
| `EN1`/`EN2` | low / high | ILIM-resistor mode — Adafruit's default too |
| `EN2` source | tied to `OUT` | `OUT` never exceeds 4.4 V; `IN` sees whatever a faulty charger puts on the cable |
| `ILIM` | 1.2 kΩ → ~1.29 A (1.25–1.43 A over TI's spread) | A Basic part, safely above TI's 1.1 kΩ minimum even at −1 % (1.1 kΩ until 1 Nov; Adafruit uses 1 kΩ, just under the minimum). Leaves ~0.3 A for the 3.3 V side at full charge; when the system needs more, the charger turns the charge current down, not the system |
| `ISET` | 910 Ω → ~0.98 A | 0.2C into the 5000 mAh cell |
| `TD` (pin 15) | to GND | Termination on: charging stops at 10 % of the charge current, as `ITERM` open did on the bq24074. TI: never leave `TD` unconnected. On the board, a short stub joins it to the centre ground pad |
| `TS` | 10 kΩ to GND | TI's specified substitute for a thermistor |
| `TMR` | **68 kΩ → ~9 h** (6.8–11.3 h) | Left open, TI's default is 5 h (4–6 h) — shorter than charging this cell from empty at ~1 A, which takes roughly 5.5–6 h. The charger would stop and flash `/CHG` before the cell was full |

**Which chips fit this layout.** Pin 15 is tied to ground, so the board takes a **BQ24073**,
or a **BQ24075**, whose pin 15 is `SYSOFF` and also needs to be low. Its `OUT` is limited at
5.5 V instead of 4.4 V; on this board's 5 V input it follows the input less the charger's
0.3–0.5 V drop, so `VSYS` sits near 4.5–5 V. `U2` and everything else on `VSYS` take that, though
`U2` runs warmer. A
**BQ24074** would charge but never signal "done", and would fault on its ~9 h safety timer.

**No back-off for a weak source in this mode.** In the resistor-set mode used here, the
charger doesn't turn its input current down when a weak source's voltage sags (TI's VIN-DPM
works only in its USB100/USB500 modes). Its 6.6 V input over-voltage cut-off still works. Charge
from a USB-C wall charger rated 1.5 A or more; a computer port may shut off.

**The bench charger differs in two ways, on purpose.** Adafruit's 4755 ties `TMR` to
ground, which turns the safety timers off, and fits 10 kΩ on `ITERM`, which ends charging
at about a third of the charge current instead of a tenth. Both stay as they are: the timer
only matters after ~9 h of charging, and the earlier cut-off leaves the cell a percent or
two short of full. The bench is being changed to set its charge current with ~910 Ω on
`ISET`, to match `R22`.

## The boost converter

`U5` is a **TPS61236P** — the same TI family as the TPS61236 on the bench EVM,
so what the bench proves carries straight over: up to 3.5 A from 3.3 V to 5 V,
10 µA quiescent, true disconnect in shutdown (~0.01 µA, 3 µA worst case),
2.5 × 2.5 mm. The parts around it follow TI's 3 A design and the EVM's bill of
materials:

| Part | Value | Why |
|---|---|---|
| `L1` | 1 µH, TDK SPM6530T-1R0M120 | TI require 0.7–1.3 µH effective. 14.1 A saturation, 7.81 mΩ, against a ~6.9 A worst-case peak. Replaced the EVM's Coilcraft XAL7030-102 on 31 Oct ($0.22 against $11.94 at JLCPCB) |
| `C24`, `C25` | 2 × 22 µF 10 V X5R 0805 | Input; TI ask for at least 4.7 µF *effective*, and X5R loses about half at 4 V |
| `C29` | 220 µF 6.3 V | Input bulk — the cell is on a harness; the EVM carries a 150 µF tantalum for the same reason |
| `C26`–`C28` | 3 × 22 µF 10 V X5R 0805 | Output, exactly as on the EVM: TI need 20 µF effective at 5 V; these give ~30 µF |
| `R26`/`R27` | 100 kΩ / 33 kΩ | Feedback: 1.244 V × (1 + 100k/33k) = **5.01 V** in normal (PWM) running, 4.83–5.20 V worst case. At light load the boost switches to PFM, where TI give a slightly higher 1.256 V feedback level: about 5.06 V typical, roughly 4.97–5.25 V. All under the 5.6 V over-voltage trip and the WS2812B's 5.3 V maximum. Basic parts, since 1 Nov (the EVM's 1 MΩ / 332 kΩ before). ~38 µA through the divider while the boost runs, well over TI's rule of 100 × the FB pin's leakage; nothing in sleep, when 5 V is off. A feed-forward capacitor across `R26`, if one is ever added, should be ~100 pF, not TI's 10 pF, which assumes 1 MΩ |
| `R28` + `C23` | 33 kΩ + 10 nF | Output-current limit ≈ 124 kΩ·A ÷ 33 kΩ = **~3.8 A** (3.2–4.3 A over tolerance) |
| `R38` | 100 kΩ, EN to GND | TI: EN must never float. Holds the boost off at boot and in sleep |
| — | INACT (pin 8) to GND | The load-status output isn't used; TI allow tying it to ground |

**The current limit is a backstop, not a feature you'll see.** Firmware caps the
strips at ~2.9 A, and the whole 5 V rail at ~3.0 A (see *Firmware rules*). If firmware ever hangs on full white — 5.2 A wanted — the
boost holds ~3.8 A instead of the ~5 A its internal switch limit would allow,
which keeps the cell, the strip connectors and the heat in bounds. The EVM
ships with this function off (0 Ω on its CC pin); fit 0 Ω for `R28` to match it.

**Symbol and footprint.** Neither ships with KiCad, so both are in `lib/`, and the project's `sym-lib-table` and `fp-lib-table`
point KiCad at `${KIPRJMOD}/lib` — open the project and they're simply there. The
footprint is TI's RWL0009A example board layout and stencil (datasheet
SLVSCK4A, pages 35–37): pins 1, 2 and 9 are solder-mask defined, with copper
running 0.07 mm under the mask, and those three get split paste apertures for
TI's 86 % coverage. TI's pattern leaves only **0.16 mm** of copper between pins
1/9 and pin 2, so those pads carry a local 0.15 mm clearance and the board's
minimum clearance is 0.15 mm; every netclass still asks 0.2 mm or more. That is
comfortably above JLCPCB's minimum spacing.

**Layout rules (TI section 11).** Put `U5`, `L1` and `C24`–`C28` together on the
top layer. The critical loop is the output caps to VOUT (pin 9) and PGND
(pin 1) — they sit side by side, so the caps go straight across them. Keep the
SW node (pin 2, the long pad) short and wide, and keep `R26`/`R27`/`R28`/`C23`
at the FB and CC pins, away from it. Return AGND (pin 5) and the divider and
current-limit grounds to PGND at one point near the chip, over a ground plane
stitched with vias.

**Sourcing.** LCSC carries the TPS61236PRWLR as C130295, an extended part. A
stock listing checked on 26 Oct showed none at LCSC but stock at Mouser and
HQonline, so check before ordering — JLCPCB can also source it through its
global parts service.
