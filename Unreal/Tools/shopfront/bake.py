"""Bake orthographic room layers in Blender Cycles, metres in and pixels out."""

import argparse
import sys
import tempfile
from math import sqrt
from pathlib import Path

import bpy
from mathutils import Vector

sys.path.insert(0, str(Path(__file__).resolve().parent))
from interiors import furnish
from solids import DEPTH, HEIGHT, WIDTH, Set

# The near display and counter face the street. A slight overhead angle
# shows the turntable, tableware and other horizontal surfaces. Rays through
# the glass slide across these same planes in both game renderers.
PASSES = {
    "rear": ((0, 1, 0), DEPTH, 1024, 384, WIDTH, HEIGHT),
    "counter": ((0, 1, -0.135), 3.13, 1024, 384, WIDTH, HEIGHT),
    "near": ((0, 1, -0.208), 1.14, 1024, 384, WIDTH, HEIGHT),
    "left": ((-1, 0, 0), DEPTH / 2, 512, 320, DEPTH, HEIGHT),
    "right": ((1, 0, 0), DEPTH / 2, 512, 320, DEPTH, HEIGHT),
    "floor": ((0, 0, -1), DEPTH / 2, 512, 320, WIDTH, DEPTH),
    "roof": ((0, 0, 1), DEPTH / 2, 512, 320, WIDTH, DEPTH),
}


def photograph(stage, camera, folder, label, scale):
    scene = bpy.context.scene
    direction, depth, w, h, width, height = PASSES[label]
    for layer, obj in stage.objects:
        obj.visible_camera = layer == label
    view = Vector(direction).normalized()
    camera.location = Vector((0, depth, HEIGHT * 0.5)) - view * 11
    if label in ("floor", "roof"):
        camera.rotation_euler = (0, 0, 0) if label == "floor" else (3.14159265, 0, 0)
    else:
        camera.rotation_euler = view.to_track_quat("-Z", "Y").to_euler()
    # Ortho scale uses the longer dimension. Anchor projected props
    # exactly at their chosen floor depth regardless of the tilt.
    ratio = sqrt(1 + direction[2] ** 2) if direction[1] else 1.0
    aspect = (height / ratio / width) * (w / h)
    camera.data.ortho_scale = width
    out = scene.render
    out.resolution_x = w // scale
    out.resolution_y = h // scale
    out.pixel_aspect_x = max(1, 1 / aspect)
    out.pixel_aspect_y = max(1, aspect)
    out.filepath = str(folder / (label + ".png"))
    bpy.ops.render.render(write_still=True)


def bake(index, args):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.render.threads_mode = "FIXED"
    scene.render.threads = args.threads
    scene.render.use_persistent_data = True
    scene.render.film_transparent = True
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = "PNG"
    scene.render.image_settings.color_mode = "RGBA"
    scene.render.image_settings.compression = 14
    scene.cycles.device = "CPU"
    scene.cycles.samples = args.samples
    scene.cycles.max_bounces = 4
    scene.cycles.diffuse_bounces = 3
    scene.cycles.glossy_bounces = 2
    scene.cycles.sample_clamp_indirect = 3.0
    scene.cycles.use_adaptive_sampling = True
    scene.cycles.adaptive_threshold = 0.024
    scene.cycles.adaptive_min_samples = min(args.samples, 12)
    scene.cycles.use_denoising = not args.no_denoise
    if not args.no_denoise:
        scene.cycles.denoiser = "OPENIMAGEDENOISE"
    scene.view_settings.view_transform = "AgX"
    scene.view_settings.look = "AgX - Medium High Contrast"
    scene.view_settings.exposure = args.exposure
    world = scene.world = bpy.data.worlds.new("Shop")
    if not world.use_nodes:
        world.use_nodes = True
    world.node_tree.nodes["Background"].inputs["Color"].default_value = (
        0.16,
        0.192,
        0.245,
        1.0,
    )
    cam = bpy.data.cameras.new("Street")
    cam.type = "ORTHO"
    camera = bpy.data.objects.new("Street", cam)
    scene.camera = camera
    scene.collection.objects.link(camera)
    destination = (args.output / str(index)).resolve()
    destination.mkdir(exist_ok=True, parents=True)
    with tempfile.TemporaryDirectory(prefix="shop-decals-") as tmp:
        stage = Set(tmp, index)
        furnish(stage)
        stage.build()
        print(
            f"Unit {index}, {len(stage.objects)} batches, {sum(len(g.v) for g in stage.groups.values())} vertices.",
            flush=True,
        )
        for layer in args.layers:
            photograph(stage, camera, destination, layer, args.scale)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("output", type=Path)
    parser.add_argument("--shops", nargs="+", type=int, default=list(range(16)))
    parser.add_argument(
        "--layers", nargs="+", choices=list(PASSES), default=list(PASSES)
    )
    parser.add_argument("--scale", type=int, choices=(1, 2, 4), default=1)
    parser.add_argument("--threads", type=int, default=4)
    parser.add_argument("--samples", type=int, default=64)
    parser.add_argument("--exposure", type=float, default=-1.0)
    parser.add_argument("--no-denoise", action="store_true")
    args = parser.parse_args(
        sys.argv[sys.argv.index("--") + 1 :] if "--" in sys.argv else sys.argv[1:]
    )
    for shop in args.shops:
        bake(shop, args)


if __name__ == "__main__":
    main()
