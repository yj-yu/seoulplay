"""Run from the SeoulPlay Editor Python commandlet, sharing texture import helpers."""


def granite_pavement(node, wire, color):
    # RGB stores linear diffuse gain / 2 and the east / south slopes.
    # Keep the roughness channel separate so it is never gamma corrected.
    uv = node(ue.MaterialExpressionTextureCoordinate, -1460, 40)
    scale = node(ue.MaterialExpressionMultiply, -1220, 240)
    scale.set_editor_property("const_b", 16.0)
    wire(uv, scale, port="A")
    rock = node(ue.MaterialExpressionTextureSample, -970, 240)
    rock.set_editor_property("texture", get_texture("Granite.png", False))
    rock.set_editor_property(
        "sampler_type", ue.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR
    )
    wire(scale, rock, port="UVs")
    point = node(ue.MaterialExpressionWorldPosition, -1220, 480)
    rain = node(ue.MaterialExpressionScalarParameter, -980, 630)
    rain.set_editor_property("parameter_name", "Wetness")
    rain.set_editor_property("default_value", 0.0)

    # UV is local to a 500 m tile. 625 columns, 1,250 rows and 320
    # mineral repeats are all integral, including the running-bond offset.
    slab = """
        float2 metres = StoneUV*25.0;
        float2 aa = max(fwidth(metres)*.56, .0001);
        float2 p = metres*float2(1.25,2.5);
        p.x += .5*fmod(floor(p.y),2.);
        float2 local = frac(p)-.5;
        float3 h = frac(floor(p).xyx * float3(.1031,.103,.0973));
        h += dot(h,h.yzx+33.33);
        float id = frac((h.x+h.y)*h.z);
        float3 tone = pow(max(PavingTint.rgb,.0001),1./2.2);
        float delta = max(tone.r,max(tone.g,tone.b))-min(tone.r,min(tone.g,tone.b));
        float hard = 1.-smoothstep(.09,.13,delta);
        float3 Stone=PavingTint.rgb, Tone=tone, Grain=Rock.rgb;
        float2 Local=metres, Site=float2(PointCM.y,-PointCM.x)*.01;
        float Hard=hard, Rain=Wetness, Foot=max(aa.x,aa.y)/.56;
    """
    slab += landmark_body("park")
    slab += """
        hard=Hard;
        float fine = (1.-smoothstep(.02,.14,max(aa.x,aa.y)))*hard;
        float chips = saturate(.6-Rock.r);
        float2 edge = (.5-abs(local))*float2(.8,.4)-.006*chips;
        float2 joint = (1.-smoothstep(.001-aa,.005+aa,edge))*min(1.,.005/aa);
        float grout = max(joint.x,joint.y);
        float film = hard*saturate(Wetness)*(1.-.91*grout*fine)
            *saturate(.97-.32*id+.28*(.7-Dryness));
    """

    def finish(slot, code, order, scalar=False):
        fx = node(ue.MaterialExpressionCustom, -550, order * 340)
        inputs = (
            ("StoneUV", uv, ""),
            ("PointCM", point, ""),
            ("Rock", rock, ""),
            ("Dryness", rock, "A"),
            ("PavingTint", color, ""),
            ("Wetness", rain, ""),
        )
        pins = []
        for name, _, _ in inputs:
            pin = ue.CustomInput()
            pin.set_editor_property("input_name", name)
            pins.append(pin)
        fx.set_editor_property("inputs", pins)
        types = ue.CustomMaterialOutputType
        fx.set_editor_property(
            "output_type", types.CMOT_FLOAT1 if scalar else types.CMOT_FLOAT3
        )
        fx.set_editor_property("code", slab + code)
        for name, src, channel in inputs:
            wire(src, fx, channel, name)
        wire(fx, slot)

    finish(
        prop.MP_BASE_COLOR,
        """
        float dirt = 1.-smoothstep(.002,.048,min(edge.x,edge.y));
        float3 tint = lerp(float3(.87,.95,1.03),float3(1.045,1.,.963),id);
        float dust = .804+.23*id-.157*dirt;
        float gain = clamp(Rock.r*1.04+.48,.45,1.54);
        float3 color = lerp(float3(1.,1.,1.),gain*tint*dust*(1.-.84*grout),fine);
        return Stone*color*(1.-.24*hard*Wetness-.35*film);
    """,
        0,
    )
    finish(
        prop.MP_NORMAL,
        """
        float2 bevel = smoothstep(.001-aa,.004+aa,edge)
            *(1.-smoothstep(.005-aa,.010+aa,edge))*min(1.,.006/aa);
        float2 slope = (Rock.gb*2.-1.)*(.68-.61*film);
        slope += sign(local)*bevel*.39*(1.-.37*film);
        return normalize(float3(slope*fine,1.));
    """,
        1,
    )
    finish(
        prop.MP_ROUGHNESS,
        """
        return lerp(lerp(.82,Dryness,fine),.085,film);
    """,
        2,
        scalar=True,
    )


def shop_projection(node, wire, color):
    """Compile the same metre-scale glass projection in UE and Desktop."""
    atlas = node(ue.MaterialExpressionTextureObject, -1220, 240)
    atlas.set_editor_property("texture", get_texture("Shoprooms.png", False))
    atlas.set_editor_property("sampler_type", ue.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    lanterns = node(ue.MaterialExpressionTextureObject, -1220, 70)
    lanterns.set_editor_property("texture", get_texture("QuarterSigns.png", False))
    lanterns.set_editor_property("sampler_type", ue.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    transit = node(ue.MaterialExpressionTextureObject, -1220, -100)
    transit.set_editor_property("texture", get_texture("NightStops.png", False))
    transit.set_editor_property("sampler_type", ue.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    room = node(ue.MaterialExpressionCustom, -380, 145)
    parameters = {
        "ShopAtlas": atlas,
        "Lanterns": lanterns,
        "N42Map": transit,
        "Store": color,
        "Pane": node(ue.MaterialExpressionTextureCoordinate, -1220, 420),
        "SurfaceToEye": node(ue.MaterialExpressionCameraVectorWS, -1220, 580),
        "SurfaceNormal": node(ue.MaterialExpressionPixelNormalWS, -1220, 740),
        "DistanceCm": node(ue.MaterialExpressionPixelDepth, -1220, 900),
        "WetClock": node(ue.MaterialExpressionTime, -1220, 1900),
    }
    # Do the absolute-position operation with material nodes so that LWC
    # precision applies even on the far side of the city. The custom body
    # receives only a small, scalar pane radius in centimetres.
    staff = node(ue.MaterialExpressionTextureObjectParameter, -1220, 2010)
    staff.set_editor_property("parameter_name", "StaffImage")
    staff.set_editor_property("texture", get_texture("Shoprooms.png", False))
    staff.set_editor_property("sampler_type", ue.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    center = node(ue.MaterialExpressionVectorParameter, -1800, 2280)
    center.set_editor_property("parameter_name", "StaffCenter")
    radius = node(ue.MaterialExpressionDistance, -1220, 2280)
    wire(node(ue.MaterialExpressionWorldPosition, -1800, 2160), radius, port="A")
    wire(center, radius, port="B")
    parameters["StaffImage"] = staff
    parameters["StaffRadius"] = radius

    for i, name in enumerate(("Night", "Wetness", "StaffVisible", "StaffOffset", "StaffCode")):
        p = node(ue.MaterialExpressionScalarParameter, -1220, 1060 + 165 * i)
        p.set_editor_property("parameter_name", name)
        p.set_editor_property("default_value", 0.0)
        parameters[name] = p

    pins = []
    for name in parameters:
        pin = ue.CustomInput()
        pin.set_editor_property("input_name", name)
        pins.append(pin)
    room.set_editor_property("inputs", pins)
    room.set_editor_property("output_type", ue.CustomMaterialOutputType.CMOT_FLOAT3)
    body = (ROOT / "Desktop/shaders/shoproom.glsl").read_text(encoding="utf8")
    body = body.replace('#include "atrium.glsl"', (ROOT / "Desktop/shaders/atrium.glsl").read_text(encoding="utf8"))
    for source, target in (
        ("vec2", "float2"),
        ("vec3", "float3"),
        ("vec4", "float4"),
        ("mix(", "lerp("),
        ("fract(", "frac("),
        ("READ_TRANSIT(", "Texture2DSampleLevel(N42Map,N42MapSampler,"),
        ("READ_LANTERN(", "Texture2DSampleLevel(Lanterns,LanternsSampler,"),
        ("READ_SHOP(", "Texture2DSampleLevel(ShopAtlas,ShopAtlasSampler,"),
    ):
        body = body.replace(source, target)

    # CaptureSource SCS_SceneColorHDR returns inverse opacity in alpha.
    # Composite against the rear of the shop before the two nearer shelves.
    marker = "#ifdef SHOP_WORKERS"
    if body.count(marker) != 1:
        raise RuntimeError("Shop counter insertion point missing")
    body = body.replace(
        marker,
        """
        float expected=length(here-float2(0.,1.59));
        if(StaffVisible>.001 && abs(StaffRadius*.01-expected)<.055 &&
           abs(bytesIn.y*256.+bytesIn.z-StaffCode)<.5){
            float2 wall=here+slope*endAt;
            float side=wall.x-StaffOffset;
            float shade=.18*exp(-2.3*side*side-1.82*(wall.y-1.19)*(wall.y-1.19));
            shade+=.74*exp(-6.8*side*side-8.1*(endAt-3.756)*(endAt-3.756))*
                        (1.-smoothstep(.0,.12,wall.y));
            inside*=1.-StaffVisible*shade;
            float2 spot=here+slope*3.756;
            float2 coord=(spot-float2(StaffOffset,1.05))/float2(1.72,-2.28)+.5;
            if(endAt>3.756 && all(coord>=0.) && all(coord<=1.)){
                float4 actor=Texture2DSampleLevel(StaffImage,StaffImageSampler,coord,0.);
                float cover=saturate(1.-actor.a);
                float trim=smoothstep(.0,.06,min(coord.x,1.-coord.x));
                float power=StaffVisible*trim;
                float3 light=max(0.,actor.rgb)/max(.001,cover);
                light=1.34*light/(1.+light);
                light*=.48+.52*smoothstep(.58,1.61,spot.y);
                inside=lerp(inside,light,cover*power);
            }
        }
        """
        + marker,
    )

    # The streamed X/Y axes are north/east. Recover the sign of the
    # outward normal on two-sided quads before projecting the local ray.
    room.set_editor_property(
        "code",
        """
        float3 v=normalize(SurfaceToEye);
        float3 n=normalize(SurfaceNormal);
        n*=dot(v,n)<0.?-1.:1.;
        float3 Sight=float3(dot(v.xy,float2(n.y,-n.x)),v.z,dot(n,v));
        float DistanceM=max(.05,DistanceCm*.01);
        float Rain=Wetness;
        #define SHOP_FINISH(c,a) ((c)*(1.-saturate(a)))
        """
        + body
        + "\n#undef SHOP_FINISH\n",
    )
    for name, source in parameters.items():
        wire(source, room, port=name)
    wire(room, prop.MP_EMISSIVE_COLOR)


def landmark_body(stem):
    """Share surface dimensions, park cover and lighting with the PC renderer."""
    body = (ROOT / f"Desktop/shaders/{stem}.glsl").read_text(encoding="utf8")
    for source, target in (
        ("vec2", "float2"),
        ("vec3", "float3"),
        ("vec4", "float4"),
        ("mix(", "lerp("),
        ("fract(", "frac("),
        ("atan(", "atan2("),
    ):
        body = body.replace(source, target)
    return body


def cut_stone(node, wire, vertex, chart, rain):
    """Compute the shared landmark albedo and height once per pixel on Solid."""
    point = node(ue.MaterialExpressionWorldPosition, -2320, -970)
    grain = node(ue.MaterialExpressionTextureObject, -2320, -780)
    grain.set_editor_property("texture", get_texture("Granite.png", False))
    grain.set_editor_property("sampler_type", ue.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)

    def expression(x, y, shape, inputs, code):
        n = node(ue.MaterialExpressionCustom, x, y)
        pins = []
        for name in inputs:
            pin = ue.CustomInput()
            pin.set_editor_property("input_name", name)
            pins.append(pin)
        n.set_editor_property("inputs", pins)
        n.set_editor_property("output_type", shape)
        n.set_editor_property("code", code)
        for name, src in inputs.items():
            wire(src, n, "A" if name == "FaceId" else "", name)
        return n

    surface = expression(
        -1640,
        -1060,
        ue.CustomMaterialOutputType.CMOT_FLOAT4,
        {
            "FaceId": vertex,
            "LinearPaint": vertex,
            "LensUV": chart,
            "Wetness": rain,
            "PointCM": point,
            "Mineral": grain,
        },
        """
        int Design=(int)round(255.*FaceId);
        if (Design<2 || Design>15) return float4(LinearPaint,0.);
        float3 Site=float3(PointCM.y,-PointCM.x,PointCM.z)*.01;
        float3 area=cross(ddx(Site),ddy(Site));
        float3 Axis=area*rsqrt(max(1.e-20,dot(area,area)));
        float Pixel=max(.00072,sqrt(length(area)));
        float2 plane=abs(Axis.z)>.69?Site.xy:abs(Axis.y)>abs(Axis.x)?Site.xz:Site.yz;
        float Grain=Texture2DSampleLevel(Mineral,MineralSampler,plane*.71,clamp(log2(Pixel*600.),0.,9.)).r;
        float3 Paint=sqrt(max(LinearPaint,0.));
        float Rain=Wetness;
        float HandCut=step(115.9,LensUV.x);
        """
        + landmark_body("masonry"),
    )
    normal = expression(
        -650,
        -1040,
        ue.CustomMaterialOutputType.CMOT_FLOAT3,
        {"CutStone": surface, "PointCM": point},
        """
        // Solve the two screen derivatives for slope along the actual
        // tangent frame. The old terrain, glass and props remain flat.
        float3 dx=ddx(PointCM)*.01, dy=ddy(PointCM)*.01;
        float3 T=Parameters.TangentToWorld[0].xyz, B=Parameters.TangentToWorld[1].xyz;
        float2 px=float2(dot(dx,T),dot(dx,B)),py=float2(dot(dy,T),dot(dy,B));
        float det=px.x*py.y-px.y*py.x;
        float2 slope=(ddx(CutStone.a)*float2(py.y,-py.x)+ddy(CutStone.a)*float2(-px.y,px.x))
                     *sign(det)/max(abs(det),1.e-8);
        return normalize(float3(-slope*min(.9,.64/max(.001,length(slope))),1.));
        """,
    )
    wire(normal, prop.MP_NORMAL)
    return surface


def street_trees(node, wire, paint):
    """Use StreetTree's ring and square coordinates in the existing Solid section."""
    chart = node(ue.MaterialExpressionTextureCoordinate, -1280, -620)
    rain = node(ue.MaterialExpressionScalarParameter, -1280, -420)
    rain.set_editor_property("parameter_name", "Wetness")
    rain.set_editor_property("default_value", 0.0)

    finish = cut_stone(node, wire, paint, chart, rain)

    def layer(body, output, y, scalar=True):
        surface = node(ue.MaterialExpressionCustom, -660, y)
        inputs = []
        sources = {"LensUV": chart, "Wetness": rain}
        if not scalar:
            sources["TrimColor"] = finish
        for name in sources:
            pin = ue.CustomInput()
            pin.set_editor_property("input_name", name)
            inputs.append(pin)
        surface.set_editor_property("inputs", inputs)
        shape = ue.CustomMaterialOutputType
        surface.set_editor_property("output_type", shape.CMOT_FLOAT1 if scalar else shape.CMOT_FLOAT3)
        surface.set_editor_property("code", body)
        for name, source in sources.items():
            wire(source, surface, port=name)
        wire(surface, output)

    layer(
        """
        if (LensUV.x > 89.99 && LensUV.x < 105.01) {
            float tag=2.*floor(.5*LensUV.x);
            float2 uv=LensUV-float2(tag,0.);
            float fade=1.-smoothstep(.012,.18,max(fwidth(uv.x),fwidth(uv.y)));
            float warp=sin(uv.x*21.7+sin(uv.y*5.9));
            if(tag==90.){
                float grain=sin(uv.y*80.+warp)*.068+sin(uv.y*173.-warp*5.)*.106;
                return TrimColor.rgb*(.96+grain*fade);
            }
            if(tag==92.)
                return TrimColor.rgb*(.85+.14*fade*cos(uv.y*231.));
            if(tag==94.){
                float rib=sin(uv.x*144.5);
                float dots=smoothstep(.32,.40,frac(uv.x*24.));
                float band=1.-smoothstep(.007,.011,abs(uv.y-.777));
                return lerp(TrimColor.rgb*(.75+.084*fade*rib),float3(.44,.51,.53),band*dots);
            }
            if(tag==96. || tag==98.){
                float grain=frac(sin(dot(floor(uv*89.),float2(44.74,91.39)))*448.71);
                return TrimColor.rgb*(1.+fade*.35*(grain-.5))*(1.-.18*Wetness);
            }
            if(tag==104.)
                return TrimColor.rgb*lerp(.18,1.34,smoothstep(.02,1.,uv.y))*(1.-.19*Wetness);
        }
        float2 q = LensUV - float2(80,0);
        float2 cell = abs(q);
        float edge = max(cell.x,cell.y);
        float aa = clamp(.52*length(fwidth(q)),.002,.12);
        if(edge<=1.01){
            float r=length(q);
            float2 t=abs(frac(q*float2(11.,2.5)+.5)-.5);
            float bars=max(t.x-.146,t.y-.414);
            float holes=(1.-smoothstep(-aa*8.,aa*8.,bars))*smoothstep(.45,.49,r)*(1.-smoothstep(.86,.89,edge));
            float outer=smoothstep(.895,.928,edge)*(1.-smoothstep(.952,.999,edge));
            float lip=1.-smoothstep(.012,.034+aa,abs(r-.426));
            float bolts=1.-smoothstep(.016,.028+aa,length(cell-.921));
            float3 iron=float3(.085,.099,.109)*(1.-holes*.91);
            iron*=.34+.66*smoothstep(.008,.016+aa,min(cell.x,cell.y));
            iron=lerp(iron,float3(.218,.172,.116),max(outer,lip))+.29*bolts;
            float3 mulch=float3(.065,.038,.021)*smoothstep(.134,.49,r);
            return lerp(mulch,iron,smoothstep(.392-aa,.392+aa,r))*(1.-.74*smoothstep(.98-aa,1.,edge))*(1.-.29*Wetness);
        }
        if(abs(LensUV.x-71.5)<.51){
            float rad=6.2831853*(LensUV.x-71.);
            float ridge=sin(rad*13.+1.55*sin(rad*9.+LensUV.y*3.4)+LensUV.y*.9);
            float flakes=cos(rad*38.+.95*sin(LensUV.y*11.5+rad*6.));
            float gain=1.-(.18*ridge+.115*flakes+.13)*(1.-smoothstep(.01,.13,aa));
            float3 rim=lerp(float3(.63,.74,.57),float3(1.,1.,1.),smoothstep(.08,.86,LensUV.y));
            return TrimColor.rgb*gain*rim*(1.-.28*Wetness);
        }
        return TrimColor.rgb;
        """,
        prop.MP_BASE_COLOR,
        -540,
        False,
    )
    layer(
        """
        if(abs(LensUV.x-120.)<.1) return .241;
        if(abs(LensUV.x-121.)<.1) return .436;
        if(abs(LensUV.x-122.)<.1) return .298;
        if(abs(LensUV.x-124.)<.1) return .264;
        if(abs(LensUV.x-90.5)<.51) return .52;
        if(abs(LensUV.x-92.5)<.51) return lerp(.296,.184,Wetness);
        if(abs(LensUV.x-94.5)<.51) return .157;
        if(abs(LensUV.x-96.5)<.51) return lerp(.68,.36,Wetness);
        if(abs(LensUV.x-100.5)<.51) return .38;
        if(abs(LensUV.x-104.5)<.51) return lerp(.63,.28,Wetness);
        if(abs(LensUV.x-106.5)<.51) return .132;
        if(LensUV.x>107.99 && LensUV.x<111.01) return .346;
        return abs(LensUV.x-80.)<1.01?lerp(.51,.24,Wetness):abs(LensUV.x-71.5)<.51?lerp(.92,.66,Wetness):.82;
        """,
        prop.MP_ROUGHNESS,
        -120,
    )
    layer(
        """
        if(abs(LensUV.x-120.)<.1) return .83;
        if(abs(LensUV.x-121.)<.1) return .37;
        if(abs(LensUV.x-122.)<.1) return .74;
        if(abs(LensUV.x-92.5)<.51) return .78;
        return abs(LensUV.x-80.)<1.01?.34*smoothstep(.396,.46,length(LensUV-float2(80.,0.))):0.;
        """,
        prop.MP_METALLIC,
        260,
    )


def shelter_displays(node, wire, tex):
    # Keep all six quads in one section. The even display IDs leave room
    # for a corner U to round to the next integer on half-precision UVs.
    chart = node(ue.MaterialExpressionTextureCoordinate, -1610, 0)
    weather = node(ue.MaterialExpressionScalarParameter, -1610, 180)
    weather.set_editor_property("parameter_name", "Weather")
    weather.set_editor_property("default_value", 0.0)
    uv = node(ue.MaterialExpressionCustom, -1350, 80)
    pins = []
    for name in ("PanelUV", "Weather"):
        pin = ue.CustomInput()
        pin.set_editor_property("input_name", name)
        pins.append(pin)
    uv.set_editor_property("inputs", pins)
    uv.set_editor_property("output_type", ue.CustomMaterialOutputType.CMOT_FLOAT2)
    uv.set_editor_property(
        "code",
        """
        float tag = 2.0 * floor(PanelUV.x * .5);
        float u = clamp(PanelUV.x - tag, .004, .996);
        float v = PanelUV.y;
        if (tag == 22.) {
            // The tall line marker is stored sideways below the appeal sheets.
            float row = (v*4096. - 3584.) / 128.;
            return float2((1. + row)*.5, (3586. + (1. - u)*124.) / 4096.);
        }
        if (tag == 20.) u += 1.;
        if (tag == 16.) v += clamp(round(Weather),0.,3.) * (80. / 4096.);
        return float2(.5*u,v);
        """,
    )
    wire(chart, uv, port="PanelUV")
    wire(weather, uv, port="Weather")
    wire(uv, tex, port="UVs")

    night = node(ue.MaterialExpressionScalarParameter, -1000, -360)
    night.set_editor_property("parameter_name", "Night")
    night.set_editor_property("default_value", 0.0)
    # Dim the boards after sunset so printed white glyphs retain detail.
    gain = node(ue.MaterialExpressionLinearInterpolate, -710, -270)
    gain.set_editor_property("const_a", 1.65)
    gain.set_editor_property("const_b", 0.72)
    wire(night, gain, port="Alpha")
    light = node(ue.MaterialExpressionMultiply, -370, -330)
    wire(tex, light, port="A")
    wire(gain, light, port="B")
    wire(light, prop.MP_EMISSIVE_COLOR)


def cladding(node, wire, vertex, color, tex):
    """Use one aperture for daylight, reflected sky and interior emission."""
    uv = node(ue.MaterialExpressionTextureCoordinate, -1850, -900)
    finish = node(ue.MaterialExpressionCustom, -1470, -680)
    pins = []
    for name in ("WallUV", "FaceId", "Painted", "Aperture"):
        pin = ue.CustomInput()
        pin.set_editor_property("input_name", name)
        pins.append(pin)
    finish.set_editor_property("inputs", pins)
    finish.set_editor_property("output_type", ue.CustomMaterialOutputType.CMOT_FLOAT4)
    finish.set_editor_property(
        "code",
        """
        float Address=round(255.*FaceId);
        float2 BayUV=WallUV*4.;
        float2 Deriv=fwidth(BayUV);
        """
        + landmark_body("elevation"),
    )
    wire(uv, finish, port="WallUV")
    wire(vertex, finish, "A", "FaceId")
    wire(color, finish, port="Painted")
    wire(tex, finish, "A", "Aperture")

    def mask(alpha):
        part = node(ue.MaterialExpressionComponentMask, -1030, -990 if alpha else -770)
        for channel in ("r", "g", "b", "a"):
            part.set_editor_property(channel, (channel == "a") == alpha)
        # The mask has a single unnamed input.
        if not edit.connect_material_expressions(finish, "", part, ""):
            raise RuntimeError("Could not separate the wall finish from the glass aperture")
        return part

    wire(mask(False), prop.MP_BASE_COLOR)
    return mask(True)


def project_bays(node, wire, vertex, glass, office):
    """Project an entire bay through both panes, including a moving office shift."""
    inputs = {
        "WallUV": node(ue.MaterialExpressionTextureCoordinate, -1210, -770),
        "Glazing": glass,
        "FaceId": vertex,
        "NightLevel": node(ue.MaterialExpressionScalarParameter, -1210, -590),
        "SurfaceToEye": node(ue.MaterialExpressionCameraVectorWS, -1210, -410),
        "SurfaceNormal": node(ue.MaterialExpressionPixelNormalWS, -1210, -230),
        "Clock": node(ue.MaterialExpressionTime, -1210, -50),
    }
    inputs["NightLevel"].set_editor_property("parameter_name", "Night")
    inputs["NightLevel"].set_editor_property("default_value", 0.0)
    rooms = node(ue.MaterialExpressionCustom, -410, -450)
    pins = []
    for name in inputs:
        pin = ue.CustomInput()
        pin.set_editor_property("input_name", name)
        pins.append(pin)
    rooms.set_editor_property("inputs", pins)
    rooms.set_editor_property("output_type", ue.CustomMaterialOutputType.CMOT_FLOAT3)
    # In the plane of the wall the camera vector divided by its normal
    # projection varies linearly with position. Take its derivative to
    # recover the sign of the U axis even for reverse-wound footprints.
    setup = """
        float Address=round(255.*FaceId);
        float2 BayUV=WallUV*4.;
        float2 footprint=fwidth(BayUV);
        float Footprint=max(footprint.x,footprint.y);
        float radial=max(.03,abs(dot(SurfaceToEye,SurfaceNormal)));
        float tangentRay=dot(SurfaceToEye,float3(-SurfaceNormal.y,SurfaceNormal.x,0.));
        float across=-tangentRay/radial;
        float polarity=ddx(across)*ddx(WallUV.x)+ddy(across)*ddy(WallUV.x);
        float3 ToViewer=float3(tangentRay*sign(polarity),SurfaceToEye.z,radial);
    """
    setup += "float Office=" + ("1.;" if office else "0.;") + "\n"
    body = landmark_body("bay").replace("Glazing", "(Glazing*Glazing)")
    rooms.set_editor_property("code", setup + body)
    for name, source in inputs.items():
        wire(source, rooms, "A" if name == "FaceId" else "", name)
    return rooms


def add_facade_lights(node, wire, vertex, lights, office):
    """Keep the street and room shaders intact. Both receive the same surveyed lighting as Desktop."""
    pos = node(ue.MaterialExpressionWorldPosition, -1680, 1530)
    camera = node(ue.MaterialExpressionCameraPositionWS, -1680, 1670)
    dist = node(ue.MaterialExpressionDistance, -1270, 1590)
    wire(pos, dist, port="A")
    wire(camera, dist, port="B")
    night = node(ue.MaterialExpressionScalarParameter, -1270, 1720)
    night.set_editor_property("parameter_name", "Night")
    night.set_editor_property("default_value", 0.0)
    inputs = {
        "FaceId": vertex,
        "LinearPaint": vertex,
        "PointCM": pos,
        "SightCM": dist,
        "NightLevel": night,
        "Clock": node(ue.MaterialExpressionTime, -1270, 1850),
    }
    lamp = node(ue.MaterialExpressionCustom, -810, 1520)
    pins = []
    for name in inputs:
        pin = ue.CustomInput()
        pin.set_editor_property("input_name", name)
        pins.append(pin)
    lamp.set_editor_property("inputs", pins)
    lamp.set_editor_property("output_type", ue.CustomMaterialOutputType.CMOT_FLOAT3)
    setup = """
        int Design=(int)round(255.*FaceId);
        float3 Paint=sqrt(max(LinearPaint,0.));
        float3 Site=float3(PointCM.y,-PointCM.x,PointCM.z)*.01;
        float Range=SightCM*.01;
    """
    setup += "float Glass=" + ("1.;" if office else "0.;") + "\n"
    lamp.set_editor_property("code", setup + landmark_body("facade"))
    for name, source in inputs.items():
        wire(source, lamp, "A" if name == "FaceId" else "", name)
    total = node(ue.MaterialExpressionAdd, -230, 930)
    wire(lights, total, port="A")
    wire(lamp, total, port="B")
    wire(total, prop.MP_EMISSIVE_COLOR)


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

    vertex = color = node(ue.MaterialExpressionVertexColor, -1024, 0)
    if texture:
        tex = node(ue.MaterialExpressionTextureSample, -1000, 240)
        tex.set_editor_property("texture", get_texture(texture, False))
        mul = node(ue.MaterialExpressionMultiply, -550, 120)
        wire(color, mul, port="A")
        wire(tex, mul, port="B")
        color = mul
    if key == "M_Metro_Ground":
        granite_pavement(node, wire, color)
    elif key in ("M_Metro_Wall", "M_Metro_Office"):
        glass = cladding(node, wire, vertex, color, tex)
    elif key == "M_Metro_Solid":
        street_trees(node, wire, color)
    elif key == "M_Metro_Shoprooms":
        wire(scalar(0.013, 0), prop.MP_BASE_COLOR)
        shop_projection(node, wire, color)
    else:
        wire(color, prop.MP_BASE_COLOR)
    if key == "M_Metro_Solid":
        # UV.x = -20, -21, -22 marks a red, amber or green LED.
        uv = node(ue.MaterialExpressionTextureCoordinate, -900, 1020)
        phase = node(ue.MaterialExpressionScalarParameter, -900, 1140)
        phase.set_editor_property("parameter_name", "SignalSeconds")
        phase.set_editor_property("default_value", 0.0)
        start = node(ue.MaterialExpressionScalarParameter, -900, 1290)
        start.set_editor_property("parameter_name", "GridLights")
        start.set_editor_property("default_value", 0.0)
        leds = node(ue.MaterialExpressionCustom, -500, 1020)
        pins = []
        for name in ("LensUV", "CycleSeconds", "TrimColor", "GridLights"):
            pin = ue.CustomInput()
            pin.set_editor_property("input_name", name)
            pins.append(pin)
        leds.set_editor_property("inputs", pins)
        leds.set_editor_property("output_type", ue.CustomMaterialOutputType.CMOT_FLOAT3)
        leds.set_editor_property(
            "code",
            """
            if(LensUV.x>=127.9 && LensUV.x<=130.1) {
                if(GridLights>3.5) return float3(.061,3.8,.837);
                return GridLights>LensUV.x-127.95?float3(4.8,.039,.019):float3(0,0,0);
            }
            if(abs(LensUV.x-123.)<.1) return TrimColor.rgb*.52;
            if(abs(LensUV.x-125.)<.1) return TrimColor.rgb*(1.+5.*pow(saturate(cos(CycleSeconds*3.41)),6.));
            if(abs(LensUV.x-102.5)<.51) {
                float rib=.82+.18*smoothstep(.0,.18,abs(frac(LensUV.y*4.)-.5));
                return TrimColor.rgb*2.45*rib;
            }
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
        wire(start, leds, port="GridLights")
        wire(color, leds, port="TrimColor")
        add_facade_lights(node, wire, vertex, leds, False)
    if key == "M_Metro_SeoulTrees":
        material.set_editor_property("blend_mode", ue.BlendMode.BLEND_MASKED)
        material.set_editor_property("opacity_mask_clip_value", 0.42)
        wire(tex, prop.MP_OPACITY_MASK, "A")
    elif key == "M_Metro_Pavilion":
        shelter_displays(node, wire, tex)
    elif key in ("M_Metro_StreetSigns", "M_Metro_Diner"):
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
        office = key == "M_Metro_Office"
        rooms = project_bays(node, wire, vertex, glass, office)
        if office:
            add_facade_lights(node, wire, vertex, rooms, True)
        else:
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
            wire(glass, mix, port="Alpha")
        wire(mix, prop.MP_ROUGHNESS)
    elif key not in ("M_Metro_Ground", "M_Metro_Solid"):
        wire(scalar(rough, 540), prop.MP_ROUGHNESS)
    if key != "M_Metro_Solid":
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
metro_material("M_Metro_Shoprooms", rough=0.146, wet=0.103)
metro_material("M_Metro_Pavilion", "Pavilion.png", rough=0.34)
metro_material("M_Metro_Diner", "Diner.png", rough=0.37)
metro_material("M_Metro_Folios", "Folios.png", rough=0.56)
get_texture("SeoulMap.png", False)
get_texture("PhoneHud.png", False)
