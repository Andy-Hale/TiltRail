# E2 parts list

Everything for one E2, the TiltRail handheld with a speaker. The same list is in [`BOM.xlsx`](BOM.xlsx).
The files to print are in [`print/`](print). How to print them is in the [README](README.md).
Tools are listed on the first page of the [assembly guide](https://andy-hale.github.io/TiltRail/e2-assembly/).

## Printed parts

| Part | Qty | File in `print/` | Note | Print job |
|---|---|---|---|---|
| Body | 1 | `E2_body.stl` | The frame and both wings in one print. Supports in five places only, from the build plate: see the README. Takes 8 M3 inserts | B |
| Pan | 1 | `E2_pan.stl` | Holds the speaker, board and cell. Floor down, no supports. Takes 17 M3 inserts | A |
| Box lid | 1 | `E2_box_lid.stl` | Closes the speaker box. Smooth face on the bed, no supports. Glued to the pan | B |
| Grille | 1 | `E2_grille.stl` | Outer face on the bed, no supports | B |
| OLED bezel | 1 | `E2_OLED_bezel.stl` | Front face down, no supports. Takes 4 M2 inserts | B |
| End block, head (-X) | 1 | `E2_end_block_head_-X.stl` | Tree supports; support blocker on the tee-nut recess | C |
| End block, tail (+X) | 1 | `E2_end_block_tail_+X.stl` | Tree supports; support blocker on the tee-nut recess | C |
| Handle hub + neck | 2 | `E2_handle_hub_neck.stl` | Print two the same. 0.12 mm layers over the hub | D |
| Ergo grip | 2 | `E2_handle_grip_ergo.stl` | Oval swell and a 10 degree bend. Glued onto the hub + neck. As modeled the bend points away from the rails; glue it in whatever direction is most comfortable | D |
| Knob | 2 | `E2_handle_knob.stl` | Cap down | B |
| Rail module (body + rails) | 1 | `rail-module/E2_rail_module_45_body.stl`<br>`rail-module/E2_rail_module_45_rails_conductive.stl` | Two materials in one print. The 26.5 or 55.5 degree module also fits | E |
| Foam ring cutting guides (a tool) | 1 set | `E2_foam_ring_guide_A_outer.stl`<br>`E2_foam_ring_guide_B_inner.stl` | Not part of the device: one set cuts every speaker seal ring. About 26 g | on its own |

The E2 comes with grip handles and the ergo grip. Every other handle style in [`../G2/print/handles`](../G2/print/handles) fits the E2 too.

## Print jobs, as built

| Job | On the plate | Filament | g | Time |
|---|---|---|---|---|
| A | Pan | Black PLA | 242 | 13 h 56 min |
| B | Body, box lid, grille, OLED bezel, 2 knobs | Black PLA | 220 | 16 h 32 min |
| C | Both end blocks | Black PLA | 74 | 7 h 18 min |
| D | Handles: 2 hub + neck, 2 ergo grips | Marine Dream HTPLA | 117 | 7 h 10 min |
| E | Rail module | Marine Dream HTPLA 169 g + conductive PLA 13 g | 182 | 12 h 57 min |
| | **All five** | | **835** | **57 h 53 min** |

These are slicer figures from the builder's own prints on a Bambu H2D, at slow settings chosen for good surfaces. Faster settings shorten the time.

## Filament

| Part | Qty | Spec or file | Note | Where to get it |
|---|---|---|---|---|
| PLA filament, main color | 536 g | Proto-pasta Premium Basic PLA, 1.75 mm. As built: Black | Pan, body, box lid, grille, OLED bezel, knobs, end blocks (jobs A, B, C) | [Proto-pasta](https://proto-pasta.com/products/back-to-basics-black-4043d-pla) |
| HTPLA filament, second color | 286 g | Proto-pasta HTPLA, 1.75 mm. As built: Marine Dream Blue Multicolor | Rail module body 169 g, handle hubs and grips 117 g (jobs D, E) | [Proto-pasta](https://proto-pasta.com/products/marine-dream-blue-multicolor-htpla) |
| Conductive PLA filament | 13 g | Proto-pasta Electrically Conductive Composite PLA, 1.75 mm | The two rails of one rail module (job E) | [Proto-pasta](https://proto-pasta.com/products/conductive-pla?variant=1265211476) |

## Bought parts

| Part | Qty | Spec or file | Note | Where to get it |
|---|---|---|---|---|
| railgame-pro board (ESP32-S3) | 1 | 110 x 45 mm, with buzzer, speaker amplifier (J8) and charger | It arrives blank. Firmware: set DEVICE to DEV_E2; sound from the speaker on J8 | [JLCPCB (made to order)](https://github.com/Andy-Hale/TiltRail/tree/main/hardware/pcb/jlcpcb) · [spec](https://github.com/Andy-Hale/TiltRail/tree/main/hardware/pcb) |
| Speaker, Gikfun EK1725 | 1 | 2 in, 4 ohm, 3 W | Check each one before use: the rolled ring on the back 1.70 to 2.30 mm high; that height plus the gap under the terminal board 3.80 mm or more | [Amazon: Gikfun EK1725, pack of 2](https://www.amazon.com/dp/B01CHYIU26) |
| WS2812E LED strip, 43 LEDs | 2 | 144 LEDs per meter, IP30, 12 x 2 mm, self-adhesive (SEZO WS2812B ECO) | Cut from a 1 m reel: one reel makes 3 strips | [Amazon: SEZO WS2812B ECO, 3.3 ft, 144 LEDs/m, black IP30](https://www.amazon.com/dp/B097BXQF8J) |
| OLED 1.3" SH1106 I2C module | 1 | Ver 3.1, 4-pin header | Fitted pins-down in both | [Amazon: Hosyond 1.3 in SH1106, white, 5-pack](https://www.amazon.com/dp/B0C3L7N917) |
| Steel ball, 27 mm | 1 | Chrome steel, 80 g |  | [Amazon: BC Precision 1-1/16 in pinball, 10-pack](https://www.amazon.com/dp/B00H6A80WW) |

## Battery

| Part | Qty | Spec or file | Note | Where to get it |
|---|---|---|---|---|
| Protected 1S 21700 pack with wires | 1 | KeepPower P2150R, custom-wired: 5,000 mAh, 15 A, 74.5 x 21.6 mm | Ready-made, so no spot welder is needed. Cut its factory plug off one wire at a time: a snip through both wires shorts the pack | [Illumn](https://www.illumn.com/21700-keeppower-p2150r-custom-wired-5000mah-high-discharge-protected-battery-pack.html) |
| XT30U female connector | 1 | The female half; the board has the male | Soldered onto the pack's wires: red to +, black to -. Thin heat-shrink over each joint | [Amazon: MADCATZ XT30U, 5 pairs](https://www.amazon.com/dp/B0DB5DPDB8) |

This is the battery the E2 is built with. It snaps into the pan's two cradles, on foam tape. [Step 8 of the assembly guide](https://andy-hale.github.io/TiltRail/e2-assembly/#step-8) shows how to change its plug.

### Option: weld the pack yourself

With a battery spot welder you can build the G2's pack instead. It takes the place of the two parts above, and fits the same cradles and plug. Steps 8 to 12 of the [G2 assembly guide](https://andy-hale.github.io/TiltRail/g2-assembly/) show how.

| Part | Qty | Spec or file | Note | Where to get it |
|---|---|---|---|---|
| EVE 50E 21700 cell, flat top, unprotected | 1 | 5,000 mAh | From a battery shop, not Amazon (fakes) | [18650 Battery Store](https://www.18650batterystore.com/products/eve-50e-21700-5000mah-15a-battery) · [spec](https://www.nkon.nl/en/amfile/file/download/file/275/product/5496) |
| 1S Li-ion protection board, 6 MOSFET | 1 | Teyleten 15A; 40 x 8.5 x 2.6 mm or smaller | 3.7 V Li-ion type, not LiFePO4. All pads are on the side without parts: B+ and B- are small nickel plates (about 4 x 3 mm), soldered because they are too small to weld | [Amazon: Teyleten Robot 1S 15A 6MOS, 10-pack](https://www.amazon.com/dp/B0FYMVDN3P) |
| XT30U female pigtail, 16 AWG | 1 | 10 cm. 18 AWG also works | Used full length: about 75 mm leaves the pack's + end | [Amazon: Acxetx XT30 pigtails, 16 AWG, 100 mm, 12 pcs](https://www.amazon.com/dp/B0GXVZ2QT3) |
| Pure nickel strip, 0.15 x 8 mm | 80 mm |  | Cut about 25 mm (+) and 55 mm (-), trimmed to about 22 and 50 mm; plus scraps to practice | [Amazon: SHONAN pure nickel, 0.15 x 8 mm, 32 ft roll](https://www.amazon.com/dp/B08QCL4L2Q) |
| Insulator ring, 21700, self-adhesive | 1 | QRITY; hollow type | For the + end | [Amazon: QRITY 21700, 120 hollow + 120 solid](https://www.amazon.com/dp/B0GTV2NSWC) |
| Solid paper end cap, 21700, self-adhesive | 2 | Barley or fish paper, no hole | One on each end, under the heat-shrink | [Amazon: QRITY 21700 (the solid ones in the same pack)](https://www.amazon.com/dp/B0GTV2NSWC) |
| Kapton tape | 1 roll |  | Two layers under the board, and to tape it down | [Amazon: UistMek polyimide tape, 1/2 in x 108 ft, 2 rolls](https://www.amazon.com/dp/B0G53HBWSY) |
| PVC heat-shrink, 40 mm flat | 80 mm | MECCANIXITY | Not a ready-cut 35 mm wrap | [Amazon: MECCANIXITY 25 mm dia (40 mm flat), 2.5 m](https://www.amazon.com/dp/B0GKPQ4YDB) |

## Lead parts

| Part | Qty | Spec or file | Note | Where to get it |
|---|---|---|---|---|
| Wire, red | 270 mm | 22 AWG stranded silicone wire, 1.6-1.8 mm OD | Cut lengths of the two strip leads added up; 135 + 135 | [Amazon: NAOEVO 22 AWG silicone wire, 6 colors x 60 ft](https://www.amazon.com/dp/B0CMLGS4YG) |
| Wire, white | 270 mm | 22 AWG stranded silicone wire, 1.6-1.8 mm OD | Cut lengths of the two strip leads added up; 135 + 135 | [Amazon: NAOEVO (the same kit)](https://www.amazon.com/dp/B0CMLGS4YG) |
| Wire, black | 270 mm | 22 AWG stranded silicone wire, 1.6-1.8 mm OD | Cut lengths of the two strip leads added up; 135 + 135 | [Amazon: NAOEVO (the same kit)](https://www.amazon.com/dp/B0CMLGS4YG) |
| Wire, yellow | 580 mm | 22 AWG stranded silicone wire, 1.6-1.8 mm OD | Front-rail wires of the two rail cables; 285 + 295 | [Amazon: NAOEVO (the same kit)](https://www.amazon.com/dp/B0CMLGS4YG) |
| Wire, blue | 560 mm | 22 AWG stranded silicone wire, 1.6-1.8 mm OD | Rear-rail wires of the two rail cables; 285 + 275 | [Amazon: NAOEVO (the same kit)](https://www.amazon.com/dp/B0CMLGS4YG) |
| JST XHP-3 plug housing | 2 | XH, 2.5 mm pitch | Strip leads (J3, J10) | [Amazon: CQRobot JST XH 3-pin kit, 50 sets](https://www.amazon.com/dp/B0B2R99X99) · [spec](https://www.jst-mfg.com/product/index.php?series=277) |
| JST XHP-2 plug housing | 2 | XH, 2.5 mm pitch | Rail cables (J2, J11) | [Amazon: CQRobot JST XH 2-pin kit, 50 sets](https://www.amazon.com/dp/B0B2R966ZY) · [spec](https://www.jst-mfg.com/product/index.php?series=277) |
| JST XH socket contact | 10 | SXH-001T-P0.6 size | Plus a few spares to practice on | [Amazon: in the two CQRobot kits](https://www.amazon.com/dp/B0B2R99X99) · [spec](https://www.jst-mfg.com/product/index.php?series=277) |
| Ring terminal, bare, straight, #6 | 4 | For 22-16 AWG wire (RNB1.25-3.5 type); hole 3.2-3.7 mm, 7 mm across or less | Rail cables. Crimped, then soldered | [Amazon: HKS #6 ring terminals, 22-16 AWG, 100 pcs](https://www.amazon.com/dp/B0DZ5KJJ91) |
| Capacitor, 1000 uF 10 V, 8 x 12 mm | 2 |  | One on each strip lead, about 35 mm from the strip end, in one bundle with the resistor. 8 x 16 mm also fits. Stuck to the inside of a wing with foam tape | [Amazon: THROZZIK 1000 uF 10 V, 8 x 12 mm, 20 pcs](https://www.amazon.com/dp/B0FRG22GV1) |
| Resistor, 330 ohm | 2 |  | In the white (data) wire of each strip lead, 35 mm from the strip end | [Amazon: BOJACK resistor kit, 1%, 1/4 W, 1350 pcs](https://www.amazon.com/dp/B07P3MFG5D) |
| 4-way Dupont ribbon, female-female, 170 mm | 1 |  | OLED. The E2 needs only about 100 mm | [Amazon: ELEGOO Dupont wires, 8 inch, 120 pcs](https://www.amazon.com/dp/B01EV70C78) |
| Dupont 1x4 housing | 2 |  | One each end of the ribbon | [Amazon: Raogoodcx 1x4 housings, 200 pcs](https://www.amazon.com/dp/B01H0C76PW) |
| Heat-shrink, assorted small | 1 lot | Thin: 2 x 35 mm, 4 x 18 mm, 2 x 18 mm. Large, 10 mm across: 2 x 45 mm | Thin: the resistors, the capacitor joints and the XT30. Large: one around each strip lead's bundle | [Amazon: Eventronic heat-shrink kit, 2:1, 600 pcs](https://www.amazon.com/dp/B072PCQ2LW) |
| JST PH 2.0 mm 2-pin pigtail, 200 mm | 1 | 22 AWG, plug already on, ends stripped and tinned | Speaker lead to J8, soldered to the speaker's two lugs. A pair is a plug and a socket: use the half that fits J8 | [Amazon: CHANZON JST PH 2.0 mm 2-pin, 20 cm, 30 pairs](https://www.amazon.com/dp/B0B2DDCDRX) |

## Hardware

| Part | Qty | Spec or file | Note | Where to get it |
|---|---|---|---|---|
| M3 heat-set insert, 4 mm long | 25 | Hole 4.0 mm | Body 8, pan 17 | [Amazon: Yaocom M3 x D4.5 x L4, 300 pcs](https://www.amazon.com/dp/B0GL8KPHCY) |
| M2 heat-set insert, 3 mm long | 4 | Hole 2.8 mm | OLED bezel | [Amazon: Nefuree insert kit M2 to M6, 607 pcs](https://www.amazon.com/dp/B0GYD133M5) |
| M6 tee nut, 4 prongs | 2 | DIN 1624; flange 19.5 mm across or less | End blocks | [Amazon: Runseaway M6 x 9 mm, 60 pcs](https://www.amazon.com/dp/B0DRNC1NZD) |
| M3x6 button head | 6 | ISO 7380 | Board 5. All 6 first clamp the box lid, overnight, until its glue has dried. Then they come out again: 1 is left over | [Amazon: SVLING M3 x 6, grade 10.9, black, 600 pcs](https://www.amazon.com/dp/B0FY5N9LSX) |
| M3x8 button head | 12 | ISO 7380 | Body to pan 8; 4 more as holding screws during assembly, left over at the end | [Amazon: SVLING M3 x 8, grade 10.9, black, 600 pcs](https://www.amazon.com/dp/B0FY5MWJCB) |
| M3x14 button head | 8 | ISO 7380 | End blocks 4 (heads 5.6 mm across or less), grille and speaker 4 | [Amazon: HEXPHANT M3 x 14, black stainless, 50 pcs](https://www.amazon.com/dp/B0GJWH2KBH) |
| M3x25 socket head | 4 | ISO 4762 | End-block top fasteners | [Amazon: SVLING M3 x 25, grade 12.9, black, 200 pcs](https://www.amazon.com/dp/B0GHN7D8QW) |
| M3x35 socket head | 4 | ISO 4762 | Rail-module terminals | [Amazon: BNUOK M3 x 35, 304 stainless, 60 pcs](https://www.amazon.com/dp/B0DJQH1HT4) |
| M3 nut | 4 |  | Rail-module terminals | [Amazon: in the Kadrick M2 to M5 kit](https://www.amazon.com/dp/B0CQJZCC9T) |
| M3 flat washer, 7 mm | 8 | Plain | Rail terminals: 4 on the pads, 4 in the slots | [Amazon: PATIKIL M3 3 x 7 x 0.5 mm, 304 stainless, 200 pcs](https://www.amazon.com/dp/B0FSJGLHZZ) |
| M2x6 button head | 4 | ISO 7380 | OLED bezel, from the back | [Amazon: Kadrick M2 to M5 button head kit, 2000 pcs](https://www.amazon.com/dp/B0CQJZCC9T) |
| M6x20 hex bolt, steel | 2 | DIN 933, fully threaded | Glued into the knobs. Only M6x20 fits | [Amazon: MroMax M6 x 20, 304 stainless, 25 pcs](https://www.amazon.com/dp/B0DXTM2PZZ) |
| M6 x 25 mm fender washer | 2 |  | On each knob's bolt | [Amazon: kvohlum M6 x 25 mm, 304 stainless, 100 pcs](https://www.amazon.com/dp/B0GSMDFVMX) |

## Consumables

| Part | Qty | Spec or file | Note | Where to get it |
|---|---|---|---|---|
| Closed-cell foam sheet, 1/16 in, adhesive back | 1 roll | Neoprene, soft. The pocket is drawn for foam that measures about 1.35 mm, as this roll does | Speaker seal: one 48.4 x 53 mm ring, cut with the printed guides. A 60 x 60 mm piece for each ring | [Amazon: AMGSH neoprene foam with adhesive, 1/16 in x 12 in x 59 in](https://www.amazon.com/dp/B0GL229N62) |
| CA glue (super glue), gel | 1 pack | Ordinary gel type | Box lid to pan; tee nuts into the end blocks; bolt heads into knobs, grips onto hubs; a light line under each LED strip. Keep it out of the lid's 6 screw holes. Let a fan blow over the joints until the next day: that keeps the white haze off the parts | [Amazon: WOUSEDO super glue gel, 12 x 3 g](https://www.amazon.com/dp/B0F6XZFXDB) |
| Hot-glue stick | 1 |  | Seals the speaker lead's hole in the bulkhead. Silicone sealant also works | [Amazon: Surebonder mini glue sticks, 4 in, 25 pack](https://www.amazon.com/dp/B0000BYD4Y) · [spec](https://surebonder.com/products/dt-25-mini-size-4-clear-hot-glue-stick-dual-temperature-25-pack) |
| Soft foam tape, 1-1.5 mm | 1 roll | Must squash easily | Double-sided. Under the battery: a 35 x 10 mm strip between the cradles and a 10 x 10 mm square past the second one. A 10 x 10 mm square behind each capacitor | [Amazon: Tatuo double-sided foam tape, 1/2 in x 50 ft, 2 rolls](https://www.amazon.com/dp/B07DWX1NN9) |
| Masking tape | 1 roll |  | Holds the foam ring guides down, and a lead for a moment; labels for the leads |  |
| Solder, rosin core | 1 roll | For electronics, 0.6 to 0.8 mm | Every solder joint: the leads, the ring terminals, the LED strips, the speaker lugs and the XT30 |  |
| No-clean flux (pen or paste) | 1 |  | The LED strips' pads and the XT30 | [Amazon: Outus no-clean flux pens, 3 pcs](https://www.amazon.com/dp/B0953NGKXR) |
