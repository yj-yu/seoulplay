"""Offline visual check of the native mesh dump. Uses OpenGL, not Unreal."""

import os, sys, math, struct, subprocess
from pathlib import Path
import moderngl as gl
import numpy as np
from PIL import Image

scene = Path(sys.argv[1])
shot = sys.argv[2]
weather = int(sys.argv[3])
output = Path(sys.argv[4])
movie = output.suffix == ".mp4"
width = int(sys.argv[5]) if len(sys.argv) > 5 else 1600
height = width * 9 // 16
scale = 1 if movie else 2
w, h = width * scale, height * scale
ctx = gl.create_standalone_context(backend="egl" if sys.platform == "linux" else None)


def unit(v):
    return v / np.linalg.norm(v)


def look(p, q):
    b = unit(p - q)
    r = unit(np.cross(b, [0, 0, 1]))
    m = np.eye(4)
    m[:3, :3] = [r, np.cross(r, b), b]
    m[:3, 3] = -m[:3, :3] @ p
    return m


def put(prog, key, m):
    prog[key].write(m.T.astype("f4").tobytes())


def tex(path, slot):
    img = Image.open(path).convert("RGBA")
    t = ctx.texture(img.size, 4, img.tobytes())
    t.build_mipmaps()
    t.anisotropy = 4
    t.use(slot)
    return t


facades = [tex("Art/SeoulWall.png", 0), tex("Art/SeoulOffice.png", 1)]
array = np.fromfile(scene, dtype="u1")


def buffers():
    offset = 0
    while offset < len(array):
        layer, n, m = struct.unpack_from("<III", array, offset)
        offset += 12
        data = array[offset : offset + n * 24]
        offset += n * 24
        indices = array[offset : offset + m * 4]
        offset += m * 4
        yield layer, data, indices


sun = unit(np.array([-0.61, -0.57, 0.91] if weather == 0 else [-0.84, -0.34, 0.31]))
views = {
    "namsan": ((112, -90, 282), (807, 1647, 235)),
    "park": ((1576, 2328, 496), (908, 1713, 270)),
    "jamsil": ((10320, 4750, 366), (11005, 6010, 237)),
    "songpa": ((11940, 6940, 488), (10981, 6070, 231)),
    "city": ((670, -72, 320), (-270, -900, 45)),
    "civic": ((-376, 421, 344), (20, -577, 66)),
    "tower": ((-370, -1180, 268), (426, 135, 48)),
    "hannam": ((3478, 5048, 250), (2985, 4210, 15)),
    "water": ((2391, 4880, 191), (3190, 4250, 10)),
    "gangnam": ((4310, 8050, 252), (4560, 6990, 90)),
    "street": ((4640, 7310, 175), (3910, 7685, 18)),
}
start, target = map(lambda p: np.array(p, dtype=float), views[shot])
far = 4400
aspect = w / h
f = 2.05
projection = np.array(
    [
        [f / aspect, 0, 0, 0],
        [0, f, 0, 0],
        [0, 0, -(far + 3) / (far - 3), -6 * far / (far - 3)],
        [0, 0, -1, 0],
    ]
)
center = (start + target) * 0.5
center[2] = 20
sunMatrix = np.diag([1 / 1650, 1 / 1650, -1 / 3200, 1]) @ look(center, center - sun)
common = """#version 330
uniform mat4 light;
uniform vec3 sun,eye;
uniform float time;
uniform int weather;
float hash(vec2 p){
 vec3 k=fract(vec3(p.xyx)*vec3(.1031,.103,.0973));
 k+=dot(k,k.yzx+33.33);return fract((k.x+k.y)*k.z);
}
float noise(vec2 p){
 vec2 i=floor(p),u=fract(p);u=u*u*(3.-2.*u);
 return mix(mix(hash(i),hash(i+vec2(1,0)),u.x),mix(hash(i+vec2(0,1)),hash(i+1.),u.x),u.y);
}
vec3 haze(){return weather==0?vec3(.49,.691,.91):weather==1?vec3(.99,.62,.36):vec3(.39,.53,.61);}
vec3 sky(vec3 d){
 float y=max(.0,d.z);
 vec3 zenith=weather==0?vec3(.024,.255,.65):weather==1?vec3(.1,.17,.39):vec3(.095,.16,.28);
 float glow=max(dot(sun,d),0.);
 vec3 base=mix(haze(),zenith,1.-exp(-y*3.9));
 vec2 p=d.xy*2.8/(y+.025)+time*.018;
 float a=noise(p)*.55+noise(p*2.)*.28+noise(p*4.)*.13+noise(p*9.)*.04;
 float cloud=smoothstep(.49,.85,a);
 base=mix(base,vec3(.99,.955,.89),cloud*.86*smoothstep(0.,.27,y));
 return base+vec3(1,.77,.49)*(pow(glow,10.)*.47+pow(glow,750.)*5.);
}
"""
shadow = ctx.program(
    vertex_shader="""#version 330
uniform mat4 light;in vec3 pos;
void main(){gl_Position=light*vec4(pos,1);}
""",
    fragment_shader="""#version 330
void main(){}""",
)
put(shadow, "light", sunMatrix)
shadowmap = ctx.depth_texture((4096, 4096))
shadowmap.compare_func = "<="
shadowmap.repeat_x = shadowmap.repeat_y = False
depthpass = ctx.framebuffer(depth_attachment=shadowmap)
geo = ctx.program(
    vertex_shader="""#version 330
uniform mat4 vp;in vec3 pos,col;in vec2 uv;
out vec3 P,C;out vec2 U;
void main(){P=pos;U=uv;C=col.bgr;gl_Position=vp*vec4(pos,1);}
""",
    fragment_shader=common
    + """
in vec3 P,C;in vec2 U;
uniform int layer;
uniform sampler2D wall,office;
uniform sampler2DShadow shadow;
out vec4 frag;
float direct(vec3 n){
 vec3 q=(light*vec4(P+n*.43,1.)).xyz*.5+.5;
 if(any(greaterThan(abs(q.xy-.5),vec2(.499))))return .6;
 float lightval=0.;
 for(int x=-1;x<=1;x++)for(int y=-1;y<=1;y++)
 lightval+=texture(shadow,vec3(q.xy+vec2(x,y)*.00022,q.z-.00007));
 return lightval/9.;
}
void main(){
 vec3 n=normalize(cross(dFdx(P),dFdy(P))),v=normalize(eye-P);
 if(dot(n,v)<0.) n=-n;
 float dist=length(eye-P);
 float lit=direct(n);
 vec3 base=pow(C,vec3(2.2));float metal=0.;
 if(layer==1||layer==2){
    vec4 t=layer==1?texture(wall,U):texture(office,U);
    base*=pow(t.rgb,vec3(2.2));
    metal=t.a*(layer==1?.35:.69);
    base*=.78+.26*hash(floor(P.xy*.048));
 }else if(layer==0){
    base*=.77+.31*noise(P.xy*.16)+.13*noise(P.xy*.61);
 }else if(layer==5){
    n=normalize(n+vec3(.021*noise(P.xy*.67),.034*noise(P.xy*vec2(.22,1.3)+time*.12),0));
    metal=.63;
 }else if(layer==4){
    metal=weather==2?.64:0.;
    base*=.88+.14*noise(P.xy*1.6);
 }
 vec3 r=reflect(-v,n);
 vec3 directColor=weather==0?vec3(1.09,.972,.812):weather==1?vec3(1.52,.68,.29):vec3(.21,.24,.26);
 vec3 indirect=weather==0?vec3(.158,.212,.318):weather==1?vec3(.172,.178,.299):vec3(.18,.269,.375);
 vec3 rgb=base*(directColor*lit*max(0.,dot(n,sun))+indirect*(.76+.24*n.z));
 if(metal>.01){
    vec3 env=sky(r);
    float b=pow(1.-max(.0,dot(n,v)),4.);
    float glint=pow(max(0.,dot(r,sun)),260.);
    rgb+=metal*(env*(.08+.28*b)*(r.z<0.?.21:1.)+vec3(.94,.74,.52)*lit*glint*1.47);
 }
 float fog=1.-exp(-pow(max(0.,dist-55.)*(weather==2?.00108:.000365),1.96));
 fog=max(fog,smoothstep(2420.,3310.,dist));
 rgb=mix(rgb,haze(),fog);
 frag=vec4(rgb,1.);
}""",
)
geo["wall"] = 0
geo["office"] = 1
geo["shadow"] = 2
put(geo, "light", sunMatrix)
trios = []
for layer, data, indices in buffers():
    b = ctx.buffer(data)
    i = ctx.buffer(indices)
    bounds = np.frombuffer(data, dtype="<f4").reshape((-1, 6))[:, :3]
    low = bounds.min(axis=0)
    high = bounds.max(axis=0)
    middle = (low + high) * 0.5
    trios.append(
        (
            np.append(middle, 1),
            np.linalg.norm(high - low) / 2,
            layer,
            ctx.vertex_array(shadow, [(b, "3f 12x", "pos")], i),
            ctx.vertex_array(geo, [(b, "3f 2f 3f1 1x", "pos", "uv", "col")], i),
        )
    )
ctx.enable(gl.DEPTH_TEST)
depthpass.use()
depthpass.clear()
for _, _, l, vao, _ in trios:
    if l != 5:
        vao.render()
shadowmap.use(2)
color = ctx.texture((w, h), 4, dtype="f2")
depth = ctx.depth_texture((w, h))
depth.compare_func = ""
fbo = ctx.framebuffer([color], depth)
post = ctx.program(
    vertex_shader="""#version 330
out vec2 U;
void main(){U=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2));gl_Position=vec4(U*2.-1.,0.,1.);}
""",
    fragment_shader=common
    + """
in vec2 U;out vec4 frag;
uniform sampler2D frame,depth;
uniform mat4 inv;
float linear(float h){return 3.*4400./(4400.-h*4397.);}
void main(){
 float z=texture(depth,U).r;
 vec4 world=inv*vec4(U*2.-1.,1.,1.);
 vec3 d=normalize(world.xyz/world.w-eye);
 vec3 a=texture(frame,U).rgb;
 if(z>.999999) a=sky(d);
 else {
    float len=linear(z),ao=0.;
    vec2 du=vec2(.5625,1.)*min(.015,5./len);
    for(int i=0;i<12;i++){
       float f=float(i)*2.4;
       vec2 u=U+vec2(cos(f),sin(f))*du*(.13+.073*float(i));
       float h=len-linear(texture(depth,u).r);
       ao+=smoothstep(.7,6.,h)*(1.-smoothstep(8.,40.,h));
    }
    a*=exp(-ao*.057);
 }
 if(weather==2){
    vec2 line=vec2(U.x+.127*U.y,U.y+time*1.53)*vec2(480.,10.);
    a+=.08*step(.963,hash(floor(line)))*smoothstep(.47,.5,fract(line.x));
 }
 a*=1.04-.58*dot(U-.5,U-.5);
 a=(a*(2.51*a+.03))/(a*(2.43*a+.59)+.14);
 frag=vec4(pow(clamp(a,0.,1.),vec3(.4545)),1.);
}""",
)
post["frame"] = 3
post["depth"] = 4
postvao = ctx.vertex_array(post, [])
final = ctx.simple_framebuffer((w, h), components=3)
for prog in (post, geo):
    prog["weather"] = weather
    prog["sun"] = tuple(sun)


def frame(t):
    velocity = {
        "park": (-40, 13, -8),
        "jamsil": (41, 42, -6),
        "namsan": (35, 32, -6),
        "water": (29, -19, -8),
    }
    p = start + t * np.array(velocity.get(shot, (22, -32, -4)))
    vp = projection @ look(p, target)
    put(geo, "vp", vp)
    put(post, "inv", np.linalg.inv(vp))
    for prog in (post, geo):
        prog["eye"] = tuple(p)
        prog["time"] = t
    ctx.enable(gl.DEPTH_TEST)
    fbo.use()
    fbo.clear()
    planes = np.stack((vp[3] - vp[0], vp[3] + vp[0], vp[3] - vp[1], vp[3] + vp[1], vp[3] - vp[2]))
    planes /= np.linalg.norm(planes[:, :3], axis=1, keepdims=True)
    for mid, radius, layer, _, vao in trios:
        if np.min(planes @ mid) < -radius:
            continue
        geo["layer"] = layer
        vao.render()
    color.use(3)
    depth.use(4)
    ctx.disable(gl.DEPTH_TEST)
    final.use()
    postvao.render(vertices=3)
    return Image.frombytes("RGB", (w, h), final.read()).transpose(Image.Transpose.FLIP_TOP_BOTTOM)


if not movie:
    frame(0).resize((width, height), Image.Resampling.LANCZOS).save(output, quality=96)
else:
    movieproc = subprocess.Popen(
        [
            "ffmpeg",
            "-loglevel",
            "error",
            "-y",
            "-f",
            "rawvideo",
            "-pix_fmt",
            "rgb24",
            "-s",
            f"{w}x{h}",
            "-r",
            "24",
            "-i",
            "-",
            "-vf",
            "format=yuv420p",
            "-c:v",
            "libx264",
            "-crf",
            "17",
            "-movflags",
            "+faststart",
            str(output),
        ],
        stdin=subprocess.PIPE,
    )
    for i in range(84):
        movieproc.stdin.write(frame(i / 24).tobytes())
        if i % 20 == 0:
            print(shot, i, flush=True)
    movieproc.stdin.close()
    assert movieproc.wait() == 0
