"""UE 5.6 character materials built by the city import commandlet.

Each vertex carries a linear tint and a scalar attribute. See CastSections.h
for the meaning of that fourth channel on each material.
"""

from pathlib import Path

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


# Share the metric drop profile and drain timing with the desktop build.
# Keep gradients outside the optional rain loop (and texture samples in
# the graph). No extra samplers or per-person material instances.
_DROPS = (
    (Path(__file__).resolve().parents[1] / "Desktop/shaders/droplets.glsl")
    .read_text(encoding="utf8")
    .replace("vec2", "float2")
    .replace("vec3", "float3")
    .replace("fract(", "frac(")
)
FACE_RAIN = """
float2 st=Chart*4096.-float2(736*AtlasRow.x,1392*AtlasRow.y+696.5);
float2 FilmUV=float2(st.y,-st.x)*float2(.000698,.000508);
float FilmSeed=Weather.y, FilmClock=Weather.z, FilmGain=Weather.x;
const bool FilmVertical=true;
""" + _DROPS

# UV1 carries Y (right) and Z (up), UV2 carries X (forward) and a
# receiver mask. Derive the weights from the undeformed triangle.
FABRIC_RAIN = """
float3 p=float3(BindX.x,BindYZ);
float3 area=cross(ddx(p),ddy(p));
float3 w=area*area;
w*=1./max(1.e-29,w.x+w.y+w.z);
w=w*w*w;
w*=1./max(1.e-8,w.x+w.y+w.z);
float2 patch=BindYZ+float2(.413,-.61)*p.x;
float shade=.5+.25*sin(134*patch.x+1.8*cos(91*patch.y)+Weather.y)
                +.25*cos(73*patch.y+sin(97*patch.x));
float upper=smoothstep(1.07,1.41,p.z);
float side=lerp(Coat.x,Coat.y,smoothstep(-.16,.16,p.y));
float splash=1.-smoothstep(.115,.418,p.z-.171*(shade-.5));
float exposure=(.17+.29*upper+.53*w.z)*side+.83*Coat.z*splash;
float wet=saturate(.53*exposure+.52*smoothstep(.19,.95,exposure+.58*(shade-.37)));
return float3(w.x,w.y,wet*BindX.y);
"""
FABRIC_FRAME = """
// Return the drop slopes to the tangent basis used by the cloth atlas.
// Props without an atlas still carry the coverage and roughness.
float3 p=float3(BindX.x,BindYZ);
float3 dx=ddx(p), dy=ddy(p);
float2 tx=ddx(Chart),ty=ddy(Chart);
float3 s=dx*ty.y-dy*tx.y;
float3 t=dy*tx.x-dx*ty.x;
float dir=sign(tx.x*ty.y-tx.y*ty.x);
s*=dir*rsqrt(max(1.e-28,dot(s,s)));
t-=s*dot(s,t);
t*=dir*rsqrt(max(1.e-28,dot(t,t)));
float3 turn=float3(Side.x+Top.x,Front.x+Top.y,Front.y+Side.y);
float shine=saturate(Side.z+Top.z+Front.z+.43*length(turn));
return float3(dot(s,turn),dot(t,turn),shine);
"""

# The head component carries the chart and individual traits. Interpolating
# marks between vertices would make a birthmark vanish at a lower mesh LOD.
# Chart is UV0, Tint is linear, Creases is the alpha of the portrait atlas.
EPIDERMIS_UV = """
float2 st = Chart*4096.0 - float2(736*AtlasRow.x,1392*AtlasRow.y+696.5);
return st*(6./1024.) + AtlasRow.z*float2(.43438,.71932);
"""

SKIN_ZONES = """
float2 st = Chart*4096.0 - float2(736*AtlasRow.x,1392*AtlasRow.y+696.5);
float pixel = max(.1,length(fwidth(st)));
float u = abs(st.y);
float fine = 1-smoothstep(1.1,3.4,pixel);
float side = (u-70)/16;
float lid = 404.4 - 1.51*side + 5.46*side*side;
float rim = 418.0 - .4*side - 1.54*side*side;
float edges = 1-smoothstep(12.5,18,abs(u-70));
float water = exp2(-.67*(st.x-rim)*(st.x-rim))*edges;
float arch = st.y/42;
float lipT = 530+23*arch*arch-5*exp(-pow(abs(abs(arch)*4-1),2));
float lipB = 586-26*arch*arch;
float lip = smoothstep(lipT-4,lipT+3,st.x)*(1-smoothstep(lipB-3,lipB+4,st.x));
float wet = smoothstep(562,571,st.x)*(1-smoothstep(576,588,st.x))*lip;
float2 patch = (float2(st.x,u)-float2(463,88))/float2(41,55);
float cheek = exp(-dot(patch,patch));
float squeeze = lerp(Folds.y,Folds.z,smoothstep(455,502,st.x));
squeeze = lerp(squeeze,Folds.x,1-smoothstep(355,399,st.x));
float pull=(1-Creases)*2.318*squeeze;
float2 nose=float2(st.x-451,u)/float2(47,26);
float2 orbit=float2(st.x-411,u-70)/float2(19,35);
float bridge=exp(-dot(nose,nose));
float socket=exp(-dot(orbit,orbit));
float grain=(1-.83*lip)*(1-.68*socket)*lerp(.66,1.,max(cheek,bridge))*(1+.115*AtlasRow.x);
float pore=(DetailMap.b-.5)*grain;
float2 ala=float2(st.x-487,u-28)/float2(13,10);
float noseWing=exp(-dot(ala,ala));
float lipEdge=exp(-.27*abs(st.x-lipT+1))*(1-smoothstep(.68,.99,abs(arch)));
float striation=sin(st.y*2.44+.72*sin(st.x*.44)+.029*st.y*(st.x-555));
striation*=lip*(1-smoothstep(.61,1.51,pixel));
"""

SKIN_ALBEDO = (
    SKIN_ZONES
    + """
float3 pigment = SurfaceMap.rgb*CastTint.rgb*2;
float capillary=(Blood-.5)*(.38+.48*cheek+.33*bridge+.18*socket);
pigment *= (1-.122*pore)*(1+float3(.031,-.109,-.084)*capillary);
float2 commissure=float2(st.x-554,u-41)/float2(8,5);
// Definition on the rolling alar crease and the sheltered nostril floor.
float dy=st.x-484.;
float2 creaseUV=float2(st.x-486.,u-32.+.017*dy*dy)/float2(10.8,3.75);
float2 notchUV=float2(st.x-493.5-.125*(u-16.),u-16.)/float2(6.13,7.45);
pigment*=1.-.18*exp(-dot(creaseUV,creaseUV))-.37*exp(-dot(notchUV,notchUV));
pigment *= lerp(float3(1,1,1),float3(.93,.817,.788),noseWing);
pigment *= 1-.31*exp(-dot(commissure,commissure))+.047*lipEdge-.034*striation;
float seed = AtlasRow.z;
float2 offset = seed*float2(11.7,7.43);
// Retain larger pigment variations at dialogue distance after the
// smaller pores mip out. Pin the pattern to the animated face chart.
float2 spotUV=st*.18+seed*.19;
float2 t=frac(spotUV);
t=t*t*(3.-2.*t);
float4 j=floor(spotUV).xyxy+float4(0,0,1,1);
float4 m=frac(j.xzxz*.1031), k=frac(j.yyww*.103);
float4 b=frac(j.xzxz*.0973);
float4 d=m*(k+33.33)+k*(b+33.33)+b*(m+33.33);
float4 v=frac((m+k+2.*d)*(b+d));
float bloom=lerp(lerp(v.x,v.y,t.x),lerp(v.z,v.w,t.x),t.y)-.5;
float mottled=bloom*.78*fine*(.052+.032*cheek+.017*AtlasRow.x);
pigment*=1.+float3(.69,1.13,1.18)*mottled*(1.-.75*lip);
float2 cell = float2(.38*st.x+.212*st.y,-.21*st.x+.384*st.y)+offset;
float3 hash = frac(floor(cell).xyx*float3(.1031,.1030,.0973));
hash += dot(hash,hash.yzx+33.33);
float3 grit = frac((hash.xxy+hash.yzz)*hash.zyx);
float2 local = frac(cell)-.23-.54*grit.xy;
float spot = saturate(1-dot(local,local)*5.6);
float cluster = .57+.31*sin(st.x*.114+seed)*cos(st.y*.17);
float scatter = Traits.x*cheek*spot*smoothstep(.53,.96,grit.z)*cluster*fine;
float mark = 1-smoothstep(Mole.z*.32,Mole.z+max(.47,pixel*.41),length(st-Mole.xy));
mark *= step(.2,Mole.z)*(1-smoothstep(1.3,6.5,pixel));
pigment *= lerp(float3(1,1,1),float3(.16,.082,.049),saturate(.78*mark+.84*scatter));
float2 chin = st-float2(611,0);
float2 jaw = float2(st.x-551,u-105)/float2(54,56);
float2 moustache = (st-float2(518,0))/float2(9,38);
chin /= float2(33,69);
float growth = exp(-min(dot(chin,chin),min(dot(jaw,jaw),dot(moustache,moustache))));
growth *= Traits.y*(1-lip);
pigment *= lerp(float3(1,1,1),float3(.722,.782,.83),growth);
pigment *= 1-.32*growth*spot*fine;
float seam = exp2(-.0108*(st.x-555)*(st.x-555));
float fibre = sin(st.y*4.7+.4*sin(st.x*.22)+st.y*st.x*.0049)*fine;
float3 vermilion = lerp(float3(.989,.905,.887),float3(1.027,.552,.658),Traits.z);
float stain=smoothstep(.0,.89,1.-abs(arch))*(.08+.72*Traits.z)*(.52+.48*frac(AtlasRow.z*.617));
vermilion*=lerp(float3(1,1,1),float3(1.075,.81,.865),stain);
pigment *= lerp(float3(1,1,1),vermilion*(.956+.049*fibre-.22*seam+.094*wet),lip);
float liner = exp2(-.183*(st.x-lid)*(st.x-lid))*edges;
float2 trough = float2(st.x-438,u-74)/float2(10,28);
float2 corner = float2(st.x-413,u-53.5)/float2(4,3);
float outside = smoothstep(55.,86.,u);
float tail = (1.-smoothstep(85.,92.,u))*smoothstep(76.,83.,u);
float edge = st.x-lid+18.*tail*outside;
float wing = exp(-.186*edge*edge)*tail;
pigment *= 1-(.24+.246*Traits.z)*max(liner*(.74+.51*outside),wing)-(.082+.026*AtlasRow.x)*pull;
pigment *= lerp(float3(1,1,1),float3(.77,.43,.42),.62*exp(-dot(corner,corner))+.41*water);
pigment *= 1-float3(.12,.153,.14)*exp(-dot(trough,trough))*(.42+.104*AtlasRow.x);
return saturate(pigment*(1.-.095*Drizzle.z));
"""
)

SKIN_RELIEF = (
    SKIN_ZONES
    + """
float gain = 1.21+.05*AtlasRow.x+.71*pull;
float2 ridges=(DetailMap.rg-.5)*float2(.85,-.85)*grain;
ridges+=float2(.069*lipEdge,.045*arch*lipEdge-.081*striation);
ridges+=float2(-Drizzle.y,Drizzle.x)*1.38*(1.-.71*lip-.53*socket);
gain = lerp(1,gain,fine);
return normalize(float3(PoreMap.xy*gain+ridges,max(.48,PoreMap.z)));
"""
)

SKIN_ROUGHNESS = (
    SKIN_ZONES
    + """
float local = .043*(PoreMap.x+PoreMap.y)*fine+.346*pore;
float2 tip=float2(st.x-465.,u-6.)/float2(29.,11.);
float2 forehead=float2(st.x-340.,u-13.)/float2(31.,62.);
float2 cheekbone=float2(st.x-458.+.24*(u-90.),u-90.)/float2(18.,39.);
float oil=.041*exp(-dot(tip,tip))+.069*exp(-dot(cheekbone,cheekbone))
         +.047*exp(-dot(forehead,forehead));
float3 id=frac(AtlasRow.zzz*float3(.1031,.103,.0973)+float3(.0,.53,.0));
id+=dot(id,id.yzx+33.33);
float finish=.75+.42*frac((id.x+id.y)*id.z);
local-=oil*finish;
local+=.024*noseWing-.018*lipEdge-.01*striation;
float dry=clamp(Amount+local-.093*wet-.158*water+.028*pull,.259,.64);
return max(.20,dry-.16*Drizzle.z);
"""
)


def import_cast(ue, tools, assets, edit, package, get_texture):
    prop = ue.MaterialProperty
    # Keep the source alpha for the lashes, brows and outer hair cards.
    for file in ("Portrait", "Cloth", "Epidermis", "Transit"):
        tex = get_texture("Cast/" + file + ".png", False)
        tex.set_editor_property(
            "compression_settings", ue.TextureCompressionSettings.TC_BC7
        )
        if file == "Epidermis":
            # Keep four independent linear channels in the PC texture.
            tex.set_editor_property("srgb", False)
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

        def custom(code, pins, y, scalar=False, pair=False):
            n = node(ue.MaterialExpressionCustom, -630, y)
            fields = []
            for field in pins:
                pin = ue.CustomInput()
                pin.set_editor_property("input_name", field)
                fields.append(pin)
            n.set_editor_property("inputs", fields)
            n.set_editor_property(
                "output_type",
                ue.CustomMaterialOutputType.CMOT_FLOAT1
                if scalar
                else ue.CustomMaterialOutputType.CMOT_FLOAT2
                if pair
                else ue.CustomMaterialOutputType.CMOT_FLOAT3,
            )
            n.set_editor_property("code", code)
            for pin, (source, channel) in pins.items():
                wire(source, n, channel, pin)
            return n

        def surface(code, texture, tint, uv=None):
            pins = {
                "SurfaceMap": (texture, ""),
                "CastTint": (tint, ""),
                "Amount": (tint, "A"),
            }
            if uv is not None:
                pins["Chart"] = (uv, "")
            return custom(code, pins, 60)

        def primitive(key, offset, y):
            p = node(ue.MaterialExpressionVectorParameter, -1530, y)
            p.set_editor_property("parameter_name", "Cast" + key)
            p.set_editor_property("use_custom_primitive_data", True)
            p.set_editor_property("primitive_data_index", offset)
            return p, ""

        def raincoat(base, roughness):
            coords = {}
            for index, key in enumerate(("Chart", "BindYZ", "BindX")):
                uv = node(ue.MaterialExpressionTextureCoordinate, -1290, 1920 + 175 * index)
                uv.set_editor_property("coordinate_index", index)
                coords[key] = (uv, "")
            weather = primitive("Weather", 16, 2420)
            bind = {"BindYZ": coords["BindYZ"], "BindX": coords["BindX"]}
            state = custom(
                FABRIC_RAIN,
                {**bind, "Weather": weather, "Coat": primitive("Coat", 4, 2620)},
                2140,
            )
            layers = {}
            planes = (
                ("Front", "yz", "State.x", 0),
                ("Side", "xz", "State.y", 11),
                ("Top", "xy", "max(0.,1.-State.x-State.y)", 23),
            )
            for index, (key, plane, weight, salt) in enumerate(planes):
                head = f"""
                float2 FilmUV=float3(BindX.x,BindYZ).{plane};
                float FilmSeed=Weather.y+{salt}., FilmClock=Weather.z;
                float FilmGain=State.z*.77*{weight};
                const bool FilmVertical={'false' if key=='Top' else 'true'};
                """
                bead = custom(
                    head + _DROPS,
                    {**bind, "Weather": weather, "State": (state, "")},
                    2450 + index * 310,
                )
                layers[key] = (bead, "")
            drizzle = custom(FABRIC_FRAME, {**coords, **layers}, 3300)
            response = {"State": (state, ""), "Drizzle": (drizzle, "")}
            if label == "Cloth":
                normal = custom(
                    "return normalize(PoreMap+float3(Drizzle.xy*1.3,0.));",
                    {"PoreMap": (sample("ClothNormal", True), ""), "Drizzle": (drizzle, "")},
                    3500,
                )
                wire(normal, prop.MP_NORMAL)
            wet = custom(
                "return min(Amount,max(.095,Amount*(1.-.31*State.z)-.33*Drizzle.z));",
                {**response, "Amount": roughness},
                3670,
                scalar=True,
            )
            wire(wet, prop.MP_ROUGHNESS)
            return custom(
                "return Dye*(1.-.37*State.z-.12*Drizzle.z);",
                {**response, "Dye": (base, "")},
                3810,
            )

        def skin(albedo, paint):
            # Primitive data uses four floats per parameter. The fourth
            # component is reserved so the connections below are float3.
            row = node(ue.MaterialExpressionTextureCoordinate, -1430, 950)
            normal = sample("SkinNormal", True)
            pins = {"Chart": (row, ""), "Creases": (albedo, "A")}
            for i, key in enumerate(("Traits", "Mole", "AtlasRow", "Folds", "Weather")):
                pins[key] = primitive(key, i * 4, 1170 + 240 * i)
            weights = {k: pins[k] for k in ("Chart", "AtlasRow", "Weather")}
            pins["Drizzle"] = (custom(FACE_RAIN, weights, 2370), "")
            del pins["Weather"]
            # Keep the texture outside the custom expression. Unreal
            # chooses the mip from the animated face's UV derivatives.
            detail = node(ue.MaterialExpressionTextureSample, -880, 1830)
            detail.set_editor_property(
                "texture", get_texture("Cast/Epidermis.png", False)
            )
            detail.set_editor_property(
                "sampler_type", ue.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR
            )
            coords = custom(
                EPIDERMIS_UV,
                {"Chart": pins["Chart"], "AtlasRow": pins["AtlasRow"]},
                1910,
                pair=True,
            )
            wire(coords, detail, pin="")
            pins["DetailMap"] = (detail, "")
            zones = {k: v for k, v in pins.items() if k not in ("Traits", "Mole")}
            pins["Blood"] = (detail, "A")
            zones["PoreMap"] = (normal, "")
            wire(custom(SKIN_RELIEF, zones, 680), prop.MP_NORMAL)
            wire(
                custom(
                    SKIN_ROUGHNESS, {**zones, "Amount": (paint, "A")}, 1380, scalar=True
                ),
                prop.MP_ROUGHNESS,
            )
            return custom(
                SKIN_ALBEDO,
                {**pins, "SurfaceMap": (albedo, ""), "CastTint": (paint, "")},
                70,
            )

        def hair_mask(albedo, paint):
            # Amount < .4 marks the extra analytic ribbons. Above .6 it
            # carries distance from an open boundary of the stock cut.
            chart = node(ue.MaterialExpressionTextureCoordinate, -1190, 1160)
            threshold = custom(
                """
                if(Amount<.4){
                    float tip=1-smoothstep(.61,1,Chart.y);
                    float beam=saturate(1-abs(Chart.x*2-1)*1.28);
                    return (.19+.74*beam)*smoothstep(0,.115,Chart.y)*tip;
                }
                float2 p=Chart*4096.;
                float a=Density;
                if(p.y>3946.&&p.x<2065.){
                    float t=saturate((p.y-3948.5)/127.);
                    float axis=frac((p.x-16.)/128.);
                    a*=smoothstep(0,.15,min(axis,1-axis))
                        *smoothstep(0,.079,t)*(1-smoothstep(.64,.987,t));
                }
                float fray=saturate((Amount-.65)/.34);
                return a*(1-smoothstep(.19,1.16,fray));
                """,
                {
                    "Chart": (chart, ""),
                    "Amount": (paint, "A"),
                    "Density": (albedo, "A"),
                },
                1280,
                scalar=True,
            )
            wire(threshold, prop.MP_OPACITY_MASK)
            gloss = custom(
                """
                // R contains fibre value and the other channels encode flow.
                // The normal alpha channel is also used by the edge ribbons.
                float cut=Amount<.4?.45:Amount>.60?.48:Amount;
                float lamp=smoothstep(.086,.61,SurfaceMap.r);
                float relief=Amount<.4?0.:(.094-.122*lamp);
                return clamp((cut+relief)*(1.-.291*Weather.x),.23,.76);
                """,
                {
                    "Amount": (paint, "A"),
                    "SurfaceMap": (albedo, ""),
                    "Weather": primitive("Weather", 16, 2280),
                },
                1570,
                scalar=True,
            )
            wire(gloss, prop.MP_ROUGHNESS)
            bump = custom(
                "return Amount<.4?float3(0,0,1):PoreMap;",
                {"PoreMap": (sample("SkinNormal", True), ""), "Amount": (paint, "A")},
                660,
            )
            wire(bump, prop.MP_NORMAL)

        paint = node(ue.MaterialExpressionVertexColor, -1330, 340)
        base = paint
        if label in ("Skin", "Eyes", "Fringe", "Hair"):
            albedo = sample("Portrait")
            if mask:
                mat.set_editor_property(
                    "opacity_mask_clip_value", 0.30 if label == "Hair" else 0.23
                )
                if label == "Hair":
                    mat.set_editor_property("dither_opacity_mask", True)
                    hair_mask(albedo, paint)
                else:
                    wire(albedo, prop.MP_OPACITY_MASK, "A")
                base = surface(
                    """
                    if(Amount<.4)return CastTint.rgb;
                    float3 pigment=CastTint.rgb;
                    float silver=smoothstep(.105,.35,pigment.r);
                    float lum=dot(pigment,float3(.2126,.7152,.0722));
                    float bright=pow(max(SurfaceMap.r,1.e-6),1./2.2);
                    bright=lerp(bright,smoothstep(.22,.91,bright),.42*silver);
                    float thin=smoothstep(.36,.98,bright);
                    float3 dusk=lum*float3(1.036,.988,.959);
                    pigment=lerp(dusk,pigment,.41+.52*thin+.07*silver);
                    return saturate(pigment*(.135+(.003*silver)+(1.69+.60*silver)*bright*bright));
                    """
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
                    // The tongue, tear rim and teeth share this draw.
                    // Dentin scatters more light than the painted gums.
                    if(Amount>.24 && Amount<.32) {
                        float enamel=smoothstep(.15,.70,SurfaceMap.g/max(.01,SurfaceMap.r));
                        float3 ivory=lerp(float3(.625,.585,.529),SurfaceMap.rgb,.36);
                        float3 gum=SurfaceMap.rgb*float3(.63,.59,.53);
                        return lerp(gum,ivory,enamel)*CastTint.rgb;
                    }
                    // Tear film is below the duct's UV strip. Its low
                    // roughness catches the same highlights as the cornea.
                    if (Amount>.15 && Amount<.204 && Chart.y*4096.<3000.) {
                        float t = saturate((Chart.x*4096.-2100.)/64.);
                        float v = saturate((Chart.y*4096.-2968.)/28.16);
                        float seam = 1.-smoothstep(.03,.13,abs(t+.14*(v-.5)-.63));
                        float ridge = 1.-smoothstep(.02,.15,abs(t+.19*(v-.5)-.815));
                        float moist = (.69+.31*sin(3.14159*v))*(1.-.16*seam);
                        return (CastTint.rgb+float3(.058,.042,.039)*ridge)*moist;
                    }
                    if(Amount>=.15) return SurfaceMap.rgb*CastTint.rgb;
                    // The iris rotates. The socket and its shadow do not.
                    bool flip = CastTint.b>=.495;
                    float side = flip ? 1. : -1.;
                    float visibility = saturate((CastTint.b-(flip?.5:0.))/.48);
                    float2 socket = CastTint.rg-.5;
                    float2 p = (Chart*4096.0 - float2(4.0,2788.0))/760.0;
                    p -= flip ? float2(.295,.704) : float2(.704,.296);
                    float slope = side*.13;
                    float lateral = socket.x-slope*socket.y;
                    float top = socket.y+slope*socket.x-.12*abs(socket.x);
                    // The upper lid tracks the iris. Recover vertical
                    // gaze from the animated chart and the fixed socket,
                    // removing the per-side atlas registration in eyeShift.
                    float2 offset = p-socket;
                    float up = offset.y+slope*offset.x-.0038*side;
                    float rise = clamp(.068+4.72*up,0.,.225);
                    float upper = .21+.79*smoothstep(-.068,.039,top+.142*rise);
                    float lower = 1.-.27*smoothstep(.038,.125,socket.y+slope*socket.x);
                    p = float2(p.x-slope*p.y,-.914*(p.y+slope*p.x));
                    float r = length(p);
                    float aa=min(.041,.36*length(fwidth(p)));
                    float hue=saturate((Amount-.099)/.039);
                    float radius=.100+.0055*hue;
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
                    float3 sclera=lerp(float3(.426,.393,.364),SurfaceMap.rgb,.32);
                    sclera*=1.-float3(.33,.55,.51)*smoothstep(.1,.224,abs(lateral));
                    sclera*=1.-float3(.22,.482,.498)*smoothstep(.129,.205,-side*lateral);
                    float rim=smoothstep(radius-.003-aa,radius+.006+aa,r)
                             *(1.-smoothstep(radius+.007,radius+.034+aa,r));
                    sclera*=1.-float3(.32,.26,.218)*rim;
                    return lerp(sclera,iris,outer)*visibility*upper*lower;
                    """,
                    albedo,
                    paint,
                    uv,
                )
            else:
                base = skin(albedo, paint)
            if label == "Skin":
                subsurface = node(ue.MaterialExpressionConstant3Vector, -860, 990)
                subsurface.set_editor_property(
                    "constant", ue.LinearColor(0.52, 0.165, 0.078, 1.0)
                )
                wire(subsurface, prop.MP_SUBSURFACE_COLOR)
                wire(value(0.73, 1140), prop.MP_OPACITY)
            if label == "Hair":
                # Atlas GB stores the gradient as a double angle. Recover
                # the sRGB pair before decoding. Grayscale swatches are the
                # explicitly combed ribbons whose fibres already follow V.
                strand = surface(
                    """
                    if(Amount<.4)return float3(0.,1.,0.);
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
        elif label == "Solid":
            # The body has its own CPD bank, separate from the face. Update
            # the trip once per body tick without streaming a new colour or
            # texture for each vertex of the screen. The two independent
            # lookups keep their gradients intact across the scrolling seam.
            chart = node(ue.MaterialExpressionTextureCoordinate, -1310, 1060)
            trip = node(ue.MaterialExpressionVectorParameter, -1530, 1280)
            trip.set_editor_property("parameter_name", "CastTrip")
            trip.set_editor_property("use_custom_primitive_data", True)
            trip.set_editor_property("primitive_data_index", 0)
            pins = {"Chart": (chart, ""), "Trip": (trip, "")}

            def journey(band, y):
                coord = custom(
                    """
                    float2 mm=(Chart-.5)*float2(100,250);
                    float u=.25*Trip.z+.125+mm.x/256.;
                    float band="""
                    + band
                    + """;
                    return float2(u,(band-mm.y)/256.);
                    """,
                    pins,
                    y,
                    pair=True,
                )
                ticket = sample("Transit")
                wire(coord, ticket, pin="")
                return (ticket, "")

            route = custom(
                """
                if (Amount>.066 || Trip.x<=0.) return float3(0,0,0);
                float y=(Chart.y-.5)*250.;
                float3 ink=(y>39. || y< -59.) ? FixedInk : StopInk;
                return ink*Trip.x;
                """,
                {
                    **pins,
                    "Amount": (paint, "A"),
                    "FixedInk": journey("mm.y>0.?72.:169.", 1510),
                    "StopInk": journey("96.+19.*Trip.y", 1850),
                },
                920,
            )
            wire(route, prop.MP_EMISSIVE_COLOR)
        elif label == "Gear":
            base = multiply(sample("Cloth"), paint, -640, 0)

        if glass:
            wire(value(0.07, 930), prop.MP_OPACITY)
        if label == "Signal":
            wire(multiply(paint, value(1.9, 500), -320, 0), prop.MP_EMISSIVE_COLOR)
        else:
            if label == "Cloth":
                # CastSections packs four dye responses. The fractional
                # part retains a separate roughness for each fabric.
                scale = node(ue.MaterialExpressionMultiply, -750, 980)
                wire(paint, scale, "A", "A")
                wire(value(4.0, 1150), scale, pin="B")
                fraction = node(ue.MaterialExpressionFrac, -370, 980)
                wire(scale, fraction, pin="")
                base = raincoat(base, (fraction, ""))
            elif label in ("Gear", "Solid"):
                base = raincoat(base, (paint, "A"))
            elif label not in ("Skin", "Hair"):
                wire(paint, prop.MP_ROUGHNESS, "A")
            wire(base, prop.MP_BASE_COLOR)
            spec = {
                "Skin": 0.36,
                "Eyes": 0.39,
                "Cloth": 0.28,
                "Hair": 0.39,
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
