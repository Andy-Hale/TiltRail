# Ordering the TiltRail board from JLCPCB (REV 0.0)

Everything JLCPCB needs is in this folder. You place the order at
<https://cart.jlcpcb.com/quote>. Options and prices are as they were on 1 Nov 2026.

| File | What it is | Where it goes |
|---|---|---|
| `railgame-pro_REV0.0_gerbers.zip` | The board itself: copper, solder mask, silkscreen, outline, drill files | "Add gerber file" at the top of the quote page |
| `railgame-pro_BOM_JLCPCB.csv` | Bill of materials: 54 lines, 102 parts, each with its LCSC part number | Assembly step, "BOM file" |
| `railgame-pro_CPL_JLCPCB.csv` | Pick-and-place: where each of the 102 parts sits, and its rotation | Assembly step, "CPL file" |
| `gerbers/` | The same files as the zip, unzipped, for looking at | Not uploaded |

The 5 M3 holes (plated, with a gold ground ring), the 2 tooling holes, 12 solder jumpers and 4 test
pads are bare board features, so they aren't in the BOM or CPL.

## 1. The board (PCB) options

Upload the zip. JLCPCB reads 2 layers and 110 × 45 mm from it. Set or check:

| Option | Choose | Why |
|---|---|---|
| Base material | FR-4 | |
| Layers | 2 | |
| PCB Qty | 5 | |
| Product type | Industrial/Consumer electronics | |
| Different design | 1 | |
| Delivery format | Single PCB | |
| PCB thickness | 1.6 mm | The housing drawings assume 1.6 |
| **PCB color** | **Green** | Purple with ENIG would force the dearer Standard assembly |
| Silkscreen | White | |
| Material type | FR4 TG135 (the default) | |
| **Surface finish** | **ENIG** (gold thickness 1U", the default) | Flat pads for the four leadless chips |
| Outer copper weight | 1 oz | |
| Via covering | Tented | The default and free |
| Via Plating Method | Not Specified (the default) | |
| **Min via hole size/diameter** | **0.3mm/(0.4/0.45mm)** (the default; don't change it) | Every hole on the board is 0.3 mm or larger |
| Board outline tolerance | ±0.2 mm (Regular) | |
| **Confirm production file** | **Yes** ($1.05 on 1 Nov) | JLCPCB emails you the files as they'll build them, including any edge rails they want to add, and waits for your OK. Worth it on a first order with parts over every edge: you see any rails they add before anything is made |
| **Mark on PCB** | **Remove Mark** (the default) | Free. JLCPCB stopped printing order numbers in May 2026 and adds no mark by default; the other choice is a 2D barcode. The board no longer carries the `JLCJLCJLCJLC` placeholder, which JLCPCB now asks customers not to use |
| Electrical test | Flying Probe Fully Test (the default) | |
| Humidity Indicator Card | No (the default) | |
| Gold fingers, castellated holes, edge plating, blind slots, UL marking | No | |

On 31 Oct this came to **$23.60** for 5 boards with a 2-day build, plus $1.05 for confirming the
production file: **about $24.65**. The rounded corners and plated holes cost nothing extra, and
nor do Remove Mark and the tooling holes (checked on the quote page, 1 Nov).
JLCPCB's Gerber viewer then shows the board; it should look like `../exports/railgame-pro_top.png`
and `_bottom.png`.

**PCB Remark.** Under Advanced Options on the quote page, paste this into **PCB Remark**. The box
takes 200 characters; this is 196, plain text:

```
Keep U8's 1.31mm centre-pad mask opening; leave in-pad vias (U1, U6, U8) unplugged. Parts overhang edges on purpose. Rails OK, no need to ask: mouse bites, at least 10mm on the ESP32 antenna edge.
```

The assembly instructions go in a second box, *Assembly remark* (section 2). Section 6 has the
full explanation of each point, ready for any email JLCPCB sends.

**No rails of our own.** Economic assembly doesn't require edge rails or fiducials, so the files
have none. It does require tooling holes, and the board has its own two (section 2). If JLCPCB
wants rails, the remarks say they may add them without asking: mouse bites (small perforated
tabs that snap off by hand), at least 10 mm wide on the ESP32 antenna edge and 5 mm elsewhere.
The antenna sits 6 mm past its edge, so a 10 mm rail still leaves the 2.5 mm clearance JLCPCB
wants at the panel's edge; the USB-C socket (1.5 mm past) and the side connectors (0.5 mm past)
fit inside a 5 mm rail the same way. "Confirm production file" still shows you any rails before
anything is made.

## 2. Assembly (PCBA) options

Turn on **PCB Assembly** under the board options:

| Option | Choose | Why |
|---|---|---|
| **PCBA type** | **Economic** | About $63 cheaper than Standard for this order |
| Assembly side | Top side | Every part is on the top |
| PCBA Qty | 5 (or 2 to start; the minimum is 2) | |
| **Confirm parts placement** | **Yes** ($0.45) | JLCPCB's engineers check every part's rotation before building (section 4) |
| **Tooling holes** | **Added by Customer** | Free. The board has its own: two 1.152 mm unplated holes in opposite corners, `TH1` near the bottom-left M3 hole at board (10.0, 40.0) and `TH2` near the top-right one at (105.0, 9.7) |
| Nitrogen reflow | Yes (for Economic), the default | No charge shown |
| Depanel boards & edge rail | No (the default) | JLCPCB lists a post-production fee for it. If they add rails, they snap off by hand |
| **Advanced Options → Assembly remark** | **Yes** | Opens a 500-character box for the text below |
| Anything else | Leave at the default | |

**Assembly remark.** Paste this into the box (495 of 500 characters, plain text):

```
Cut U6/U8 centre-pad paste exactly as our paste layer (windowed off the vias). Parts overhang every edge on purpose (USB-C 1.5mm, ESP32 antenna 6mm, side connectors 0.5mm). Rails OK if needed, no need to ask: mouse bites, at least 10mm on the ESP32 antenna edge, 5mm elsewhere. Tooling holes: 2x 1.152mm NPTH supplied. LS1 (KLJ-8530-5027) fits this CMT-8504 land pattern, + corner on the + pad. J6 is a female socket on a 2x4 header footprint. J7 pins are solid to copper planes: please preheat.
```

Click Next, upload the BOM and CPL files, then **Process BOM & CPL**.

## 3. Check the parts list page

- **Every line should show a matched part.** There are 54 lines: 31 Basic, 1 Preferred and 22
  Extended. Each Extended part type costs $3.07 to load. That's 16 surface-mount types, about $49. The 6 through-hole types (the JST, XT30, pin-header and pin-socket connectors) are soldered
  by hand, for about $6 in joint and labour fees. In an older forum reply, JLCPCB support said
  the $3.07 Extended fee also applies to hand-soldered parts, so they may add up to 6 × $3.07
  more: **budget $49–68 for loading fees** (16 surface-mount types, plus up to 6 connector types).
- **Stock of `U6`, the BQ24073RGTR charger (C15220).** On 1 Nov JLCPCB had 26,449, at $0.88
  each. It replaced the BQ24074RGTT (C2861252), which had run out; no pre-order is needed. If the
  page shows fewer than you need, either:
  - buy the shortfall in advance through JLCPCB's parts pre-order or global sourcing (the page
    offers it, or use "Parts Manager → Order parts"), then come back to the order; or
  - assemble fewer boards.
- **X-ray** is added automatically for `U5`, `U6`, `U7` and `U8`, about $16 for 5 boards. It's
  required for parts whose joints are hidden underneath them.
- Some parts have a minimum purchase quantity. The spares go into your JLCPCB parts stock for
  next time.

## 4. Check the placement preview

JLCPCB shows each part drawn over its pads. Rotations in the CPL are KiCad's own. JLCPCB's
library sometimes uses a different "zero" for a part, which is why "Confirm parts placement" is
worth the $0.45. Their engineers will fix any part that's turned wrong. It helps to look at
these yourself:

- **`J1`, the USB-C socket**, should sit on its row of pads with its metal legs in the four slots.
  Some JLCPCB footprints for this socket sit about 1.4 mm off.
- **Parts with a polarity**, which must point the right way:
  - **`LS1`, the buzzer**: its + corner must sit on the pad with the "+" mark (top left as the
    board is drawn, nearest the middle screw hole and edge A). On the part, + is the corner
    nearest the ⊕ printed on top. Its body is cut off at all four corners; three corners have a
    triangular metal tab, and the fourth only a thin metal strip along its cut. That strip corner
    lands on the top-right pad. Looking down, going clockwise, the corners are: strip, unmarked
    tab, −, +. All four corners have metal, so the part can sit on the pads turned the wrong
    way.
  - **`C12`, `C15`, `C22`, `C29`**, the round 220 µF cans: their stripe is the negative side.
  - **`D1`–`D4`**, the diodes.
  - **The chips `U1`–`U9`**: each pin-1 dot sits on the pin-1 pad.
- **The side-entry connectors `J2`, `J3`, `J10`, `J11` and the XT30 `J7`**: each one's opening
  faces the nearest board edge.

## 5. What it should cost (31 Oct and 1 Nov prices, 5 boards)

| | |
|---|---|
| Bare boards (green, ENIG), with "Confirm production file" | about $24.65 |
| Assembly fees (Economic): setup, stencil, Extended-part loading, hand soldering, X-ray, joints | about $85–103 (two fewer Extended types since 1 Nov; the high end if the 6 hand-soldered connector types also pay the $3.07 loading fee, section 3) |
| Parts | about $17 a board, so about $85, a little more for JLCPCB's spares and minimum quantities (the BQ24073 and the new buzzer cost about $4.50 less per board than the parts they replaced; the capped J12 adds about $0.10) |
| Shipping | about $25–35, plus any import duty shown at checkout |

## 6. Questions JLCPCB may email you, and the answers

- **"Vias are inside pads. Plug them?"** No; leave them as designed. They are:
  - one in `U8`'s centre pad;
  - four in `U6`'s centre pad;
  - the twelve 0.3 mm holes in the ESP32's (`U1`) ground pad, which are part of its footprint.

  They carry heat away from the chips. The solder paste on `U6` and `U8` is shaped to keep clear
  of them; the ESP32's footprint already does the same.
- **"We'd like to change the paste (stencil) openings."** Not on the centre pads of `U6` and
  `U8`: ask them to cut those as supplied. If the production files they email show plain squares
  there, point them to the Assembly remark (section 2).
- **"U8's centre-pad mask opening is smaller than the pad."** That's intended: 1.31 mm on a
  1.75 mm copper pad, to match the amplifier's own 1.1 mm pad and keep a mask dam to its pins.
  Keep it as supplied. When they email the production files, check it's still there.
- **"Parts overhang the board edge" (the ESP32 antenna, the USB-C socket, the side-entry
  connectors).** That's intended: the ESP32 module's antenna sits 6 mm past one long edge, the
  USB-C socket 1.5 mm past the other, and connectors are flush with both short edges and the
  antenna edge (up to 0.5 mm past).
- **"We'd like to add edge rails."** The remarks already say yes: mouse bites, at least 10 mm
  wide on the antenna edge (the antenna sits 6 mm past it, so that keeps their 2.5 mm clearance)
  and 5 mm elsewhere. When they send the production file, check that the antenna-edge rail is at
  least 10 mm wide.
- **"Where are the tooling holes?"** In the unplated-hole drill file (`NPTH`): two 1.152 mm
  holes, at board (10.0, 40.0) near the bottom-left corner and (105.0, 9.7) near the top-right,
  measured from the top-left corner with the USB-C edge at the top. In the Gerbers' own
  coordinates they are at (110.0, −140.0) and (205.0, −109.7). The file's two 0.65 mm holes are
  the USB-C socket's locating pegs.
- **"The part doesn't match its footprint" (`LS1`, `J6`).** Both are intended. `LS1`, the
  KLJ-8530-5027 buzzer, sits on the CMT-8504 land pattern: its four corner terminals land on the
  four pads, + on the pad marked "+" (section 4). `J6` is a female 2 × 4 socket on a 2 × 4
  pin-header footprint: the same 2.54 mm grid and 1.0 mm holes.
- **"`J7`'s pins are hard to solder."** The XT30's pins join the copper pours solidly, without
  thermal spokes, to carry up to about 5 A from the cell. Ask them to preheat the board, and to
  make sure solder fills both holes.
- **"Silkscreen runs past the board edge"** (the outlines of those same connectors). Trim it at
  the edge. That's intended.
- **Anything about part rotation**: accept their engineer's correction, or ask them to match
  the part's pin 1 to the pin-1 mark on the board.
