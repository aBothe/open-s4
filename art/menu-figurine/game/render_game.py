"""Renders a rigged humanoid model as a walking settler in the game's isometric view.

Run: blender -b --factory-startup --python-exit-code 1 --python render_game.py -- [options]
  --model FILE    .blend, .glb, .gltf or .fbx with an armature and its meshes (default ../model/figurine.blend)
  --config FILE   JSON that overrides parts of DEFAULTS: bone names, facing, walk, light (--print-config shows them)
  --out DIR       where to write (default render/, or render-x<N>/ with --scale N)
  --scale N       pixels per game pixel (1 = the size of the game's sprites)
  --directions    which of the six walking directions: 0 E, 1 SE, 2 SW, 3 W, 4 NW, 5 NE
  --race N        whose carrier gives the size and the comparison: 0 Romans, 1, 2, ...
Writes:
  d<direction>f<frame>.png  13 frames per direction on the canvas of sprites.py (64 x 72, hot spot 32, 60)
  sheet.png                 a row per direction
  compare.png               per direction the game's frames above the rendered ones
  walk.png                  the directions walking side by side (animated PNG)
"""
import argparse
import copy
import json
import math
import os
import struct
import sys
import zlib

import bpy
import numpy as np
from mathutils import Matrix, Vector

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.dont_write_bytecode = True
from sprites import CANVAS, HOT, Settlers  # noqa: E402

# The map draws a row half a cell width high, rows shifted by half a cell. With equal distances between neighbouring
# cells on the ground this is an orthographic camera at asin(1/sqrt(3)) = 35.26 degrees.
ELEVATION = math.asin(1 / math.sqrt(3))
FRAMES = 13              # frames of the carrier's walk; all of them are the loop
WALK_JOB = 1             # the carrier's walk without goods
SHADOW_ALPHA = 90 / 255
SHEET_BACKGROUND = (110, 130, 80)
# the carrier's mean highest and lowest opaque row against the hot spot, used when the game cannot be read
CARRIER_EXTENT = (-40.5, 5.5)

DEFAULTS = {
    # where the model looks in its rest pose: "-Y", "+Y", "+X" or "-X"
    'facing': '-Y',
    # the model's bone names; null or a missing bone is left unmoved (the thighs are needed)
    'bones': {
        'spine': 'spine', 'head': 'head',
        'thigh.R': 'thigh.R', 'shin.R': 'shin.R', 'foot.R': 'foot.R',
        'upper_arm.R': 'upper_arm.R', 'forearm.R': 'forearm.R', 'hand.R': 'hand.R',
        'thigh.L': 'thigh.L', 'shin.L': 'shin.L', 'foot.L': 'foot.L',
        'upper_arm.L': 'upper_arm.L', 'forearm.L': 'forearm.L', 'hand.L': 'hand.L',
    },
    # how tall the figure is against the carrier's picture, measured from the feet
    'height': 1.08,
    # angles in degrees. Like the carrier's walk: in stand_frames both legs are straight under the body, in
    # stride_frames they are furthest apart, the right leg in front in the first, the left one in the second
    'walk': {'stand_frames': [0, 7], 'stride_frames': [4, 10], 'thigh': 34, 'knee': 8, 'knee_lift': 55, 'foot_level': 0.6, 'arm': 38,
             'arm_from_body': 18, 'elbow': 22, 'elbow_lift': 28, 'lean': 5, 'head': -3},
    # light: direction towards the light (east, north, up); shadow: ground offset per unit of height (east, north)
    'light': {'direction': [-0.45, -0.35, 0.82], 'ambient': 0.5, 'sun': 0.65, 'shadow': [0.45, 0.15]},
    'frames_per_second': 14,  # of walk.png only; assumed, not taken from the game
}
FACINGS = {'-Y': 0, '+X': 90, '+Y': 180, '-X': -90}  # degrees about Z from -Y


def arguments():
    parser = argparse.ArgumentParser(prog='render_game.py')
    parser.add_argument('--model', default=os.path.join(HERE, '..', 'model', 'figurine.blend'))
    parser.add_argument('--config')
    parser.add_argument('--print-config', action='store_true')
    parser.add_argument('--out')
    parser.add_argument('--scale', type=int, default=1)
    parser.add_argument('--directions', default='0,1,2,3,4,5')
    parser.add_argument('--race', type=int, default=0)
    return parser.parse_args(sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else [])


def configuration(path):
    config = copy.deepcopy(DEFAULTS)
    if path:
        with open(path, encoding='utf-8') as f:
            for key, value in json.load(f).items():
                if key not in config:
                    raise SystemExit('unknown setting in %s: %s' % (path, key))
                if isinstance(config[key], dict):
                    unknown = set(value) - set(config[key])
                    if unknown:
                        raise SystemExit('unknown %s settings in %s: %s' % (key, path, ', '.join(sorted(unknown))))
                    config[key].update(value)
                else:
                    config[key] = value
    return config


# ---- the model --------------------------------------------------------------
def load_model(path):
    """The armature and the meshes it moves."""
    path = os.path.abspath(path)
    kind = os.path.splitext(path)[1].lower()
    if not os.path.isfile(path):
        raise SystemExit('no model at ' + path)
    if kind == '.blend':
        bpy.ops.wm.open_mainfile(filepath=path)
    else:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        if kind in ('.glb', '.gltf'):
            bpy.ops.import_scene.gltf(filepath=path)
        elif kind == '.fbx':
            bpy.ops.import_scene.fbx(filepath=path)
        else:
            raise SystemExit('cannot read %s files' % kind)
    armatures = [o for o in bpy.data.objects if o.type == 'ARMATURE']
    if len(armatures) != 1:
        raise SystemExit('the model needs exactly one armature, found %d' % len(armatures))
    skeleton = armatures[0]
    meshes = [o for o in bpy.data.objects if o.type == 'MESH' and
              (o.parent == skeleton or any(m.type == 'ARMATURE' and m.object == skeleton for m in o.modifiers))]
    if not meshes:
        raise SystemExit('the armature moves no mesh')
    for ob in list(bpy.data.objects):
        if ob != skeleton and ob not in meshes and ob != skeleton.parent:
            bpy.data.objects.remove(ob)
    skeleton.animation_data_clear()
    for bone in skeleton.pose.bones:
        bone.matrix_basis.identity()
    return skeleton, meshes


class Walker:
    """The walk on one model: poses it, turns it and stands it on the ground."""

    def __init__(self, skeleton, meshes, config):
        self.skeleton, self.meshes, self.walk = skeleton, meshes, config['walk']
        self.bones = {role: name for role, name in config['bones'].items() if name and name in skeleton.pose.bones}
        if 'thigh.R' not in self.bones or 'thigh.L' not in self.bones:
            raise SystemExit('no thigh bones; name them in --config "bones". The model has: ' +
                             ', '.join(b.name for b in skeleton.pose.bones))
        missing = sorted(set(config['bones']) - set(self.bones))
        if missing:
            print('RESULT bones not found, left unmoved:', ', '.join(missing))
        if config['facing'] not in FACINGS:
            raise SystemExit('facing must be one of ' + ', '.join(FACINGS))
        self.facing = Matrix.Rotation(math.radians(FACINGS[config['facing']]), 3, 'Z')
        self.base = skeleton.matrix_world.copy()
        self.to_world = self.base.to_quaternion().to_matrix()
        rest = self.vertices()
        low, high = rest.min(0), rest.max(0)
        self.centre = Vector(((low[0] + high[0]) / 2, (low[1] + high[1]) / 2, 0))
        self.size = float(max(high - low))
        # from each arm's rest direction (T-pose, A-pose, ...) to hanging beside the body
        self.hang = {}
        for suffix, side in (('.R', -1), ('.L', 1)):
            upper = self.bones.get('upper_arm' + suffix)
            if not upper:
                continue
            bone = skeleton.data.bones[upper]
            elbow = self.bones.get('forearm' + suffix)
            end = skeleton.data.bones[elbow].head_local if elbow else bone.tail_local
            # in the figure's own frame (facing -Y)
            direction = self.facing.inverted() @ self.to_world @ (end - bone.head_local).normalized()
            angle = math.radians(self.walk['arm_from_body'])
            target = Vector((side * math.sin(angle), 0, -math.cos(angle)))
            self.hang[suffix] = direction.rotation_difference(target).to_matrix()

    def rotations(self, frame):
        """Rotations in the figure's frame (facing -Y) per role; each is relative to its already turned parent."""
        w = self.walk
        # the phase of the right leg, 0 = furthest in front: a quarter turn from each key frame to the next
        stand, stride = w['stand_frames'], w['stride_frames']
        keys = [stand[0], stride[0], stand[1], stride[1], stand[0] + FRAMES]
        since = (frame - keys[0]) % FRAMES
        quarter = next(i for i in range(4) if since < keys[i + 1] - keys[0])
        start, end = keys[quarter] - keys[0], keys[quarter + 1] - keys[0]
        phase = math.pi / 2 * (quarter - 1 + (since - start) / (end - start))
        swing, speed = math.cos(phase), -math.sin(phase)  # of the right leg

        def rx(degrees):
            return Matrix.Rotation(math.radians(degrees), 3, 'X')

        pose = {'spine': rx(w['lean']), 'head': rx(w['head'])}
        for suffix, side in (('.R', 1), ('.L', -1)):
            thigh = w['thigh'] * swing * side                            # forwards
            # bends while the leg comes forward, but is straight where it passes the other one
            lift = abs(math.sin(2 * phase)) if speed * side > 1e-6 else 0.0
            knee = w['knee'] + w['knee_lift'] * lift
            pose['thigh' + suffix] = rx(-thigh)
            pose['shin' + suffix] = rx(knee)
            pose['foot' + suffix] = rx(w['foot_level'] * (thigh - knee))
            if suffix in self.hang:
                arm = -swing * side                                      # against the leg of its side
                down = self.hang[suffix]
                pose['upper_arm' + suffix] = rx(-w['arm'] * arm) @ down
                pose['forearm' + suffix] = (down.inverted() @ rx(-w['elbow'] - w['elbow_lift'] * max(0.0, arm)) @ down)
        return pose

    def pose(self, direction, frame):
        """Poses the figure and returns its vertices, standing on the ground under the hot spot."""
        for role, rotation in self.rotations(frame).items():
            if role not in self.bones:
                continue
            bone = self.skeleton.pose.bones[self.bones[role]]
            world = self.facing @ rotation @ self.facing.inverted()
            rest = bone.bone.matrix_local.to_3x3()
            local = rest.inverted() @ self.to_world.inverted() @ world @ self.to_world @ rest
            bone.rotation_mode = 'QUATERNION'
            bone.rotation_quaternion = local.to_quaternion()
        # direction 0 walks to the right of the screen, each next one 60 degrees further towards the viewer
        turn = (Matrix.Rotation(math.radians(90 - 60 * direction), 4, 'Z') @ self.facing.inverted().to_4x4() @
                Matrix.Translation(-self.centre))
        self.skeleton.matrix_world = turn @ self.base
        vertices = self.vertices()
        ground = float(vertices[:, 2].min())
        self.skeleton.matrix_world = Matrix.Translation((0, 0, -ground)) @ turn @ self.base
        bpy.context.view_layer.update()
        vertices[:, 2] -= ground
        return vertices

    def vertices(self):
        """World positions of the posed meshes, one after the other."""
        bpy.context.view_layer.update()
        graph = bpy.context.evaluated_depsgraph_get()
        parts = []
        for ob in self.meshes:
            evaluated = ob.evaluated_get(graph)
            mesh = evaluated.to_mesh()
            co = np.empty(len(mesh.vertices) * 3, np.float32)
            mesh.vertices.foreach_get('co', co)
            evaluated.to_mesh_clear()
            matrix = np.array(evaluated.matrix_world)
            parts.append(co.reshape(-1, 3) @ matrix[:3, :3].T + matrix[:3, 3])
        return np.concatenate(parts)


# ---- scene ------------------------------------------------------------------
def shade_materials(meshes, light):
    """Every material becomes its texture (or plain colour) lit by one fixed light, without noise from the renderer."""
    towards = Vector(light['direction']).normalized()
    for material in {slot.material for ob in meshes for slot in ob.material_slots if slot.material}:
        colour = tuple(material.diffuse_color)
        image = None
        if material.use_nodes:
            for node in material.node_tree.nodes:
                if node.type == 'TEX_IMAGE' and node.image and image is None:
                    image = node.image
                if node.type == 'BSDF_PRINCIPLED':
                    colour = tuple(node.inputs['Base Color'].default_value)
        material.use_nodes = True
        nodes, links = material.node_tree.nodes, material.node_tree.links
        nodes.clear()
        geometry = nodes.new('ShaderNodeNewGeometry')
        dot = nodes.new('ShaderNodeVectorMath')
        dot.operation = 'DOT_PRODUCT'
        dot.inputs[1].default_value = towards
        clamp = nodes.new('ShaderNodeClamp')
        strength = nodes.new('ShaderNodeMath')
        strength.operation = 'MULTIPLY_ADD'
        strength.inputs[1].default_value = light['sun']
        strength.inputs[2].default_value = light['ambient']
        emission = nodes.new('ShaderNodeEmission')
        emission.inputs['Color'].default_value = colour
        output = nodes.new('ShaderNodeOutputMaterial')
        links.new(geometry.outputs['Normal'], dot.inputs[0])
        links.new(dot.outputs['Value'], clamp.inputs['Value'])
        links.new(clamp.outputs['Result'], strength.inputs[0])
        links.new(strength.outputs['Value'], emission.inputs['Strength'])
        if image:
            texture = nodes.new('ShaderNodeTexImage')
            texture.image = image
            links.new(texture.outputs['Color'], emission.inputs['Color'])
        links.new(emission.outputs['Emission'], output.inputs['Surface'])


def setup(scale):
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.cycles.device = 'CPU'
    scene.cycles.samples = 16
    scene.cycles.use_denoising = False
    scene.cycles.filter_width = 1.0
    scene.view_settings.view_transform = 'Standard'
    scene.render.film_transparent = True
    scene.render.resolution_x, scene.render.resolution_y = CANVAS[0] * scale, CANVAS[1] * scale
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = 'PNG'
    scene.render.image_settings.color_mode = 'RGBA'
    camera = bpy.data.objects.new('game camera', bpy.data.cameras.new('game camera'))
    camera.data.type = 'ORTHO'
    scene.collection.objects.link(camera)
    scene.camera = camera
    return scene, camera


def screen_extent(vertices):
    """Highest and lowest point of the picture, in model units upwards from the hot spot."""
    up = vertices[:, 2] * math.cos(ELEVATION) + vertices[:, 1] * math.sin(ELEVATION)
    return float(up.max()), float(up.min())


def place_camera(camera, walker, carrier, height):
    """Looks north and down, scaled and placed so that the figure stands as low as the carrier and is height times
    as tall."""
    extents = [screen_extent(walker.pose(d, f)) for d in range(6) for f in range(0, FRAMES, 3)]
    top, bottom = np.mean(extents, axis=0)
    high, low = -carrier[0], -carrier[1]  # pixels upwards from the hot spot
    high = low + (high - low) * height
    pixels_per_unit = (high - low) / (top - bottom)
    rise = (high + low) / 2 / pixels_per_unit - (top + bottom) / 2  # of the picture against the model's origin

    forward = Vector((0, math.cos(ELEVATION), -math.sin(ELEVATION)))
    up = Vector((0, math.sin(ELEVATION), math.cos(ELEVATION)))
    centre = (Vector(((CANVAS[0] / 2 - HOT[0]) / pixels_per_unit, 0, 0)) +
              up * ((HOT[1] - CANVAS[1] / 2) / pixels_per_unit - rise))
    camera.data.sensor_fit = 'VERTICAL'
    camera.data.ortho_scale = CANVAS[1] / pixels_per_unit
    camera.data.clip_end = walker.size * 20
    camera.location = centre - forward * walker.size * 5
    camera.rotation_euler = (math.pi / 2 - ELEVATION, 0, 0)


def render(scene, path):
    scene.render.filepath = path
    bpy.ops.render.render(write_still=True)
    image = bpy.data.images.load(path, check_existing=False)
    w, h = image.size
    pixels = np.array(image.pixels[:], np.float32).reshape(h, w, 4)[::-1]
    bpy.data.images.remove(image)
    return pixels


# ---- pictures ---------------------------------------------------------------
def chunk(kind, body):
    return struct.pack('>I', len(body)) + kind + body + struct.pack('>I', zlib.crc32(kind + body))


def scanlines(rgba):
    return zlib.compress(b''.join(b'\0' + row.tobytes() for row in rgba))


def write_png(path, frames, milliseconds=0):
    """One frame: a PNG. More: an animated PNG that loops."""
    height, width = frames[0].shape[:2]
    out = b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', width, height, 8, 6, 0, 0, 0))
    if len(frames) == 1:
        out += chunk(b'IDAT', scanlines(frames[0]))
    else:
        out += chunk(b'acTL', struct.pack('>II', len(frames), 0))
        number = 0
        for i, frame in enumerate(frames):
            out += chunk(b'fcTL', struct.pack('>IIIIIHHBB', number, width, height, 0, 0, milliseconds, 1000, 0, 0))
            number += 1
            if i == 0:
                out += chunk(b'IDAT', scanlines(frame))
            else:
                out += chunk(b'fdAT', struct.pack('>I', number) + scanlines(frame))
                number += 1
    with open(path, 'wb') as f:
        f.write(out + chunk(b'IEND', b''))


def on_background(frame, zoom):
    alpha = frame[..., 3:] / 255.0
    rgb = frame[..., :3] * alpha + np.array(SHEET_BACKGROUND) * (1 - alpha)
    rgba = np.dstack([rgb, np.full(frame.shape[:2], 255)]).astype(np.uint8)
    return rgba.repeat(zoom, 0).repeat(zoom, 1)


def grid(rows, zoom):
    return np.vstack([np.hstack([on_background(f, zoom) for f in row]) for row in rows])


def carrier_rows(race):
    """The frames of the carrier walking with empty hands, per direction, or None when they cannot be read."""
    try:
        settlers = Settlers(race)
        return [[np.array(settlers.frame(WALK_JOB, o), np.uint8).reshape(CANVAS[1], CANVAS[0], 4) for o in offsets]
                for offsets in settlers.directions(WALK_JOB)]
    except (OSError, KeyError, IndexError, AssertionError) as error:
        print('RESULT the game cannot be read, no comparison:', error)
        return None


def carrier_extent(rows):
    """Mean highest and lowest opaque row of the walk against the hot spot."""
    if not rows:
        return CARRIER_EXTENT
    opaque = [np.nonzero((frame[..., 3] == 255).any(1))[0] for row in rows for frame in row]
    return (float(np.mean([y.min() for y in opaque])) - HOT[1],
            float(np.mean([y.max() + 1 for y in opaque])) - HOT[1])


def shadow_object(scene, meshes):
    """An empty mesh with the faces of all parts; its vertices are set per frame to the flattened figure."""
    vertices, faces = [], []
    for ob in meshes:
        start = len(vertices)
        vertices += [(0, 0, 0)] * len(ob.data.vertices)
        faces += [[start + v for v in p.vertices] for p in ob.data.polygons]
    mesh = bpy.data.meshes.new('shadow')
    mesh.from_pydata(vertices, [], faces)
    black = bpy.data.materials.new('shadow')
    black.use_nodes = True
    black.node_tree.nodes.clear()
    emission = black.node_tree.nodes.new('ShaderNodeEmission')
    emission.inputs['Color'].default_value = (0, 0, 0, 1)
    output = black.node_tree.nodes.new('ShaderNodeOutputMaterial')
    black.node_tree.links.new(emission.outputs['Emission'], output.inputs['Surface'])
    mesh.materials.append(black)
    shadow = bpy.data.objects.new('Shadow', mesh)
    scene.collection.objects.link(shadow)
    return shadow


def main():
    options = arguments()
    config = configuration(options.config)
    if options.print_config:
        print(json.dumps(config, indent=2))
        return
    directions = [int(d) for d in options.directions.split(',')]
    scale = options.scale
    target = os.path.abspath(options.out or os.path.join(HERE, 'render' if scale == 1 else 'render-x%d' % scale))
    os.makedirs(target, exist_ok=True)

    skeleton, meshes = load_model(options.model)
    walker = Walker(skeleton, meshes, config)
    shade_materials(meshes, config['light'])
    scene, camera = setup(scale)
    original = carrier_rows(options.race)
    place_camera(camera, walker, carrier_extent(original), config['height'])
    shadow = shadow_object(scene, meshes)
    east, north = config['light']['shadow']

    scratch = os.path.join(target, '_pass.png')
    rows, clipped = [], 0
    for d in directions:
        row = []
        for f in range(FRAMES):
            flat = walker.pose(d, f)
            flat[:, 0] += east * flat[:, 2]
            flat[:, 1] += north * flat[:, 2]
            flat[:, 2] = 0
            shadow.data.vertices.foreach_set('co', flat.astype(np.float32).ravel())
            shadow.data.update()

            for ob in meshes:
                ob.hide_render = False
            shadow.hide_render = True
            body = render(scene, scratch)
            for ob in meshes:
                ob.hide_render = True
            shadow.hide_render = False
            cast = render(scene, scratch)[..., 3]

            alpha = body[..., 3]
            if scale == 1:
                alpha = (alpha > 0.5).astype(np.float32)  # hard edges, as the game's sprites have
                cast = (cast > 0.5).astype(np.float32)
            border = np.concatenate([alpha[0], alpha[-1], alpha[:, 0], alpha[:, -1]])
            clipped += bool(border.max() > 0.5)
            under = cast * SHADOW_ALPHA * (1 - alpha)
            total = alpha + under
            rgb = body[..., :3] * (alpha / np.maximum(total, 1e-6))[..., None]
            frame = (np.dstack([rgb, total]) * 255 + 0.5).astype(np.uint8)
            write_png(os.path.join(target, 'd%df%02d.png' % (d, f)), [frame])
            row.append(frame)
        rows.append(row)
        print('RESULT direction', d, 'done', flush=True)
    os.remove(scratch)

    zoom = max(1, 4 // scale)
    write_png(os.path.join(target, 'sheet.png'), [grid(rows, zoom)])
    write_png(os.path.join(target, 'walk.png'), [grid([[row[f] for row in rows]], zoom) for f in range(FRAMES)],
              1000 // config['frames_per_second'])
    if original and len(original[0]) == FRAMES:
        pairs = [row for d, ours in zip(directions, rows)
                 for row in ([f.repeat(scale, 0).repeat(scale, 1) for f in original[d]], ours)]
        write_png(os.path.join(target, 'compare.png'), [grid(pairs, zoom)])
    if clipped:
        print('RESULT warning:', clipped, 'frames touch the edge of the canvas')
    print('RESULT written to', target)


main()
