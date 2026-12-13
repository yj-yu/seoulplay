world = bpy.data.worlds.new("Afterstorm")
world.use_nodes = True
scene.world = world
env = world.node_tree.nodes.new("ShaderNodeTexEnvironment")
env.image = bpy.data.images.load(str(ASSETS / "qwantani_dusk_2_puresky_hdri.hdr"))
bg = world.node_tree.nodes["Background"]
world.node_tree.links.new(env.outputs[0], bg.inputs[0])
bg.inputs[1].default_value = 0.68
l = bpy.data.lights.new("Horizon", "SUN")
l.energy = 1.55
l.angle = 0.18
l.color = (1, 0.58, 0.31)
sun = bpy.data.objects.new("Horizon", l)
scene.collection.objects.link(sun)
sun.rotation_euler = (0.77, -0.68, 0.33)
cam = bpy.data.cameras.new("Lens")
obj = bpy.data.objects.new("Camera", cam)
scene.collection.objects.link(obj)
scene.camera = obj


def aim(p, q, mm):
    obj.location = p
    obj.rotation_euler = (Vector(q) - obj.location).to_track_quat("-Z", "Y").to_euler()
    cam.lens = mm


aim((8.57, -44.12, 1.34), (5.54, -34.9, 1.79), 30)
if "reverse" in sys.argv:
    aim((1.19, -30.49, 0.863), (5.79, -37, 1.23), 34)
if not hasattr(scene, "cycles"):
    bpy.ops.preferences.addon_enable(module="cycles")
scene.render.engine = "CYCLES"
scene.cycles.device = "CPU"
scene.cycles.max_bounces = 5
scene.cycles.diffuse_bounces = 2
scene.cycles.use_denoising = "no-denoise" not in sys.argv
scene.cycles.samples = 8
scene.cycles.sample_clamp_indirect = 6
scene.render.resolution_percentage = 100
scene.render.resolution_x = 896
scene.render.resolution_y = 504
scene.view_settings.view_transform = "AgX"
scene.view_settings.look = "AgX - Medium High Contrast"
scene.view_settings.exposure = 0.53


# Skylight break over the junction and a warm shop spill.
def softbox(p, target, watts, c, width):
    o = light(p, c, watts, width, "AREA", game=False)
    o.rotation_euler = (Vector(target) - o.location).to_track_quat("-Z", "Y").to_euler()


softbox((10.41, -41.98, 4.11), (7, -37, 1.28), 284, "ffd1a9", 5.16)
softbox((6, -31, 5.91), (6, -37, 1.18), 520, "9ee9ff", 4.5)
softbox((-5, -37, 9), (3, -37, 1), 901, "82acff", 9)
world.mist_settings.start = 4
world.mist_settings.depth = 210
world.mist_settings.falloff = "LINEAR"
scene.view_layers[0].use_pass_mist = True
if bpy.app.version[0] >= 5:
    tree = bpy.data.node_groups.new("Night look", "CompositorNodeTree")
    scene.compositing_node_group = tree
    tree.interface.new_socket(name="Image", in_out="OUTPUT", socket_type="NodeSocketColor")
    out = tree.nodes.new("NodeGroupOutput")
else:
    scene.use_nodes = True
    tree = scene.node_tree
    tree.nodes.clear()
    out = tree.nodes.new("CompositorNodeComposite")
img = tree.nodes.new("CompositorNodeRLayers")
if bpy.app.version[0] >= 5:
    haze = tree.nodes.new("ShaderNodeMix")
    haze.data_type = "RGBA"
    source, dest, index = 6, 7, 2
else:
    haze = tree.nodes.new("CompositorNodeMixRGB")
    source, dest, index = 1, 2, 0
haze.inputs[dest].default_value = (0.032, 0.062, 0.119, 1)
tree.links.new(img.outputs["Mist"], haze.inputs[0])
tree.links.new(img.outputs[0], haze.inputs[source])
glare = tree.nodes.new("CompositorNodeGlare")
if "Type" in glare.inputs:
    glare.inputs["Type"].default_value = "Fog Glow"
    glare.inputs["Quality"].default_value = "High"
else:
    glare.glare_type = "FOG_GLOW"
    glare.quality = "HIGH"
if "Strength" in glare.inputs:
    glare.inputs["Strength"].default_value = 0.33
    glare.inputs["Threshold"].default_value = 1.7
    glare.inputs["Size"].default_value = 0.38
else:
    glare.size = 7
    glare.threshold = 1.4
    glare.mix = -0.61
tree.links.new(haze.outputs[index], glare.inputs[0])
tree.links.new(glare.outputs[0], out.inputs[0])
if "final" in sys.argv:
    scene.render.resolution_x = 1920
    scene.render.resolution_y = 1080
    scene.cycles.samples = 32
if "save" in sys.argv:
    scene.render.filepath = "//SeoulPlay.png"
    for area in bpy.context.screen.areas:
        if area.type == "VIEW_3D":
            area.spaces.active.region_3d.view_perspective = "CAMERA"
    bpy.ops.file.pack_all()
    bpy.ops.wm.save_as_mainfile(filepath=str(ROOT / "Tools/_work/AfterRain.blend"), compress=True)
scene.render.filepath = str(
    ROOT / "Tools/_work" / ("front.png" if "reverse" in sys.argv else "street.png")
)
bpy.context.view_layer.update()
bpy.ops.render.render(write_still=True)
