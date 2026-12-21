"""Build the E2 hull and write its STL files.

    python3 export_print_files.py

Writes out/device_frame/*.stl (parts where they sit in the device: x along the track, -y toward the player, z up)
and out/print/E2_*.stl (the same parts turned for printing and set on the bed). The six files in out/print are the
ones in ../print: body, pan, box lid, grille and the two foam ring cutting guides.
Needs: numpy, scipy, trimesh, manifold3d, shapely, rtree, networkx."""
import os
import numpy as np, trimesh
import hull
from geom import export_clean
from concepts import A_AX

BED_X, BED_Y = 325.0, 320.0          # Bambu H2D; a part that does not fit square is turned about z


def on_bed(m, T):
    m = m.copy(); m.apply_transform(T); z0 = m.bounds[0][2]
    v = m.vertices; best = None
    for ang in np.arange(0, 180.0, 0.5):
        c_, s_ = np.cos(np.radians(ang)), np.sin(np.radians(ang))
        x = v[:, 0] * c_ - v[:, 1] * s_; y = v[:, 0] * s_ + v[:, 1] * c_
        slack = min(BED_X - np.ptp(x), BED_Y - np.ptp(y))
        if best is None or slack > best[0] + 1e-6: best = (slack, ang)
    ang = 0.0 if min(BED_X - np.ptp(v[:, 0]), BED_Y - np.ptp(v[:, 1])) >= 15.0 else best[1]
    m.apply_transform(trimesh.transformations.rotation_matrix(np.radians(ang), [0, 0, 1]))
    Tb = np.eye(4); Tb[:3, 3] = (-(m.bounds[0][0] + m.bounds[1][0]) / 2, -(m.bounds[0][1] + m.bounds[1][1]) / 2, -z0)
    m.apply_transform(Tb)
    return m, ang


if __name__ == "__main__":
    here = os.path.dirname(os.path.abspath(__file__))
    dev, prn = os.path.join(here, "out", "device_frame"), os.path.join(here, "out", "print")
    os.makedirs(dev, exist_ok=True); os.makedirs(prn, exist_ok=True)
    parts, bought, aux = hull.build()
    for k, m in {**parts, **bought}.items():
        m.export(os.path.join(dev, k + ".stl"))
    flip = trimesh.transformations.rotation_matrix(np.pi, [1, 0, 0])                      # lid: smooth top face on the bed
    Tg = np.eye(4); Tg[0, :3] = (1, 0, 0); Tg[2, :3] = -np.array(A_AX); Tg[1, :3] = np.cross(Tg[2, :3], Tg[0, :3])     # grille: outer face on the bed
    for k, T, name in (("body", np.eye(4), "E2_body"), ("pan", np.eye(4), "E2_pan"), ("lid", flip, "E2_box_lid"), ("grille", Tg, "E2_grille")):
        m, ang = on_bed(trimesh.load(os.path.join(dev, k + ".stl")), T)
        r = export_clean(m, os.path.join(prn, name + ".stl"), voids=(k == "body"))
        print("%-12s turned %5.1f deg  %6.1f x %6.1f x %5.1f mm  %6.1f g solid" % (name, ang, *r.extents, r.volume * hull.RHO))
    A, B = hull.foam_guides()
    for m, name in ((A, "E2_foam_ring_guide_A_outer"), (B, "E2_foam_ring_guide_B_inner")):
        r = export_clean(m, os.path.join(prn, name + ".stl"))
        print("%-28s %5.1f x %5.1f x %4.1f mm  %5.1f g solid" % (name, *r.extents, r.volume * hull.RHO))
