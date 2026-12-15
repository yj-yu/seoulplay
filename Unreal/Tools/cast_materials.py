"""UE 5.6 character materials built by the city import commandlet.

Each vertex carries a linear tint and a scalar attribute. See CastSections.h
for the meaning of that fourth channel on each material.
"""

LABELS = (
    "Skin",
    "Eyes",
    "Fringe",
    "Hair",
    "Frames",
    "Glass",
    "Signal",
    "Cloth",
    "Solid",
    "Gear",
)


def import_cast(ue, tools, assets, edit, package, get_texture):
    prop = ue.MaterialProperty
    # Keep the source alpha for the lashes, brows and outer hair cards.
    for file in ("Portrait", "Cloth"):
        tex = get_texture("Cast/" + file + ".png", False)
        tex.set_editor_property(
            "compression_settings", ue.TextureCompressionSettings.TC_BC7
        )
        assets.save_loaded_asset(tex, False)

    def material(label):
        name = "M_Cast_" + label
        path = package + "/" + name
        mat = (
            assets.load_asset(path)
            if assets.does_asset_exist(path)
            else tools.create_asset(name, package, ue.Material, ue.MaterialFactoryNew())
        )
        if not mat:
            raise RuntimeError("Could not create " + name)
        edit.delete_all_material_expressions(mat)
        mask = label in ("Hair", "Fringe")
        mat.set_editor_property("two_sided", True)
        blend = ue.BlendMode.BLEND_MASKED if mask else ue.BlendMode.BLEND_OPAQUE
        glass = label == "Glass"
        mat.set_editor_property(
            "blend_mode", ue.BlendMode.BLEND_TRANSLUCENT if glass else blend
        )
        if glass:
            mat.set_editor_property(
                "translucency_lighting_mode",
                ue.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING,
            )
        model = (
            ue.MaterialShadingModel.MSM_PREINTEGRATED_SKIN
            if label == "Skin"
            else ue.MaterialShadingModel.MSM_UNLIT
            if label == "Signal"
            else ue.MaterialShadingModel.MSM_DEFAULT_LIT
        )
        mat.set_editor_property("shading_model", model)

        def node(kind, x, y):
            return edit.create_material_expression(mat, kind, x, y)

        def wire(source, target, channel="", pin=None):
            ok = (
                edit.connect_material_expressions(source, channel, target, pin)
                if pin is not None
                else edit.connect_material_property(source, channel, target)
            )
            if not ok:
                raise RuntimeError(
                    f"{name} failed connecting {channel} to {pin or target}"
                )

        def value(amount, y):
            n = node(ue.MaterialExpressionConstant, -400, y)
            n.set_editor_property("r", float(amount))
            return n

        def sample(stem, normal=False):
            n = node(ue.MaterialExpressionTextureSample, -1340, 660 if normal else 0)
            n.set_editor_property("texture", get_texture(f"Cast/{stem}.png", normal))
            n.set_editor_property(
                "sampler_type",
                ue.MaterialSamplerType.SAMPLERTYPE_NORMAL
                if normal
                else ue.MaterialSamplerType.SAMPLERTYPE_COLOR,
            )
            return n

        def multiply(a, b, x, y):
            n = node(ue.MaterialExpressionMultiply, x, y)
            wire(a, n, pin="A")
            wire(b, n, pin="B")
            return n

        def surface(code, texture, tint, uv=None):
            n = node(ue.MaterialExpressionCustom, -630, 60)
            fields = []
            names = ["SurfaceMap", "CastTint", "Amount"]
            if uv is not None:
                names.append("Chart")
            for field in names:
                pin = ue.CustomInput()
                pin.set_editor_property("input_name", field)
                fields.append(pin)
            n.set_editor_property("inputs", fields)
            n.set_editor_property(
                "output_type", ue.CustomMaterialOutputType.CMOT_FLOAT3
            )
            n.set_editor_property("code", code)
            wire(texture, n, pin="SurfaceMap")
            wire(tint, n, pin="CastTint")
            wire(tint, n, "A", "Amount")
            if uv is not None:
                wire(uv, n, pin="Chart")
            return n

        paint = node(ue.MaterialExpressionVertexColor, -1330, 340)
        base = paint
        if label in ("Skin", "Eyes", "Fringe", "Hair"):
            albedo = sample("Portrait")
            if mask:
                mat.set_editor_property(
                    "opacity_mask_clip_value", 0.30 if label == "Hair" else 0.23
                )
                wire(albedo, prop.MP_OPACITY_MASK, "A")
                base = surface(
                    "return CastTint.rgb * (.184 + 2.4 * pow(max(SurfaceMap.r, .0001), .92));"
                    if label == "Hair"
                    else "return CastTint.rgb * (.82 + .44 * SurfaceMap.r);",
                    albedo,
                    paint,
                )
            elif label == "Eyes":
                # The mouth, tear line and teeth use the unmodified chart.
                # UV0 receives the per-eye shift for this pose from C++.
                uv = node(ue.MaterialExpressionTextureCoordinate, -1340, 1040)
                base = surface(
                    """
                    if(Amount>=.15) return SurfaceMap.rgb*CastTint.rgb;
                    float2 p = (Chart*4096.0 - float2(4.0,2788.0))/760.0;
                    bool flip = p.x<.5;
                    p -= flip ? float2(.295,.704) : float2(.704,.296);
                    float slope = flip?.13:-.13;
                    p = float2(p.x-slope*p.y,-.914*(p.y+slope*p.x));
                    float r = length(p);
                    float aa=min(.022,.41*length(fwidth(p)));
                    float hue=saturate((Amount-.099)/.039);
                    float radius=.108+.004*hue;
                    float pupil=1-smoothstep(.039-aa,.045+aa,r);
                    float outer=1-smoothstep(radius-.004-aa,radius+.004+aa,r);
                    float ring=1-smoothstep(radius-.020-aa,radius-.005+aa,r);
                    float2 direction=p/max(.0001,r);
                    float ray=sin(53*direction.x+43*direction.y+25*r)
                             *cos(128*direction.y-36*r);
                    float strand=ray*(1.0-smoothstep(.003,.013,aa));
                    float3 honey=lerp(float3(.033,.015,.01),float3(.088,.039,.019),hue);
                    float caustic=smoothstep(-.025,.065,-p.y-.31*p.x);
                    float3 iris=SurfaceMap.rgb*.21+honey*ring*(1.07+.34*strand+.63*caustic);
                    iris=lerp(iris+.009*(1-ring),float3(.003,.002,.002),pupil);
                    float3 sclera=lerp(float3(.42,.38,.36),SurfaceMap.rgb,.39);
                    sclera*=1.-float3(.33,.55,.51)*smoothstep(.1,.21,abs(p.x));
                    return lerp(sclera,iris,outer)*CastTint.rgb;
                    """,
                    albedo,
                    paint,
                    uv,
                )
            else:
                base = multiply(albedo, paint, -820, 60)
            if label == "Skin":
                base = multiply(base, value(2.0, 120), -400, 50)
                wire(sample("SkinNormal", True), prop.MP_NORMAL)
                subsurface = node(ue.MaterialExpressionConstant3Vector, -860, 990)
                subsurface.set_editor_property(
                    "constant", ue.LinearColor(0.52, 0.165, 0.078, 1.0)
                )
                wire(subsurface, prop.MP_SUBSURFACE_COLOR)
                wire(value(0.73, 1140), prop.MP_OPACITY)
            if label == "Hair":
                wire(sample("SkinNormal", True), prop.MP_NORMAL)
                # Atlas GB stores the gradient as a double angle. Recover
                # the sRGB pair before decoding. Grayscale swatches are the
                # explicitly combed ribbons whose fibres already follow V.
                strand = surface(
                    """
                    float2 encoded = SurfaceMap.gb;
                    float2 high = 1.055 * pow(max(encoded, 1e-6), 1.0/2.4) - .055;
                    float2 srgb = lerp(12.92*encoded, high, step(.0031308, encoded));
                    float2 axis = srgb * 2.0 - 1.0;
                    bool ribbon = all(abs(SurfaceMap.rg - SurfaceMap.gb) < .004);
                    float a = ribbon ? 0.0 : .5 * atan2(axis.y, axis.x + .0001);
                    return float3(-sin(a),cos(a),0.);
                """,
                    albedo,
                    paint,
                )
                wire(strand, prop.MP_TANGENT)
                wire(value(0.59, 880), prop.MP_ANISOTROPY)
        elif label == "Cloth":
            base = surface(
                """
                float luma = dot(SurfaceMap.rgb,float3(.2126,.7152,.0722));
                if (Amount >= .5) {
                    float ratio = luma / (Amount >= .75 ? .015 : .089);
                    return saturate(CastTint.rgb * sqrt(max(.001,ratio)));
                }
                float3 dye = CastTint.rgb * (32.0 * luma);
                // Reserve bright shirt collars, reflected piping and tie.
                dye = lerp(dye, SurfaceMap.rgb, smoothstep(.15,.32,luma));
                return saturate(lerp(SurfaceMap.rgb * CastTint.rgb,dye,step(.25,Amount)));
            """,
                sample("Cloth"),
                paint,
            )
            wire(sample("ClothNormal", True), prop.MP_NORMAL)
        elif label == "Gear":
            base = multiply(sample("Cloth"), paint, -640, 0)

        if glass:
            wire(value(0.07, 930), prop.MP_OPACITY)
        if label == "Signal":
            wire(multiply(paint, value(1.9, 500), -320, 0), prop.MP_EMISSIVE_COLOR)
        else:
            wire(base, prop.MP_BASE_COLOR)
            if label == "Cloth":
                # CastSections packs four dye responses. The fractional
                # part retains a separate roughness for each fabric.
                scale = node(ue.MaterialExpressionMultiply, -750, 980)
                wire(paint, scale, "A", "A")
                wire(value(4.0, 1150), scale, pin="B")
                fraction = node(ue.MaterialExpressionFrac, -370, 980)
                wire(scale, fraction, pin="")
                wire(fraction, prop.MP_ROUGHNESS)
            else:
                wire(paint, prop.MP_ROUGHNESS, "A")
            spec = {
                "Skin": 0.36,
                "Eyes": 0.39,
                "Cloth": 0.28,
                "Hair": 0.42,
                "Fringe": 0.18,
            }.get(label, 0.48)
            wire(value(spec, 760), prop.MP_SPECULAR)
        edit.layout_material_expressions(mat)
        edit.recompile_material(mat)
        assets.save_loaded_asset(mat, False)
        if not assets.does_asset_exist(path):
            raise RuntimeError("Missing character material " + name)

    for key in LABELS:
        material(key)
