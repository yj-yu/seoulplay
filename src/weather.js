import * as T from 'three'
import { Reflector } from 'three/addons/objects/Reflector.js'
import { UnrealBloomPass } from 'three/addons/postprocessing/UnrealBloomPass.js'
import { FullScreenQuad } from 'three/addons/postprocessing/Pass.js'
import { pi, V, C, mesh, group, rng, clamp } from './shared.js'
function lanes(arr, widths, axis) {
  return arr
    .map(
      (x, i) =>
        'if(abs(P.' +
        axis +
        '-(' +
        x +
        '.))<abs(d.' +
        axis +
        ')){d.' +
        axis +
        '=P.' +
        axis +
        '-(' +
        x +
        '.);w.' +
        axis +
        '=' +
        widths[i] +
        '.;}',
    )
    .join('\n')
}
export function road(scene, map, tex, low) {
  const { X, Z, WX, WZ } = map
  const shader = {
    uniforms: {
      ...Reflector.ReflectorShader.uniforms,
      asphalt: { value: tex.asphalt },
      normalRoad: { value: tex.asphaltN },
      time: { value: 0 },
      rain: { value: 1 },
      night: { value: 0 },
      vehicle: { value: V() },
      player: { value: V() },
    },
    vertexShader: `
   uniform mat4 textureMatrix;
   varying vec3 P;
   varying vec4 proj;
   void main(){
    proj=textureMatrix*vec4(position,1.);
    P=(modelMatrix*vec4(position,1.)).xyz;
    gl_Position=projectionMatrix*viewMatrix*vec4(P,1.);
   }`,
    fragmentShader: `
   varying vec3 P;
   varying vec4 proj;
   uniform sampler2D tDiffuse,asphalt,normalRoad;
   uniform vec3 vehicle,player;
   uniform float time,rain,night;
   void main(){
    vec2 d=vec2(10000.),w=vec2(1.);
    ${lanes(X, WX, 'x')}
    ${lanes(Z, WZ, 'z').replaceAll('d.z', 'd.y').replaceAll('w.z', 'w.y')}
    vec2 dst=abs(d)-w;
    bool vert=dst.x<dst.y;
    float u=vert?abs(d.x):abs(d.y);
    float width=vert?w.x:w.y;
    float len=vert?P.z:P.x;
    float junction=vert?dst.y:dst.x;
    float edge=width-u;
    vec2 uv=P.xz;
    vec3 tex=texture2D(asphalt,uv*.135).rgb;
    vec3 normalA=texture2D(normalRoad,uv*.135).xyz-.5;
    float cloud=texture2D(asphalt,uv*.039).r;
    float water=smoothstep(.075,.16,cloud*.73+tex.r*.42);
    float paint=0.;vec3 ink=vec3(.82,.83,.87);
    if(edge>0.&&junction>0.){
     if(junction<4.18&&junction>.58&&edge>.32&&mod(u,1.)<.53)paint=1.;
     if(junction>4.68&&junction<5.04)paint=1.;
     if(junction>5.55){
      if(edge>.15&&edge<.29||u>.076&&u<.185){ink=vec3(1.,.54,.046);paint=1.;}
      if(width>=6.&&edge>1.&&mod(u,width/floor(width/3.))<.125&&u>.45&&mod(len,7.)<3.4)paint=.97;
      if(width>9.&&edge>2.78&&edge<2.94){paint=1.;ink=vec3(.035,.37,.9);}
      float a=abs(u-width*.25);
      float f=junction-13.;
      if((a<.104&&abs(f)<1.85)||(a<.71&&abs(a-(f+2.15)*.52)<.16&&f<0.))paint=.78;
     }
    }
    vec3 base=tex*.49;
    base=mix(base,ink*clamp(.27+tex.r*2.6,.3,.77),paint);
    float dist=distance(cameraPosition,P);
    float facing=max(0.,normalize(cameraPosition-P).y);
    vec2 ripple=.002*vec2(sin(126.*uv.x+time*5.),cos(91.*uv.y+time*3.))*rain;
    vec2 shift=(normalA.xy+texture2D(normalRoad,uv*.027).xy*.33-.165)*vec2(.062,.182)*mix(1.,.19,water)+ripple;
    vec2 st=proj.xy/proj.w+shift/(1.+dist*.036);
    vec3 refl=texture2D(tDiffuse,st).rgb;
    vec2 blur=vec2(.00045,.0026)*(1.-water);
    refl=(refl*2.+texture2D(tDiffuse,st+blur).rgb+texture2D(tDiffuse,st-blur).rgb)*.25;
    float ao=smoothstep(-.6,3.3,edge);
    base*=(.48+.41*ao)*(1.-night*.84);
    vec3 col=base+min(refl,vec3(5.))*(.105+.57*water+.12*pow(1.-facing,4.))*(.93-.45*paint);
    vec2 car=P.xz-vehicle.xz;
    float a=vehicle.y;
    vec2 near=vec2(dot(car,vec2(cos(a),-sin(a))),dot(car,vec2(sin(a),cos(a))));
    col*=.22+.78*smoothstep(.62,1.46,length(near/vec2(1.18,2.53)));
    col*=.28+.72*smoothstep(.08,.64,length(P.xz-player.xz));
    gl_FragColor=vec4(mix(col,mix(vec3(.29,.35,.41),vec3(.018,.042,.092),night),1.-exp(-dist*dist*.000007)),1.);
   }`,
  }
  const o = new Reflector(new T.PlaneGeometry(2800, 2800), {
    shader,
    textureWidth: low ? 448 : 1024,
    textureHeight: low ? 256 : 576,
    multisample: 0,
  })
  scene.add(o)
  o.rotation.x = -pi / 2
  o.renderOrder = -2
  const u = o.material.uniforms
  return u
}

export function atmosphere(scene, sky) {
  scene.fog = new T.FogExp2(0x919fad, 0.0027)
  scene.environment = sky
  scene.background = sky
  sky.mapping = T.EquirectangularReflectionMapping
  scene.backgroundIntensity = 0.34
  scene.environmentIntensity = 0.36
  scene.backgroundRotation.y = scene.environmentRotation.y = 0.67
  const sun = new T.DirectionalLight(0xffdaa9, 2.19)
  sun.position.set(-50, 68, 48)
  const ambient = new T.HemisphereLight(0xbcd7ff, 0x95706a, 0.91)
  scene.add(sun, ambient)
  const rand = rng(82),
    points = []
  for (let i = 0; i < 2700; i++) {
    const x = rand() * 48 - 24,
      y = rand() * 24,
      z = rand() * 48 - 24
    points.push(x, y, z, x + 0.027, y - 0.212, z - 0.011)
  }
  const geo = new T.BufferGeometry()
  geo.setAttribute('position', new T.Float32BufferAttribute(points, 3))
  const drops = new T.LineSegments(
    geo,
    new T.LineBasicMaterial({ color: 0xc4deff, transparent: true, opacity: 0.22, depthWrite: false }),
  )
  scene.add(drops)
  return (x, z, t, rain, night) => {
    sun.intensity = 1.62 - night * 1.41
    ambient.intensity = 0.91 - 0.56 * night
    scene.backgroundIntensity = 0.27 - 0.255 * night
    scene.environmentIntensity = 0.23 - 0.174 * night
    drops.visible = rain
    drops.position.set(x, -((t * 13) % 12), z)
  }
}
export function compose(renderer, scene, camera, low) {
  const rt = new T.WebGLRenderTarget(2, 2, { type: T.HalfFloatType, samples: low ? 0 : 2 })
  const bloom = new UnrealBloomPass(new T.Vector2(256, 144), 0.36, 0.58, 0.92)
  const mat = new T.ShaderMaterial({
    uniforms: {
      frame: { value: rt.texture },
      speed: { value: 0 },
      clock: { value: 0 },
      exposure: { value: 0.96 },
    },
    vertexShader: 'varying vec2 st; void main(){st=uv;gl_Position=vec4(position.xy,0.,1.);}',
    fragmentShader: `
   varying vec2 st;
   uniform sampler2D frame;
   uniform float speed,clock,exposure;
   vec3 film(vec3 x){return clamp((x*(2.51*x+.03))/(x*(2.43*x+.59)+.14),0.,1.);}
   void main(){
    vec2 d=st-.5;
    vec3 col=texture2D(frame,st).rgb;
    if(speed>0.01){
     for(int i=1;i<=5;i++)col+=texture2D(frame,st-d*float(i)*.031*dot(d,d)*speed).rgb;
     col/=6.;
    }
    col*=1.035-.75*dot(d,d);
    col=film(max(vec3(.0005,.001,.002),col*vec3(1.03,1.015,.98)-vec3(.011,.009,.006))*exposure);
    col=pow(col,vec3(.48,.46,.442));
    col+=(fract(52.982*fract(dot(gl_FragCoord.xy+clock,vec2(.06711,.005838))))-.5)*.027;
    gl_FragColor=vec4(col,1.);
   }`,
  })
  const screen = new FullScreenQuad(mat)
  function resize() {
    const w = innerWidth,
      h = innerHeight
    const scale = Math.min(devicePixelRatio, Math.sqrt((low ? 720000 : 2250000) / (w * h)))
    renderer.setSize(w, h)
    renderer.setPixelRatio(scale)
    rt.setSize(Math.floor(w * scale), Math.floor(h * scale))
    bloom.setSize(Math.floor(w * scale * 0.67), Math.floor(h * scale * 0.67))
    camera.aspect = w / h
    camera.updateProjectionMatrix()
  }
  resize()
  addEventListener('resize', resize)
  return (t, speed) => {
    mat.uniforms.speed.value = speed
    mat.uniforms.clock.value = t
    renderer.setRenderTarget(rt)
    renderer.render(scene, camera)
    bloom.render(renderer, null, rt)
    renderer.setRenderTarget(null)
    screen.render(renderer)
  }
}
