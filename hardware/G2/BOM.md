# G2 parts list

Everything for one G2. The same list as a spreadsheet: [`BOM.xlsx`](BOM.xlsx).
Tools are listed on the first page of the [assembly guide](https://andy-hale.github.io/TiltRail/g2-assembly/).

**Handles:** build one style (A, B or C), not all three. See [`print/handles`](print/handles).

## Printed parts

| Part | Qty | File | Note | g each | h each |
|---|---|---|---|---|---|
| Front wing | 1 | `G2_front_wing.stl` | No supports. Takes 12 M3 inserts | 43.4 | 3.4 |
| Rear wing | 1 | `G2_rear_wing.stl` | With the OLED pod. No supports. Takes 12 M3 inserts | 53.3 | 4.1 |
| OLED bezel | 1 | `G2_OLED_bezel.stl` | Front face down, no supports. Takes 4 M2 inserts | 4 | 0.6 |
| End block, head (-X) | 1 | `G2_end_block_head_-X.stl` | Tree supports; support blocker on the tee-nut recess | 46.4 | 3.6 |
| End block, tail (+X) | 1 | `G2_end_block_tail_+X.stl` | Tree supports; support blocker on the tee-nut recess | 46.4 | 3.6 |
| Rail module (body + rails) | 1 | `RailModule_revE4_45_body_HTPLA.stl`<br>`RailModule_revE4_45_rails_CONDUCTIVE.stl` | Two materials in one print. 26.5 or 55.5 degree modules also fit | 118 | 11.3 |
| Belly ring | 1 | `G2_belly_ring.stl` | No supports. Takes 9 M3 inserts; holds the board | 37.6 | 3.3 |
| Belly tray | 1 | `G2_belly_tray.stl` | Floor down, no supports | 52.6 | 4.5 |
| Keel unit, head (-X) | 1 | `G2_keel_unit_head_-X.stl` | No supports | 20.2 | 1.7 |
| Keel unit, tail (+X) | 1 | `G2_keel_unit_tail_+X.stl` | No supports | 20.7 | 1.8 |

## Filament

| Part | Qty | Spec or file | Note | Where to get it |
|---|---|---|---|---|
| HTPLA filament, main colour | 330 g | Proto-pasta HTPLA, 1.75 mm. As built: Dusty Smoke | Wings, belly ring and tray, end blocks, keel units, OLED bezel | [Proto-pasta](https://proto-pasta.com/products/dusty-smoke-htpla?variant=44259479224568) |
| HTPLA filament, second colour | 115 g | Proto-pasta HTPLA, 1.75 mm. As built: Midnight Multicolor | Rail module body. Add 65 to 130 g for the handles you choose | [Proto-pasta](https://proto-pasta.com/products/midnight-multicolor-htpla?variant=44386100314360) |
| Conductive PLA filament | 10 g | Proto-pasta Electrically Conductive Composite PLA, 1.75 mm | The two rails: about 8 g for one rail module | [Proto-pasta](https://proto-pasta.com/products/conductive-pla?variant=1265211476) |

## Handles, style A: grip handles

| Part | Qty | Spec or file | Note | Where to get it |
|---|---|---|---|---|
| Handle hub + neck | 2 | `HANDLE_hub_neck.stl` | Print two the same. 0.12 mm layers over the hub | Printed, 20 g and 1.7 h each |
| Grip (choose one shape) | 2 | One file from choose-one-grip/ | Round 19.7 g, hex-textured, controller 28 g, pistol 34 g, paddle 32 g or barrel 28 g. Glued onto the hub + neck | Printed, 19.7 g and 1.7 h each |
| Knob | 2 | `HANDLE_knob.stl` | Cap down | Printed, 9.6 g and 1 h each |
| M6x20 hex bolt, steel | 2 | DIN 933, fully threaded | Glued into the knobs. Only M6x20 fits | [Amazon: MroMax M6 x 20, 304 stainless, 25 pcs](https://www.amazon.com/dp/B0DXTM2PZZ) |
| M6 x 25 mm fender washer | 2 |  | On each handle hub | [Amazon: kvohlum M6 x 25 mm, 304 stainless, 100 pcs](https://www.amazon.com/dp/B0GSMDFVMX) |

## Handles, style B: knob handles

| Part | Qty | Spec or file | Note | Where to get it |
|---|---|---|---|---|
| Knob handle (choose one shape) | 2 | `K1_ball.stl, K2_pebble.stl or K3_wheel.stl` | Ball 32 g, pebble 46 g or wheel 55 g. 6 walls. One printed part, no gluing of grips | Printed, 32 g and 2.6 h each |
| Knob cap | 2 | `KNOB_cap_M6x45.stl` | Nose down. The same cap fits all three shapes | Printed, 6 g and 0.7 h each |
| M6x45 hex bolt, steel | 2 | DIN 933, fully threaded | Glued into the caps. Not M6x50: it would reach the rail module | [Amazon: Joamang M6 x 45, grade 8.8, 20 pcs](https://www.amazon.com/dp/B0BTYFQVVP) |
| M6 x 25 mm fender washer | 2 |  | Between the bolt's cap and the handle | [Amazon: kvohlum M6 x 25 mm, 304 stainless, 100 pcs](https://www.amazon.com/dp/B0GSMDFVMX) |

## Handles, style C: peg handles

| Part | Qty | Spec or file | Note | Where to get it |
|---|---|---|---|---|
| Peg handle | 2 | `K4_peg.stl` | Hub, neck and a short grip in one part. No hub + neck part and no grip to glue | Printed, 23 g and 1.9 h each |
| Knob | 2 | `HANDLE_knob.stl` | Cap down | Printed, 9.6 g and 1 h each |
| M6x20 hex bolt, steel | 2 | DIN 933, fully threaded | Glued into the knobs. Only M6x20 fits | [Amazon: MroMax M6 x 20, 304 stainless, 25 pcs](https://www.amazon.com/dp/B0DXTM2PZZ) |
| M6 x 25 mm fender washer | 2 |  | On each handle hub | [Amazon: kvohlum M6 x 25 mm, 304 stainless, 100 pcs](https://www.amazon.com/dp/B0GSMDFVMX) |

## Bought parts

| Part | Qty | Spec or file | Note | Where to get it |
|---|---|---|---|---|
| railgame-pro board (ESP32-S3) | 1 | 110 x 45 mm, with buzzer, speaker amplifier (J8) and charger | It arrives blank. Firmware: set DEVICE to DEV_G2; sound from the buzzer | [JLCPCB (made to order)](https://github.com/Andy-Hale/TiltRail/tree/main/hardware/pcb/jlcpcb) · [spec](https://github.com/Andy-Hale/TiltRail/tree/main/hardware/pcb) |
| WS2812E LED strip, 43 LEDs | 2 | 144 LEDs per metre, IP30, 12 x 2 mm, self-adhesive (SEZO WS2812B ECO) | Cut from a 1 m reel: one reel makes 3 strips | [Amazon: SEZO WS2812B ECO, 3.3 ft, 144 LEDs/m, black IP30](https://www.amazon.com/dp/B097BXQF8J) |
| OLED 1.3" SH1106 I2C module | 1 | Ver 3.1, 4-pin header | Fitted pins-down in both | [Amazon: Hosyond 1.3 in SH1106, white, 5-pack](https://www.amazon.com/dp/B0C3L7N917) |
| Steel ball, 27 mm | 1 | Chrome steel, 80 g |  | [Amazon: BC Precision 1-1/16 in pinball, 10-pack](https://www.amazon.com/dp/B00H6A80WW) |

## Battery pack parts

| Part | Qty | Spec or file | Note | Where to get it |
|---|---|---|---|---|
| EVE 50E 21700 cell, flat top, unprotected | 1 | 5,000 mAh | From a battery shop, not Amazon (fakes) | [18650 Battery Store](https://www.18650batterystore.com/products/eve-50e-21700-5000mah-15a-battery) · [spec](https://www.nkon.nl/en/amfile/file/download/file/275/product/5496) |
| 1S Li-ion protection board, 6 MOSFET | 1 | Teyleten 15A; 40 x 8.5 x 2.6 mm or smaller | 3.7 V Li-ion type, not LiFePO4. All pads are on the side without parts: B+ and B- are small nickel plates (about 4 x 3 mm), soldered because they are too small to weld | [Amazon: Teyleten Robot 1S 15A 6MOS, 10-pack](https://www.amazon.com/dp/B0FYMVDN3P) |
| XT30U female pigtail, 16 AWG | 1 | 10 cm. 18 AWG also works | Used full length: about 75 mm leaves the pack's + end | [Amazon: Acxetx XT30 pigtails, 16 AWG, 100 mm, 12 pcs](https://www.amazon.com/dp/B0GXVZ2QT3) |
| Pure nickel strip, 0.15 x 8 mm | 80 mm |  | Cut about 25 mm (+) and 55 mm (-), trimmed to about 22 and 50 mm; plus scraps to practise | [Amazon: SHONAN pure nickel, 0.15 x 8 mm, 32 ft roll](https://www.amazon.com/dp/B08QCL4L2Q) |
| Insulator ring, 21700, self-adhesive | 1 | QRITY; hollow type | For the + end | [Amazon: QRITY 21700, 120 hollow + 120 solid](https://www.amazon.com/dp/B0GTV2NSWC) |
| Solid paper end cap, 21700, self-adhesive | 2 | Barley or fish paper, no hole | One on each end, under the heat-shrink | [Amazon: QRITY 21700 (the solid ones in the same pack)](https://www.amazon.com/dp/B0GTV2NSWC) |
| Kapton tape | 1 roll |  | Two layers under the board, and to tape it down | [Amazon: UistMek polyimide tape, 1/2 in x 108 ft, 2 rolls](https://www.amazon.com/dp/B0G53HBWSY) |
| PVC heat-shrink, 40 mm flat | 80 mm | MECCANIXITY | Not a ready-cut 35 mm wrap | [Amazon: MECCANIXITY 25 mm dia (40 mm flat), 2.5 m](https://www.amazon.com/dp/B0GKPQ4YDB) |

## Battery pack, no-welder option

Instead of every battery pack part above. How to fit the plug: [No spot welder?](README.md#no-spot-welder)

| Part | Qty | Spec or file | Note | Where to get it |
|---|---|---|---|---|
| KeepPower P2150R 1S1P custom-wired pack, 21700 | 1 | 5,000 mAh, protected, 15 A; 74.5 x 21.6 mm; wires attached | Solder on the XT30 one wire at a time | [Illumn](https://www.illumn.com/21700-keeppower-p2150r-custom-wired-5000mah-high-discharge-protected-battery-pack.html) |
| XT30U female connector | 1 | The female half; the board has the male | Thin heat-shrink on each joint | [Amazon: MADCATZ XT30U, 5 pairs](https://www.amazon.com/dp/B0DB5DPDB8) |

## Lead parts

| Part | Qty | Spec or file | Note | Where to get it |
|---|---|---|---|---|
| Wire, red | 400 mm | 22 AWG stranded silicone wire, 1.6-1.8 mm OD | Cut lengths of the two strip leads added up; 195 + 205 | [Amazon: NAOEVO 22 AWG silicone wire, 6 colours x 60 ft](https://www.amazon.com/dp/B0CMLGS4YG) |
| Wire, white | 400 mm | 22 AWG stranded silicone wire, 1.6-1.8 mm OD | Cut lengths of the two strip leads added up; 195 + 205 | [Amazon: NAOEVO (the same kit)](https://www.amazon.com/dp/B0CMLGS4YG) |
| Wire, black | 400 mm | 22 AWG stranded silicone wire, 1.6-1.8 mm OD | Cut lengths of the two strip leads added up; 195 + 205 | [Amazon: NAOEVO (the same kit)](https://www.amazon.com/dp/B0CMLGS4YG) |
| Wire, yellow | 490 mm | 22 AWG stranded silicone wire, 1.6-1.8 mm OD | Front-rail wires of the two rail cables; 285 + 205 | [Amazon: NAOEVO (the same kit)](https://www.amazon.com/dp/B0CMLGS4YG) |
| Wire, blue | 480 mm | 22 AWG stranded silicone wire, 1.6-1.8 mm OD | Rear-rail wires of the two rail cables; 245 + 235 | [Amazon: NAOEVO (the same kit)](https://www.amazon.com/dp/B0CMLGS4YG) |
| JST XHP-3 plug housing | 2 | XH, 2.5 mm pitch | Strip leads (J3, J10) | [Amazon: CQRobot JST XH 3-pin kit, 50 sets](https://www.amazon.com/dp/B0B2R99X99) · [spec](https://www.jst-mfg.com/product/index.php?series=277) |
| JST XHP-2 plug housing | 2 | XH, 2.5 mm pitch | Rail cables (J2, J11) | [Amazon: CQRobot JST XH 2-pin kit, 50 sets](https://www.amazon.com/dp/B0B2R966ZY) · [spec](https://www.jst-mfg.com/product/index.php?series=277) |
| JST XH socket contact | 10 | SXH-001T-P0.6 size | Plus a few spares to practise on | [Amazon: in the two CQRobot kits](https://www.amazon.com/dp/B0B2R99X99) · [spec](https://www.jst-mfg.com/product/index.php?series=277) |
| Ring terminal, bare, straight, #6 | 4 | For 22-16 AWG wire (RNB1.25-3.5 type); hole 3.2-3.7 mm, 7 mm across or less | Rail cables | [Amazon: HKS #6 ring terminals, 22-16 AWG, 100 pcs](https://www.amazon.com/dp/B0DZ5KJJ91) |
| Capacitor, 1000 uF 10 V, 8 x 12 mm | 2 |  | One on each strip lead. 8 x 16 mm also fits; a 10 mm can does not | [Amazon: THROZZIK 1000 uF 10 V, 8 x 12 mm, 20 pcs](https://www.amazon.com/dp/B0FRG22GV1) |
| Resistor, 330 ohm | 2 |  | In the data wire at each strip | [Amazon: BOJACK resistor kit, 1%, 1/4 W, 1350 pcs](https://www.amazon.com/dp/B07P3MFG5D) |
| 4-way Dupont ribbon, female-female, 170 mm | 1 |  | OLED | [Amazon: ELEGOO Dupont wires, 8 inch, 120 pcs](https://www.amazon.com/dp/B01EV70C78) |
| Dupont 1x4 housing | 2 |  | One each end of the ribbon | [Amazon: Raogoodcx 1x4 housings, 200 pcs](https://www.amazon.com/dp/B01H0C76PW) |
| Heat-shrink, assorted small | 1 lot | 9.5 mm for the capacitors; thin for joints |  | [Amazon: Eventronic heat-shrink kit, 2:1, 600 pcs](https://www.amazon.com/dp/B072PCQ2LW) |

## Hardware

| Part | Qty | Spec or file | Note | Where to get it |
|---|---|---|---|---|
| M3 heat-set insert, 4 mm long | 33 | Hole 4.0 mm | Wings 24, belly ring 9 | [Amazon: Yaocom M3 x D4.5 x L4, 300 pcs](https://www.amazon.com/dp/B0GL8KPHCY) |
| M2 heat-set insert, 3 mm long | 4 | Hole 2.8 mm | OLED bezel | [Amazon: Nefuree insert kit M2 to M6, 607 pcs](https://www.amazon.com/dp/B0GYD133M5) |
| M6 tee nut, 4 prongs | 2 | DIN 1624; flange 19.5 mm across or less | End blocks | [Amazon: Runseaway M6 x 9 mm, 60 pcs](https://www.amazon.com/dp/B0DRNC1NZD) |
| M3x6 button head | 9 | ISO 7380 | Board 5, wings to ring 4 | [Amazon: SVLING M3 x 6, grade 10.9, black, 600 pcs](https://www.amazon.com/dp/B0FY5N9LSX) |
| M3x12 button head | 12 | ISO 7380 | Keel units to wings | [Amazon: SVLING M3 x 12, grade 10.9, black, 500 pcs](https://www.amazon.com/dp/B0FY5V2SK3) |
| M3x14 button head | 4 | ISO 7380 | End-block clevis 4 | [Amazon: HEXPHANT M3 x 14, black stainless, 50 pcs](https://www.amazon.com/dp/B0GJWH2KBH) |
| M3x25 socket head | 8 | ISO 4762 | End-block top fasteners 4, tray 4 | [Amazon: SVLING M3 x 25, grade 12.9, black, 200 pcs](https://www.amazon.com/dp/B0GHN7D8QW) |
| M3x35 socket head | 4 | ISO 4762 | Rail-module terminals | [Amazon: BNUOK M3 x 35, 304 stainless, 60 pcs](https://www.amazon.com/dp/B0DJQH1HT4) |
| M3 nut | 4 |  | Rail-module terminals | [Amazon: in the Kadrick M2 to M5 kit](https://www.amazon.com/dp/B0CQJZCC9T) |
| M3 flat washer, 7 mm | 8 | Plain | Rail terminals: 4 on the pads, 4 in the slots | [Amazon: PATIKIL M3 3 x 7 x 0.5 mm, 304 stainless, 200 pcs](https://www.amazon.com/dp/B0FSJGLHZZ) |
| M2x6 button head | 4 | ISO 7380 | OLED bezel, from the back | [Amazon: Kadrick M2 to M5 button head kit, 2000 pcs](https://www.amazon.com/dp/B0CQJZCC9T) |

## Consumables

| Part | Qty | Spec or file | Note | Where to get it |
|---|---|---|---|---|
| Hot-glue stick | 1 |  | A dab where the strip tails leave each face slot | [Amazon: Surebonder mini glue sticks, 4 in, 25 pack](https://www.amazon.com/dp/B0000BYD4Y) · [spec](https://surebonder.com/products/dt-25-mini-size-4-clear-hot-glue-stick-dual-temperature-25-pack) |
| Soft foam tape, 1-1.5 mm | 1 roll | Must squash easily | 2 cell pads, 2 squares under the capacitors, the gap at the cell's end without the lead | [Amazon: Tatuo double-sided foam tape, 1/2 in x 50 ft, 2 rolls](https://www.amazon.com/dp/B07DWX1NN9) |
| 2-part epoxy | 1 pack |  | Handles: bolt heads into knobs or caps, grips onto hubs | [Amazon: Gorilla 2 Part Epoxy, 5 minute, 0.85 oz](https://www.amazon.com/dp/B001Z3C3AG) · [spec](https://gorillatough.com/product/gorilla-epoxy) |
| Grease | 1 tube |  | M6 bolt thread and under its head |  |
| DAP RapidFuse (all-purpose adhesive) | 1 bottle |  | Small dots under each LED strip | [Amazon: DAP RapidFuse, 2 tubes of 3 g](https://www.amazon.com/dp/B06XRL25KW) · [spec](https://www.dap.com/products-projects/product-categories/adhesives/glues-epoxies/rapidfuse-all-purpose/) |
| Masking tape | 1 roll |  | Holds the tee nuts in; labels for the leads |  |
| No-clean flux (pen or paste) | 1 |  | Battery pack: the strip and lead solder joints | [Amazon: Outus no-clean flux pens, 3 pcs](https://www.amazon.com/dp/B0953NGKXR) |
