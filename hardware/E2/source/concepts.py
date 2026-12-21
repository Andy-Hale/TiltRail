"""E2 centered-speaker concepts: block-out solids (30 Nov 2026).

The hull is new geometry. Everything above it (module, end blocks, wings, OLED pod,
handles) is an APPROXIMATION of G2 drawn from the brief's dimensions, because the
real model source was not reachable in this session.
"""
import os
import numpy as np
import trimesh
from geom import *

T50, C50, S50 = np.tan(np.radians(50)), np.cos(np.radians(50)), np.sin(np.radians(50))
A_AX = np.array([0, -S, S])       # speaker axis: toward the player and up 45 deg
D_DN = np.array([0, -S, -S])      # in the speaker face, pointing forward-down
YW, YR, ZTOP = -37.0, 37.0, -28.0  # real G2: wing skirts SK 37, wing bottom WB -28 (the keel units went to -37)
LID_Z = -35.0                      # box lid top: 1 mm under the module's bottom (z -34)
XEND, ZEND = 162.0, -44.0          # real G2: wings end at SH_X 162; end-block floor EB_FLOOR -44
HALF = 34.0                        # half width of the speaker face
WALL = 2.0                         # as G2's belly (D36)
GR = 8.0                           # flange rear face to the grille's outside: rim 2.9 + surround 1.6 proud (Andy: 30 mm overall) + 1.5 air + 2.0 grille
FRAME = 52.5                       # measured from Andy's 30 Nov photos
MAG_BACK = 19.6                    # flange rear face to the magnet center (30 Nov photos; was assumed 26)
RIM, DEPTH_BEHIND = 2.9, 25.5      # rim in front of the flange's rear face; motor behind it (28.4 overall)

CONCEPTS = {
    # name: magnet center (y, z), floor z
    "A": dict(title="A  Chin", M=(-20.0, -75.5), ZF=-96.5),
    "B": dict(title="B  Light-bar wedge", M=(-42.8, -65.6), ZF=-87.0),
    "C": dict(title="C  Delta", M=(-32.0, -70.5), ZF=-92.0),
    # round 2 (30 Nov, after Andy's feedback)
    "A2": dict(title="A2  Chin, front wing opened", base="A", M=(-20.0, -75.5), ZF=-96.5, wing_scoop=True),
    "C2": dict(title="C2  Delta, USB-C at the back", base="C", M=(-40.1, -75.8), ZF=-96.8, usb_rear=True, cell_y=6.0),   # hull rev A1: 5 mm further down the face than the block-out: grille screws below the frame, and 2 mm of wall between the pocket and the lid's glue groove
    "C2s": dict(title="C2  short tail side", base="C", M=(-36.6, -72.3), ZF=-93.8, usb_rear=True, cell_y=6.0, xtail=100.0),
}
USB_X = -95.0                      # USB-C is at board x 55; the board spans x -150..-40
SIGHT = 57.0                       # the player's face, degrees above horizontal (brief F7)


class Spk:
    def __init__(self, M):
        self.M = np.array([0.0, M[0], M[1]])
        self.B = self.M + MAG_BACK * A_AX          # center of the mounting plane
        self.O = self.B + GR * A_AX                # a point on the outer grille plane
        self.top = self.B - FRAME / 2 * D_DN
        self.bot = self.B + FRAME / 2 * D_DN
        nb = self.O + (FRAME / 2 + 4.0) * D_DN     # sharp nose edge
        self.Yn = nb[1] + 2.0                      # blunt nose face
        self.z_on_face = lambda y: self.O[2] + (y - self.O[1])  # z of the outer plane at y
        self.zb = self.z_on_face(self.Yn) - 4.0    # bottom of the blunt face
        self.zw = self.z_on_face(YW)               # where the grille plane meets the front wall plane


REAR_CORNER_OUT = 0.0     # hull rev B sets 12: the rear corner facets start 12 mm nearer the ends (room for the XT30 plug; no cut in the rim under the frame's corners)


def base_planes(ZF, front_chamfer=14.0, rear_run=18.0, xtail=None):
    """Straight hull between the end blocks, all flat faces: list of (plane, offsettable)."""
    xt = XEND if xtail is None else xtail
    pl = [
        (P((0, 0, -1), (0, 0, ZF)), True),
        (P((0, 0, 1), (0, 0, ZTOP)), False),
        (P((0, -1, 0), (0, YW, 0)), True),
        (P((0, 1, 0), (0, YR, 0)), True),
        (P((0, S50, -C50), (0, YR, ZF + rear_run * T50)), True),      # rear lower facet, 50 deg
        (P((0, -S, -S), (0, YW, ZF + front_chamfer)), True),          # front lower facet, 45 deg
        (P((1, 0, 0), (xt, 0, 0)), True), (P((-1, 0, 0), (-XEND, 0, 0)), True),
        (P((S50, 0, -C50), (xt, 0, ZEND)), True), (P((-S50, 0, -C50), (-XEND, 0, ZEND)), True),
    ]
    # corner facets where the end ramps meet the front and rear facets (about 55 deg from flat)
    for sx, xe in ((1, xt), (-1, XEND)):
        xf = xe - (ZEND - ZF) / T50                                   # where the ramp meets the floor
        pl.append((P((sx * 0.58, -0.58, -0.57), (sx * (xf - 6), YW + front_chamfer, ZF)), True))
        pl.append((P((sx * 0.58, 0.58, -0.57), (sx * (xf - 6 + REAR_CORNER_OUT), YR - rear_run, ZF)), True))
    return pl


def pod_common(sp, ZF):
    return [
        (P(A_AX, sp.O), True),                                        # grille plane
        (P((0, -1, 0), (0, sp.Yn, 0)), True),                         # blunt nose
        (P((0, -S50, -C50), (0, sp.Yn, sp.zb)), True),                # under-facet, 50 deg
        (P((0, 0, -1), (0, 0, ZF)), True),
    ]


def cheeks(sp, spread=0.58, lean=0.35):
    """Pod side facets: open out toward the wall in plan and lean back a little (they face up, so they print)."""
    dy = YW - sp.Yn; out = []
    for sx in (1, -1):
        n = np.array([sx * dy, -spread * dy, 0.0]); n = n / np.linalg.norm(n); n[2] = lean
        out.append((P(n, (sx * (HALF - 1), sp.Yn, sp.zb)), True))
    return out


def pieces(name, xtail=None):
    """Convex pieces (unioned) and cutters (subtracted) for a concept."""
    c = CONCEPTS[name]; sp = Spk(c["M"]); ZF = c["ZF"]
    xtail = c.get("xtail", xtail)
    pcs, cuts = [base_planes(ZF, xtail=xtail)], []
    back = (P((0, 1, 0), (0, 0, 0)), False)
    name = c.get("base", name)
    if name == "A":
        # pod below the wing; the speaker face runs up into a notch under the front wall
        cheek = cheeks(sp)
        pcs.append(pod_common(sp, ZF) + cheek + [back, (P((0, 0, 1), (0, 0, ZTOP)), False)])
        cuts.append([(P(-A_AX, sp.O), True), (P((1, 0, 0), (HALF, 0, 0)), True), (P((-1, 0, 0), (-HALF, 0, 0)), True),
                     (P((0, 0, 1), (0, 0, ZTOP + 1)), False), (P((0, -1, 0), (0, YW - 1, 0)), False)])
    elif name == "B":
        # the grille plane is the LED strip face's plane carried on down; cheeks open 45 deg in plan
        cheek = cheeks(sp)
        low = pod_common(sp, ZF) + cheek + [back, (P((0, 0, 1), (0, 0, ZTOP)), False)]
        high = pod_common(sp, ZF) + cheek + [(P((0, 1, 0), (0, YW, 0)), True), (P((0, 0, -1), (0, 0, ZTOP)), False)]
        pcs += [low, high]
    elif name == "C":
        # arrowhead: flank facets sweep from the speaker face back to the wall at the ends
        fl = []
        for sx in (1, -1):
            nt = (sx * HALF, YW, sp.zw); nb = (sx * HALF, sp.Yn - 2.0, sp.z_on_face(sp.Yn - 2.0))
            e = (sx * XEND, YW, -50.0)
            fl.append((plane3(nt, nb, e, (sx * 0.2, -1, 1)), True))
            u1 = (sx * HALF, sp.Yn, sp.zb); u2 = (sx * XEND, YW, -56.0)
            u3 = (sx * HALF, sp.Yn + (sp.zb - ZF) / T50, ZF)
            fl.append((plane3(u1, u2, u3, (sx * 0.2, -1, -1)), True))
        xt_ = XEND if xtail is None else xtail
        ends = [(P((1, 0, 0), (xt_, 0, 0)), True), (P((-1, 0, 0), (-XEND, 0, 0)), True),
                (P((S50, 0, -C50), (xt_, 0, ZEND)), True), (P((-S50, 0, -C50), (-XEND, 0, ZEND)), True)]
        low = pod_common(sp, ZF) + fl + ends + [back, (P((0, 0, 1), (0, 0, ZTOP)), False)]
        high = pod_common(sp, ZF) + fl + ends + [(P((0, 1, 0), (0, YW, 0)), True), (P((0, 0, -1), (0, 0, ZTOP)), False)]
        pcs += [low, high]
        # USB-C scoop at the board's port, and its mirror image on the tail side (not when the port is at the back)
        for xs in (() if c.get("usb_rear") else (-95.0, 95.0)):
            zc = -43.5
            cuts.append([(P((S, S, 0), (xs + 13, YW, 0)), True),
                         (P((-S, S, 0), (xs - 13, YW, 0)), True),
                         (P((0, S, S), (0, YW, zc + 6.5)), True), (P((0, S, -S), (0, YW, zc - 6.5)), True),
                         (P((0, 1, 0), (0, YW - 0.0, 0)), True), (P((0, -1, 0), (0, -120, 0)), False)])
    if c.get("usb_rear"):
        zu = board_pose(c, ZF)["usb_z"]
        cuts.append([(P((1, 0, 0), (USB_X + 6.5, 0, 0)), True), (P((-1, 0, 0), (USB_X - 6.5, 0, 0)), True),
                     (P((0, 0, 1), (0, 0, zu + 3.3)), True), (P((0, 0, -1), (0, 0, zu - 3.3)), True),
                     (P((0, -1, 0), (0, YR - 6, 0)), False), (P((0, 1, 0), (0, YR + 5, 0)), False)])
    return sp, pcs, cuts


def board_pose(c, ZF):
    """Where the board and the cell sit. Front USB: G2's pose moved toward the head (parts down, as in G2).
    Rear USB: the board turned over about its long axis (parts up), so the head end stays at the head."""
    if c.get("usb_rear"):
        top = -50.0                                   # parts side up; the real envelope (12.6 mm) then clears the module bottom (-34) by 3.4
        return dict(y0=YR - 1.5 - 45.0, y1=YR - 1.5, z0=top - 1.6, z1=top, usb_y=(YR - 7.5, YR), usb_z=top + 1.6,
                    cell_y=c.get("cell_y", 6.0), cell_z=ZF + WALL + 1.0 + 10.75, antenna_y=(YR - 1.5 - 45.0 - 21.0, YR - 1.5 - 45.0))
    return dict(y0=-35.5, y1=9.5, z0=-46.4, z1=-44.8, usb_y=(YW, YW + 7.5), usb_z=-43.2,
                cell_y=c.get("cell_y", -9.0), cell_z=ZF + WALL + 1.0 + 10.75, antenna_y=(9.5, 30.5))


def wing_scoop(sp):
    """Cut in the front wing above A's notch: a facet from the top of the grille plane toward the player's face."""
    y0 = sp.O[1] + (ZTOP - sp.O[2]); a = np.radians(SIGHT)
    return poly([P((0, np.sin(a), np.cos(a)), (0, y0, ZTOP)), P((0, 0, -1), (0, 0, ZTOP - 0.5)),
                 P((S, S, 0), (HALF, y0, 0)), P((-S, S, 0), (-HALF, y0, 0)), P((0, -1, 0), (0, -70, 0)), P((0, 0, 1), (0, 0, 5))])


def solid(pcs, cuts, t=0.0):
    def mk(pl, tt, grow_open):
        out = []
        for (n, p), off in pl:
            out.append((n, p - n * tt) if off else (n, p + n * grow_open))
        return poly(out)
    body = U(*[mk(pl, t, 1.0 if t else 0.0) for pl in pcs])
    if cuts:
        body = D(body, *[mk(pl, -t, 1.0) for pl in cuts])
    return body


def driver(sp):
    """EK1725 from Andy's 30 Nov caliper photos: 52.5 mm square frame (67.7 across corners), 28.4 mm overall,
    rim 2.9 mm, magnet about dia 39 x 7 with its center 19.6 mm behind the flange's rear face."""
    B, a = sp.B, A_AX
    fr = box(-FRAME / 2, FRAME / 2, -FRAME / 2, FRAME / 2, 0, 1.0)
    R = np.eye(4); R[:3, 0] = (1, 0, 0); R[:3, 1] = -D_DN; R[:3, 2] = a; R[:3, 3] = B
    fr.apply_transform(R)
    rim = cyl(B, B + RIM * a, 25.5)
    basket = U(cone(B, B - 13.6 * a, 24.5, 19.0), cyl(B - 13.6 * a, B - 16.1 * a, 19.5))
    magnet = U(cyl(B - 16.1 * a, B - 23.1 * a, 19.5), cyl(B - 23.1 * a, B - DEPTH_BEHIND * a, 17.5))
    cone_ = cone(B + 1.5 * a, B - 6 * a, 23.0, 12.0)
    return U(fr, rim), basket, magnet, cone_


def grille_slots(sp):
    bars = []
    for k in range(-7, 8):
        c0 = sp.O + (k * 3.4) * D_DN
        b = box(-30, 30, -0.95, 0.95, -8, 4)
        R = np.eye(4); R[:3, 0] = (1, 0, 0); R[:3, 1] = -D_DN; R[:3, 2] = A_AX; R[:3, 3] = c0
        b.apply_transform(R); bars.append(b)
    return I(cyl(sp.O - 8 * A_AX, sp.O + 4 * A_AX, 22.5), U(*bars))


def build(name, xtail=None):
    c = CONCEPTS[name]; ZF = c["ZF"]; bp = board_pose(c, ZF)
    sp, pcs, cuts = pieces(name, xtail)
    outer = solid(pcs, cuts, 0.0)
    inner = solid(pcs, cuts, WALL)
    shell = D(outer, inner)
    # baffle (mounting plane), with the cone opening
    slab = box(-HALF, HALF, -60, 60, -2.4, 0)
    R = np.eye(4); R[:3, 0] = (1, 0, 0); R[:3, 1] = -D_DN; R[:3, 2] = A_AX; R[:3, 3] = sp.B
    slab.apply_transform(R)
    baffle = D(I(inner, slab), cyl(sp.B - 5 * A_AX, sp.B + 5 * A_AX, 23.5))
    # bulkhead between the head (board + cell) bay and the sealed box; lid over the box
    XB = -28.0
    below = box(-400, 400, -400, 400, -400, ZTOP)
    bulk = I(inner, box(XB - 1.2, XB + 1.2, -200, 200, -200, ZTOP))
    lid = I(inner, box(XB + 1.2, 400, YW, 200, LID_Z - 2.4, LID_Z))
    front = box(-HALF, HALF, -80, 80, -2.4, 60); front.apply_transform(R)      # in front of the baffle's back face
    boxvol = D(I(inner, box(XB + 1.2, 400, -400, 400, -400, 100)), front,
               box(XB + 1.2, 400, YW, 200, LID_Z - 2.4, 200))
    shell = D(shell, grille_slots(sp))
    fr, basket, magnet, cone_ = driver(sp)
    # head bay: board over cell, moved toward the head (board x -150..-40)
    board = box(-150, -40, bp["y0"], bp["y1"], bp["z0"], bp["z1"])
    usb = box(USB_X - 4.5, USB_X + 4.5, bp["usb_y"][0], bp["usb_y"][1], bp["usb_z"] - 1.6, bp["usb_z"] + 1.6)
    zc = bp["cell_z"]
    cell = cyl((-118, bp["cell_y"], zc), (-44, bp["cell_y"], zc), 10.75)
    return dict(name=name, title=c["title"], sp=sp, ZF=ZF, outer=outer, inner=inner, shell=shell,
                baffle=baffle, bulk=bulk, lid=lid, boxvol=boxvol, frame=fr, basket=basket,
                magnet=magnet, cone=cone_, board=board, usb=usb, cell=cell, cell_z=zc, bp=bp, cfg=c)


# ---------------------------------------------------------------- G2 context: the REAL parts
G2MESH = os.path.join(os.path.dirname(os.path.abspath(__file__)), "inputs")      # device-frame meshes of the shared parts (only needed for context(), which the hull does not call)
_CTX = {}


def context(name=None):
    """Real G2 parts that C2 keeps. The belly ring, belly tray and both wing keel units are replaced by the hull."""
    if not _CTX:
        ld = lambda *fs: trimesh.util.concatenate([trimesh.load(f"{G2MESH}/{f}.stl") for f in fs])
        _CTX.update(module=ld("rail_module_45deg_HTPLA"), rails=ld("rail_near_conductive_PLA", "rail_far_conductive_PLA"),
                    body=ld("front_wing", "rear_wing"), strips=ld("strip_front", "strip_rear"),
                    endblocks=ld("end_block_head_X", "end_block_tail_X"),
                    grips=ld("handle_L_shared_hub_neck_grip_accent", "handle_R_shared_hub_neck_grip_accent"),
                    knobs=ld("handle_L_knob", "handle_R_knob"), oled_pod=ld("OLED_bezel"), oled_glass=ld("OLED_module"))
        ball = trimesh.creation.icosphere(subdivisions=4, radius=13.5); ball.apply_translation((48, 0, 0))
        _CTX["ball"] = ball
    return dict(_CTX)


if __name__ == "__main__":
    for n in CONCEPTS:
        b = build(n)
        print(n, "outer watertight", b["outer"].is_watertight, "shell", b["shell"].is_watertight,
              "shell vol mL %.1f" % (b["shell"].volume / 1000), "box mL %.0f" % (b["boxvol"].volume / 1000 - 30),
              "zw %.1f Yn %.1f" % (b["sp"].zw, b["sp"].Yn))
