"""E2 "C2 Delta" hull, rev B (30 Nov 2026; A1 = glued lid in a tongue-and-groove joint, printed roof over the pod; B = fit-check kit: board 10.5 mm lower and 26 mm tailward so every plug has its free length (lib.PLUG_NEEDS), stepped bulkhead, USB-C window, cell under the board at the head end, capacitor clips, bridged screw seats, insert mouths, OLED opening in the frame): frame + pan + box lid + grille, on the real G2 rev B5 parts.

Frame = G2's two wing keel units made one part, open in the middle; it takes over their wing and end-block joints.
Pan   = the deep hull below z -37: speaker pod, sealed box (middle + tail), head bay with the board (parts up) and the cell.
Frame: z -37..-28 under the wings.  Pan: floor..-37.  Device frame as lib.py (x track, -y player, z up).
Fit-check kit. Not run: stiffness FEA, G2-style voxel cable routing.
"""
import os, sys, json
import numpy as np, trimesh
from geom import *
from concepts import *
import concepts as C

N = "C2"
C.REAR_CORNER_OUT = 18.0     # rev B: rear corner facets 18 mm nearer the ends (room for the whole XT30 plug section, not only its center line)
CFG = CONCEPTS[N]; ZF = CFG["ZF"]; SP = Spk(CFG["M"])
ZS = -37.0                 # frame / pan split = G2's keel bottom (KEEL_Z)
WB, WING_IN, SK, SH_X = -28.0, 24.6, 37.0, 162.0
RHO = 1.24e-3

# ---- G2 joints the frame reuses (concept.py: KEEL_ST, KEEL_USE, JOINT_X/Y, TONGUE_X/Y, KEEL_TG)
KEEL_SCREWS = [(sx * x, sy * y) for sx in (-1, 1) for sy, row in ((-1, ((111, 28.2), (131, 28.2), (158, 33.4))), (1, ((111, 33.4), (131, 33.4), (158, 33.4)))) for x, y in row]
RING_SCREWS = [(-64, -31.5), (64, -31.5), (-16, 28.2), (34, 28.2)]       # M3x6 in G2; here M3x10 in a 3 mm counterbore
TONGUES = [(sx * 165.0, sy * 30.8) for sx in (-1, 1) for sy in (-1, 1)]
# all 12 keel stations are used again: with the board at x -116..-6 the front |x| 111 inserts are 35 mm outside the antenna keep-out

# ---- board (parts up, edge A on the rear wall) and cell
BX0 = -116.0               # board head edge; tail edge -6. The head end of the hull is a rising prow, so the board sits where the XT30 has its 28 mm and J3/J10 their 22
BY_A = 34.5                # edge A (USB-C side) 0.5 mm off the rear wall's inside; the USB-C shell ends 1.0 mm inside the wall's outside face
BZ_TOP = -60.5             # board's parts face. J4 (OLED, top entry, under the rear wing) then has 22.4 mm up to the wing (rule 22)
HOLES = [(BX0 + hx, BY_A + hy) for hx, hy in ((4, -41), (19, -4), (69, -4), (106, -4), (106, -41))]
USB_X = BX0 + 55.0
USB_WIN = (11.0, 5.4, 1.2)      # rev B3: window width, height, top-corner chamfer (rev B2: 14.0, 9.0, 2.5). Review 9: 11.0 x 5.4, not 10.4 x 5.2: the board is located only by
                                # screw clearance on printed posts, and 5.4 puts sill and lintel on 0.2 mm layers (print z 35.2 and 40.6)
CELL = dict(x0=-116.0, x1=-42.0, y=11.0, z=ZF + WALL + 0.8 + 10.75, r=10.75)      # leads at the head end (x0); the floor is full depth from x -116.7
# pan screws (M3x8 button from above, under the module bay, outside the module's bottom flange |y| <= 9.5): (x, y, tie)
PAN_SCREWS_T = [(-157.0, -15.0, ("x", -162.0)), (-157.0, 15.0, ("x", -162.0)), (-22.0, -18.0, ("y", -14.0)), (24.5, 15.0, ("x", 16.5)),
                (100.0, -15.0, ("v", 100.0)), (100.0, 15.0, ("v", 100.0)), (150.0, -15.0, ("x", 162.0)), (150.0, 15.0, ("x", 162.0))]      # the tail pair is at 150, clear of the lid ledge and its glue groove
PAN_SCREWS = [(x, y) for x, y, _ in PAN_SCREWS_T]
CAPS = [dict(x=-125.0, y=-16.0), dict(x=-106.0, y=-16.0)]      # clips for the two 1000 uF strip capacitors (8 x 16 mm cans, axis along x)
CAP_Z = -68.0
CAP_CLIPS = False      # pan rev B4 (D107, 12 Dec): no capacitor supports. The two capacitors ride on the strip leads, heat-shrunk to the wires beside the J3 / J10 plugs
ONE_PIECE = True       # body rev A (D98, D100; 13 Dec): frame + front wing + rear wing as one print. No frame-to-wing screws, no frame tongues
WELD = 0.15            # the frame's rail tops are raised this far into the wing floors, so the union is a true overlap and not two faces that only touch
G2MESH = os.path.join(os.path.dirname(os.path.abspath(__file__)), "inputs")      # the wings and the board envelope, in the device frame
INS = 0.6                  # insert mouth chamfer (D31)
# wire clips on the frame's inner walls (rev B1): (x, side) with side -1 = front, +1 = rear. A lay-in slot 2.4 wide, 7 deep, mouth 1.4, open upward.
CLIPS = [(-95.0, -1), (-66.0, -1), (22.0, -1), (55.0, -1), (80.0, -1), (-95.0, 1), (-66.0, 1), (-10.0, 1), (40.0, 1), (70.0, 1)]
CLIP_SLOT, CLIP_FINGER, CLIP_BARB, CLIP_HALF = 2.4, 1.2, 0.5, 3.0
XB_REAR, XB_FRONT, YJ0, BT = 16.5, -33.5, -14.0, 2.4         # stepped bulkhead: rear part at x 16.5 (J11 needs 22 mm), front part at x -33.5, step wall at y -16.4..-14


def SEAT(x, y):
    """Counterbore depth of a frame screw: 2 mm at the keel stations (M3x12, as G2), 2.6 mm at the four ring-joint stations (M3x10: the wing's holes there end at z -23.4, so the tip stops 1.0 mm short)."""
    return 2.6 if (x, y) in RING_SCREWS else 2.0


def spk_frame(m):
    """Place a mesh modeled in speaker coordinates (u = x, v = up the face, w = out of the cone) on the mounting plane."""
    R = np.eye(4); R[:3, 0] = (1, 0, 0); R[:3, 1] = -D_DN; R[:3, 2] = A_AX; R[:3, 3] = SP.B
    m = m.copy(); m.apply_transform(R); return m


def zc(x, y, z0, z1, r, n=40):
    return cyl((x, y, z0), (x, y, z1), r, sections=n)


def region(d=0.0):
    """The box side of the stepped bulkhead, set back d from the bulkhead's head-bay face (tall solid)."""
    return U(box(XB_REAR + d, 400, -200, 200, -200, 50), box(XB_FRONT + d, 400, -200, YJ0 - d, -200, 50))


def box_region():
    return region(0.0)


def bulkhead_solid():
    return D(region(0.0), region(BT))


def in_box(x, y):
    return x > XB_REAR or (x > XB_FRONT and y < YJ0)


def build():
    sp, pcs, cuts = C.pieces(N)
    cuts = cuts[:-1]            # drop the block-out's USB opening: the pan has its own U slot at the board's real port
    # rev A1: a printed roof over the pod and flanks, 0.8 mm below the rim, so the lid only has to close the straight-walled base
    pcs = [pcs[0]] + [pl + [(P((0, 0, 1), (0, 0, ZS - 0.8)), True)] for pl in pcs[1:]]
    base_in = lambda t: C.solid([pcs[0]], [], t)
    outer = C.solid(pcs, cuts, 0.0); inner = C.solid(pcs, cuts, WALL)
    below = box(-400, 400, -400, 400, -400, ZS)
    P_ = {}
    # ------------------------------------------------------------------ pan
    pan = I(D(outer, inner), below)
    reg = box_region()
    bulk = I(outer, bulkhead_solid(), box(-400, 400, -400, 400, -400, ZS - 2.4))
    # speaker collar: baffle floor (w -2.4..0), pocket walls up to the skin, 4 insert bosses behind
    BB = [P((1, 0, 0), (400, 0, 0)), P((-1, 0, 0), (-400, 0, 0)), P((0, 1, 0), (0, 200, 0)), P((0, -1, 0), (0, -200, 0)), P((0, 0, 1), (0, 0, 50)), P((0, 0, -1), (0, 0, -300))]
    # pan rev B3 (6 Dec): shelf 2.75 below the pads (was 3.0), lip back 3.75 (was 4.0), hole unchanged 48.8; see the constants. Nothing else in the pocket moved.
    # pan rev B2 (3 Dec): the pocket of coupon 3F. Four corner pads at w PAD, a 53.1 recess for the rolled ring down to the foam shelf, a 48.8 hole,
    # a uniform 1.0 mm lip under the foam (its back is 4.0 mm behind the pads, in front of the terminal board's lower edge at 4.44).
    THINP = SHELF3F - LIP3F
    col = spk_frame(box(-31.2, 31.2, -31.2, 31.2, THINP, GR))
    pocket = spk_frame(box(-26.8, 26.8, -26.8, 26.8, PAD, GR + 3))
    recess = spk_frame(cyl((0, 0, SHELF3F), (0, 0, PAD + 1), BEAD_R))
    rebate = spk_frame(box(-29.4, 29.4, -27.2, 29.4, GR - 2.2, GR + 3))      # its lower edge stops short of the nose, leaving a 45 deg lip (review: no feather edge)
    hole = spk_frame(cyl((0, 0, -12.0), (0, 0, 1), NECK_R3F))
    # the baffle is thick down both sides (|u| 16.9..31.2) from the top inserts to the nose: the insert bosses hang under a 45 deg face,
    # and as separate bosses they started in mid-air (review finding 1). The top and bottom middle stay thin: the terminal board stands behind one of them.
    # Strips reach w -10.0 (were -8.0): the inserts now sit 3.2 mm below the pads (top w -2.8), bore to -7.0, tip hole to -9.0 (M3x14, tip at w -7.8).
    strips = [spk_frame(box(min(su * 16.9, su * 31.2), max(su * 16.9, su * 31.2), -45.0, 25.3, INS_TOP3F - 7.2, THINP + 0.01)) for su in (-1, 1)]
    ins = []
    for su in (-1, 1):
        for sv in (-1, 1):
            u, v = su * 21.1, sv * 21.1; k = 20.3 / 21.1
            ins += [spk_frame(m_) for m_ in (cyl((u, v, INS_TOP3F), (u, v, PAD + 1), 2.6), cyl((u * k, v * k, INS_TOP3F), (u * k, v * k, PAD + 1), 2.6),
                                             cone((u, v, INS_TOP3F + 0.01), (u, v, INS_TOP3F - INS), 2.0 + INS, 2.0), cyl((u, v, INS_TOP3F - 4.2), (u, v, INS_TOP3F + 0.01), 2.0),
                                             cyl((u, v, INS_TOP3F - 6.2), (u, v, INS_TOP3F - 4.19), 1.65))]
    collar = I(U(col, *strips), outer, below)
    collar = D(collar, box(-40, 40, YW + WALL, 0, ZS - 2.4, ZS + 1))        # nothing of the collar above the lid plane behind the front wall: the lid passes over it
    pan = D(U(pan, collar, bulk), pocket, recess, rebate, hole, *ins)
    # glue groove along the top of the bulkhead (0.8 wide, 0.6 deep), so the lid's lap there holds a bead like the outer groove does
    pan = D(pan, I(D(region(0.8), region(1.6)), base_in(WALL + 0.5), box(-400, 400, -400, 400, ZS - 2.4 - 0.6, ZS + 1)))
    # box stiffening rib at x 100 (a ring, so the box stays one volume) and the pan-screw bosses
    rib = D(I(outer, box(98.8, 101.2, -400, 400, -400, ZS - 2.4)), poly([P((1, 0, 0), (110, 0, 0)), P((-1, 0, 0), (90, 0, 0)), P((0, 1, 0), (0, 24, 0)), P((0, -1, 0), (0, -24, 0)), P((0, 0, -1), (0, 0, ZF + 12)), P((0, S, S), (0, 0, ZS - 8)), P((0, -S, S), (0, 0, ZS - 8))]))
    pan = U(pan, rib)
    zb0, zb1 = ZS - 12.0, ZS - 2.4
    zh0 = ZS - 8.4            # head-bay bosses stand to the rim (no lid there); hole 7.6 deep for the same M3x8
    def hang(x, y, r, ax, wall, zt, zb):
        """Screw boss whose whole underside is one 45 deg plane falling toward the wall it grows from: its lowest edge is on the wall, so no layer starts in mid-air."""
        if ax == "v":      # boss astride the rib at x = wall: a V underside whose lowest line lies on the rib
            return I(zc(x, y, zb - 40, zt, r), poly([P((S, 0, -S), (wall + r, 0, zb)), P((-S, 0, -S), (wall - r, 0, zb))] + BB))
        a = x if ax == "x" else y
        sgn = 1.0 if a > wall else -1.0
        far = a + sgn * r
        if ax == "x":
            body = U(zc(x, y, zb - 40, zt, r), box(min(a, wall), max(a, wall), y - r, y + r, zb - 40, zt)); pl = P((sgn * S, 0, -S), (far, 0, zb))
        else:
            body = U(zc(x, y, zb - 40, zt, r), box(x - r, x + r, min(a, wall), max(a, wall), zb - 40, zt)); pl = P((0, sgn * S, -S), (0, far, zb))
        return I(body, poly([pl] + BB))
    for (x, y, t_) in PAN_SCREWS_T:
        if in_box(x, y): pan = U(pan, I(hang(x, y, 5.0, t_[0], t_[1], zb1, zb0), outer, reg))
        else: pan = U(pan, I(hang(x, y, 4.2, t_[0], t_[1], ZS, zh0), outer))
    def pan_holes(p):      # insert holes: 4 mm insert + stop, chamfered mouths (D31); in the box a glue ring on each boss top seals the screw hole to the lid
        for (x, y) in PAN_SCREWS:
            zt, dep = (zb1, 5.6) if in_box(x, y) else (ZS, 7.6)
            p = D(p, zc(x, y, zt - dep, zt + 1, 2.0), cone((x, y, zt + 0.01), (x, y, zt - INS), 2.0 + INS, 2.0))
            if in_box(x, y): p = D(p, D(zc(x, y, zt - 0.5, zt + 1, 4.1), zc(x, y, zt - 1, zt + 2, 3.3)))
        return p
    pan = pan_holes(pan)
    # board posts (M3 inserts in their tops; the board is screwed down from above)
    posts = []
    zp = BZ_TOP - 1.6
    for (x, y) in HOLES:
        p = zc(x, y, ZF, zp, 3.5)
        if y > 20: p = U(p, box(x - 1.6, x + 1.6, y, YR - 1.0, ZF, zp - 3.5))                 # rib to the rear wall, kept below the board's solder side
        elif x > -60: p = U(p, box(x - 1.6, x + 1.6, YJ0 - 1.0, y, ZF, zp - 3.5))            # rib to the step wall
        else: p = U(p, box(x - 9.0, x + 9.0, y - 1.2, y + 1.2, ZF, ZF + 22.0))               # free-standing post: a fin at its foot so it does not wobble while printing
        posts.append(I(p, outer))
    pan = D(U(pan, *posts), *[zc(x, y, zp - 5.6, zp + 1, 2.0) for (x, y) in HOLES], *[cone((x, y, zp + 0.01), (x, y, zp - INS), 2.0 + INS, 2.0) for (x, y) in HOLES])
    # cell: two snap cradles and end stops on the floor
    cr = []
    for xc in (CELL["x0"] + 14, CELL["x1"] - 14):
        ring = D(cyl((xc - 3, CELL["y"], CELL["z"]), (xc + 3, CELL["y"], CELL["z"]), CELL["r"] + 2.0), cyl((xc - 4, CELL["y"], CELL["z"]), (xc + 4, CELL["y"], CELL["z"]), CELL["r"] + 0.15),
                 box(xc - 4, xc + 4, CELL["y"] - 20, CELL["y"] + 20, CELL["z"] + 4.0, CELL["z"] + 30))     # mouth 20.3 for the 21.5 cell: 0.6 mm of spring per arm
        foot = box(xc - 3, xc + 3, CELL["y"] - 9, CELL["y"] + 9, ZF, CELL["z"] - CELL["r"] + 2)
        cr.append(I(U(ring, D(foot, cyl((xc - 4, CELL["y"], CELL["z"]), (xc + 4, CELL["y"], CELL["z"]), CELL["r"] + 0.15))), outer))
    stops = [I(box(CELL["x0"] - 2.6, CELL["x0"] - 0.6, CELL["y"] - 7, CELL["y"] + 7, ZF, CELL["z"] + 3), outer),
             I(box(CELL["x1"] + 0.6, CELL["x1"] + 2.6, CELL["y"] - 7, CELL["y"] + 7, ZF, CELL["z"] + 3), outer)]
    # strip capacitors: a web off the head wall carrying two C clips, below the J2 plug and outside the antenna zone
    zw = CAP_Z - 5.85 - 2.8
    if CAP_CLIPS: cr.append(I(box(-161.0, CAPS[-1]["x"] + 3.0, CAPS[0]["y"] - 1.2, CAPS[0]["y"] + 1.2, ZF, zw + 0.01), outer))
    for cp in (CAPS if CAP_CLIPS else []):
        xc, yc = cp["x"], cp["y"]
        bore = cyl((xc - 4, yc, CAP_Z), (xc + 4, yc, CAP_Z), 4.35)
        ring = D(cyl((xc - 3, yc, CAP_Z), (xc + 3, yc, CAP_Z), 5.85), box(xc - 4, xc + 4, yc - 10, yc + 10, CAP_Z + 1.2, CAP_Z + 20))      # mouth 8.4 for the 8.5 can: a lay-in cradle with a light grip
        foot = poly([P((1, 0, 0), (xc + 3, 0, 0)), P((-1, 0, 0), (xc - 3, 0, 0)), P((0, 1, 0), (0, yc + 4, 0)), P((0, -1, 0), (0, yc - 4, 0)), P((0, 0, 1), (0, 0, CAP_Z - 2.0)),
                     P((0, 0, -1), (0, 0, zw - 0.5)), P((0, S, -S), (0, yc + 1.2, zw)), P((0, -S, -S), (0, yc - 1.2, zw))])
        cr.append(D(U(ring, foot), bore))
    pan = U(pan, *cr, *stops)
    # USB-C window in the rear wall. Rev B..B2: 14 x 9 (drawn for tilting the board in, and to admit a plug's body).
    # Rev B3: 11.0 x 5.4 (G2: 10.2 x 5.05), top corners chamfered 1.2 so its lintel is an 8.6 mm bridge. The board goes in flat and slides back
    # (3.5 mm of room toward the player), so only the socket's nose (8.94 x 3.26) passes. The shell ends 1.0 mm inside the wall's outside face;
    # Andy measured 2.25..2.35 mm of plug metal showing on G2 (flush shell) with three cables, so a plug's body stays about 1.3 mm outside this wall.
    zu = BZ_TOP + 1.6
    UW, UH, UC = USB_WIN
    win = poly([P((1, 0, 0), (USB_X + UW / 2, 0, 0)), P((-1, 0, 0), (USB_X - UW / 2, 0, 0)), P((0, 1, 0), (0, YR + 5, 0)), P((0, -1, 0), (0, YR - 6, 0)), P((0, 0, 1), (0, 0, zu + UH / 2)), P((0, 0, -1), (0, 0, zu - UH / 2)),
                P((S, 0, S), (USB_X + UW / 2 - UC, 0, zu + UH / 2)), P((-S, 0, S), (USB_X - UW / 2 + UC, 0, zu + UH / 2))])
    pan = D(pan, win, cyl((XB_REAR - 5, 4, -58), (XB_REAR + 5, 4, -58), 4.0))      # and the speaker-lead hole in the bulkhead (grommet)
    P_["pan"] = pan
    # ------------------------------------------------------------------ lid over the box (glued or gasketed on a ledge)
    # Lid joint (D44: glued; no glue or bloom may reach an outside surface): the ledge is 4.5 mm wide with a 1.8 x 1.6 mm
    # glue groove 1.0 mm in from the wall; the lid carries a 1.2 x 1.2 mm tongue that sits in the groove. The glue stays in
    # the groove, 3 mm inside the wall and 2.4 mm below the rim, and the frame covers the joint.
    zl = ZS - 2.4
    ledge = U(*[I(D(outer, base_in(WALL + w_)), reg, box(-400, 400, -400, 400, zl - d1, zl - d0))
                for w_, d0, d1 in ((4.5, 0.0, 2.0), (3.8, 2.0, 2.9), (3.1, 2.9, 3.8), (2.4, 3.8, 4.7), (1.7, 4.7, 5.6), (1.0, 5.6, 6.5), (0.3, 6.5, 7.4))])   # 0.7 out per 0.9 down: still inside 45 deg where the wall behind is the 50 deg end ramp
    reg_g = region(BT + 1.0)        # the groove stops 1 mm short of the bulkhead (it must not cut through it)
    groove = I(D(base_in(WALL + 1.0), base_in(WALL + 2.8)), reg_g, box(-400, 400, -400, 400, zl - 1.6, zl + 1))
    reg_in = region(BT + 1.6)      # no tongue over the bulkhead: the lid laps onto its top there
    tongue = I(D(base_in(WALL + 1.3), base_in(WALL + 2.5)), reg_in, box(-400, 400, -400, 400, zl - 1.2, zl + 0.1))
    tongue = D(tongue, box(140, 400, -200, -15, -200, 50))      # no tongue round the front tail corner, where the groove's walls lean (review 9); the glue fills the groove there
    P_["pan"] = D(U(P_["pan"], D(ledge, pocket, recess, rebate, hole, *ins)), groove)
    P_["pan"] = pan_holes(P_["pan"])
    # Where the delta flanks widen the hull in front of y -35, the ledge (box side) and the flank's roof (head side) would be flat
    # ceilings hanging from the outer wall. A 45 deg corbel under each makes them self-supporting (found by fdm.py, rev B).
    yi = YW + WALL
    bnd = [P((1, 0, 0), (400, 0, 0)), P((-1, 0, 0), (-400, 0, 0)), P((0, -1, 0), (0, -200, 0)), P((0, 0, -1), (0, 0, -300))]
    cb_box = poly([P((0, 1, 0), (0, yi + 0.1, 0)), P((0, 0, 1), (0, 0, zl - 7.39)), P((0, S, -S), (0, yi, zl - 7.4))] + bnd)
    cb_head = poly([P((0, 1, 0), (0, yi + 0.1, 0)), P((0, 0, 1), (0, 0, ZS - 2.79)), P((0, S, -S), (0, yi, ZS - 2.8)), P((1, 0, 0), (XB_FRONT + 0.1, 0, 0))] + bnd[1:])
    side = U(box(31.2, 400, -400, 400, -400, 50), box(-400, -31.2, -400, 400, -400, 50))
    # tail tip: the ledge passes close over the rising floor; a 45 deg wedge off the end wall carries its last steps round the corner facets
    cb_tail = poly([P((1, 0, 0), (400, 0, 0)), P((0, 1, 0), (0, 200, 0)), P((0, -1, 0), (0, -200, 0)), P((0, 0, -1), (0, 0, -300)), P((0, 0, 1), (0, 0, zl - 7.39)), P((-S, 0, -S), (144.0, 0, zl - 7.4))])
    P_["pan"] = U(P_["pan"], I(cb_box, outer, reg, side), I(cb_head, outer), I(cb_tail, outer, reg))
    # pan rev B2: the measured magnet is 39.28 dia with a square rear edge 27.1 mm behind the frame; its lowest edge came within 0.15 mm of the floor.
    # A scoop in the floor (the magnet grown 1.2 mm, never deeper than leaves a 1.0 mm floor) restores 1.1 mm of air there.
    mag_room = spk_frame(cyl((0, 0, PAD - SPK["G"] - 1.2), (0, 0, PAD - SPK["G"] + SPK["J"]), SPK["H"] / 2 + 1.2))
    P_["pan"] = D(P_["pan"], I(mag_room, box(-400, 400, -400, 400, ZF + 1.0, 50)))
    P_["pan"] = I(P_["pan"], box(-161.75, 161.75, -400, 400, -400, 50))      # 0.25 mm of air to each end block (review 4)
    lid = U(I(base_in(WALL + 0.25), reg, box(-400, 400, -400, 400, zl, ZS)), tongue)
    lid = D(lid, *[zc(x, y, ZS - 5, ZS + 1, 1.7) for (x, y) in PAN_SCREWS if in_box(x, y)])
    P_["lid"] = lid
    lid_glued = I(outer, reg, box(-400, 400, -400, 400, zl - 0.2, ZS))          # for the seal check only: the lid with its glue line filled
    # ------------------------------------------------------------------ grille (bezel over the driver, 4 screws through the driver's slots)
    gr = spk_frame(box(-29.1, 29.1, -27.0, 29.1, GR - 2.0, GR))
    slots = I(spk_frame(cyl((0, 0, GR - 4), (0, 0, GR + 2), 22.5)), U(*[spk_frame(box(-30, 30, k * 3.4 - 0.95, k * 3.4 + 0.95, GR - 4, GR + 2)) for k in range(-7, 8)]))
    pts = [(su * 21.1, sv * 21.1) for su in (-1, 1) for sv in (-1, 1)]
    feet = [spk_frame(cyl((u, v, 1.0), (u, v, GR - 1.9), 4.3)) for u, v in pts]          # they press the frame corners (front at w 1.0) onto the pads
    g = I(U(D(gr, slots), *feet), box(-400, 400, -400, 400, -400, ZS - 1.0))
    cuts_g = []
    for u, v in pts:        # M3x14 button: head in a 1.8 mm counterbore; its roof = two bridge layers (slot, then square), F29
        cuts_g += [spk_frame(cyl((u, v, 0), (u, v, GR + 1), 1.7)), spk_frame(cyl((u, v, GR - 1.8), (u, v, GR + 1), 3.1)),
                   spk_frame(box(u - 3.1, u + 3.1, v - 1.7, v + 1.7, GR - 2.0, GR - 1.79)), spk_frame(box(u - 1.7, u + 1.7, v - 1.7, v + 1.7, GR - 2.2, GR - 1.99))]
    P_["grille"] = D(g, *cuts_g)
    # ------------------------------------------------------------------ frame (z -37..-28): U rails under the wings, ribs, tongues, cross bars
    BBF = [P((0, 1, 0), (0, 200, 0)), P((0, -1, 0), (0, -200, 0)), P((0, 0, 1), (0, 0, 50)), P((0, 0, -1), (0, 0, -300))]
    fr = []
    for sy in (-1, 1):
        y0, y1 = sorted((sy * WING_IN, sy * SK))
        rail = D(box(-SH_X, SH_X, y0, y1, ZS, WB), box(-SH_X + 2, SH_X - 2, y0 + 2, y1 - 2, ZS + 2, WB + 1))
        fr.append(rail)
        if not ONE_PIECE:      # the end tongues: in the one-piece body they would sit 7 mm under the wing tongues' insert bores and block the iron (F102)
            fr.append(box(-168 if True else 0, -SH_X + 0.01, sy * 25.8 if sy > 0 else sy * 35.8, sy * 35.8 if sy > 0 else sy * 25.8, ZS, ZS + 2))
            fr.append(box(SH_X - 0.01, 168, sy * 25.8 if sy > 0 else sy * 35.8, sy * 35.8 if sy > 0 else sy * 25.8, ZS, ZS + 2))
    for (x, y) in KEEL_SCREWS + RING_SCREWS:
        sy = np.sign(y); y0, y1 = sorted((sy * (WING_IN + 1.99), sy * (SK - 1.99)))
        fr.append(box(x - 4, x + 4, y0, y1, ZS + 0.5, WB))
    W_ = WING_IN + 0.01      # cross bars at the ends and at x 100; two tabs in the middle, so the bay over the board stays open for the cables
    bars = [(-SH_X, -152.0, -W_, W_), (-28.0, -16.0, -W_, -11.0), (18.5, 30.5, 8.0, W_), (94.0, 106.0, -W_, W_), (144.0, SH_X, -W_, W_)]
    for (xa, xb, ya, yb) in bars:
        fr.append(box(xa, xb, ya, yb, ZS, ZS + 2))
    frame = U(*fr)
    FS = [] if ONE_PIECE else KEEL_SCREWS + RING_SCREWS      # one piece: the 16 stations keep their ribs but have no holes, counterbores or seats
    frame = D(frame, *[zc(x, y, ZS - 1, WB + 1, 1.7) for (x, y) in FS + ([] if ONE_PIECE else TONGUES)], *[zc(x, y, ZS - 1, ZS + SEAT(x, y), 3.1) for (x, y) in FS],
              *[zc(x, y, ZS - 1, ZS + 3, 1.7) for (x, y) in PAN_SCREWS])
    seats = []
    for (x, y) in FS:      # counterbore roofs on the bed face: two bridge layers (slot, then square) instead of supports (F29)
        s_ = SEAT(x, y)
        seats += [box(x - 3.1, x + 3.1, y - 1.7, y + 1.7, ZS + s_ - 0.01, ZS + s_ + 0.2), box(x - 1.7, x + 1.7, y - 1.7, y + 1.7, ZS + s_ + 0.19, ZS + s_ + 0.4)]
    # OLED opening: J4 (top entry) sits under the rear rail, so the rail's floor and inner wall are open over it
    xj = BX0 + 90.0
    notch = [box(xj - 8.5, xj + 6.0, WING_IN - 0.1, SK - 2.0, ZS - 1, ZS + 2.01), box(xj - 8.5, xj + 6.0, WING_IN - 0.1, WING_IN + 2.01, ZS - 1, WB + 1)]      # x -34.5..-20: stops at the rib of the screw station at x -16
    frame = D(frame, *seats, *notch)
    # rev B1 wire clips: a finger standing off the inner wall on a 2 mm foot, 45 deg barbs on the finger and on the wall narrowing the mouth.
    # Everything rises from the bed face; the only overhangs are the 0.5 mm barbs, at 45 deg.
    cl = []
    for (x, sy) in CLIPS:
        yw = sy * WING_IN; yf = yw - sy * CLIP_SLOT; yo = yf - sy * CLIP_FINGER
        xb = [P((1, 0, 0), (x + CLIP_HALF, 0, 0)), P((-1, 0, 0), (x - CLIP_HALF, 0, 0))]
        cl.append(box(x - CLIP_HALF, x + CLIP_HALF, min(yo, yw + sy * 0.5), max(yo, yw + sy * 0.5), ZS, ZS + 2))            # foot, let 0.5 mm into the wall
        cl.append(box(x - CLIP_HALF, x + CLIP_HALF, min(yo, yf), max(yo, yf), ZS, WB))                                    # finger
        for (y0, s) in ((yf, sy), (yw, -sy)):                                                                             # barb on the finger, barb on the wall
            cl.append(poly(xb + [P((0, -s, 0), (0, y0 - s * 0.3, 0)), P((0, s * S, -S), (0, y0, WB - 2 * CLIP_BARB)), P((0, s * S, S), (0, y0, WB)), P((0, 0, 1), (0, 0, WB))] + BBF))
    frame = U(frame, *cl)
    if not ONE_PIECE:
        P_["frame"] = frame
    else:
        # ---- body rev A: the frame and the two G2 wings (rev B3 files, unchanged above their floors) in one solid
        fw = trimesh.load(G2MESH + "/front_wing.stl"); rw = trimesh.load(G2MESH + "/rear_wing.stl")
        riser = I(frame, box(-SH_X, SH_X, -SK, SK, WB - 0.5, WB + 1), D(box(-400, 400, -400, 400, -400, 400), box(-400, 400, -WING_IN, WING_IN, -400, 400)))
        riser = riser.copy(); riser.apply_translation((0, 0, WELD))      # rail walls and ribs only (|y| >= WING_IN): the clip fingers in the bay keep their height
        # the 16 frame-screw insert holes in the wing floors are filled (hole 4.0 with a 5.2 mouth; bosses are wider): measured tops z -23.4 (ring stations), -22.4 (keel stations)
        fills = [zc(x, y, WB - 0.5, (-23.4 if (x, y) in RING_SCREWS else -22.4) + 0.3, 2.75) for (x, y) in KEEL_SCREWS + RING_SCREWS]
        body = U(frame, riser, fw, rw, *fills)
        # end-block (clevis) screw: its head now seats on the end block's landing (z -35), 2 mm higher than on the old frame tongue, so an M3x14's tip
        # reaches z -21 = the top of the wing tongue. So the bore's 1 mm roof is removed (4.2 through, the bore itself is 4.0): M3x14 (as G2) and M3x12 both fit,
        # and no ledge is left inside the bore for a slicer to try to support. The insert is pressed flush with the tongue's underside, as before (the roof was 2 mm above it)
        body = D(body, *[zc(x, y, -22.5, -20.5, 2.1) for (x, y) in TONGUES])
        # review 11, should-fix 1: the body's own end wall (x +-162) stood 3.00 mm from each tongue-screw axis, as close as the end block's slot wall on the other side
        # (a 6.0 mm gap for a 5.4 to 5.7 mm head), and beside the path of the insert iron. A scallop of radius 4.0 about each axis, z -37 to -28, cuts 1.0 mm into the wall
        # (solid for 8 mm behind: the rib of the x +-158 station): 1.15 mm at the head.
        body = D(body, *[zc(x, y, ZS - 1, WB, 4.0) for (x, y) in TONGUES])
        P_["body"] = body
    # ------------------------------------------------------------------ bought parts in place
    fr_, basket, magnet, cone_, terms = [spk_frame(m_) for m_ in driver_real()]
    pcb = trimesh.load(G2MESH + "/PCB_envelope_railgame_pro.stl")
    T = np.eye(4); T[1, 1] = -1; T[2, 2] = -1                      # G2 pose is Rot(180 about x); undo it, then place parts-up
    T[:3, 3] = (BX0 + 51.5, BY_A - 35.5, (BZ_TOP - 1.6) - 37.0)   # G2: X0 -51.5, Y0 -35.5, Z0 -37 (board's back face)
    pcb.apply_transform(T)
    cell = cyl((CELL["x0"], CELL["y"], CELL["z"]), (CELL["x1"], CELL["y"], CELL["z"]), CELL["r"])
    bought = dict(driver=U(fr_, basket, magnet, terms), cone=cone_, board=pcb, cell=cell)
    return P_, bought, dict(outer=outer, inner=inner, reg=reg, sp=sp, lid_glued=lid_glued, magnet_c=sp.B + (PAD - (SPK["G"] - SPK["J"] / 2)) * A_AX, terminals=terms)


def coupon():
    """Speaker-pocket test coupon, in speaker coordinates (prints flat, w up): the pan's pocket, gasket recess, grille rebate, baffle hole and
    the four insert holes with the pan's dimensions, 8 mm deep at the sides like the pan. Open at the top middle, where the pan's baffle is thin."""
    pts = [(su * 21.1, sv * 21.1) for su in (-1, 1) for sv in (-1, 1)]
    c = D(box(-31.2, 31.2, -31.2, 31.2, -8.0, GR), box(-26.8, 26.8, -26.8, 26.8, -0.5, GR + 3), box(-29.4, 29.4, -27.2, 29.4, GR - 2.2, GR + 3),
          cyl((0, 0, -9), (0, 0, 1), 24.9), box(-16.9, 16.9, 0, 40, -9, GR + 3),
          *[cyl((u, v, -7.0), (u, v, 0.5), 2.0) for u, v in pts], *[cone((u, v, -0.49), (u, v, -0.5 - INS), 2.0 + INS, 2.0) for u, v in pts])
    c.apply_translation((0, 0, 8.0))
    return c


# ---- EK1725 as measured by Andy on 30 Nov (one unit), datum = rear face of the frame's flat corners; rear is negative
SPK = dict(A=0.60, B=52.10, C=1.97, D=47.30, E=3.61, F=43.8, G=27.1, H=39.28, J=7.97, K=50.55, L=1.21, M=(52.75, 52.77), slot=(4.25, 5.14))
PAD = 0.4                                  # the corners' seat, in speaker w: 0.4 above the old plane, so the 0.6 mm frame's front is at w 1.0 and the grille is unchanged
ORING = dict(ID=47.0, CS=2.5, duro=70)     # 47 x 2.5 mm silicone (VMQ), 70 durometer, section +/-0.08 (owner's choice, 1 Dec): on the neck (47.3), under the formed ring
BEAD_R = SPK["B"] / 2 + 0.5                # recess for the formed ring: 0.5 mm clear all round
SHELF = PAD - 4.0                          # O-ring shelf, exactly 4.0 mm (20 layers) below the pads: gap 2.03 mm = 19 % squeeze nominal, 10 % loose, 27 % tight on the 70 durometer ring. 4.2 mm was tried and rejected (review 4): its loose case, 0.04 mm, does not seal
NECK_R = 24.0                              # hole behind the shelf (neck 23.65)
INS_TOP = SHELF - 0.2                      # inserts sit one layer below the shelf level: beside the recess only 0.9 mm of plastic would be left
THIN = SHELF - 1.4                         # back of the baffle at the top and bottom middle (lip 1.4 mm = 7 layers; 1.6 if the strip measures 6.8 mm or more behind the datum), where the terminal strip passes behind it


def coupon2():
    """Speaker-pocket coupon 2 (after coupon 1 failed on the formed ring): four corner pads, a 53.1 mm recess for the formed ring, an O-ring
    shelf, the 48 mm hole, inserts set 4 mm down (M3x14), and the baffle's real thickness: thin at the top and bottom middle, thick at the sides.
    Speaker coordinates, printed flat, pocket up. The thin zones are ceilings 33.8 mm wide over the bed: THIS PART NEEDS SUPPORTS there."""
    WB2 = INS_TOP - 4.2 - 1.5 - 1.1                      # every level of the coupon then falls on a 0.2 mm layer
    pts = [(su * 21.1, sv * 21.1) for su in (-1, 1) for sv in (-1, 1)]
    cuts = [box(-26.8, 26.8, -26.8, 26.8, PAD, GR + 3), box(-29.4, 29.4, -27.2, 29.4, GR - 2.2, GR + 3),
            cyl((0, 0, SHELF), (0, 0, PAD + 1), BEAD_R), cyl((0, 0, WB2 - 1), (0, 0, 1), NECK_R), box(-16.9, 16.9, -40, 40, WB2 - 1, THIN)]
    for u, v in pts:
        k = 20.3 / 21.1
        cuts += [cyl((u, v, INS_TOP), (u, v, PAD + 1), 2.6), cyl((u * k, v * k, INS_TOP), (u * k, v * k, PAD + 1), 2.6),      # access bore, opened into the recess (no thin fin)
                 cone((u, v, INS_TOP + 0.01), (u, v, INS_TOP - INS), 2.0 + INS, 2.0), cyl((u, v, INS_TOP - 4.2), (u, v, INS_TOP + 0.01), 2.0),
                 cyl((u, v, INS_TOP - 5.8), (u, v, INS_TOP - 4.19), 1.65)]                                               # insert bore 4.2 deep to a step, then 3.3 mm for the screw tip
    c = D(box(-31.2, 31.2, -31.2, 31.2, WB2, GR), *cuts)
    c.apply_translation((0, 0, -WB2))
    return c, WB2


# ---- coupon 3 (2 Dec): the terminals are an upright board, not a flat strip. Measured by the owner, speaker face down on a table
# (table to the datum = 1.21 + 0.60 = 1.81; the rolled ring's rear is 1.97 behind the datum):
BOARD = dict(gap=2.47, length=22.88, lugs=26.76, height=6.09, top=13.22, lug_top=12.51, far_low=49.6, far_up=48.8, far_out=49.1)
BOARD["low"] = SPK["C"] + BOARD["gap"]              # lower edge at the middle, behind the datum: 4.44
BOARD["y_low"] = BOARD["far_low"] - SPK["B"] / 2    # outer face at the lower edge, from the axis: 23.55
BOARD["y_up"] = BOARD["far_up"] - SPK["B"] / 2      # outer face at the upper edge: 22.75
ORING3 = dict(ID=47.35, CS=1.78, duro=70)           # AS568-032: thin enough to leave room for a lip in front of the board
SHELF3 = PAD - 3.4                                  # 17 layers below the pads: gap 1.43 mm = 19.7 % squeeze on 1.78
INS_TOP3 = SHELF3 - 0.2
THIN3 = SHELF3 - 1.4                                # lip 1.4 mm, as coupon 2
V_CH = 24.3                                         # the board's footprint in plan: outer face 23.55 + 0.42 the speaker can shift + 0.33
POCKETS3 = [(6.0, 0.6), (9.8, 0.8)]                 # (half-width in u, skin left under the O-ring): relief in the back of the lip for the board's lower edge


def coupon3():
    """Speaker-pocket coupon 3: coupon 2 with the shelf 0.6 mm higher for a 1.78 mm O-ring, and the back of the lip relieved where the terminal
    board's lower edge sits (both the +v and the -v side, so the speaker can go in either way round). Printed flat, pocket up; supports under the
    two thin-zone ceilings only."""
    WB3 = INS_TOP3 - 4.2 - 1.6 - 1.0
    pts = [(su * 21.1, sv * 21.1) for su in (-1, 1) for sv in (-1, 1)]
    cuts = [box(-26.8, 26.8, -26.8, 26.8, PAD, GR + 3), box(-29.4, 29.4, -27.2, 29.4, GR - 2.2, GR + 3),
            cyl((0, 0, SHELF3), (0, 0, PAD + 1), BEAD_R), cyl((0, 0, WB3 - 1), (0, 0, 1), NECK_R), box(-16.9, 16.9, -40, 40, WB3 - 1, THIN3)]
    for hw, skin in POCKETS3:
        cuts += [box(-hw, hw, -V_CH, V_CH, WB3 - 1, SHELF3 - skin)]
    for u, v in pts:
        k = 20.3 / 21.1
        cuts += [cyl((u, v, INS_TOP3), (u, v, PAD + 1), 2.6), cyl((u * k, v * k, INS_TOP3), (u * k, v * k, PAD + 1), 2.6),
                 cone((u, v, INS_TOP3 + 0.01), (u, v, INS_TOP3 - INS), 2.0 + INS, 2.0), cyl((u, v, INS_TOP3 - 4.2), (u, v, INS_TOP3 + 0.01), 2.0),
                 cyl((u, v, INS_TOP3 - 5.8), (u, v, INS_TOP3 - 4.19), 1.65)]
    c = D(box(-31.2, 31.2, -31.2, 31.2, WB3, GR), *cuts)
    c.apply_translation((0, 0, -WB3))
    return c, WB3


# ---- coupon 3F (2 Dec, after review 5 of coupon 3): a soft foam ring instead of an O-ring, so the lip can be thin, uniform and wholly in front of the board
# Coupon 3F and pan rev B2 (2-3 Dec): FOAM ID 49.0, T 1.6; SHELF3F = PAD - 3.0; NECK_R3F 24.4; INS_TOP3F = SHELF3F - 0.2 (3.2 below the pads).
# Pan rev B3 (6 Dec), from Andy's foam (1.35 mm free, 0.80 squeezed), his foam test and nine measured speakers
# (ring height B 1.86..2.13, mean 1.97; board edge A+B 3.91..5.02 behind the datum):
FOAM = dict(ID=48.4, OD=53.0, T=1.35)               # ring 0.3 mm wider inward (was 49.0): the rolled ring's flat lies further in than the old ring covered.
                                                    # The hole stays 48.8, so the foam overhangs the lip by 0.2 mm; the neck (23.65 + 0.5 play) stays clear of the foam
SHELF3F = PAD - 2.75                                # 0.25 shallower than rev B2: squeeze = B - 1.40, 0.46..0.73 on the nine (mean 0.57 = 42 % of 1.35); rev B2 0.21..0.48.
                                                    # Drawn 2.85 on 6 Dec (morning); set to 2.75 the same evening without the two-pod-cut test (Andy: the test would not
                                                    # discriminate 0.10 mm). Reasons: too little squeeze is an unseen leak, too much only shows at assembly; the rev B2 foam
                                                    # test had faint areas; review 9's blind choice was 2.75; 0.10 mm more room for the lowest terminal boards.
LIP3F = 1.0                                         # unchanged thickness: its back is now 3.75 behind the datum, in front of the lowest measured board edge (3.91)
NECK_R3F = 24.4                                     # hole stays 48.8 (lug passage and neck clearance as proven on nine speakers); the shelf is 2.15 wide
INS_TOP3F = PAD - 3.2                               # inserts stay 3.2 mm below the pads (M3 x 14: 4.0 engaged, 1.2 to the hole floor)


def coupon3f():
    """Speaker-pocket coupon 3F: foam-ring seal. Shelf 3.0 below the pads, uniform 1.0 mm lip, 48.8 hole, no relief pockets.
    Printed flat, pocket up; supports under the two thin-zone ceilings only."""
    WB = INS_TOP3F - 4.2 - 2.0 - 1.0
    thin = SHELF3F - LIP3F
    pts = [(su * 21.1, sv * 21.1) for su in (-1, 1) for sv in (-1, 1)]
    cuts = [box(-26.8, 26.8, -26.8, 26.8, PAD, GR + 3), box(-29.4, 29.4, -27.2, 29.4, GR - 2.2, GR + 3),
            cyl((0, 0, SHELF3F), (0, 0, PAD + 1), BEAD_R), cyl((0, 0, WB - 1), (0, 0, 1), NECK_R3F), box(-16.9, 16.9, -40, 40, WB - 1, thin)]
    for u, v in pts:
        k = 20.3 / 21.1
        cuts += [cyl((u, v, INS_TOP3F), (u, v, PAD + 1), 2.6), cyl((u * k, v * k, INS_TOP3F), (u * k, v * k, PAD + 1), 2.6),
                 cone((u, v, INS_TOP3F + 0.01), (u, v, INS_TOP3F - INS), 2.0 + INS, 2.0), cyl((u, v, INS_TOP3F - 4.2), (u, v, INS_TOP3F + 0.01), 2.0),
                 cyl((u, v, INS_TOP3F - 6.2), (u, v, INS_TOP3F - 4.19), 1.65)]
    c = D(box(-31.2, 31.2, -31.2, 31.2, WB, GR), *cuts)
    c.apply_translation((0, 0, -WB))
    return c, WB


BLADE = 0.5                                         # hobby-knife blade (X-Acto no. 11) is about 0.5 mm thick: a cut along a wall lands about 0.25 mm inside it (review 6)


GUIDE_RA, GUIDE_RB = 42.5, 38.5                     # guide outer radii, rev B (rev A: 35.0, 31.0)
GUIDE_B_RECESS = 1.0                                # rev B: 1.0 deep (rev A 1.2), review 8: grips 1.35 mm foam at 26 % instead of 11 %


def foam_guides():
    """Two cutting guides for the foam ring, no spokes. A: lay it on the foam sheet and cut round the INSIDE of its hole: a foam disc 53.0.
    B: a cap that drops over that disc (recess 53.3, GUIDE_B_RECESS deep, printed recess-up) with a hole to cut round: ring ID 49.0. Both print without supports."""
    # rev B (5 Dec 2026, Andy): outer diameters 15 mm larger (A 70 -> 85, B 62 -> 77) so the fingers that hold the guide stay away from the blade. Holes and recess unchanged.
    A = D(cyl((0, 0, 0), (0, 0, 3.0), GUIDE_RA), cyl((0, 0, -1), (0, 0, 4.0), FOAM["OD"] / 2 + BLADE / 2))
    Bg = D(cyl((0, 0, 0), (0, 0, 4.0), GUIDE_RB), cyl((0, 0, -1), (0, 0, 5.0), FOAM["ID"] / 2 + BLADE / 2), cyl((0, 0, 4.0 - GUIDE_B_RECESS), (0, 0, 5.0), (FOAM["OD"] + 0.3) / 2))
    return A, Bg


TERM_SIDE = 1                                       # terminal board on the +v side of the pocket (up the face, toward the lid)


def driver_real(side=None):
    """EK1725 as measured (F52 and the nine board readings), in speaker coordinates: frame sheet and rolled ring and black front ring, basket, magnet,
    cone, terminal board with lugs. Datum (rear face of the frame corners) at w PAD."""
    s = TERM_SIDE if side is None else side
    d = lambda depth: PAD - depth
    sq = box(-SPK["M"][0] / 2, SPK["M"][0] / 2, -SPK["M"][1] / 2, SPK["M"][1] / 2, PAD, PAD + SPK["A"])
    dg = box(-33.85, 33.85, -33.85, 33.85, PAD - 1, PAD + 2); dg.apply_transform(trimesh.transformations.rotation_matrix(np.pi / 4, (0, 0, 1)))
    frame = U(I(sq, dg), cyl((0, 0, d(SPK["C"])), (0, 0, PAD), SPK["B"] / 2), cyl((0, 0, PAD + SPK["A"]), (0, 0, PAD + SPK["A"] + SPK["L"]), SPK["K"] / 2))
    basket = U(cone((0, 0, d(SPK["C"])), (0, 0, d(9.0)), SPK["D"] / 2, SPK["F"] / 2), cone((0, 0, d(9.0)), (0, 0, d(SPK["G"] - SPK["J"])), SPK["F"] / 2, SPK["H"] / 2))
    magnet = cyl((0, 0, d(SPK["G"])), (0, 0, d(SPK["G"] - SPK["J"])), SPK["H"] / 2)
    cone_ = cone((0, 0, PAD + SPK["A"] + 0.5), (0, 0, d(6.4)), 23.0, 12.0)
    B = BOARD; hl = B["length"] / 2; top = B["top"] - 1.81
    pts = [(su * hl, s * v, w) for su in (-1, 1) for v, w in ((B["y_low"] - 1.0, d(B["low"])), (B["y_low"], d(B["low"])), (B["y_up"], d(top)), (B["y_up"] - 1.0, d(top)))]
    board = trimesh.convex.convex_hull(np.array(pts))
    lt = B["lug_top"] - 1.81; yo = B["far_out"] - SPK["B"] / 2 + 0.5
    lugs = [box(min(su * 6.5, su * B["lugs"] / 2), max(su * 6.5, su * B["lugs"] / 2), min(s * 21.8, s * yo), max(s * 21.8, s * yo), d(lt), d(lt - 2.5)) for su in (-1, 1)]
    return frame, basket, magnet, cone_, U(board, *lugs)


def gasket():
    """Speaker gasket, flat: 0.6 mm (three 0.2 mm layers of TPU), or cut the same shape from 0.5 mm foam or gasket paper."""
    pts = [(su * 21.1, sv * 21.1) for su in (-1, 1) for sv in (-1, 1)]
    return D(box(-26.4, 26.4, -26.4, 26.4, 0, 0.6), cyl((0, 0, -1), (0, 0, 2), 24.9), *[cyl((u, v, -1), (u, v, 2), 1.9) for u, v in pts])


if __name__ == "__main__":
    import os
    P_, bought, aux = build()
    os.makedirs("out/device_frame", exist_ok=True)
    for k, m in {**P_, **bought}.items():
        m.export(f"out/device_frame/{k}.stl")
        print("%-8s watertight %s  bodies %d  vol %.1f mL  mass %.1f g  z %.1f..%.1f" % (k, m.is_watertight, len(m.split(only_watertight=False)), m.volume / 1000, m.volume * RHO, m.bounds[0][2], m.bounds[1][2]))
