# Invoked in seoul.py, after construction. FBX uses cm and Z up.
# UE legacy import reads the already-baked X-forward coordinates and flips Y.
outdir = ART / "Meshes"
outdir.mkdir(exist_ok=True)
scene.unit_settings.system = "METRIC"
scene.unit_settings.scale_length = 0.01
slots = {}
bpy.ops.object.select_all(action="DESELECT")
for name, mesh in library.items():
    temp = mesh.copy()
    if not temp.uv_layers:
        temp.uv_layers.new(name="UVMap")
    temp.transform(Matrix.Scale(100, 4) @ Matrix.Rotation(-pi / 2, 4, "Z"))
    ob = bpy.data.objects.new("SM_" + name, temp)
    scene.collection.objects.link(ob)
    slots[name] = [m.name for m in temp.materials]
    ob.select_set(True)
    bpy.context.view_layer.objects.active = ob
    bpy.ops.export_scene.fbx(
        filepath=str(outdir / (name + ".fbx")),
        use_selection=True,
        global_scale=1,
        apply_unit_scale=True,
        axis_forward="-Y",
        axis_up="Z",
        use_mesh_modifiers=False,
        mesh_smooth_type="FACE",
        bake_anim=False,
        add_leaf_bones=False,
        object_types={"MESH"},
        path_mode="STRIP",
    )
    bpy.data.objects.remove(ob, do_unlink=True)
    bpy.data.meshes.remove(temp)


def save_json(path, obj):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(obj, separators=(",", ":")) + "\n")


save_json(ART / "palette.json", dict(materials=MATS, meshes=slots))
save_json(
    ROOT / "Content/Seoul/City.json",
    dict(nodes=placed, lights=lamps, parts=parts, roadsX=xs, roadsY=ys, blocks=obstacles, start=start),
)
