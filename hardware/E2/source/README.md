# E2 hull: source

The Python model of the E2's body, pan, box lid, grille and foam ring cutting guides. It works on triangle meshes (trimesh and manifold3d), not in a CAD kernel, so it writes STL files and no STEP.

```
pip install numpy scipy trimesh manifold3d shapely rtree networkx
python3 export_print_files.py
```

This writes `out/device_frame/` (parts in their position in the device) and `out/print/` (the same parts turned for printing). The files in `out/print/` have the same shape as those in [`../print`](../print), to within about 0.001 mm.

| File | What it is |
|---|---|
| `hull.py` | The model. `build()` returns the parts; the dimensions are constants near the top |
| `concepts.py` | The pan's outline, the speaker box and the speaker's own dimensions |
| `geom.py` | Small mesh helpers (boxes, cylinders, union, difference, a safe STL export) |
| `export_print_files.py` | Builds everything and writes the STL files |
| `inputs/` | The two wings and the board's envelope from the G2, in the device frame. The body is the frame joined to these wings |

Device frame: x along the track (head at −x, tail at +x), −y toward the player, z up. Lengths in mm.

The comments in the code use the working names of the design's history (C2, rev A, rev B and so on). The published files are the final version: the one-piece body and the pan without capacitor clips.
