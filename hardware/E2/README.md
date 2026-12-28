# E2

The TiltRail handheld with a speaker. This is the main TiltRail hardware.

- Parts list: [`BOM.md`](BOM.md) to read here, or [`BOM.xlsx`](BOM.xlsx) as a spreadsheet
- Assembly: the E2 assembly guide is being revised after the latest builds and is not published yet

The E2 keeps the G2's rail module, end blocks, handles, display and board. Its battery is a ready-made protected pack, so you don't need a spot welder. What is new is the hull: a one-piece body (the frame and both wings in one print) on a deep pan. The pan holds the board, the battery and a sealed 0.58 L box for a 2-inch speaker.

## Files

| Folder | What it holds |
|---|---|
| [`print/`](print) | STL files for every printed part, already in their print orientation |
| [`print/rail-module/`](print/rail-module) | The rail module in three V angles: 26.5° (fast ball), 45° (standard) and 55.5° (slow). Print one |
| [`cad/`](cad) | The body, pan, box lid and grille as STL files in their position in the device, and STEP files of each rail module |
| [`source/`](source) | The Python model that makes the body, pan, box lid, grille and foam ring guides |

The body, pan, box lid and grille were modeled as meshes in Python, so there is no STEP file of them: change them in [`source/`](source). STEP files of the end blocks, OLED bezel and handles are in the G2's assembly: [`../G2/cad`](../G2/cad).

## Printing

Printed on a Bambu H2D with 0.4 mm nozzles.

- **Bed size:** the body, the pan and the rail module each need a bed of about 300 × 290 mm. The body is 340 mm long, so its file is already turned 44° to lie across the bed. The other parts fit on about 250 × 250 mm.
- **Material:** PLA or HTPLA. As built: Proto-pasta Premium Basic PLA in black for the body, pan, box lid, grille, OLED bezel, end blocks and knobs, and Proto-pasta Marine Dream HTPLA for the rail module and the handles' hubs and grips. The rails are Proto-pasta conductive PLA.
- **Settings:** 0.2 mm layers, 5 walls, 4 top and 4 bottom layers, 15 % gyroid infill, elephant-foot compensation 0.1 mm.
- **Time:** about 58 hours in five print jobs, at slow settings. The [parts list](BOM.md#print-jobs-as-built) has each job.
- **Supports:** off, except for the body, the end blocks and the rail module.
- **Pan:** floor down, no supports.
- **Box lid:** smooth face on the bed, no supports.
- **Grille:** outer face on the bed, no supports.
- **OLED bezel:** front face down, no supports.
- **End blocks:** tree supports from the plate. Put a Ø22 mm support blocker over the tee-nut recess.
- **Handles:** no supports. 4 walls for the hub + neck, and 0.12 mm layers over its top 40 mm (the teeth).
- **Foam ring guides:** flat face down, no supports. They are a tool for cutting the speaker's foam seal; print them once.

### Body (supports in five places)

The body prints with its flat bottom face on the bed, and the wings stand 9 mm above the bed. It needs supports in five places only, all from the build plate and 9 mm tall:

- under the four tongues at the ends (1 to 4 in the picture)
- under the rear wing's floor where the rail is open for the display plug (5)

Paint these supports, or use automatic supports with "On build plate only" and a threshold angle of 30°. Check the slicer preview: there must be no supports anywhere else, and none inside the body.

![The five support places under the body](print/E2_body_supports.png)

### Rail module (two materials in one print)

1. Load the body and rails STL files together. When the slicer asks "Load these files as a single object with multiple parts?", choose **Yes**.
2. Set the body to PLA or HTPLA and the rails to conductive PLA.
3. Do not move or rotate the two parts relative to each other.
4. Set the bottom shell thickness to 3.6 mm. The flat base must print solid.
5. Tree supports with "On build plate only". Brim 5 mm. Ironing off for the rails.
6. Use 0.12 mm layers for the 26.5° module, and 0.2 mm for the other two.

## Notes for the build

- **Speaker:** check each Gikfun EK1725 before use; the [parts list](BOM.md#bought-parts) gives the two sizes to measure.
- **Speaker seal:** a ring of 1/16 in closed-cell foam, 48.4 mm inside and 53.0 mm outside, cut with the two printed guides. The pan's pocket is drawn for foam that measures about 1.35 mm thick.
- **Box lid:** glued to the pan with CA glue, and clamped by six screws. Leave the screws in until the glue has dried: overnight, about 12 hours. Keep glue out of the six screw holes: CA glue in a thread can lock a screw in. Let a fan blow over the pan until the next day, so that no white haze settles on it, and wipe off any haze with a microfiber cloth.
- **Strip leads:** each lead is 135 mm long and carries its 330 Ω resistor and 1000 µF capacitor in one shrunk bundle, 35 mm from the strip end. Front and rear are the same.
- **Ring terminals:** crimped onto the rail wires, then soldered.
- **USB-C:** the window in the pan is 11.0 × 5.4 mm.
- **Firmware:** TiltRail OS with `#define DEVICE DEV_E2`. See the [main README](../../README.md#firmware).

## Battery

The E2 is built with a ready-made, protected 21700 pack: the KeepPower P2150R with wires attached, 5,000 mAh. It snaps into the pan's two cradles. It only needs a plug that fits the board, an XT30U **female**. Both are in the [parts list](BOM.md#battery).

The pack is live all the time. Never let its two bare wires touch.

1. Cut the pack's own plug off **one wire at a time**, black first. A snip through both wires shorts the pack through your cutters. Tape over black's bare end, then cut red.
2. Slide a piece of heat-shrink onto each wire.
3. Leave black taped. Strip about 5 mm of red, tin it and solder it to the XT30's **+**. Shrink the tube over the joint.
4. Take the tape off black and solder it to the **−** the same way.
5. Meter the plug on DC volts, red probe on +. It should read +3.0 to +4.2 V. A minus sign means that the wires are swapped: a reversed pack destroys the board.

Use only a protected 1S pack (3.7 V nominal). The board has no battery fuse: the protection board inside the pack is what stops a short.

### Option: weld the pack yourself

If you have a battery spot welder, you can build the G2's pack instead, from an EVE 50E cell and a protection board. It uses the same plug and the same cradles. The [parts list](BOM.md#option-weld-the-pack-yourself) has its parts, and steps 8 to 12 of the [G2 assembly guide](https://andy-hale.github.io/TiltRail/g2-assembly/) show how to build it.

## Other handles

Every handle style of the G2 fits the E2: see [`../G2/print/handles`](../G2/print/handles). The ergo grip bends 10°. As modeled, the bend points away from the rails. Glue it in whatever direction is most comfortable for you.
