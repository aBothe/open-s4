"""Builds the menu figurine from the T-pose picture, cut out by ../raw/extract.py.

Run: blender -b --factory-startup --python figurine.py
All measures below are pixels of the 3x enlarged crop (170,80)-(640,560) of the picture.
"""
import bpy, bmesh, math, os
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree

HERE = os.path.dirname(os.path.abspath(__file__))
SOURCE = os.path.join(HERE, '..', 'raw', 'cut-gfx00-045.png')
CENTER, FLOOR, UNIT = 712.0, 1376.0, 1000.0
TEXTURE_SIZE = 2048
TUNIC_BRIGHTNESS = 1.16  # of the whitened cloth against the picture


def P(px, py, depth=0.0):
    """Picture position plus depth (positive = towards the viewer) to Blender space."""
    return Vector(((px - CENTER) / UNIT, -depth / UNIT, (FLOOR - py) / UNIT))


parts = []  # (name, group, bmesh)


# How much deeper than first drawn each part is; judged against the turned view gfx18-056.
# Names win over groups.
DEPTH = {'head': 1.42, 'hair': 1.38, 'neck': 1.3, 'tunic': 1.32, 'belt': 1.32, 'buckle': 1.32,
         'sleeve': 1.15, 'arm': 1.12, 'leg': 1.15, 'ankle strap': 1.15, 'foot': 1.1, 'sandal': 1.1,
         'strap': 1.1}


def add(name, group, bm):
    for v in bm.verts:
        v.co.y *= DEPTH.get(name, DEPTH.get(group, 1.0))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    parts.append((name, group, bm))


def loft(name, group, rings, segments=32, power=2.0):
    """rings: (centre, axis1, radius1, axis2, radius2) with lengths in pixels."""
    bm = bmesh.new()
    loops = []
    for c, a1, r1, a2, r2 in rings:
        loop = []
        for i in range(segments):
            t = 2 * math.pi * i / segments
            cs, sn = math.cos(t), math.sin(t)
            u = math.copysign(abs(cs) ** (2 / power), cs)
            v = math.copysign(abs(sn) ** (2 / power), sn)
            loop.append(bm.verts.new(c + a1 * (u * r1 / UNIT) + a2 * (v * r2 / UNIT)))
        loops.append(loop)
    for a, b in zip(loops, loops[1:]):
        for i in range(segments):
            j = (i + 1) % segments
            bm.faces.new((a[i], a[j], b[j], b[i]))
    bm.faces.new(loops[0])
    bm.faces.new(loops[-1])
    add(name, group, bm)


X, Y, Z = Vector((1, 0, 0)), Vector((0, -1, 0)), Vector((0, 0, 1))  # Y = towards the viewer


def upright(name, group, rows, power=2.0):
    """rows: (py, left, right, back depth, front depth)."""
    loft(name, group, [(P((l + r) / 2, py, (f + b) / 2), X, (r - l) / 2, Y, (f - b) / 2)
                       for py, l, r, b, f in rows], power=power)


def tube(name, group, points, segments=20):
    """points: (px, py, depth, radius across, radius in depth)."""
    pts = [P(p[0], p[1], p[2]) for p in points]
    rings = []
    for i, p in enumerate(points):
        d = (pts[min(i + 1, len(pts) - 1)] - pts[max(i - 1, 0)]).normalized()
        a1 = d.cross(Y).normalized()
        a2 = a1.cross(d).normalized()
        rings.append((pts[i], a1, p[3], a2, p[4]))
    loft(name, group, rings, segments)


def ball(name, group, px, py, depth, rx, ry, rz, tilt=0.0):
    bm = bmesh.new()
    bmesh.ops.create_icosphere(bm, subdivisions=3, radius=1.0)
    ca, sa = math.cos(tilt), math.sin(tilt)
    c = P(px, py, depth)
    for v in bm.verts:
        x, y, z = v.co.x * rx, v.co.y * rz, v.co.z * ry
        v.co = c + Vector((x * ca - z * sa, y, x * sa + z * ca)) / UNIT
    add(name, group, bm)


# ---- head -----------------------------------------------------------------
upright('head', 'head', [
    (100, 640, 780, -70, 45), (125, 590, 832, -105, 80), (170, 560, 850, -118, 96),
    (230, 556, 846, -118, 104), (285, 560, 846, -105, 102), (335, 572, 836, -82, 100),
    (385, 598, 818, -55, 98), (420, 636, 792, -30, 92), (442, 680, 752, 0, 70)], power=2.15)
upright('neck', 'skin', [(360, 636, 786, -70, 40), (420, 640, 784, -66, 38), (500, 632, 792, -70, 40)])
for side in (-1, 1):
    ex = 712 + side * 165
    ball('ear', 'head', ex - side * 8, 288, -12, 24, 44, 20, -side * 0.15)
    ball('brow', 'head', 712 + side * 60, 218, 88, 46, 20, 18)
    ball('cheek', 'head', 712 + side * 68, 320, 72, 44, 40, 30)
loft('nose', 'head', [(P(716, 235, 96), X, 10, Y, 8), (P(718, 280, 108), X, 14, Y, 16),
                      (P(720, 312, 118), X, 27, Y, 24), (P(720, 330, 108), X, 20, Y, 12)], 20)
ball('mouth', 'head', 718, 368, 88, 50, 22, 16)

# hair: cap over crown and back, then the fringe locks
upright('hair', 'hair', [
    (50, 680, 745, -40, 15), (68, 618, 800, -95, 62), (100, 568, 848, -122, 92),
    (140, 538, 872, -134, 100), (168, 532, 876, -136, 62), (210, 532, 876, -138, 12),
    (260, 540, 868, -132, -12), (305, 556, 852, -122, -30), (345, 590, 820, -104, -40),
    (375, 640, 775, -80, -48)], power=2.2)
for lx, ly, dx, w in ((585, 185, -12, 26), (628, 178, -8, 28), (668, 170, -4, 30),
                      (712, 158, 8, 24), (752, 176, 6, 30), (795, 172, 10, 28), (836, 188, 12, 24)):
    tube('lock', 'hair', [(lx - dx * 2, 82, 55, w, 22), (lx, 128, 100, w, 24), (lx + dx, ly - 12, 106, w * .6, 14),
                          (lx + dx * 1.6, ly + 6, 100, 5, 5)], 12)
for side in (-1, 1):
    tube('sideburn', 'hair', [(712 + side * 148, 150, 30, 30, 48), (712 + side * 156, 230, 12, 20, 34),
                              (712 + side * 148, 285, 22, 8, 10)], 12)

# ---- tunic, belt ----------------------------------------------------------
upright('tunic', 'tunic', [
    (448, 645, 780, -70, 45), (466, 590, 838, -90, 62), (500, 520, 904, -98, 76),
    (545, 505, 915, -100, 88), (600, 525, 895, -98, 92), (660, 537, 882, -95, 95),
    (735, 527, 889, -98, 102), (800, 512, 902, -108, 108), (880, 506, 908, -118, 114),
    (950, 508, 906, -122, 114), (984, 508, 906, -120, 110)], power=2.35)
loft('belt', 'belt', [(P(706, py, 2), X, rx, Y, 106) for py, rx in ((716, 182), (726, 190), (764, 190), (774, 182))],
     48, 2.35)
for py in (716,):
    pass
ball('buckle', 'buckle', 702, 757, 104, 52, 36, 16)

# ---- arms, hands ----------------------------------------------------------
for side, shoulder, sleeve, elbow, wrist, handY in (
        (-1, (560, 532), (466, 548), (320, 558), (170, 538), 535),
        (1, (864, 532), (958, 548), (1090, 558), (1225, 535), 532)):
    s = side
    tube('sleeve', 'tunic', [(shoulder[0] - s * 30, shoulder[1] - 6, -10, 82, 74), (shoulder[0] + s * 40, 534, -8, 82, 64),
                             (sleeve[0], sleeve[1] - 3, -8, 74, 58)], 28)
    tube('arm', 'skin', [(sleeve[0] - s * 60, 545, -8, 50, 48), (sleeve[0] + s * 30, 553, -8, 46, 44),
                         (elbow[0], elbow[1], -10, 45, 42), ((elbow[0] + wrist[0]) / 2, 550, -6, 40, 37),
                         (wrist[0], wrist[1], 0, 27, 24)])
    wx = wrist[0]
    tube('palm', 'skin', [(wx - s * 10, handY + 3, 0, 27, 22), (wx + s * 35, handY, 4, 38, 20),
                          (wx + s * 72, handY - 2, 6, 34, 15)])
    tube('thumb', 'skin', [(wx + s * 10, handY, 6, 17, 15), (wx + s * 35, handY - 38, 12, 14, 13),
                           (wx + s * 62, handY - 62, 16, 9, 9)], 12)
    for i, (dy, length, dep) in enumerate(((-22, 150, 18), (-2, 166, 6), (17, 150, -6), (33, 120, -16))):
        tube('finger', 'skin', [(wx + s * 60, handY + dy * .7, dep * .5, 12, 11),
                                (wx + s * (60 + (length - 60) * .55), handY + dy, dep, 10.5, 10),
                                (wx + s * length, handY + dy * 1.15, dep, 7.5, 7.5)], 10)

# ---- legs, sandals --------------------------------------------------------
for s, hip, knee, ankle, foot in ((-1, 622, 590, 566, 548), (1, 800, 824, 846, 872)):
    tube('leg', 'skin', [(hip, 920, -10, 74, 72), (hip - (hip - knee) * .4, 1000, -8, 70, 64),
                         (knee, 1070, -6, 55, 52), (knee + s * 6, 1120, -14, 58, 57),
                         ((knee + ankle) / 2 + s * 4, 1175, -12, 47, 45), (ankle, 1232, -12, 38, 36),
                         (ankle - s * 1, 1280, -8, 41, 40)])
    tube('ankle strap', 'strap', [(ankle, 1172 + 2, -12, 49, 50), (ankle, 1212, -12, 47, 48)], 28)
    # foot and sole point towards the viewer and slightly outwards
    loft('foot', 'foot', [(P((ankle + foot) / 2 + dx, py, d), X, rx * 1.12, Z, rz) for dx, py, d, rx, rz in (
        (-s * 12, 1290, -55, 38, 38), (-s * 6, 1288, 0, 52, 46), (s * 6, 1312, 60, 66, 34),
        (s * 14, 1326, 112, 68, 25), (s * 18, 1332, 136, 50, 17))], 24)
    for i in range(5):
        big = i == 0
        tx = foot + s * 6 - s * (2 - i) * 24
        ball('toe', 'foot', tx, 1334 + (0 if big else 3), 142 - i * 7, 17 if big else 12.5, 17 if big else 13, 27)
    loft('sole', 'sandal', [(P((ankle + foot) / 2 + dx, py, d), X, rx * 1.12, Z, rz) for dx, py, d, rx, rz in (
        (-s * 14, 1340, -70, 40, 14), (-s * 8, 1342, -40, 60, 18), (s * 6, 1350, 50, 80, 18),
        (s * 16, 1356, 130, 84, 18), (s * 18, 1358, 168, 55, 13))], 28, 2.6)
    cx = (ankle + foot) / 2
    for dy, d, w, h in ((1268, 22, 58, 16), (1302, 82, 72, 13)):
        tube('strap', 'strap', [(cx - w - 8, dy + 42, d, 11, 13), (cx - w * .75, dy + 8, d, h, 16),
                                (cx, dy - 12, d + 10, h, 18), (cx + w * .75, dy + 8, d, h, 16),
                                (cx + w + 8, dy + 42, d, 11, 13)], 10)
    tube('heel strap', 'strap', [(ankle, 1215, 30, 12, 12), (ankle + s * 2, 1260, 38, 13, 13),
                                 (cx, 1285, 48, 14, 14)], 10)


# ---- one mesh -------------------------------------------------------------
def make_object(name, bm):
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    ob = bpy.data.objects.new(name, me)
    bpy.context.collection.objects.link(ob)
    return ob


bpy.ops.wm.read_factory_settings(use_empty=True)
trees = []
joined = bmesh.new()
for name, group, bm in parts:
    trees.append((group, BVHTree.FromBMesh(bm)))
    tmp = bpy.data.meshes.new('tmp')
    bm.to_mesh(tmp)
    joined.from_mesh(tmp)
    bpy.data.meshes.remove(tmp)
figure = make_object('Figurine', joined)
bpy.context.view_layer.objects.active = figure
figure.select_set(True)


def modifier(kind, **settings):
    m = figure.modifiers.new(kind, kind)
    for k, v in settings.items():
        setattr(m, k, v)
    bpy.ops.object.modifier_apply(modifier=m.name)


modifier('REMESH', mode='VOXEL', voxel_size=0.0045)
modifier('SMOOTH', factor=0.6, iterations=4)
me = figure.data
me.calc_loop_triangles()
modifier('DECIMATE', ratio=16000 / len(figure.data.loop_triangles))
modifier('TRIANGULATE')
me = figure.data
for p in me.polygons:
    p.use_smooth = True

bpy.ops.object.mode_set(mode='EDIT')
bpy.ops.mesh.select_all(action='SELECT')
bpy.ops.uv.smart_project(angle_limit=math.radians(66), island_margin=0.004)
bpy.ops.object.mode_set(mode='OBJECT')

# ---- texture --------------------------------------------------------------
picture = bpy.data.images.load(SOURCE)
w, h = picture.size
full = np.array(picture.pixels[:], np.float32).reshape(h, w, 4)[::-1]
bpy.data.images.remove(picture)  # or pack_all() puts the game's picture into figurine.blend
def enlarge(a, n):
    """Bilinear enlargement by n, pixel centres aligned."""
    for axis in (0, 1):
        x = np.clip((np.arange(a.shape[axis] * n) + 0.5) / n - 0.5, 0, a.shape[axis] - 1)
        i = np.minimum(x.astype(int), a.shape[axis] - 2)
        f = (x - i).astype(np.float32).reshape([-1 if k == axis else 1 for k in range(a.ndim)])
        a = np.take(a, i, axis) * (1 - f) + np.take(a, i + 1, axis) * f
    return a


crop = enlarge(full[80:560, 170:640], 3)
H, W = crop.shape[:2]
crop, covered = crop[..., :3], crop[..., 3] > 0.95  # pixels of the figurine, not of the menu
gy, gx = np.mgrid[0:H, 0:W]


def polygon(points):
    inside = np.zeros((H, W), bool)
    for (x1, y1), (x2, y2) in zip(points, points[1:] + points[:1]):
        if y1 != y2:
            inside ^= ((y1 > gy) != (y2 > gy)) & (gx < (x2 - x1) * (gy - y1) / (y2 - y1) + x1)
    return inside


def box(x1, y1, x2, y2):
    return polygon([(x1, y1), (x2, y1), (x2, y2), (x1, y2)])


def fill(mask):
    """Spreads the masked pixels over the whole picture (pull-push)."""
    mask = mask & covered
    levels = [(crop * mask[..., None], mask.astype(np.float32))]
    while min(levels[-1][1].shape) > 1:
        c, a = levels[-1]
        ph, pw = a.shape[0] + a.shape[0] % 2, a.shape[1] + a.shape[1] % 2
        c = np.pad(c, ((0, ph - a.shape[0]), (0, pw - a.shape[1]), (0, 0)))
        a = np.pad(a, ((0, ph - a.shape[0]), (0, pw - a.shape[1])))
        c = c.reshape(ph // 2, 2, pw // 2, 2, 3).sum((1, 3))
        a = a.reshape(ph // 2, 2, pw // 2, 2).sum((1, 3))
        n = np.maximum(a, 1)
        levels.append((c / n[..., None], np.minimum(a, 1)))
    out = levels[-1][0] / np.maximum(levels[-1][1], 1e-6)[..., None]
    for c, a in reversed(levels[:-1]):
        up = enlarge(out, 2)[:a.shape[0], :a.shape[1]]
        own = c / np.maximum(a, 1e-6)[..., None]
        out = np.where(a[..., None] > 0, own, up)
    return out


# regions of the picture that hold clean pixels of each material
face = polygon([(578, 175), (640, 160), (712, 150), (800, 165), (842, 190), (838, 300), (810, 380),
                (760, 430), (712, 442), (660, 428), (610, 380), (582, 300)])
ears = box(540, 262, 575, 325) | box(845, 262, 868, 325)
arms = (polygon([(40, 522), (150, 478), (225, 500), (330, 520), (448, 515), (448, 598), (330, 600), (200, 575), (40, 540)])
        | polygon([(1380, 522), (1270, 476), (1195, 500), (1090, 520), (975, 515), (975, 598), (1090, 600), (1215, 575), (1380, 540)]))
legs = polygon([(545, 985), (688, 985), (668, 1070), (640, 1110), (610, 1165), (532, 1165), (552, 1070)]) | \
       polygon([(735, 990), (880, 990), (873, 1070), (880, 1160), (808, 1165), (780, 1110), (752, 1070)])
neckskin = polygon([(640, 448), (790, 448), (778, 490), (745, 505), (712, 509), (675, 505), (648, 490)])
tunic = polygon([(478, 485), (600, 452), (650, 515), (775, 515), (818, 452), (948, 485), (945, 600), (885, 615),
                 (888, 700), (880, 790), (903, 895), (905, 958), (712, 980), (515, 962), (515, 895),
                 (538, 780), (535, 700), (530, 620), (478, 605)])
beltbox = polygon([(522, 704), (648, 736), (706, 736), (760, 736), (886, 696), (884, 742), (755, 778), (660, 778), (524, 750)])
buckle = ((gx - 702) / 50.0) ** 2 + ((gy - 757) / 34.0) ** 2 < 1
hair = (polygon([(540, 100), (600, 66), (700, 50), (740, 52), (820, 70), (866, 130), (868, 180), (842, 185),
                 (800, 150), (760, 168), (712, 140), (660, 165), (600, 175), (575, 215), (540, 215)]))
feet = box(478, 1290, 568, 1345) | box(845, 1290, 930, 1345)
straps = box(522, 1170, 615, 1212) | box(798, 1170, 888, 1212) | box(508, 1240, 580, 1262) | box(838, 1240, 905, 1262)
sandal = polygon([(440, 1345), (480, 1335), (600, 1345), (590, 1375), (450, 1375)]) | \
         polygon([(785, 1345), (900, 1335), (968, 1345), (955, 1375), (795, 1372)])

head_front = fill(face | ears)
hair_layer = fill(hair)
skin_head = fill(neckskin | box(600, 300, 660, 350) | box(770, 300, 820, 350))
skin_layer = fill(arms | legs | neckskin)
tunic_layer = fill(tunic & ~beltbox & ~buckle)
belt_layer = fill(beltbox & ~buckle & box(0, 0, W, 752))
buckle_layer = fill(buckle)
foot_layer = fill(feet | sandal | straps)
toes_layer = fill(feet)
strap_layer = fill(straps)
sandal_layer = fill(sandal)
GROUPS = ['head', 'hair', 'skin', 'tunic', 'belt', 'buckle', 'foot', 'sandal', 'strap']


def sample(layer, px, py):
    x = np.clip(px - 0.5, 0, W - 1.001)
    y = np.clip(py - 0.5, 0, H - 1.001)
    x0, y0 = x.astype(int), y.astype(int)
    fx, fy = (x - x0)[:, None], (y - y0)[:, None]
    return ((layer[y0, x0] * (1 - fx) + layer[y0, x0 + 1] * fx) * (1 - fy) +
            (layer[y0 + 1, x0] * (1 - fx) + layer[y0 + 1, x0 + 1] * fx) * fy)


# which part each triangle belongs to
owner = np.zeros(len(me.polygons), int)
for f in me.polygons:
    best = (1e9, 'skin')
    for group, tree in trees:
        d = tree.find_nearest(f.center)[3]
        # a hit on a thin outer layer wins over the body below it
        if d is not None and d - (0.002 if group in ('hair', 'belt', 'buckle', 'strap') else 0) < best[0]:
            best = (d - (0.002 if group in ('hair', 'belt', 'buckle', 'strap') else 0), group)
    owner[f.index] = GROUPS.index(best[1])

uv = me.uv_layers.active.data
T = TEXTURE_SIZE
position = np.zeros((T, T, 3), np.float32)
normal = np.zeros((T, T, 3), np.float32)
part = np.full((T, T), -1)
vertex_normals = [v.normal.copy() for v in me.vertices]
for f in me.polygons:
    li = f.loop_indices
    t = np.array([uv[i].uv for i in li]) * T - 0.5
    co = np.array([me.vertices[v].co for v in f.vertices])
    no = np.array([vertex_normals[v] for v in f.vertices])
    lo = np.maximum(np.floor(t.min(0)).astype(int) - 1, 0)
    hi = np.minimum(np.ceil(t.max(0)).astype(int) + 1, T - 1)
    m = np.array([t[1] - t[0], t[2] - t[0]]).T
    if abs(np.linalg.det(m)) < 1e-9:
        continue
    xs, ys = np.meshgrid(np.arange(lo[0], hi[0] + 1), np.arange(lo[1], hi[1] + 1))
    q = np.stack([xs.ravel(), ys.ravel()], 1) - t[0]
    b = q @ np.linalg.inv(m).T
    bary = np.column_stack([1 - b.sum(1), b])
    inside = (bary >= -0.02).all(1)
    ix, iy, bary = xs.ravel()[inside], ys.ravel()[inside], bary[inside]
    position[iy, ix] = bary @ co
    normal[iy, ix] = bary @ no
    part[iy, ix] = owner[f.index]

used = part >= 0
pos, nor, pid = position[used], normal[used], part[used]
nor /= np.maximum(np.linalg.norm(nor, axis=1), 1e-6)[:, None]
px = pos[:, 0] * UNIT + CENTER
py = FLOOR - pos[:, 2] * UNIT
front = -nor[:, 1]  # 1 = looks at the viewer
color = np.zeros((len(pid), 3), np.float32)


def smooth(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def noise(p, scale):
    """Value noise in space, so that the painted back has no seams."""
    q = p * scale
    i = np.floor(q).astype(np.int64)
    f = q - i
    f = f * f * (3 - 2 * f)
    total = 0
    for corner in range(8):
        o = np.array([corner & 1, corner >> 1 & 1, corner >> 2 & 1])
        k = i + o
        n = np.sin(k[:, 0] * 127.1 + k[:, 1] * 311.7 + k[:, 2] * 74.7) * 43758.5453
        weight = np.prod(np.where(o, f, 1 - f), axis=1)
        total = total + (n - np.floor(n)) * weight
    return total


# sides and back take their pixels from further inside the silhouette
inward = np.stack([-nor[:, 0], nor[:, 2]], 1) * (1 - smooth(0.15, 0.7, front))[:, None] * 22
qx, qy = px + inward[:, 0], py + inward[:, 1]
# on the sides let the depth move the sample, else each row repeats one pixel
depth = np.abs(pos[:, 1]) * UNIT
side = smooth(0.35, 0.9, np.abs(nor[:, 0])) * (1 - smooth(0.15, 0.6, front)) * (pid != GROUPS.index('head'))
qx -= np.sign(nor[:, 0]) * side * depth * 0.35
layers = {'skin': skin_layer, 'tunic': tunic_layer, 'belt': belt_layer, 'buckle': buckle_layer,
          'foot': toes_layer, 'sandal': sandal_layer, 'strap': strap_layer}
for name, layer in layers.items():
    m = pid == GROUPS.index(name)
    color[m] = sample(layer, qx[m], qy[m])
# toes and soles were photographed below their place on the foot
m = pid == GROUPS.index('foot')
color[m] = sample(toes_layer, qx[m], np.maximum(qy[m], 1292))
m = pid == GROUPS.index('sandal')
color[m] = sample(sandal_layer, qx[m], 1352 + (qy[m] % 16))

back_shade = 1 - 0.22 * smooth(0.1, -0.8, front)
m = pid == GROUPS.index('head')
skin_back = sample(skin_head, 620 + ((px[m] - pos[m, 1] * UNIT) % 30), 310 + (py[m] % 30))
weight = smooth(0.05, 0.45, front[m])[:, None]
color[m] = sample(head_front, qx[m], qy[m]) * weight + skin_back * (1 - weight)

# hair: original strands in front, painted strands everywhere else
m = pid == GROUPS.index('hair')
p = pos[m]
angle = np.arctan2(p[:, 0], p[:, 1] - 0.0)
strands = noise(np.stack([np.sin(angle) * 40, np.cos(angle) * 40, p[:, 2] * 12], 1), 1.0)
fine = noise(p, 260.0)
painted = np.array([0.33, 0.185, 0.07]) * (0.62 + 0.7 * strands + 0.22 * fine)[:, None]
weight = (smooth(0.35, 0.8, front[m]) * smooth(225, 150, py[m]))[:, None]
color[m] = sample(hair_layer, px[m], py[m]) * weight + painted * (1 - weight)

def bleach(c):
    """The menu's yellow light taken off the cloth: light, greyish colours become white, their shading kept.
    The dark meander, the brown piping and skin are left as they are."""
    r, g, b = c[:, 0], c[:, 1], c[:, 2]
    red = np.maximum(r, 1e-3)
    cloth = smooth(0.30, 0.52, (r + g) / 2) * smooth(0.84, 0.93, g / red) * smooth(0.46, 0.64, b / red)
    value = np.clip((r + g) / 2 * TUNIC_BRIGHTNESS, 0, 0.98)
    white = value[:, None] * np.array([1.0, 0.995, 0.975])
    return c + (white - c) * cloth[:, None]


m = pid == GROUPS.index('tunic')
color[m] = bleach(color[m])

# the neckline comes straight from the picture; no material layer holds it
m = (pid == GROUPS.index('tunic')) | (pid == GROUPS.index('skin'))
weight = (smooth(0.2, 0.55, front[m]) * smooth(90, 70, np.abs(px[m] - 712)) *
          smooth(440, 455, py[m]) * smooth(540, 520, py[m]))[:, None]
color[m] = bleach(sample(crop, px[m], py[m])) * weight + color[m] * (1 - weight)

mottle = 0.93 + 0.14 * noise(pos, 90.0)
blend = smooth(0.35, -0.2, front) * (pid != GROUPS.index('hair'))
color *= (1 + (mottle - 1) * blend)[:, None]
color *= back_shade[:, None]

tex = np.zeros((T, T, 3), np.float32)
tex[used] = np.clip(color, 0, 1)
# bleed the islands into the gaps to hide the seams
done = used.copy()
for _ in range(12):
    total = np.zeros_like(tex)
    count = np.zeros((T, T), np.float32)
    for dy, dx in ((1, 0), (-1, 0), (0, 1), (0, -1)):
        d = np.roll(done, (dy, dx), (0, 1))
        total += np.roll(tex, (dy, dx), (0, 1)) * d[..., None]
        count += d
    new = ~done & (count > 0)
    tex[new] = total[new] / count[new][:, None]
    done |= new

image = bpy.data.images.new('figurine', T, T, alpha=True)
image.pixels = np.dstack([tex, np.ones((T, T), np.float32)]).ravel()
image.filepath_raw = os.path.join(HERE, 'figurine.png')
image.file_format = 'PNG'
image.save()

material = bpy.data.materials.new('Figurine')
material.use_nodes = True
nodes = material.node_tree.nodes
nodes.clear()
texture = nodes.new('ShaderNodeTexImage')
texture.image = image
background = nodes.new('ShaderNodeBackground')  # unlit: the light is in the texture
output = nodes.new('ShaderNodeOutputMaterial')
material.node_tree.links.new(texture.outputs['Color'], background.inputs['Color'])
material.node_tree.links.new(background.outputs['Background'], output.inputs['Surface'])
me.materials.clear()
me.materials.append(material)

# ---- skeleton -------------------------------------------------------------
arm_data = bpy.data.armatures.new('Skeleton')
skeleton = bpy.data.objects.new('Skeleton', arm_data)
bpy.context.collection.objects.link(skeleton)
bpy.context.view_layer.objects.active = skeleton
bpy.ops.object.mode_set(mode='EDIT')


def bone(name, head, tail, parent=None):
    b = arm_data.edit_bones.new(name)
    b.head, b.tail = P(*head), P(*tail)
    if parent:
        b.parent = arm_data.edit_bones[parent]


bone('hips', (712, 880), (712, 750))
bone('spine', (712, 750), (712, 580), 'hips')
bone('chest', (712, 580), (712, 450), 'spine')
bone('head', (712, 420), (712, 80), 'chest')
for suffix, s in (('.R', -1), ('.L', 1)):  # the figure's own right and left
    bone('upper_arm' + suffix, (712 + s * 150, 535), (712 + s * 345, 556), 'chest')
    bone('forearm' + suffix, (712 + s * 345, 556), (712 + s * 530, 537), 'upper_arm' + suffix)
    bone('hand' + suffix, (712 + s * 530, 537), (712 + s * 670, 532), 'forearm' + suffix)
    bone('thigh' + suffix, (712 + s * 90, 880), (712 + s * 115, 1085), 'hips')
    bone('shin' + suffix, (712 + s * 115, 1085), (712 + s * 140, 1250), 'thigh' + suffix)
    bone('foot' + suffix, (712 + s * 140, 1250), (712 + s * 160, 1340, 120), 'shin' + suffix)
bpy.ops.object.mode_set(mode='OBJECT')
bpy.ops.object.select_all(action='DESELECT')
figure.select_set(True)
skeleton.select_set(True)
bpy.context.view_layer.objects.active = skeleton
bpy.ops.object.parent_set(type='ARMATURE_AUTO')
loose = sum(1 for v in me.vertices if not v.groups)
print('RESULT triangles', len(me.polygons), 'vertices', len(me.vertices), 'unweighted', loose)

# ---- export ---------------------------------------------------------------
bpy.ops.file.pack_all()
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(HERE, 'figurine.blend'))
bpy.ops.export_scene.gltf(filepath=os.path.join(HERE, 'figurine.glb'), export_format='GLB')
bpy.ops.wm.obj_export(filepath=os.path.join(HERE, 'figurine.obj'), export_selected_objects=False)

# ---- previews -------------------------------------------------------------
scene = bpy.context.scene
scene.render.engine = 'CYCLES'
scene.cycles.device = 'CPU'
scene.cycles.samples = 8
scene.view_settings.view_transform = 'Standard'
scene.render.film_transparent = False
scene.world = bpy.data.worlds.new('w')
scene.world.use_nodes = True
scene.world.node_tree.nodes['Background'].inputs['Color'].default_value = (0.05, 0.07, 0.03, 1)
camera = bpy.data.objects.new('camera', bpy.data.cameras.new('camera'))
camera.data.type = 'ORTHO'
camera.data.ortho_scale = 1.45
scene.collection.objects.link(camera)
scene.camera = camera
scene.render.resolution_x = scene.render.resolution_y = 800


def render(filename, degrees):
    a = math.radians(degrees)
    camera.location = (math.sin(a) * 4, -math.cos(a) * 4, 0.67)
    camera.rotation_euler = (math.pi / 2, 0, a)
    scene.render.filepath = os.path.join(HERE, filename)
    bpy.ops.render.render(write_still=True)


for filename, degrees in (('view-front.png', 0), ('view-turned.png', -25), ('view-quarter.png', 40),
                          ('view-side.png', 90), ('view-back.png', 180)):
    render(filename, degrees)

# a pose to check the skinning
for name, angle in (('upper_arm.R', 60), ('upper_arm.L', -45), ('forearm.L', -60)):
    b = skeleton.pose.bones[name]
    rest = b.bone.matrix_local.to_3x3()
    from mathutils import Matrix
    local = rest.inverted() @ Matrix.Rotation(math.radians(angle), 3, 'Y') @ rest
    b.rotation_mode = 'QUATERNION'
    b.rotation_quaternion = local.to_quaternion()
render('view-posed.png', 0)
