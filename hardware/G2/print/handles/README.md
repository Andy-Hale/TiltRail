# G2 handles: choose one style

A G2 needs two handles. Print **one** style, not all of these files. Every style bolts into the same end blocks and can be set at any of 24 angles.

![Grip handle, ball, pebble, wheel and peg](handle-styles.jpg)

*From left: a grip handle (style A), then the ball, pebble and wheel (style B), then the peg (style C).*

| Style | Folder | Print for one G2 | Bolts |
|---|---|---|---|
| **A. Grip handles** | [`grip-handles/`](grip-handles) | 2 × `HANDLE_hub_neck.stl`<br>2 × `HANDLE_knob.stl`<br>2 × one grip from `choose-one-grip/` | 2 × M6×20 hex |
| **B. Knob handles** | [`knob-handles/`](knob-handles) | 2 × one of `K1_ball.stl`, `K2_pebble.stl`, `K3_wheel.stl`<br>2 × `KNOB_cap_M6x45.stl` | 2 × M6×45 hex |
| **C. Peg handles** | [`peg-handles/`](peg-handles) | 2 × `K4_peg.stl`<br>2 × `HANDLE_knob.stl` | 2 × M6×20 hex |

Every style also needs two M6 × 25 mm fender washers, and CA glue (super glue) to glue each bolt's head into its knob or cap. The bolts are steel, DIN 933, fully threaded. Do not use M6×50 for style B: its tip would reach the rail module.

- **Style A** is the one in the assembly guide. The grip is a separate part, glued onto the hub + neck.
- **Style B** puts the hand at the end of the device. The photo in the main README shows the ball.
- **Style C** is the hub, the neck and a short grip in one part, so there is no grip to glue.

## Style A: the grips

![Five of the six grips](grip-shapes.jpg)

| File in `choose-one-grip/` | Shape | Size, mm |
|---|---|---|
| `HANDLE_grip.stl` | Round, smooth | 33 × 33 × 100 |
| `HANDLE_grip_Hexagons_amp1p01.stl` | Round, hexagon texture (not in the picture) | 33 × 33 × 100 |
| `HANDLE_grip_ergoA_controller.stl` | A, controller: oval swell and a 10° bend | 40 × 36 × 109 |
| `GRIP_B_pistol.stl` | B, pistol: oval, with a beavertail and a palm swell | 34 × 44 × 110 |
| `GRIP_C_paddle.stl` | C, paddle: a flat blade | 31 × 47 × 110 |
| `GRIP_D_barrel.stl` | D, barrel: round, widest in the middle | 36 × 36 × 110 |

Glue the controller grip with its bend pointing away from the end block. Glue the pistol grip with its beavertail toward the player: the left handle's grip is turned half a turn.

## Printing

HTPLA or PLA, 0.2 mm layers, 15 % gyroid infill, no supports. Every file is already in its print orientation.

- **Hub + neck and peg:** 4 walls. 0.12 mm layers over the top 40 mm (the teeth). 5 mm brim on the peg.
- **Grips:** 4 walls, 5 mm brim.
- **Ball, pebble, wheel:** 6 walls, because the bolt squeezes the whole part. 0.12 mm layers over the top 3 mm (the teeth). 5 mm brim on the wheel.

## Fitting

- **Style A:** steps 4 and 34 of the [assembly guide](https://andy-hale.github.io/TiltRail/g2-assembly/).
- **Style B:** glue an M6×45 bolt's head into each cap's hex pocket. Put the washer on the bolt, then the handle with its teeth toward the end block. Screw it into the tee nut and tighten by hand. To turn the pebble, loosen its cap two turns.
- **Style C:** as style A, but skip the grip in step 4.
