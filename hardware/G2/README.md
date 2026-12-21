# G2

The TiltRail handheld with buzzer sound. This is the final hardware: wings rev B3/B4, belly rev B5, rail module rev E4.

The G2 is finished and is no longer developed. The main TiltRail is now the [E2](../E2), which adds a speaker.

- Parts list: [`BOM.md`](BOM.md) to read here, or [`BOM.xlsx`](BOM.xlsx) as a spreadsheet
- Assembly: the [G2 assembly guide](https://andy-hale.github.io/TiltRail/g2-assembly/)

## Files

| Folder | What it holds |
|---|---|
| `print/` | STL files for the body, already in their print orientation |
| `print/handles/` | Three handle styles. [Choose one](print/handles) |
| `print/rail-module/` | The rail module in three V angles: 26.5° (fast ball), 45° (standard) and 55.5° (slow). Print one |
| `cad/` | STEP files: the whole assembly (zipped), the cable routes, each rail module, and the knob and peg handles |

## Printing

Printed on a Bambu H2D with 0.4 mm nozzles. The wings need a bed of about 250 × 250 mm. The rail module needs about 300 × 280 mm and two materials.

- **Material:** HTPLA for every part (as built: Proto-pasta Dusty Smoke and Midnight Multicolor). The rails are Proto-pasta conductive PLA.
- **Settings:** 0.2 mm layers, 5 walls, 4 top and 4 bottom layers, 15 % gyroid infill, elephant-foot compensation 0.1 mm.
- **Supports:** off, except for the end blocks and the rail module.
- **End blocks:** tree supports from the plate. Put a Ø22 mm support blocker over the tee-nut recess.
- **Handles:** see [`print/handles`](print/handles).
- **OLED bezel:** front face down, no supports.
- **Belly ring and tray:** no supports. Print the ring split face down and the tray floor down.

### Rail module (two materials in one print)

1. Load the body and rails STL files together. When the slicer asks "Load these files as a single object with multiple parts?", choose **Yes**.
2. Set the body to HTPLA and the rails to conductive PLA.
3. Do not move or rotate the two parts relative to each other.
4. Set the bottom shell thickness to 3.6 mm. The flat base must print solid.
5. Tree supports with "On build plate only". Brim 5 mm. Ironing off for the rails.
6. Use 0.12 mm layers for the 26.5° module, and 0.2 mm for the other two.

## No spot welder?

Buy a protected 21700 pack with its wires already attached, and solder an XT30 plug onto them. It takes the place of the welded pack: skip steps 8 to 12 of the assembly guide, and the battery pack parts in the [parts list](BOM.md). The first TiltRail was built this way.

- **Pack:** KeepPower P2150R 1S1P custom-wired pack: 21700, 5,000 mAh, protected, 15 A ([Illumn](https://www.illumn.com/21700-keeppower-p2150r-custom-wired-5000mah-high-discharge-protected-battery-pack.html)). It is 74.5 × 21.6 mm, which fits the belly. If it is tight, leave out the foam at the end without the wires (step 32).
- **Plug:** one XT30U **female** (the board has the male): [Amazon: MADCATZ XT30U, 5 pairs](https://www.amazon.com/dp/B0DB5DPDB8).
- **Heat-shrink:** thin tube, one piece for each wire.

To fit the plug:

1. **Work on one wire at a time.** Cut only the red wire, just below the pack's own plug. Never cut both wires together: the cutters would short the pack.
2. Slide a piece of heat-shrink onto the red wire. Strip about 4 mm, tin it, and solder it to the XT30's **+** terminal. Shrink the tube over the joint.
3. Only then cut the black wire. Heat-shrink on, strip, tin, solder it to the **−** terminal, and shrink the tube.
4. Meter the plug: red probe on +. It should read 3.0–4.2 V.

