"""Run from the SeoulPlay Editor Python commandlet, sharing texture import helpers."""


def metro_material(key, texture=None, rough=0.82, wet=None, metal=0.0):
    path = PACKAGE + "/" + key
    material = (
        assets.load_asset(path)
        if assets.does_asset_exist(path)
        else tools.create_asset(key, PACKAGE, ue.Material, ue.MaterialFactoryNew())
    )
    edit.delete_all_material_expressions(material)
    material.set_editor_property("two_sided", True)

    def node(klass, x, y):
        return edit.create_material_expression(material, klass, x, y)

    def wire(source, target, channel="", port=""):
        ok = (
            edit.connect_material_expressions(source, channel, target, port)
            if port
            else edit.connect_material_property(source, channel, target)
        )
        if not ok:
            raise RuntimeError("Metro material link failed on " + key + " " + port)

    def scalar(v, y):
        n = node(ue.MaterialExpressionConstant, -360, y)
        n.set_editor_property("r", float(v))
        return n

    color = node(ue.MaterialExpressionVertexColor, -1024, 0)
    if texture:
        tex = node(ue.MaterialExpressionTextureSample, -1000, 240)
        tex.set_editor_property("texture", get_texture(texture, False))
        mul = node(ue.MaterialExpressionMultiply, -550, 120)
        wire(color, mul, port="A")
        wire(tex, mul, port="B")
        color = mul
    wire(color, prop.MP_BASE_COLOR)
    if wet is not None or texture:
        mix = node(ue.MaterialExpressionLinearInterpolate, -310, 520)
        mix.set_editor_property("const_a", rough)
        mix.set_editor_property("const_b", wet if wet is not None else 0.18)
        if wet is not None:
            rain = node(ue.MaterialExpressionScalarParameter, -720, 640)
            rain.set_editor_property("parameter_name", "Wetness")
            rain.set_editor_property("default_value", 0.0)
            wire(rain, mix, port="Alpha")
        else:
            wire(tex, mix, "A", "Alpha")
        wire(mix, prop.MP_ROUGHNESS)
    else:
        wire(scalar(rough, 540), prop.MP_ROUGHNESS)
    wire(scalar(metal, 810), prop.MP_METALLIC)
    edit.layout_material_expressions(material)
    edit.recompile_material(material)
    assets.save_loaded_asset(material, False)


metro_material("M_Metro_Ground")
metro_material("M_Metro_Wall", "SeoulWall.png")
metro_material("M_Metro_Office", "SeoulOffice.png", 0.49, metal=0.24)
metro_material("M_Metro_Solid")
metro_material("M_Metro_Asphalt", rough=0.76, wet=0.12)
metro_material("M_Metro_Water", rough=0.15, metal=0.36)

get_texture("SeoulMap.png", False)
