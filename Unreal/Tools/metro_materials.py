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
        for name in ("LensUV", "CycleSeconds", "TrimColor"):
            pin = ue.CustomInput()
            pin.set_editor_property("input_name", name)
            pins.append(pin)
        leds.set_editor_property("inputs", pins)
        leds.set_editor_property("output_type", ue.CustomMaterialOutputType.CMOT_FLOAT3)
        leds.set_editor_property(
            "code",
            """
            if (LensUV.x >= -8.1 && LensUV.x < -6.9) return TrimColor.rgb * 4.0;
            float t = fmod(CycleSeconds + LensUV.y, 36.0);
            if (abs(LensUV.x + 12.0) < .1) {
                if (t < 18.0 || t >= 33.0) return float3(1.5,.079,.018);
                float fade = t > 30.0 ? .62+.38*cos(t*12.56637) : 1.0;
                return float3(.04,1.8,.82) * fade;
            }
            if (LensUV.x < -13.0 && LensUV.x > -17.0) {
                bool median = LensUV.x < -15.0;
                float edge = abs(LensUV.x + (median ? 16.0 : 14.0));
                float segment = frac((LensUV.y+.65*edge)*.5);
                float inset = smoothstep(.035,.096,segment)*(1.0-smoothstep(.77,.85,segment));
                float pulse = pow(saturate(.5+.5*cos((LensUV.y-7.0*CycleSeconds)*.523599)),6.0);
                float3 tint = median ? float3(1,.51,.095) : float3(.15,.86,.93);
                return tint*inset*(1.0-smoothstep(.29,.42,edge))*(.37+1.55*pulse);
            }
            float live = t < 13.5 ? 2.0 : (t < 16.5 ? 1.0 : 0.0);
            float3 hue = live > 1.5 ? float3(.04, 4, .67) :
                         live > .5 ? float3(6, 2, .03) : float3(6, .017, .03);
            return abs(LensUV.x + 20.0 + live) < .25 ? hue : float3(0,0,0);
        """,
        )
        wire(uv, leds, port="LensUV")
        wire(phase, leds, port="CycleSeconds")
        wire(color, leds, port="TrimColor")
        wire(leds, prop.MP_EMISSIVE_COLOR)
    if key == "M_Metro_SeoulTrees":
        material.set_editor_property("blend_mode", ue.BlendMode.BLEND_MASKED)
        material.set_editor_property("opacity_mask_clip_value", 0.42)
        wire(tex, prop.MP_OPACITY_MASK, "A")
    elif key == "M_Metro_StreetSigns":
        light = node(ue.MaterialExpressionMultiply, -370, -330)
        light.set_editor_property("const_b", 0.58)
        wire(tex, light, port="A")
        wire(light, prop.MP_EMISSIVE_COLOR)
    elif key == "M_Metro_Asphalt":
        detail = node(ue.MaterialExpressionTextureSample, -650, 860)
        detail.set_editor_property("texture", get_texture("asphalt_02_nor_gl.jpg", True))
        detail.set_editor_property("sampler_type", ue.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        wire(detail, prop.MP_NORMAL)
    elif key in ("M_Metro_Wall", "M_Metro_Office"):
        uv = node(ue.MaterialExpressionTextureCoordinate, -940, -230)
        night = node(ue.MaterialExpressionScalarParameter, -900, -420)
        night.set_editor_property("parameter_name", "Night")
        night.set_editor_property("default_value", 0.0)
        rooms = node(ue.MaterialExpressionCustom, -440, -240)
        pins = []
        for name in ("WallUV", "Glazing", "NightLevel"):
            pin = ue.CustomInput()
            pin.set_editor_property("input_name", name)
            pins.append(pin)
        rooms.set_editor_property("inputs", pins)
        rooms.set_editor_property("output_type", ue.CustomMaterialOutputType.CMOT_FLOAT3)
        rooms.set_editor_property(
            "code",
            """
            float2 suite = floor(WallUV * float2(4.,4.));
            float2 pane = floor(WallUV * float2(8.,4.));
            float id = frac(sin(dot(suite,float2(57.2,17.81)))*7231.2);
            float shade = frac(sin(dot(pane,float2(5.91,13.74)))*4071.);
            float3 tone = lerp(float3(1.,.62,.36),float3(.52,.76,1.),step(.81,id));
            return tone * step(.63,id) * (.24+.76*shade)*Glazing*Glazing*NightLevel;
        """,
        )
        wire(uv, rooms, port="WallUV")
        wire(tex, rooms, "A", "Glazing")
        wire(night, rooms, port="NightLevel")
        wire(rooms, prop.MP_EMISSIVE_COLOR)
    if wet is not None or key in ("M_Metro_Wall", "M_Metro_Office"):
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
metro_material("M_Metro_Asphalt", "asphalt_02_Diffuse.jpg", rough=0.76, wet=0.12)
metro_material("M_Metro_Water", rough=0.15, metal=0.36)

metro_material("M_Metro_StreetSigns", "StreetSigns.png", rough=0.43)
metro_material("M_Metro_SeoulTrees", "SeoulTrees.png")
get_texture("SeoulMap.png", False)
get_texture("PhoneHud.png", False)
