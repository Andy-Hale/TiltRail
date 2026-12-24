"""Draws the pictures for the web page: the E2, the hands that hold it, their sleeves, the ball and the shadows.

They are renders of the real parts in hardware/E2, in the colors of the first E2. To see yours in other
colors, change BLACK and the three DREAM lists below and run this again:

    pip install bpy trimesh pillow scipy        (bpy is Blender as a Python module)
    npm pack @webxr-input-profiles/assets       (the hand, MIT license; unpack it here, as "package")
    python3 draw.py                             (about 15 minutes; or name the pictures: draw.py e2 hand)

It writes the .webp files beside this script, and prints where each one belongs. index.html has the same
numbers in PICTURES. Lengths are in mm: x to the right, y away from the player, z up. The middle of the
rails is at 0, 0, 0.
"""
import base64, json, math, os, re, sys
import bpy, numpy as np, trimesh
from mathutils import Matrix, Vector
from PIL import Image
from scipy.ndimage import binary_dilation, binary_opening, gaussian_filter

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.join(HERE, "../../../..")
E2 = os.path.join(REPO, "hardware/E2")

BLACK = "#17171a"                                            # Proto-pasta Premium Basic PLA, Black
# Proto-pasta Marine Dream turns from blue to teal while a part is printed. From the bottom of each print to its top:
DREAM_MODULE = [(0, "#0189bd"), (0.40, "#0190bd"), (0.55, "#02a4b2"), (1, "#04adb0")]
DREAM_GRIP = [(0, "#02adaa"), (0.22, "#02aab4"), (0.48, "#0190c2"), (0.72, "#0186bd"), (1, "#02a0bd")]
DREAM_HUB = [(0, "#02a0bd"), (0.5, "#0190c2"), (1, "#0296c4")]
SKIN, SLEEVE = "#c48a66", "#b3a792"

SHARPNESS = 4                                                # pixels per mm
LOOK_DOWN = 57                                               # the player looks down at the rails, in degrees
LOOK_AT, DISTANCE, FRAME = np.array([0, 0, -20.0]), 1500, 3600   # what every picture is measured from; the frame in pixels
TABLE = -96.8                                                # the E2 stands on the bottom of its pan
LIFTED = 90                                                  # how high the hands hold it
HAND_STEPS = 5                                               # from an open hand to a closed one


# ---- materials ----
def linear(color):
    rgb = [int(color[i:i + 2], 16) / 255 for i in (1, 3, 5)]
    return [c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4 for c in rgb] + [1]

def material(name, color, roughness, metallic=0, **more):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    settings = m.node_tree.nodes["Principled BSDF"].inputs
    settings["Base Color"].default_value = linear(color)
    settings["Roughness"].default_value = roughness
    settings["Metallic"].default_value = metallic
    for name, value in more.items():
        settings[name.replace("_", " ")].default_value = value
    return m

class Nodes:
    """A short way to add shader nodes to a material."""
    def __init__(self, m):
        self.tree = m.node_tree
        self.main = self.tree.nodes["Principled BSDF"]
    def add(self, kind, *inputs, **settings):
        node = self.tree.nodes.new("ShaderNode" + kind)
        for name, value in settings.items():
            setattr(node, name, value)
        for i, value in enumerate(inputs):
            if hasattr(value, "is_output"):
                self.tree.links.new(value, node.inputs[i])
            elif value is not None:
                node.inputs[i].default_value = value
        return node
    def math(self, operation, a, b=None):
        return self.add("Math", a, b, operation=operation).outputs[0]
    def set(self, name, output):
        self.tree.links.new(output, self.main.inputs[name])
    def along_print(self):
        where = self.add("TexCoord").outputs["Object"]
        return where, self.add("SeparateXYZ", where).outputs[2]

def print_lines(n, height, pitch, strength):
    wave = n.math("SINE", n.math("MULTIPLY", height, 2 * math.pi / pitch))
    bump = n.add("Bump")
    bump.inputs["Strength"].default_value, bump.inputs["Distance"].default_value = strength, 0.05
    n.tree.links.new(wave, bump.inputs["Height"])
    n.set("Normal", bump.outputs[0])

def marine_dream(name, colors, bottom, top):
    m = material(name, colors[0][1], 0.42, Specular_IOR_Level=0.2)
    n = Nodes(m)
    where, height = n.along_print()
    ramp = n.add("ValToRGB", n.add("MapRange", height, bottom, top).outputs[0])
    stops = ramp.color_ramp.elements
    while len(stops) < len(colors):
        stops.new(0.5)
    for stop, (at, color) in zip(stops, colors):
        stop.position, stop.color = at, linear(color)
    cells = n.add("TexVoronoi", where)                       # a touch of silver glitter
    cells.inputs["Scale"].default_value = 1.1
    chosen = n.math("GREATER_THAN", n.add("SeparateColor", cells.outputs["Color"]).outputs[0], 0.72)
    glitter = n.math("MULTIPLY", n.math("LESS_THAN", cells.outputs["Distance"], 0.16), chosen)
    mix = n.add("Mix", data_type="RGBA")
    mix.inputs[7].default_value = linear("#bfe9ee")
    n.tree.links.new(n.math("MULTIPLY", glitter, 0.55), mix.inputs[0])
    n.tree.links.new(ramp.outputs[0], mix.inputs[6])
    n.set("Base Color", mix.outputs[2])
    print_lines(n, height, 0.45, 0.22)
    return m


# ---- shapes ----
def add_mesh(name, points, faces, m, crease=30):
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(np.asarray(points).tolist(), [], np.asarray(faces).tolist())
    mesh.materials.append(m)
    o = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(o)
    bpy.context.view_layer.objects.active = o
    o.select_set(True)
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.mesh.remove_doubles(threshold=0.004)
    bpy.ops.object.mode_set(mode="OBJECT")
    bpy.ops.object.shade_auto_smooth(angle=math.radians(crease))
    o.select_set(False)
    return o

def add_cylinder(at, direction, radius, height, m, corners=32):
    bpy.ops.mesh.primitive_cylinder_add(vertices=corners, radius=radius, depth=height)
    o, d = bpy.context.object, Vector(direction).normalized()
    o.matrix_world = Matrix.Translation(Vector(at) + d * height / 2) @ d.to_track_quat("Z", "Y").to_matrix().to_4x4()
    o.data.materials.append(m)
    bpy.ops.object.shade_auto_smooth(angle=0.6)
    return o

def stl(path):
    mesh = trimesh.load(os.path.join(E2, path))
    return np.array(mesh.vertices), np.array(mesh.faces)

def guide_parts():
    """The parts that the E2 shares with the G2, at their places in the device: the G2 assembly guide has them."""
    page = open(os.path.join(REPO, "docs/g2-assembly/index.html"), encoding="utf-8").read()
    data = json.loads(re.search(r'id="g2data">(.*?)</script>', page, re.S).group(1))
    parts = {}
    for part in data["parts"]:
        points = np.frombuffer(base64.b64decode(part["v"]), "<i2").reshape(-1, 3) + 32768.0
        faces = np.frombuffer(base64.b64decode(part["i"]), "<u4" if part["i32"] else "<u2").reshape(-1, 3)
        parts[part["id"]] = points * data["qs"] + data["qmin"], faces.astype(int)
    return parts

# The handles turn on toothed hubs. Here they point at the player, 30 degrees below level.
HUB = Vector((0, -1.1, -21))
TURNED = Matrix.Translation(HUB) @ Matrix.Rotation(math.radians(-60), 4, "X") @ Matrix.Translation(-HUB)
# From the grip's print file to its place at the right: the top sits on the hub's neck, and the 10-degree bend leans outward.
RIGHT_GRIP = (TURNED @ Matrix.Translation((207, -1.1, -43)) @ Matrix.Rotation(math.radians(-10), 4, "Y")
              @ Matrix.Translation((-4.55, 0, -105.8)))
MIRROR = np.array([-1, 1, 1])

def on_grip(points):
    m = np.array(RIGHT_GRIP)
    return points @ m[:3, :3].T + m[:3, 3]

def build_e2():
    black = material("black", BLACK, 0.42)
    n = Nodes(black)
    print_lines(n, n.along_print()[1], 0.5, 0.16)
    steel, dark = material("steel", "#b9bcc2", 0.28, 1), material("dark", "#070708", 0.6)
    rails = material("conductive PLA", "#08080a", 0.55)
    module, hub = marine_dream("module", DREAM_MODULE, -20, 3), marine_dream("hub", DREAM_HUB, -55, -3)
    grip = marine_dream("grip", DREAM_GRIP, 0, 108)
    shared, objects = guide_parts(), []

    for name in ("body", "pan", "grille"):
        objects.append(add_mesh(name, *stl(f"cad/E2_{name}_device_frame.stl"), black))
    for name in ("eb_head", "eb_tail", "bezel", "knob_L", "knob_R"):
        objects.append(add_mesh(name, *shared[name], black))
    for name, m in (("module", module), ("rail_near", rails), ("rail_far", rails), ("m6bolt_L", steel), ("m6bolt_R", steel)):
        objects.append(add_mesh(name, *shared[name], m))
    for name in ("hub_L", "hub_R"):
        objects.append(add_mesh(name, *shared[name], hub))
        objects[-1].matrix_world = TURNED
    points, faces = stl("print/E2_handle_grip_ergo.stl")
    objects.append(add_mesh("grip_R", points, faces, grip))
    objects[-1].matrix_world = RIGHT_GRIP
    objects.append(add_mesh("grip_L", points, faces, grip))
    objects[-1].matrix_world = Matrix.Diagonal((-1, 1, 1, 1)) @ RIGHT_GRIP

    def screw(at, up, radius, height, m):
        at, up = np.array(at), np.array(up) / np.linalg.norm(up)
        objects.append(add_cylinder(at, up, radius, height, m))
        objects.append(add_cylinder(at + up * (height - 0.2), up, 1.35, 0.25, dark, 6))
    for x in (-172, 172):
        for y in (-10, 10):
            objects.append(add_cylinder((x, y, -6.5), (0, 0, 1), 3.5, 0.5, steel))
            screw((x, y, -6), (0, 0, 1), 2.75, 3, steel)
    for x in (-21.1, 21.1):
        for y, z in ((-73.26, -72.48), (-43.42, -42.64)):
            screw((x, y, z), (0, -1, 1), 2.85, 1.6, black)
    objects.append(add_cylinder((0, -52, -63), (0, -1, 1), 25, 0.5, dark, 64))        # the speaker, behind its grille

    # The front strip: 43 LEDs, 144 per meter. They are off here; the page lights them.
    tape, copper = material("tape", "#141416", 0.45), material("copper", "#8a5a34", 0.4, 0.6)
    case, window = material("LED", "#8f8f8c", 0.4), material("LED window", "#77766c", 0.3)
    tilted = Matrix.Translation((0, -31.3, -10.15)) @ Matrix.Rotation(math.radians(45), 4, "X")
    def box(x, across, up, *size, m):
        bpy.ops.mesh.primitive_cube_add(size=1)
        bpy.context.object.matrix_world = tilted @ Matrix.Translation((x, across, up)) @ Matrix.Diagonal((*size, 1))
        bpy.context.object.data.materials.append(m)
        objects.append(bpy.context.object)
    box(0, 0, 0.2, 298.6, 10, 0.4, m=tape)
    for i in range(43):
        x = (i - 21) * 1000 / 144
        box(x, 0, 1.1, 5, 5, 1.6, m=case)
        objects.append(add_cylinder(tilted @ Vector((x, 0, 1.85)), (0, -1, 1), 1.9, 0.1, window, 24))
        for across in (-3, 0, 3):
            if i < 42:
                box(x + 500 / 144, across, 0.42, 0.9, 1.3, 0.1, m=copper)
    return objects


# ---- the hand: a mesh with joints. Its joints are turned until it holds the grip. ----
FINGERS = ("index", "middle", "ring", "pinky")
FORWARD, PALM, THUMB_SIDE = np.array([0, 0, -1.0]), np.array([-1.0, 0, 0]), np.array([0, 1.0, 0])   # in the hand's own file
# The closed hand. A solver found these angles: the skin touches the grip and doesn't sink into it.
#          sideways, and the three joints from the knuckle to the tip
CLOSED = {"index": (0.218, 0.001, 1.281, 0.980), "middle": (-0.065, 0.446, 1.465, 0.704),
          "ring": (-0.017, 0.850, 1.293, 0.522), "pinky": (-0.091, 1.143, 0.990, 0.602),
          "thumb": (-0.618, 0.230, 0.491, -0.200, 0.708)}    # twist, away from the palm, three joints
OPEN = {"index": (0.10, 0.10, 0.34, 0.16), "middle": (0, 0.18, 0.38, 0.18), "ring": (-0.05, 0.26, 0.40, 0.18),
        "pinky": (-0.16, 0.34, 0.40, 0.20), "thumb": (-0.25, 0.35, -0.10, -0.05, 0.10)}
HAND_TURN = np.array([[0.959, 0.129, 0.253], [0.259, -0.765, -0.589], [0.118, 0.631, -0.767]])       # the hand on the grip
HAND_AT = np.array([10.894, -25.609, 38.989])

def turn(axis, angle, around=(0, 0, 0)):
    return np.array(Matrix.Translation(around) @ Matrix.Rotation(angle, 4, Vector(axis)) @ Matrix.Translation(-Vector(around)))

class Hand:
    def __init__(self):
        before = set(bpy.data.objects)
        bpy.ops.import_scene.gltf(filepath=os.path.join(HERE, "package/dist/profiles/generic-hand/right.glb"))
        new = set(bpy.data.objects) - before
        bones = next(o for o in new if o.type == "ARMATURE")
        skin = next(o for o in new if o.type == "MESH" and o.vertex_groups)
        self.joints = {b.name: np.array(bones.matrix_world @ b.head_local) for b in bones.data.bones}
        self.names = list(self.joints)
        self.points = np.array([skin.matrix_world @ v.co for v in skin.data.vertices])       # (in mm: see set_up)
        self.normals = np.array([v.normal for v in skin.data.vertices])
        self.faces = [list(p.vertices) for p in skin.data.polygons]
        self.weights = np.zeros((len(self.points), len(self.names)))
        for i, v in enumerate(skin.data.vertices):
            for g in v.groups:
                self.weights[i, self.names.index(skin.vertex_groups[g.group].name)] = g.weight
        self.weights /= self.weights.sum(1, keepdims=True)
        for o in new:
            bpy.data.objects.remove(o)

    def turns(self, closed):
        """How each joint has moved. closed: 0 is an open hand, 1 holds the grip."""
        angles = {f: np.array(OPEN[f]) * (1 - closed) + np.array(CLOSED[f]) * closed for f in CLOSED}
        turns = {name: np.eye(4) for name in self.names}
        def bend(names, steps):
            m = np.eye(4)
            for name, step in zip(names, steps):
                m = turns[name] = m @ step
            turns[names[-1].rsplit("phalanx", 1)[0] + "tip"] = m
        for f in FINGERS:
            names = [f"{f}-finger-phalanx-{part}" for part in ("proximal", "intermediate", "distal")]
            a, b, c = (self.joints[name] for name in names)
            axis, (side, first, second, third) = np.cross(b - a, PALM), angles[f]
            bend(names, [turn(PALM, side, a) @ turn(axis, first, a), turn(axis, second, b), turn(axis, third, c)])
        names = ["thumb-metacarpal", "thumb-phalanx-proximal", "thumb-phalanx-distal"]
        a, b, c = (self.joints[name] for name in names)
        unit = lambda v: v / np.linalg.norm(v)
        bone = unit(c - b)
        axis = unit(np.cross(bone, np.array([-0.35, -0.85, -0.35])))
        away = unit(np.cross(bone, PALM))
        twist, aside, first, second, third = angles["thumb"]
        bend(names, [turn(b - a, twist, a) @ turn(away, aside, a) @ turn(axis, first, a), turn(axis, second, b), turn(axis, third, c)])
        return np.stack([turns[name] for name in self.names])

    def posed(self, closed):
        m = np.einsum("vb,bij->vij", self.weights, self.turns(closed))
        points = np.einsum("vij,vj->vi", m[:, :3, :3], self.points) + m[:, :3, 3]
        normals = np.einsum("vij,vj->vi", m[:, :3, :3], self.normals)
        return on_grip(points @ HAND_TURN.T + HAND_AT), normals @ HAND_TURN.T @ np.array(RIGHT_GRIP)[:3, :3].T

    def add(self, closed, mirrored=False):
        points, normals = self.posed(closed)
        m = material("skin", SKIN, 0.5, Subsurface_Weight=0.18, Subsurface_Scale=1.0, Subsurface_Radius=(4, 1.4, 0.8), Specular_IOR_Level=0.35)
        flip = MIRROR if mirrored else 1
        self.add_nails(m, points, normals, flip)
        o = add_mesh("hand", points * flip, [f[::-1] for f in self.faces] if mirrored else self.faces, m, 180)
        o.modifiers.new("smooth", "SUBSURF").render_levels = 2
        return o

    def add_nails(self, m, points, normals, flip):
        n, nails = Nodes(m), 0.0
        turns = self.turns(0)
        for f in (*FINGERS, "thumb"):
            last = "thumb-phalanx-distal" if f == "thumb" else f"{f}-finger-phalanx-distal"
            tip = "thumb-tip" if f == "thumb" else f"{f}-finger-tip"
            own = np.where(self.weights[:, [self.names.index(last), self.names.index(tip)]].sum(1) > 0.8)[0]
            along = self.joints[tip] - self.joints[last]
            along /= np.linalg.norm(along)
            back = np.array([0.35, 0.85, 0.35]) if f == "thumb" else -PALM
            back = back - back @ along * along
            back /= np.linalg.norm(back)
            reach = (self.points[own] - self.joints[last]) @ along
            top = own[(self.normals[own] @ back > 0.6) & (reach > 0.45 * reach.max()) & (reach < 0.9 * reach.max())]
            if not len(top):
                continue
            middle, out = points[top].mean(0) * flip, normals[top].mean(0) * flip
            tipward = (points[own[np.argmax(reach)]] * flip) - middle
            out /= np.linalg.norm(out)
            tipward -= tipward @ out * out
            tipward /= np.linalg.norm(tipward)
            empty = bpy.data.objects.new("nail", None)
            bpy.context.collection.objects.link(empty)
            side = np.cross(tipward, out)
            empty.matrix_world = Matrix([[*row, at] for row, at in zip(np.stack([side, tipward, out], 1), middle)] + [[0, 0, 0, 1]])
            x, y, z = n.add("SeparateXYZ", n.add("TexCoord", object=empty).outputs["Object"]).outputs
            wide, long = (6.4, 8.2) if f == "thumb" else (4.6, 6.2)
            power = lambda v, size: n.math("POWER", n.math("ABSOLUTE", n.math("DIVIDE", v, size)), 2.8)
            inside = n.math("MULTIPLY", n.math("LESS_THAN", n.math("ADD", power(x, wide), power(y, long)), 1), n.math("GREATER_THAN", z, -5))
            nails = n.math("ADD", inside, nails)
        mix = n.add("Mix", data_type="RGBA")
        mix.inputs[6].default_value, mix.inputs[7].default_value = linear(SKIN), linear("#d9ab92")
        n.tree.links.new(nails, mix.inputs[0])
        n.set("Base Color", mix.outputs[2])
        n.set("Roughness", n.math("SUBTRACT", 0.5, n.math("MULTIPLY", nails, 0.22)))

    def wrist(self):
        return on_grip((HAND_TURN @ self.joints["wrist"] + HAND_AT)[None])[0]

    def add_sleeve(self, mirrored=False):
        """A sleeve from the wrist to the elbow, with a ribbed cuff."""
        m = material("sleeve", SLEEVE, 0.95, Sheen_Weight=0.35, Specular_IOR_Level=0.1)
        n = Nodes(m)
        noise = n.add("TexNoise", n.add("TexCoord").outputs["Object"])
        noise.inputs["Scale"].default_value, noise.inputs["Detail"].default_value = 0.35, 6
        bump = n.add("Bump")
        bump.inputs["Strength"].default_value, bump.inputs["Distance"].default_value = 0.5, 1.2
        n.tree.links.new(noise.outputs[0], bump.inputs["Height"])
        n.set("Normal", bump.outputs[0])

        hand = np.array(RIGHT_GRIP)[:3, :3] @ HAND_TURN
        backward, thumb = hand @ -FORWARD, hand @ THUMB_SIDE
        elbow = np.array([0.30, -1, -0.34]) / np.linalg.norm([0.30, -1, -0.34])
        at, before, around, rings = self.wrist() + backward * 6 + hand @ np.array([-1.5, 3, 0]), 0, np.linspace(0, 2 * np.pi, 96, endpoint=False), []
        for s in [*np.linspace(0, 34, 30), *np.linspace(36, 360, 110)]:
            bent = min(1, s / 70) ** 2 * (3 - 2 * min(1, s / 70))
            along = backward * (1 - bent) + elbow * bent
            along /= np.linalg.norm(along)
            at = at + along * (s - before)
            before = s
            across = thumb - along * (thumb @ along)
            across /= np.linalg.norm(across)
            if s <= 34:                                      # the cuff
                wide, high, wave = 33 + s * 0.03, 26 + s * 0.03, 1 + 0.022 * np.sign(np.cos(around * 24)) * np.abs(np.cos(around * 24)) ** 0.5
            else:                                            # the arm, with some folds
                puff = 1 - np.exp(-(s - 34) / 9)
                wide, high = 34 + 7 * puff + s * 0.045, 27 + 8 * puff + s * 0.05
                wave = (1 + 0.02 * np.sin(3 * around + 1 + s * 0.03) + 0.018 * np.sin(2 * around + 2 - s * 0.055) * min(1, (s - 34) / 40)
                        + 0.016 * np.sin(s * 0.16 + 2 * np.sin(around + 4)) * np.exp(-(s - 34) / 70))
            ring = lambda size: (at + np.outer(np.cos(around) * wide * wave * size, across) + np.outer(np.sin(around) * high * wave * size, np.cross(along, across)))
            if not rings:
                rings += [ring(0.93) + along * 7, ring(0.93)]        # the cloth has a thickness
            rings.append(ring(1))
        points, k = np.concatenate(rings), len(around)
        faces = [[i * k + j, i * k + (j + 1) % k, (i + 1) * k + (j + 1) % k, (i + 1) * k + j] for i in range(len(rings) - 1) for j in range(k)]
        return add_mesh("sleeve", points * (MIRROR if mirrored else 1), [f[::-1] for f in faces] if mirrored else faces, m, 180)


# ---- light, camera, pictures ----
TO_PLAYER = np.array([0, -math.cos(math.radians(LOOK_DOWN)), math.sin(math.radians(LOOK_DOWN))])
UP = np.array([0, math.sin(math.radians(LOOK_DOWN)), math.cos(math.radians(LOOK_DOWN))])

def in_picture(point):
    """Where a point is in the pictures: mm to the right of LOOK_AT, and down."""
    v = np.asarray(point, float) - LOOK_AT
    nearer = DISTANCE / (DISTANCE - v @ TO_PLAYER)
    return np.array([v[0] * nearer, -(v @ UP) * nearer])

def set_up():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s = bpy.context.scene
    s.render.engine, s.cycles.device, s.cycles.use_denoising, s.cycles.max_bounces = "CYCLES", "CPU", True, 4
    s.render.film_transparent, s.view_settings.view_transform = True, "Standard"
    s.render.image_settings.file_format, s.render.image_settings.color_mode = "PNG", "RGBA"
    s.render.resolution_x = s.render.resolution_y = FRAME
    s.render.use_persistent_data, s.unit_settings.scale_length = True, 0.001
    lens = bpy.data.cameras.new("player")
    lens.lens, lens.sensor_width, lens.clip_start, lens.clip_end = 36 * DISTANCE / (FRAME / SHARPNESS), 36, 10, 10000
    s.camera = bpy.data.objects.new("player", lens)
    bpy.context.collection.objects.link(s.camera)
    s.camera.location = LOOK_AT + TO_PLAYER * DISTANCE
    s.camera.rotation_euler = Vector(-TO_PLAYER).to_track_quat("-Z", "Y").to_euler()

    s.world = bpy.data.worlds.new("room")
    s.world.use_nodes = True
    nodes = s.world.node_tree.nodes                          # a room that is brighter toward the ceiling: the ball mirrors it
    up = nodes.new("ShaderNodeSeparateXYZ")
    ceiling = nodes.new("ShaderNodeValToRGB")
    for stop, at, color in zip(ceiling.color_ramp.elements, (0.15, 1), ("#30343e", "#ccd6e6")):
        stop.position, stop.color = at, linear(color)
    s.world.node_tree.links.new(nodes.new("ShaderNodeTexCoord").outputs["Generated"], up.inputs[0])
    s.world.node_tree.links.new(up.outputs[2], ceiling.inputs[0])
    s.world.node_tree.links.new(ceiling.outputs[0], nodes["Background"].inputs[0])
    nodes["Background"].inputs[1].default_value = 0.45
    # (every light is in the middle: so the left hand can be the right one, mirrored)
    for at, width, depth, power, color in (((0, 60, 900), 620, 420, 5.0e6, "#fff4e6"), ((0, 700, 450), 900, 300, 3.9e6, "#dfeaff"),
                                           ((0, -900, 420), 1100, 260, 3.1e6, "#eef2ff")):
        light = bpy.data.lights.new("softbox", "AREA")
        light.shape, light.size, light.size_y, light.energy, light.color = "RECTANGLE", width, depth, power, linear(color)[:3]
        o = bpy.data.objects.new("softbox", light)
        bpy.context.collection.objects.link(o)
        o.location = at
        o.rotation_euler = (Vector((0, -20, -40)) - Vector(at)).to_track_quat("-Z", "Y").to_euler()

def shoot(left, top, right, bottom, samples):
    """Renders this part of the picture. In mm from LOOK_AT, down is positive."""
    s = bpy.context.scene
    middle = FRAME / 2 / SHARPNESS
    r = s.render
    r.use_border = r.use_crop_to_border = True
    r.border_min_x, r.border_max_x = (left + middle) / 2 / middle, (right + middle) / 2 / middle
    r.border_min_y, r.border_max_y = (middle - bottom) / 2 / middle, (middle - top) / 2 / middle
    s.cycles.samples = samples
    r.filepath = f"/tmp/tiltrail-picture-{os.getpid()}.png"
    bpy.ops.render.render(write_still=True)
    return np.asarray(Image.open(r.filepath).convert("RGBA")).astype(float) / 255

def over(front, back):
    alpha = front[..., 3:] + back[..., 3:] * (1 - front[..., 3:])
    color = (front[..., :3] * front[..., 3:] + back[..., :3] * back[..., 3:] * (1 - front[..., 3:])) / np.maximum(alpha, 1e-6)
    return np.concatenate([color, alpha], 2)

def darker(before, after, soft):
    """Only the shadow that something throws on the device: black, as strong as it darkens it."""
    light = [gaussian_filter((p[..., :3] ** 2.2).sum(2) * p[..., 3], soft) for p in (before, after)]
    alpha = np.clip(1 - (light[1] + 1e-4) / (light[0] + 1e-4), 0, 0.85) ** (1 / 1.6) * before[..., 3]
    return np.concatenate([np.zeros((*alpha.shape, 3)), np.where(alpha > 0.03, alpha, 0)[..., None]], 2)

def fade_out(shadow, edge=70):
    """Black, and without a visible border at the left, the top and the right."""
    height, width = shadow.shape[:2]
    alpha = np.clip(shadow[..., 3] - shadow[:3, :, 3].mean(), 0, 1)
    x, y = np.arange(width), np.arange(height)[:, None]
    near = np.clip(np.minimum(np.minimum(x, width - 1 - x), y) / edge, 0, 1)
    return np.concatenate([np.zeros((height, width, 3)), (alpha * near * near * (3 - 2 * near))[..., None]], 2)

def save(name, picture, left, top, quality=86, sharpness=SHARPNESS):
    path = os.path.join(HERE, name + ".webp")
    image = Image.fromarray((np.clip(picture, 0, 1) * 255 + 0.5).astype(np.uint8))
    image.save(path, quality=quality, method=6)
    print(f"PICTURE {name}: left {left}, top {top}, {image.width} x {image.height} pixels, {sharpness} per mm, {os.path.getsize(path) // 1024} KB", flush=True)

def show(objects, visible=True):
    for o in objects:
        o.visible_camera = visible

def main(wanted):
    all_of_them = not wanted
    set_up()
    device = build_e2()
    hand = Hand()
    E2_BOX = (-240, -88, 240, 142)

    if all_of_them or "e2" in wanted:
        save("e2", shoot(*E2_BOX, 96), *E2_BOX[:2], quality=88)

    if all_of_them or "ball" in wanted:
        box = (-24, -32, 24, 20)
        empty = shoot(*box, 160)
        bpy.ops.mesh.primitive_uv_sphere_add(radius=13.5, segments=96, ring_count=48)
        ball = bpy.context.object
        bpy.ops.object.shade_smooth()
        ball.data.materials.append(material("ball", "#d9dce1", 0.05, 1))
        full = shoot(*box, 160)
        x, y = in_picture((0, 0, 0))
        down, right = np.mgrid[0:full.shape[0], 0:full.shape[1]]
        far = np.hypot((right + 0.5) / SHARPNESS + box[0] - x, (down + 0.5) / SHARPNESS + box[1] - y)
        disc = np.clip((13.5 * DISTANCE / (DISTANCE - (np.zeros(3) - LOOK_AT) @ TO_PLAYER) - far) * SHARPNESS + 0.5, 0, 1)
        shadow = darker(empty, full, 1.5)
        shadow[..., 3] *= np.clip((23 - far) / 6, 0, 1)
        for part in device:                                  # off the rails, it doesn't mirror them
            part.hide_render = True
        alone = shoot(*box, 160)
        for part in device:
            part.hide_render = False
        full[..., 3] = alone[..., 3] = disc
        save("ball", np.concatenate([over(full, shadow), alone], 1), *box[:2])      # on the rails, and off them
        bpy.data.objects.remove(ball)

    if all_of_them or "hand" in wanted:
        box = (120, -25, 320, 175)
        without = shoot(*box, 48)
        steps = []
        for i in range(HAND_STEPS):
            o = hand.add(i / (HAND_STEPS - 1))
            show([o], False)
            shadow = darker(without, shoot(*box, 48), 2)
            show([o]), show(device, False)
            for part in device:                              # the open hand is still on its way
                part.hide_render = not i
            whole = shoot(*box, 48)
            for part in device:
                part.hide_render = False
            show(device)
            for part in device:
                part.is_holdout = True
            front = shoot(*box, 48)
            for part in device:
                part.is_holdout = False
            front[..., 3] *= binary_dilation(without[..., 3] > 0, iterations=2)
            if i:
                front = over(front, shadow)
            else:
                front[..., :3] = whole[..., :3]              # it still moves: no thin lines around the grip
                front[..., 3] *= binary_dilation(binary_opening(front[..., 3] > 0.3, iterations=3), iterations=4)
            steps.append(np.concatenate([whole, front], 0))
            bpy.data.objects.remove(o)
        save("hand", np.concatenate(steps, 1), *box[:2])     # a row of whole hands, and below each the part in front of the E2

    if all_of_them or "sleeve" in wanted:
        box = (235, 85, 440, 440)
        o, arm = hand.add(1), hand.add_sleeve()
        show(device, False)
        o.is_holdout = True
        save("sleeve", shoot(*box, 64), *box[:2], quality=80)
        show(device)
        bpy.data.objects.remove(o), bpy.data.objects.remove(arm)

    if all_of_them or "shadow" in wanted:
        box = (-340, -110, 340, 230)
        bpy.ops.mesh.primitive_plane_add(size=4000)
        table = bpy.context.object
        table.is_shadow_catcher = True
        show(device, False)
        shadows = []
        bpy.context.scene.render.resolution_percentage = 25     # (a soft shadow needs no more)
        for height in (0, LIFTED):
            table.location = (0, 0, TABLE - height)
            if height:
                show([hand.add(1, side) for side in (False, True)] + [hand.add_sleeve(side) for side in (False, True)], False)
            shadows.append(fade_out(shoot(*box, 64)))
        save("shadow", np.concatenate(shadows, 0), *box[:2], quality=80, sharpness=SHARPNESS // 4)   # on the table, and lifted
        bpy.context.scene.render.resolution_percentage = 100

    led = [in_picture((x, -31.3 - 1.31, -10.15 + 1.31)) for x in (0, 1000 / 144)]
    ball = [in_picture((x, 0, 0)) for x in (0, 1000 / 144)]
    print("LED 21 at", led[0].round(2), "the next one", (led[1] - led[0])[0].round(3), "to the right")
    print("ball at LED 21:", ball[0].round(2), "the next one", (ball[1] - ball[0])[0].round(3), "to the right")
    print("right wrist:", in_picture(hand.wrist()).round(1), " table, 0:", in_picture((0, 0, TABLE)).round(1),
          " table, lifted:", in_picture((0, 0, TABLE - LIFTED)).round(1), " a ball on the table:", in_picture((-45, -118, TABLE + 13.5)).round(1))

main(sys.argv[1:])
