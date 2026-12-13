import * as T from 'three'
import {
  pi,
  TAU,
  sin,
  cos,
  abs,
  hypot,
  min,
  max,
  V,
  C,
  mesh,
  group,
  canvas,
  metal,
  flat,
  box,
  batch,
  spot,
  unit,
  quad,
  glowMap,
  rng,
} from './shared.js'
import { signs, crown, offices } from './atlas.js'

function architecture(tex) {
  return new T.ShaderMaterial({
    uniforms: {
      windows: { value: offices() },
      concrete: { value: tex.wall },
      brick: { value: tex.brick },
      haze: { value: C(0xa1acbe) },
    },
    vertexShader: `
  varying vec3 P,N,D,tint;varying vec2 U;
  void main(){
    P=(instanceMatrix*vec4(position,1.)).xyz;
    N=normalize(mat3(instanceMatrix)*normal);
    D=vec3(length(instanceMatrix[0].xyz),length(instanceMatrix[1].xyz),length(instanceMatrix[2].xyz));
    U=vec2(dot(abs(normal),vec3(D.z,0.,D.x))*uv.x,uv.y*D.y);
    tint=instanceColor;
    gl_Position=projectionMatrix*viewMatrix*vec4(P,1.);
  }`,
    fragmentShader: `
  uniform sampler2D windows,concrete,brick;uniform float night;
  uniform vec3 haze;
  varying vec3 P,N,D,tint;varying vec2 U;
  void main(){
    float id=fract(D.y*9.19);
    float story=D.y/max(1.,floor(D.y/3.45));
    float glass=step(24.,D.y);
    vec2 uv=U/vec2(mix(3.1,4.1,id),story);
    vec2 grid=fract(uv);
    vec3 base=texture2D(concrete,U/5.).rgb;
    if(id<.35 && glass<.5)base=texture2D(brick,U/4.).rgb*2.8;
    vec3 wall=base*tint*(.58+.42*max(0.,dot(N,normalize(vec3(-1.,.4,.54)))));
    vec3 view=normalize(cameraPosition-P);
    vec3 refl=reflect(-view,N);
    float side=abs(dot(N,view));
    vec3 sky=mix(vec3(.018,.038,.065),vec3(.47,.56,.73),smoothstep(.0,.68,refl.y+.034*sin(refl.x*27.)));
    sky+=vec3(.49,.21,.095)*pow(max(0.,refl.z),6.)*smoothstep(.12,.5,refl.y);
    vec3 win=texture2D(windows,uv/vec2(8.,16.)+floor(id*8.)*.125).rgb;
    win=win*mix(1.48,.77,glass)+sky*(.15+.56*pow(1.-side,3.)+glass*.18);
    vec2 edge=min(grid,1.-grid);
    float a=step(mix(.11,.012,glass),edge.x)*step(mix(.212,.066,glass),edge.y);
    if(grid.y<.185)wall*=.69;
    if(grid.y<.034)wall*=.48;
    if(glass>.5&&edge.y<.067)wall=sky*.22;
    wall*=mix(.86,.2,night);
    win*=mix(.92,mix(.18,.92,step(.19,win.r)),night);
    vec3 color=mix(wall,win,a);
    if(N.y>.5)color=vec3(.13,.139,.149);
    color*=.56+.44*smoothstep(0.,14.,P.y);
    color+=vec3(.14,.064,.022)*exp(-abs(P.y-3.)*.59);
    float d=length(cameraPosition-P);
    gl_FragColor=vec4(mix(color,haze,1.-exp(-d*d*.000007)),1.);
  }`,
  })
}

function lightboxes() {
  return new T.ShaderMaterial({
    uniforms: { atlas: { value: signs() }, haze: { value: C(0xa1acbe) } },
    vertexShader: `
    varying vec2 U;varying float d,light;
    void main(){
     vec4 p=instanceMatrix*vec4(position,1.);
     float idx=instanceColor.r;
     U=vec2((mod(idx,4.)+.008+uv.x*.984)/4.,1.-(floor(idx/4.)+.985-.97*uv.y)/16.);
     d=length(cameraPosition-p.xyz);light=instanceColor.g;
     gl_Position=projectionMatrix*viewMatrix*p;
    }`,
    fragmentShader: `
    varying vec2 U;varying float d,light;
    uniform sampler2D atlas;uniform vec3 haze;
    void main(){
     vec3 col=texture2D(atlas,U).rgb*light;
     gl_FragColor=vec4(mix(col,haze,1.-exp(-d*d*.000007)),1.);
    }`,
  })
}
export function city(scene, map, tex) {
  const { X, Z, WX, WZ, blocks } = map,
    rand = rng(1218),
    choose = (a) => a[Math.floor(rand() * a.length)]
  const sleep = { value: 0 },
    walls = architecture(tex),
    sign = lightboxes(),
    steel = metal(0xffffff, 0.34, 0.51),
    bulb = flat(0xffffff, 3.2)
  const leaves = new T.MeshBasicMaterial({ map: crown(), side: T.DoubleSide, alphaTest: 0.43 })
  // Fade foliage at the near plane instead of putting a leaf across the lens.
  leaves.onBeforeCompile = (s) => {
    s.fragmentShader = s.fragmentShader.replace(
      '#include <alphatest_fragment>',
      `
   diffuseColor.a*=smoothstep(.75,2.45,1./gl_FragCoord.w);
   #include <alphatest_fragment>`,
    )
  }
  const pools = new T.MeshBasicMaterial({
    map: glowMap,
    depthWrite: false,
    transparent: true,
    blending: T.AdditiveBlending,
  })
  const stone = metal(0x90959c, 0.14, 0.57)
  stone.map = tex.pave
  stone.normalMap = tex.paveN
  stone.normalScale.set(0.46, 0.46)
  stone.onBeforeCompile = (s) => {
    s.vertexShader = s.vertexShader.replace(
      '#include <uv_vertex>',
      `#include <uv_vertex>
   vec2 coord=(instanceMatrix*vec4(position,1.)).xz/3.;
   vMapUv=coord; vNormalMapUv=coord;`,
    )
  }
  const shadow = new T.MeshBasicMaterial({
    map: glowMap,
    transparent: true,
    depthWrite: false,
    opacity: 0.9,
  })
  const signals = [flat(0x10ff83, 3), flat(0x141419), flat(0xde1b05, 4), flat(0x101217)]
  const lods = [],
    poles = [],
    walks = [],
    cells = new Map(),
    dummy = new T.Object3D()
  function inst(mat, x, y, z, w, h, d, ry, color, rx = 0, rz = 0) {
    const far = mat === walls
    const key = far ? 'far' : Math.floor(x / 72) + '/' + Math.floor(z / 72)
    if (!cells.has(key)) cells.set(key, new Map())
    const cell = cells.get(key)
    if (!cell.has(mat)) cell.set(mat, [])
    dummy.position.set(x, y, z)
    dummy.rotation.set(rx, ry, rz, 'YXZ')
    dummy.scale.set(w, h, d)
    dummy.updateMatrix()
    cell.get(mat).push([dummy.matrix.clone(), color?.isColor ? color : C(color ?? 0xffffff)])
  }
  function panel(x, y, z, w, h, a, n, e = 1.7, rot = 0) {
    inst(sign, x, y, z, w, h, 1, a, new T.Color(n, e, 0), 0, rot)
  }
  function building(x, z, w, d, h) {
    inst(
      walls,
      x,
      h / 2,
      z,
      w,
      h,
      d,
      0,
      choose([0x829099, 0xb4b7ba, 0x535e69, 0xbab8ac, 0x927469, 0xe1d3c4, 0x596272]),
    )
  }
  for (const b of blocks) {
    const { x1, x2, z1, z2, i, j } = b,
      w = x2 - x1,
      d = z2 - z1,
      cx = (x1 + x2) / 2,
      cz = (z1 + z2) / 2
    inst(stone, cx, 0.049, cz, w + 8.8, 0.1, d + 8.8, 0)
    building(cx, cz, w - 18, d - 18, 11 + rand() * 13)
    for (let k = 0; k < 2; k++)
      for (let l = 0; l < 2; l++) {
        const h = rand() < 0.34 ? 44 + rand() * 76 : 13 + rand() * 21
        building(
          cx + (k - 0.5) * (w - 21) * 0.48,
          cz + (l - 0.5) * (d - 21) * 0.48,
          (w - 22) * 0.47,
          (d - 22) * 0.47,
          h,
        )
      }
    for (const [X0, Z0, a, len, street] of [
      [x1, z1, (pi / 2) * -1, d, i],
      [x2, z2, pi / 2, d, i + 1],
      [x1, z2, 0, w, j + 1],
      [x2, z1, pi, w, j],
    ]) {
      const sx = sin(a),
        sz = cos(a)
      // Start at local left edge so that planes always face the sidewalk.
      const ox = X0,
        oz = Z0
      const pos = (t, n) => [ox + sz * t + sx * n, oz - sx * t + sz * n]
      function detail(t, y, n, u, v, r, col, mat = steel, turn = 0) {
        const [x, z] = pos(t, n)
        inst(mat, x, y, z, u, v, r, a + turn, col)
      }
      function ad(t, y, n, u, v, id, e, turn = 0, rot = 0) {
        const [x, z] = pos(t, n)
        panel(x, y, z, u, v, a + turn, id, e, rot)
      }
      const [p, q] = pos(0.5, 2.5),
        [r, s] = pos(len - 0.5, 2.5)
      walks.push([p, q, r, s, a])
      detail(len / 2, 0.115, 4.25, len + 8.5, 0.11, 0.29, 0xbac0b9)
      detail(len / 2, 0.105, 2.62, len + 6, 0.017, 0.28, 0xe8b652)
      const count = Math.round(len / (12 + rand() * 7))
      for (let k = 0; k < count; k++) {
        const width = len / count,
          t = (k + 0.5) * width
        const h = rand() < 0.17 ? 27 + rand() * 38 : 8.2 + Math.floor(rand() * 5) * 3.38 + rand() * 0.52
        const [x, z] = pos(t, -5.2)
        building(x, z, abs(sz) * width + abs(sx) * 10.4, abs(sx) * width + abs(sz) * 10.4, h)
        detail(t, h, 0.04, width, 0.28, 0.33, 0x484447)
        detail(t, h + 0.66, -4, width * 0.49, 1.83, 4, 0x61636b)
        if (h > 14) {
          for (let l = 0; l < 3; l++)
            detail(t + width * 0.464 - l * 0.13, h * 0.5, 0.133, 0.075, h, 0.162, 0x3f4344)
          detail(t, 7.21, 0.142, width, 0.21, 0.3, 0x20212b)
        }
        if (k % 3 === 1) {
          const height = Math.min(h - 1.85, 12.24)
          const offset = t + width * 0.36
          detail(offset, height, 0.462, 1.47, 6.32, 0.79, 0x34303c)
          ad(offset, height, 0.864, 6.2, 1.39, (k * 7 + j * 15 + i) % 32, 2.04, 0, pi / 2)
        }
        const trim = choose([0x18232c, 0x3c2924, 0x343643, 0x5f6159, 0x473834, 0x253638])
        const shops = Math.max(1, Math.round(width / 7.3))
        for (let m = 0; m < shops; m++) {
          const u = width / shops,
            f = t - width / 2 + (m + 0.5) * u,
            randomId = Math.floor(rand() * 32)
          const [u0, v0] = pos(f, 0)
          const id =
            hypot(u0 - 12.4, v0 + 36) < 5
              ? 25
              : hypot(u0 + 243.6, v0 + 48) < 5
                ? 6
                : hypot(u0 - 190.6, v0 - 105) < 5
                  ? 18
                  : randomId
          detail(f, 1.95, 0.091, u - 0.04, 3.88, 0.24, trim)
          ad(f, 1.65, 0.223, u - 0.45, 2.64, 40 + Math.floor(rand() * 24), rand() < 0.24 ? 0.13 : 0.85)
          for (let g = -2; g <= 2; g++)
            detail(f + (g * (u - 0.43)) / 4, 1.68, 0.256, 0.077, 2.81, 0.078, 0x15202a)
          detail(f, 0.25, 0.24, u - 0.27, 0.26, 0.21, trim)
          detail(f, 3.51, 0.33, u - 0.09, 1.03, 0.37, 0x11151b)
          ad(f, 3.51, 0.526, u - 0.22, 0.92, id, 2.6)
          if (rand() < 0.42) {
            const color = choose([0xa32115, 0x17524e, 0x283549, 0xaa4613])
            detail(f, 2.92, 0.57, u - 0.14, 0.135, 1.19, color)
            detail(f, 2.821, 1.16, u - 0.14, 0.21, 0.062, color)
          }
          if (id % 4 === 0) {
            for (let n = -1; n <= 1; n += 2) {
              detail(f + n * (u * 0.5 - 0.94), 1.75, 0.279, 1.09, 1.71, 0.038, 0x252525)
              ad(f + n * (u * 0.5 - 0.94), 1.76, 0.305, 1.6, 0.97, (id + 11) % 32, 0.74, 0, pi / 2)
            }
          }
          detail(f, 2.795, 0.415, u - 0.66, 0.035, 0.058, 0xffcf85, bulb)
          if (m === 0 && rand() < 0.83) {
            const y = 5.1 + rand() * 2.6,
              g = f - u / 2 + 0.34
            detail(g, y, 0.94, 0.23, 3.79, 1.08, 0x242634)
            for (const side of [-1, 1])
              ad(g + side * 0.124, y, 0.94, 3.71, 1.01, id, 2.4, (side * pi) / 2, pi / 2)
            detail(g, y + 1.38, 0.41, 0.1, 0.095, 1, 0x292833)
            detail(g, y - 1.38, 0.41, 0.1, 0.095, 1, 0x292833)
          }
          if (rand() < 0.65) {
            detail(f, 5.55, 0.19, 1.05, 0.68, 0.43, 0x959997)
            for (let l = -2; l <= 2; l++) detail(f, 5.55 + l * 0.098, 0.414, 0.89, 0.043, 0.03, 0x2a3238)
          }
          const [xx, zz] = pos(f, 1.1)
          inst(pools, xx, 0.118, zz, 10, 7, 1, a, choose([0x644131, 0x384855, 0x6a3729]), -pi / 2)
        }
      }
      for (let t = 7; t < len - 4; t += 11) {
        const [x, z] = pos(t, 3.65)
        const parking = x > 8 && x < 10 && z > 28 && z < 38
        if (!parking) inst(shadow, x, 0.127, z, 6.35, 4.7, 1, a, 0x000000, -pi / 2)
        if (t + 9 < len && t % 33 === 18) {
          for (const k of [-1, 1]) {
            detail(t + 5 + k * 1.09, 0.389, 3.53, 0.11, 0.6, 0.52, 0x282828)
            detail(t + 5 + k * 1.09, 0.754, 3.82, 0.087, 0.52, 0.081, 0x2b2927)
          }
          for (let k = 0; k < 4; k++) detail(t + 5, 0.606, 3.31 + k * 0.131, 2.5, 0.073, 0.111, 0x955d34)
          for (let k = 0; k < 2; k++) detail(t + 5, 0.848 + k * 0.154, 3.75, 2.5, 0.125, 0.062, 0x614431)
        }
        if (t + 9 < len && t % 33 === 7 && !(x > 8 && x < 10 && z > 20 && z < 24)) {
          for (let k = 0; k < 4; k++) detail(t + 2 + k * 2.42, 0.621, 3.93, 0.075, 1.02, 0.075, 0x3f464b)
          for (let k = 0; k < 3; k++) detail(t + 5.63, 0.461 + k * 0.31, 3.93, 7.46, 0.059, 0.057, 0x525a63)
        }
        if (!parking) poles.push([x, z])
        if (t % 33 === 7) {
          detail(t, 3.72, 3.65, 0.14, 7.36, 0.14, 0x28343b)
          detail(t, 0.61, 3.65, 0.26, 1.13, 0.26, 0x23272c)
          detail(t, 7.33, 5.17, 0.12, 0.12, 3.25, 0x26313c)
          detail(t, 7.36, 6.92, 0.47, 0.21, 1.35, 0x25272d)
          detail(t, 7.24, 6.92, 0.394, 0.055, 1.16, 0xffe2a9, bulb)
          const [u, v] = pos(t, 6.92)
          inst(pools, u, 0.012, v, 14, 15, 1, a, 0x97714a, -pi / 2)
          detail(t, 4.31, 3.65, 0.17, 2.13, 0.84, 0x356d7e)
          for (const side of [-1, 1])
            ad(t + side * 0.094, 4.31, 3.65, 2.1, 0.81, 29, 1.1, (side * pi) / 2, pi / 2)
        } else {
          const h = 4.1 + rand() * 2.8
          const foliage = Array.from({ length: 3 }, () => choose([0x899574, 0xc38a64, 0xafb685, 0x728786]))
          if (parking) continue
          detail(t, 1.39, 3.65, 0.18, 2.68, 0.18, 0x493321)
          for (let n = 0; n < 3; n++)
            inst(leaves, x, h * 0.5 + 2.09, z, h, h, 1, a + (n * pi) / 3, foliage[n])
          detail(t, 0.19, 3.65, 1.24, 0.18, 0.96, 0x34363a)
        }
      }
      if (len > 52) {
        const t = len - 2
        detail(t, 2.94, 3.64, 0.19, 5.84, 0.19, 0x343640)
        detail(t, 5.77, 7.62, 0.145, 0.131, 8.15, 0x343640)
        detail(t, 5.31, 9.87, 0.38, 0.55, 1.92, 0x0b1320)
        for (const side of [-1, 1]) {
          for (let g = 0; g < 3; g++)
            detail(
              t + side * 0.204,
              5.33,
              9.87 + 0.61 * (g - 1),
              0.057,
              0.309,
              0.309,
              g === 1 ? 0x11161a : 0xffffff,
              g === 1 ? steel : signals[(g === 0 ? 2 : 0) + (abs(sx) > 0.5 ? 0 : 1)],
            )
          ad(t + side * 0.113, 6.42, 6.59, 4.72, 1.19, 33 + Math.floor(rand() * 7), 1.05, (side * pi) / 2)
        }
        detail(t, 6.42, 6.59, 0.205, 1.21, 4.77, 0x505961)
        for (let n = 0; n < 4; n++) {
          detail(1 + n * 1.59, 0.566, 3.94, 0.16, 0.919, 0.16, 0x222328)
          detail(1 + n * 1.59, 0.947, 3.94, 0.165, 0.072, 0.165, 0xe4bd72)
        }
      }
    }
  }
  // Retaining walls at the perimeter keep the district boundaries visible.
  for (const z of [Z[0] - 8, Z.at(-1) + 8]) {
    inst(steel, 0, 0.52, z, 1010, 1.1, 0.26, 0, 0xb7bbc0)
    for (let x = -500; x < 501; x += 5) inst(bulb, x, 1.095, z, 1.32, 0.091, 0.29, 0, 0xff9944)
    for (let x = -496; x < 501; x += 26) building(x, z + Math.sign(z) * 21, 25.8, 24, 16 + rand() * 35)
  }
  for (const x of [X[0] - 8, X.at(-1) + 8]) {
    inst(steel, x, 0.52, 0, 0.27, 1.1, 744, 0, 0xb7bbc0)
    for (let z = -370; z < 360; z += 5) inst(bulb, x, 1.095, z, 0.29, 0.091, 1.32, 0, 0xff9944)
    for (let z = -366; z < 354; z += 26) building(x + Math.sign(x) * 21, z, 24, 25.8, 16 + rand() * 31)
  }
  // Subway canopy and route discs near Euljiro 3-ga.
  for (const [x, z] of [
    [-10, 31],
    [22, -13],
    [-264, -52],
    [203, -132],
  ]) {
    const a = x === 22 ? pi / 2 : 0
    for (const side of [-1, 1]) {
      for (const k of [-3, 0, 3])
        inst(
          steel,
          x + side * 1.04 * cos(a) + k * sin(a),
          1.46,
          z + k * cos(a) - side * 1.04 * sin(a),
          0.1,
          2.84,
          0.1,
          a,
          0x414e56,
        )
      inst(steel, x + side * 1.08 * cos(a), 0.59, z - side * 1.08 * sin(a), 0.14, 1.19, 6.5, a, 0x65717a)
      panel(
        x + 3.29 * side * sin(a),
        2.53,
        z + 3.29 * side * cos(a),
        2.39,
        0.67,
        a + (side < 0 ? pi : 0),
        32,
        2.84,
      )
    }
    inst(steel, x, 2.989, z, 2.67, 0.22, 6.63, a, 0x23353e)
    inst(bulb, x, 2.86, z, 2.44, 0.028, 6.46, a, 0xffe7c8)
    inst(steel, x, 0.14, z, 2.2, 0.09, 6.34, a, 0x151820)
  }
  for (let i = 0; i < 145; i++) {
    const a = i * 2.4,
      r = 590 + rand() * 260
    building(cos(a) * r, sin(a) * r, 26 + rand() * 43, 22 + rand() * 40, 44 + rand() * 196)
  }
  // Namsan ridge and the illuminated observation deck to the south.
  const tower = group(scene, -35, 0, 535)
  const cylinder = (rt, rb, h, y, m) => mesh(new T.CylinderGeometry(rt, rb, h, 48), m, tower, 0, y, 0)
  const white = metal(0xe1e3e1),
    obs = metal(0x334161),
    lit = flat(0xffc275, 3)
  mesh(new T.SphereGeometry(1, 50, 17), metal(0x193434), tower, 0, -16, 58).scale.set(267, 122, 156)
  cylinder(5, 10, 165, 149, white)
  cylinder(17, 10, 12, 222, white)
  cylinder(17, 17, 19, 237, obs)
  for (const y of [228, 236, 244, 249]) cylinder(17.8, 17.8, 1.7, y, lit)
  cylinder(1, 4, 81, 283, white)
  for (let i = 0; i < 4; i++) cylinder(4 - i * 0.72, 4 - i * 0.72, 7, 258 + i * 17, flat(0xf33623, 2))
  batch(tower)
  for (const [key, cell] of cells) {
    const root = group(scene)
    for (const [m, list] of cell) {
      const geo = m === shadow || m === sign || m === leaves || m === pools ? quad : unit
      const instanced = new T.InstancedMesh(geo, m, list.length)
      list.forEach(([matrix, tint], i) => {
        instanced.setMatrixAt(i, matrix)
        instanced.setColorAt(i, tint)
      })
      root.add(instanced)
    }
    if (key !== 'far') lods.push([root, ...key.split('/').map((n) => Number(n) * 72 + 36)])
  }
  const nightColor = C(0x273859),
    lightColor = C(0x919fad)
  walls.uniforms.night = sleep
  return {
    walks,
    poles,
    windows: walls.uniforms.windows,
    signs: sign.uniforms.atlas,
    update(x, z, low, t, night) {
      sleep.value = night
      const haze = walls.uniforms.haze.value.copy(lightColor).lerp(nightColor, night)
      scene.fog.color.copy(haze)
      sign.uniforms.haze.value.copy(haze)
      const ns = t % 24 < 11,
        ew = t % 24 > 12 && t % 24 < 23
      signals.forEach((m, i) => {
        const enabled = i % 2 === 0 ? ns : ew
        m.color.set(i < 2 === enabled ? (i < 2 ? 0x10ff83 : 0xff2207) : 0x0b1419).multiplyScalar(3)
      })
      for (const [o, u, v] of lods) o.visible = hypot(x - u, z - v) < (low ? 135 : 201)
    },
  }
}
