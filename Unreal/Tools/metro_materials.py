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
    if key == "M_Metro_Solid":
        # UV.x = -20, -21, -22 marks a red, amber or green LED.
        uv = node(ue.MaterialExpressionTextureCoordinate, -900, 1020)
        phase = node(ue.MaterialExpressionScalarParameter, -900, 1140)
        phase.set_editor_property("parameter_name", "SignalSeconds")
        phase.set_editor_property("default_value", 0.0)
        leds = node(ue.MaterialExpressionCustom, -500, 1020)
        pins = []
        for name in ("LensUV", "CycleSeconds"):
            pin = ue.CustomInput()
            pin.set_editor_property("input_name", name)
            pins.append(pin)
        leds.set_editor_property("inputs", pins)
        leds.set_editor_property("output_type", ue.CustomMaterialOutputType.CMOT_FLOAT3)
        leds.set_editor_property(
            "code",
            """
            float t = fmod(CycleSeconds + (LensUV.y > .5 ? 0.0 : 18.0), 36.0);
            float live = t < 14.0 ? 2.0 : (t < 17.0 ? 1.0 : 0.0);
            float3 hue = live > 1.5 ? float3(.04, 4, .67) :
                         live > .5 ? float3(6, 2, .03) : float3(6, .017, .03);
            return abs(LensUV.x + 20.0 + live) < .25 ? hue : float3(0,0,0);
        """,
        )
        wire(uv, leds, port="LensUV")
        wire(phase, leds, port="CycleSeconds")
        wire(leds, prop.MP_EMISSIVE_COLOR)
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
