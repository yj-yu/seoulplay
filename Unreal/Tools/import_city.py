"""Executed by UE 5.6's Python commandlet, never by the game itself."""

import json
from pathlib import Path
import unreal as ue

ROOT = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
ART = ROOT / "Art"
PACKAGE = "/Game/Baked"
tools = ue.AssetToolsHelpers.get_asset_tools()
assets = ue.EditorAssetLibrary
edit = ue.MaterialEditingLibrary
prop = ue.MaterialProperty
palette = json.loads((ART / "palette.json").read_text(encoding="utf8"))
assets.make_directory(PACKAGE)
textures = {}


def import_asset(name, path, options=None):
    task = ue.AssetImportTask()
    task.set_editor_property("filename", str(path))
    task.set_editor_property("destination_path", PACKAGE)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("replace_existing_settings", True)
    task.set_editor_property("save", True)
    if options is not None:
        task.set_editor_property("options", options)
        task.set_editor_property("factory", ue.FbxFactory())
    tools.import_asset_tasks([task])
    found = task.get_editor_property("imported_object_paths")
    if not found:
        raise RuntimeError("Import failed for " + name)
    obj = assets.load_asset(PACKAGE + "/" + name)
    if not obj or obj.get_path_name() not in found:
        raise RuntimeError(f"Unexpected asset path for {name}: {found}")
    return obj


def get_texture(file, normal):
    if file not in textures:
        src = ART / file
        if not src.exists():
            src = ROOT.parent / "assets" / file
        tex = import_asset("T_" + src.stem, src)
        if normal:
            tex.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_NORMALMAP)
            tex.set_editor_property("flip_green_channel", True)
            tex.set_editor_property("srgb", False)
        elif file in ("Granite.png", "Shoprooms.png", "QuarterSigns.png", "NightStops.png"):
            tex.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_BC7)
            tex.set_editor_property("srgb", False)
            if file in ("Shoprooms.png", "QuarterSigns.png", "NightStops.png"):
                # Explicit per-layer mips must remain resident at street level.
                tex.set_editor_property("max_texture_size", 8192 if file == "Shoprooms.png" else 4096)
                tex.set_editor_property("never_stream", True)
        else:
            tex.set_editor_property("srgb", True)
        assets.save_loaded_asset(tex, False)
        textures[file] = tex
    return textures[file]


def shader(name, data):
    key = "M_" + name
    asset = PACKAGE + "/" + key
    material = (
        assets.load_asset(asset)
        if assets.does_asset_exist(asset)
        else tools.create_asset(key, PACKAGE, ue.Material, ue.MaterialFactoryNew())
    )
    edit.delete_all_material_expressions(material)
    material.set_editor_property("two_sided", True)

    def node(kind, x, y):
        return edit.create_material_expression(material, kind, x, y)

    def scalar(value, y):
        n = node(ue.MaterialExpressionConstant, -360, y)
        n.set_editor_property("r", float(value))
        return n

    def connect(n, p):
        if not edit.connect_material_property(n, "", p):
            raise RuntimeError(f"Could not bind {p} on {name}")

    def sample(path, normal):
        n = node(ue.MaterialExpressionTextureSample, -800, 450 if normal else 0)
        n.set_editor_property("texture", get_texture(path, normal))
        n.set_editor_property(
            "sampler_type",
            ue.MaterialSamplerType.SAMPLERTYPE_NORMAL
            if normal
            else ue.MaterialSamplerType.SAMPLERTYPE_COLOR,
        )
        return n

    if name == "Paint":
        base = node(ue.MaterialExpressionVectorParameter, -710, 0)
        base.set_editor_property("parameter_name", "BodyColor")
        base.set_editor_property("default_value", ue.LinearColor(*data["rgb"], 1.0))
    elif data["tex"]:
        base = sample(data["tex"], False)
    else:
        base = node(ue.MaterialExpressionConstant3Vector, -710, 0)
        base.set_editor_property("constant", ue.LinearColor(*data["rgb"], 1.0))
    if name == "WindowE":
        material.set_editor_property("blend_mode", ue.BlendMode.BLEND_TRANSLUCENT)
        material.set_editor_property("two_sided", False)
        material.set_editor_property(
            "translucency_lighting_mode", ue.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING
        )
        connect(scalar(.29, 540), prop.MP_OPACITY)
    if name == "RouteE":
        uv = node(ue.MaterialExpressionTextureCoordinate, -1520, -370)
        shift = node(ue.MaterialExpressionScalarParameter, -1760, -710)
        shift.set_editor_property("parameter_name", "LineOffset")
        vertical = node(ue.MaterialExpressionAppendVector, -1440, -670)
        zero = node(ue.MaterialExpressionConstant, -1760, -840)
        offset = node(ue.MaterialExpressionAdd, -1140, -520)
        for src, dst, pin in ((zero, vertical, "A"), (shift, vertical, "B"),
                              (vertical, offset, "B"), (uv, offset, "A"), (offset, base, "UVs")):
            if not edit.connect_material_expressions(src, "", dst, pin):
                raise RuntimeError("Coach route UV connection failed")
    connect(base, prop.MP_BASE_COLOR)
    connect(scalar(data["metal"], 130), prop.MP_METALLIC)
    if data["nor"]:
        connect(sample(data["nor"], True), prop.MP_NORMAL)
    if name == "Road":
        # Use a second asphalt frequency to modulate the roughness of puddles.
        uv = node(ue.MaterialExpressionTextureCoordinate, -1280, 750)
        uv.set_editor_property("u_tiling", 0.241)
        uv.set_editor_property("v_tiling", 0.241)
        tex = sample(data["tex"], False)
        edit.connect_material_expressions(uv, "", tex, "UVs")
        fade = node(ue.MaterialExpressionLinearInterpolate, -310, 780)
        fade.set_editor_property("const_a", 0.055)
        fade.set_editor_property("const_b", 0.89)
        if not edit.connect_material_expressions(tex, "R", fade, "Alpha"):
            raise RuntimeError("Roughness mask connection failed")
        connect(fade, prop.MP_ROUGHNESS)
    else:
        connect(scalar(data["rough"], 260), prop.MP_ROUGHNESS)
    if data["emission"]:
        mult = node(ue.MaterialExpressionMultiply, -330, -130)
        if name == "Brake":
            intensity = node(ue.MaterialExpressionScalarParameter, -690, -220)
            intensity.set_editor_property("parameter_name", "BrakePower")
            intensity.set_editor_property("default_value", 3.0)
            if not edit.connect_material_expressions(intensity, "", mult, "B"):
                raise RuntimeError("Brake connection failed")
        else:
            mult.set_editor_property("const_b", data["emission"] * 2.4)
        if not edit.connect_material_expressions(base, "", mult, "A"):
            raise RuntimeError("Emission connection failed")
        connect(mult, prop.MP_EMISSIVE_COLOR)
    edit.layout_material_expressions(material)
    edit.recompile_material(material)
    assets.save_loaded_asset(material, False)
    return material


exec((ROOT / "Tools/metro_materials.py").read_text(encoding="utf8"))
cast_module = {"__file__": str(ROOT / "Tools/cast_materials.py")}
exec((ROOT / "Tools/cast_materials.py").read_text(encoding="utf8"), cast_module)
cast_module["import_cast"](ue, tools, assets, edit, PACKAGE, get_texture)
materials = {name: shader(name, spec) for name, spec in palette["materials"].items()}
for name, slots in palette["meshes"].items():
    options = ue.FbxImportUI()
    for k, v in dict(
        import_mesh=True,
        import_as_skeletal=False,
        import_materials=False,
        import_textures=False,
        import_animations=False,
        automated_import_should_detect_type=False,
        mesh_type_to_import=ue.FBXImportType.FBXIT_STATIC_MESH,
    ).items():
        options.set_editor_property(k, v)
    settings = options.get_editor_property("static_mesh_import_data")
    for k, v in dict(
        combine_meshes=True,
        convert_scene=False,
        convert_scene_unit=False,
        auto_generate_collision=False,
        generate_lightmap_u_vs=False,
        build_nanite=name.startswith(("Tower", "Shop")),
        normal_import_method=ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,
    ).items():
        settings.set_editor_property(k, v)
    mesh = import_asset("SM_" + name, ART / "Meshes" / (name + ".fbx"), options)
    actual = mesh.get_editor_property("static_materials")
    if len(actual) != len(slots):
        raise RuntimeError(f"{name} expected {len(slots)} slots, got {len(actual)}")
    for idx, slot in enumerate(actual):
        slotname = str(slot.get_editor_property("material_slot_name"))
        if slotname not in slots and len(slots) > 1:
            slotname = str(slot.get_editor_property("imported_material_slot_name"))
        if slotname not in slots and len(slots) > 1:
            raise RuntimeError(f"Unknown material {slotname} on {name}")
        mesh.set_material(idx, materials[slotname if slotname in slots else slots[0]])
    assets.save_loaded_asset(mesh, False)
assets.save_directory(PACKAGE, only_if_is_dirty=False, recursive=True)
for label in ["Ground", "Wall", "Office", "Solid", "Asphalt", "Water", "StreetSigns", "SeoulTrees", "Shoprooms", "Pavilion", "Diner"]:
    if not assets.does_asset_exist(PACKAGE + "/M_Metro_" + label):
        raise RuntimeError("Missing metro material " + label)
for label in ("SeoulMap", "CoachAtlas", "PhoneHud", "StreetSigns", "SeoulTrees", "Granite", "Shoprooms", "QuarterSigns", "NightStops", "Pavilion", "Diner", "Folios"):
    if not assets.does_asset_exist(PACKAGE + "/T_" + label):
        raise RuntimeError("Missing texture " + label)
(ROOT / "Saved" / "CityImported.txt").write_text(str(len(palette["meshes"])), encoding="ascii")
ue.log("SeoulPlay import complete")
