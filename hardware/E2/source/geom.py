"""Small solid-geometry helpers for the E2 concept block-outs.

Frame (the brief's): x along the track (head -x, tail +x), -y toward the player,
z up, origin at the ball center on the module datum. Units mm.
"""
import numpy as np
import trimesh
from scipy.optimize import linprog
from scipy.spatial import HalfspaceIntersection, ConvexHull

S = np.sqrt(0.5)


def unit(v):
    v = np.asarray(v, float)
    return v / np.linalg.norm(v)


def P(n, p):
    """Half-space with outward normal n through point p."""
    return (unit(n), np.asarray(p, float))


def plane3(a, b, c, outward_hint):
    """Half-space through three points; the normal is flipped to agree with outward_hint."""
    a, b, c = (np.asarray(v, float) for v in (a, b, c))
    n = unit(np.cross(b - a, c - a))
    if np.dot(n, outward_hint) < 0:
        n = -n
    return (n, a)


def poly(planes, t=0.0):
    """Convex solid from half-spaces, each moved inward by t (negative t grows it)."""
    A = np.array([n for n, _ in planes])
    b = np.array([np.dot(n, p) - t for n, p in planes])
    # Chebyshev center
    c = np.zeros(4); c[3] = -1
    res = linprog(c, A_ub=np.hstack([A, np.ones((len(A), 1))]), b_ub=b,
                  bounds=[(None, None)] * 3 + [(0, None)])
    if not res.success or res.x[3] < 1e-6:
        return None
    hs = HalfspaceIntersection(np.hstack([A, -b[:, None]]), res.x[:3])
    pts = hs.intersections
    hull = ConvexHull(pts)
    m = trimesh.Trimesh(pts, hull.simplices, process=True)
    m.fix_normals()
    m.merge_vertices()
    return m


def box(x0, x1, y0, y1, z0, z1):
    m = trimesh.creation.box((x1 - x0, y1 - y0, z1 - z0))
    m.apply_translation(((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2))
    return m


def U(*ms):
    ms = [m for m in ms if m is not None and len(m.faces)]
    return ms[0] if len(ms) == 1 else trimesh.boolean.union(ms, engine="manifold")


def D(a, *bs):
    bs = [m for m in bs if m is not None and len(m.faces)]
    return trimesh.boolean.difference([a] + bs, engine="manifold") if bs else a


def I(*ms):
    return trimesh.boolean.intersection(list(ms), engine="manifold")


def extrude_yz(pts_yz, x0, x1):
    """Prism along x from a convex (y, z) polygon."""
    pts = np.array([[x, y, z] for x in (x0, x1) for y, z in pts_yz], float)
    return trimesh.convex.convex_hull(pts)


def cyl(p0, p1, r, sections=48):
    p0, p1 = np.asarray(p0, float), np.asarray(p1, float)
    h = np.linalg.norm(p1 - p0)
    m = trimesh.creation.cylinder(radius=r, height=h, sections=sections)
    T = trimesh.geometry.align_vectors([0, 0, 1], (p1 - p0) / h)
    m.apply_transform(T)
    m.apply_translation((p0 + p1) / 2)
    return m


def cone(p0, p1, r0, r1, sections=48):
    """Frustum from p0 (radius r0) to p1 (radius r1)."""
    p0, p1 = np.asarray(p0, float), np.asarray(p1, float)
    ax = unit(p1 - p0)
    ref = np.array([1.0, 0, 0]) if abs(ax[0]) < 0.9 else np.array([0, 1.0, 0])
    u = unit(np.cross(ax, ref)); v = np.cross(ax, u)
    th = np.linspace(0, 2 * np.pi, sections, endpoint=False)
    ring = lambda p, r: [p + r * (np.cos(a) * u + np.sin(a) * v) for a in th]
    return trimesh.convex.convex_hull(np.array(ring(p0, r0) + ring(p1, r1)))


def export_clean(m, path, tol=2e-3, voids=False):
    """Export an STL that is still a closed solid after the file's float32 rounding: sliver triangles are collapsed first (F39)."""
    import manifold3d, trimesh, numpy as np
    mm = manifold3d.Manifold(manifold3d.Mesh(vert_properties=np.asarray(m.vertices, np.float32), tri_verts=np.asarray(m.faces, np.uint32))).simplify(tol)
    o = mm.to_mesh(); c = trimesh.Trimesh(np.asarray(o.vert_properties)[:, :3], np.asarray(o.tri_verts), process=True)
    c.export(path)
    r = trimesh.load(path)
    shells = r.split(only_watertight=False)
    if voids:      # one outer shell plus closed inner cavities (the one-piece body's rail channels, roofed by the wing floors): every other shell must be a cavity
        vols = sorted([float(s_.volume) for s_ in shells], reverse=True)
        assert r.is_watertight and r.is_volume and vols[0] > 0 and all(v < 0 for v in vols[1:]), "export of %s: more than one outer shell, or an open shell" % path
    else:
        assert r.is_watertight and r.is_volume and len(shells) == 1, "export of %s is not one closed solid" % path
    assert abs(r.volume - m.volume) < 1e-4 * abs(m.volume) + 1.0, "cleaning changed the volume of %s" % path
    return r
