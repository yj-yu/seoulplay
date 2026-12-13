import * as T from 'three'
import {
  pi,
  TAU,
  sin,
  cos,
  abs,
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
  quad,
} from './shared.js'
import { RoundedBoxGeometry } from 'three/addons/geometries/RoundedBoxGeometry.js'

// All sections run nose to tail. Each profile is mirrored at the centreline.
function hull(p, m, rows, segments = 44) {
  const curves = rows[0]
    .slice(1)
    .map((_, i) => new T.CatmullRomCurve3(rows.map(([z, ...points]) => V(...points[i], z))))
  for (const side of [1, -1]) {
    const pos = [],
      idx = [],
      n = curves.length
    for (let i = 0; i <= segments; i++)
      curves.forEach((c, j) => {
        const a = c.getPoint(i / segments)
        pos.push(side * a.x, a.y, a.z)
        const k = i * n + j
        if (i && j) idx.push(k - n - 1, k - 1, k, k - n - 1, k, k - n)
      })
    const g = new T.BufferGeometry()
    g.setAttribute('position', new T.Float32BufferAttribute(pos, 3))
    g.setIndex(idx)
    g.computeVertexNormals()
    m.side = T.DoubleSide
    mesh(g, m, p)
  }
}
function line(p, m, r, pts, n = 24) {
  const c = new T.CatmullRomCurve3(pts.map((a) => V(...a)))
  mesh(new T.TubeGeometry(c, n, r, 6), m, p)
}
const rubber = metal(0x121217, 0, 0.81),
  carbon = metal(0x1a1d24, 0.57, 0.34),
  dark = metal(0x060910, 0.25, 0.37),
  glass = metal(0x203047, 0.68, 0.087),
  silver = metal(0xc6cfe0, 0.84, 0.23),
  red = flat(0xff1623, 6),
  white = flat(0xd4faff, 5)
function tire() {
  const p = group()
  const cyl = (m, r, h, x) => {
    mesh(new T.CylinderGeometry(r, r, h, 48), m, p, x, 0, 0).rotation.z = pi / 2
  }
  cyl(rubber, 0.342, 0.262, 0)
  cyl(dark, 0.29, 0.266, 0)
  cyl(carbon, 0.233, 0.269, 0)
  cyl(silver, 0.064, 0.31, 0)
  cyl(dark, 0.039, 0.314, 0)
  for (const side of [-1, 1]) {
    for (const [m, r, t, x] of [
      [rubber, 0.33, 0.026, 0.111],
      [carbon, 0.279, 0.013, 0.135],
      [silver, 0.267, 0.006, 0.143],
    ]) {
      mesh(new T.TorusGeometry(r, t, 5, 48), m, p, x * side).rotation.y = pi / 2
    }
    for (let i = 0; i < 10; i++) {
      const a = (TAU * i) / 10
      box(
        p,
        i % 2 ? carbon : silver,
        0.142 * side,
        0.155 * cos(a),
        0.155 * sin(a),
        0.021,
        0.228,
        0.03,
      ).rotation.x = a + 0.23
    }
  }
  return batch(p)
}
export function coupe(scene) {
  const root = group(scene),
    body = group(root),
    shell = group(body),
    rims = tire()
  const paint = new T.MeshPhysicalMaterial({
    color: 0x7b9da9,
    metalness: 0.8,
    roughness: 0.2,
    clearcoat: 1,
    clearcoatRoughness: 0.075,
  })
  const wheels = []
  const profile = [
    // z, width, centre, fender, bottom
    [-2.31, 0.58, 0.465, 0.44, 0.205],
    [-2.245, 0.865, 0.554, 0.559, 0.17],
    [-2.07, 0.974, 0.616, 0.669, 0.148],
    [-1.84, 1, 0.666, 0.764, 0.15],
    [-1.44, 1.016, 0.715, 0.826, 0.159],
    [-1.05, 0.998, 0.761, 0.801, 0.155],
    [-0.74, 0.978, 0.781, 0.769, 0.16],
    [0, 0.966, 0.76, 0.738, 0.165],
    [0.62, 0.997, 0.78, 0.81, 0.165],
    [1.05, 1.028, 0.79, 0.872, 0.16],
    [1.42, 1.046, 0.803, 0.907, 0.147],
    [1.82, 1.03, 0.821, 0.88, 0.155],
    [2.096, 0.995, 0.86, 0.842, 0.19],
    [2.214, 0.929, 0.876, 0.816, 0.238],
    [2.24, 0.88, 0.81, 0.78, 0.24],
  ]
  hull(
    shell,
    paint,
    profile.map(([z, w, h, f, b]) => [
      z,
      [0, h],
      [0.45 * w, h + 0.007],
      [0.72 * w, h * 0.57 + f * 0.43],
      [0.84 * w, f - 0.008],
      [0.92 * w, f],
      [0.98 * w, f - 0.042],
      [w, f - 0.108],
    ]),
  )
  // Cut the lower edge of each fender around the wheels.
  const sideRows = []
  for (let i = 0; i <= 156; i++) {
    const z = -2.31 + (4.55 * i) / 156
    let j = profile.findIndex((a) => a[0] >= z - 1e-6)
    j = Math.max(1, j)
    const v = profile[j - 1].map((v, k) =>
      T.MathUtils.lerp(v, profile[j][k], (z - profile[j - 1][0]) / (profile[j][0] - profile[j - 1][0])),
    )
    const [, w, , f, b] = v,
      dz = abs(abs(z) - 1.425)
    const l = dz < 0.394 ? 0.355 + Math.sqrt(0.394 ** 2 - dz ** 2) : b
    const t = f - 0.119
    sideRows.push([
      z,
      [w - 0.008, f - 0.084],
      [w + 0.003, max(t, l)],
      [w - 0.008, max(l, 0.51)],
      [w - 0.039, max(l, 0.3)],
      [w - 0.018, l],
      [w - 0.097, l],
    ])
  }
  hull(shell, paint, sideRows, 180)
  hull(
    shell,
    glass,
    [
      [-1.09, 0.786, 0.76, 0.75],
      [-0.89, 0.805, 0.887, 0.767],
      [-0.4, 0.792, 1.16, 0.775],
      [-0.18, 0.774, 1.236, 0.771],
      [0.38, 0.784, 1.268, 0.802],
      [0.73, 0.758, 1.218, 0.819],
      [1.14, 0.7, 1.052, 0.848],
      [1.73, 0.622, 0.815, 0.8],
    ].map(([z, w, y, b]) => [
      z,
      [0, y],
      [w * 0.53, y - 0.014],
      [w * 0.79, y - 0.048],
      [w * 0.84, y - 0.078],
      [w * 0.89, y * 0.73 + b * 0.27],
      [w, b],
      [w + 0.04, b - 0.061],
    ]),
  )
  hull(
    shell,
    carbon,
    [
      [-0.28, 1.226, 0.615],
      [-0.14, 1.255, 0.62],
      [0.36, 1.278, 0.628],
      [0.7, 1.25, 0.617],
      [0.87, 1.206, 0.608],
    ].map(([z, h, w]) => [z, [0, h], [w * 0.54, h - 0.012], [w, h - 0.046]]),
  )
  for (const s of [1, -1]) {
    const trace = (mat, r, ...pts) =>
      line(
        shell,
        mat,
        r,
        pts.map(([x, y, z]) => [x * s, y, z]),
      )
    trace(
      paint,
      0.038,
      [0.829, 0.753, -1.05],
      [0.7, 1.065, -0.534],
      [0.641, 1.183, -0.206],
      [0.65, 1.215, 0.437],
      [0.633, 1.17, 0.797],
      [0.691, 1.012, 1.2],
      [0.798, 0.864, 1.62],
    )
    trace(
      carbon,
      0.018,
      [0.805, 0.761, -1.06],
      [0.86, 0.767, -0.65],
      [0.827, 0.746, 0],
      [0.825, 0.796, 0.6],
      [0.803, 0.837, 1.31],
    )
    trace(carbon, 0.026, [0.665, 1.199, 0.491], [0.79, 0.82, 0.633])
    trace(carbon, 0.024, [0.84, 0.793, -0.73], [0.988, 0.878, -0.692])
    mesh(new RoundedBoxGeometry(0.198, 0.083, 0.14, 2, 0.04), paint, shell, 1.014 * s, 0.889, -0.694)
    box(shell, carbon, 1.015 * s, 0.886, -0.619, 0.169, 0.057, 0.008)
    trace(
      dark,
      0.005,
      [0.865, 0.764, -0.84],
      [0.972, 0.619, -0.859],
      [0.961, 0.287, -0.805],
      [0.957, 0.238, -0.675],
      [0.965, 0.224, 0.408],
      [0.985, 0.31, 0.576],
      [0.998, 0.65, 0.719],
      [0.826, 0.806, 0.715],
    )
    trace(dark, 0.009, [0.972, 0.651, 0.245], [0.979, 0.658, 0.429])
    trace(silver, 0.006, [0.981, 0.659, 0.255], [0.987, 0.666, 0.406])
    trace(
      carbon,
      0.008,
      [0.52, 0.511, -2.249],
      [0.532, 0.648, -1.902],
      [0.601, 0.726, -1.454],
      [0.679, 0.776, -1.04],
    )
    mesh(new RoundedBoxGeometry(0.128, 0.087, 2.05, 2, 0.032), carbon, shell, s * 0.956, 0.14, 0)
    for (const sign of [1, -1]) {
      const p = rims.clone(),
        z = sign * 1.425
      p.position.set(s * (sign > 0 ? 0.902 : 0.88), 0.356, z)
      root.add(p)
      wheels.push(p)
      const pts = []
      for (let i = 0; i <= 24; i++) {
        const a = (pi * i) / 24
        pts.push([
          (sign > 0 ? 1.031 : 1.008) - 0.02 * abs(cos(a)),
          0.355 + 0.395 * sin(a),
          z + 0.396 * cos(a),
        ])
      }
      trace(carbon, 0.013, ...pts)
    }
    trace(dark, 0.059, [0.542, 0.572, -2.24], [0.813, 0.628, -2.134], [0.921, 0.696, -1.94])
    for (const y of [0.568, 0.605])
      trace(white, 0.011, [0.53, y, -2.303], [0.78, y + 0.036, -2.219], [0.917, y + 0.111, -2.017])
    trace(
      red,
      0.014,
      [0.719, 0.692, 2.284],
      [0.89, 0.702, 2.239],
      [0.977, 0.715, 2.094],
      [1.01, 0.736, 1.94],
    )
    trace(carbon, 0.048, [0.675, 0.325, -2.234], [0.882, 0.332, -2.208], [0.93, 0.512, -2.16])
    for (let i = 0; i < 3; i++) box(shell, carbon, s * (0.33 + i * 0.117), 0.16, 2.032, 0.022, 0.187, 0.44)
    for (const m of [silver, dark])
      mesh(
        new T.CylinderGeometry(m === silver ? 0.078 : 0.065, m === silver ? 0.078 : 0.065, 0.17, 28),
        m,
        shell,
        s * 0.761,
        0.276,
        m === silver ? 2.185 : 2.19,
      ).rotation.x = pi / 2
  }
  box(shell, dark, 0, 0.239, 0, 1.57, 0.21, 4.315)
  const round = (m, x, y, z, w, h, d, r = 0.04) =>
    mesh(new RoundedBoxGeometry(w, h, d, 2, r), m, shell, x, y, z)
  round(dark, 0, 0.335, -2.284, 1.21, 0.238, 0.123, 0.055)
  for (let i = -8; i <= 8; i++) box(shell, carbon, i * 0.064, 0.332, -2.347, 0.013, 0.158, 0.012)
  for (const s of [-1, 1]) {
    round(carbon, 0.726 * s, 0.35, -2.254, 0.29, 0.193, 0.101, 0.03)
    for (let j = 0; j < 3; j++) round(dark, 0.73 * s, 0.305 + j * 0.046, -2.309, 0.24, 0.017, 0.01)
  }
  round(carbon, 0, 0.307, -2.227, 1.67, 0.305, 0.172, 0.07)
  round(dark, 0, 0.141, -2.137, 1.922, 0.065, 0.4)
  round(paint, 0, 0.495, 2.114, 1.877, 0.56, 0.269, 0.11)
  round(carbon, 0, 0.704, 2.217, 1.835, 0.165, 0.111)
  round(dark, 0, 0.27, 2.11, 1.803, 0.214, 0.274, 0.086)
  round(carbon, 0, 0.865, 2.151, 1.862, 0.037, 0.144)
  round(carbon, 0, 0.176, 2.171, 1.597, 0.176, 0.175)
  round(silver, 0, 0.857, 2.221, 1.634, 0.012, 0.034)
  for (let s of [-1, 1]) box(shell, silver, s * 0.024, 0.754, 2.279, 0.018, 0.049, 0.009).rotation.z = -0.41
  round(red, 0, 0.711, 2.276, 1.72, 0.02, 0.02)
  for (const s of [-1, 1]) round(red, s * 0.666, 0.668, 2.274, 0.392, 0.016, 0.02)
  for (let i = 0; i < 5; i++) round(carbon, 0, 0.4 + i * 0.032, 2.243, 1.16, 0.011, 0.02)
  const plate = new T.MeshBasicMaterial({
    map: canvas(512, 120, (c) => {
      c.fillStyle = '#e1efe9'
      c.fillRect(0, 0, 512, 120)
      c.fillStyle = '#1663ad'
      c.fillRect(0, 0, 26, 120)
      c.fillStyle = '#111'
      c.font = '900 91px sans-serif'
      c.fillText('37가  0301', 41, 96, 445)
    }),
  })
  mesh(quad, plate, shell, 0, 0.467, 2.262).scale.set(0.49, 0.116, 1)
  batch(shell)
  for (const s of [-1, 1]) {
    spot(body, 0.702 * s, 0.019, 2.287, 1.45, 4.4, 0xff0818, 0.48)
    spot(body, 0.69 * s, 0.019, -3.39, 3.62, 7.2, 0xb2e1ff, 0.65)
  }
  const shadow = spot(root, 0, 0.011, 0, 4.9, 9, 0, 1, false)
  const light = new T.SpotLight(0xc9eaff, 135, 34, 0.51, 0.69, 1.25)
  root.add(light, light.target)
  light.position.set(0, 0.74, -2.18)
  light.target.position.set(0, 0, -10)
  return { root, body, paint, glass, wheels, light, red, shadow }
}

// Trace the reflected view against virtual city blocks. The window and sign
// atlases are shared with the streets, so light travels across the bodywork.
export function lacquer(model, town, night) {
  for (const m of [model.paint, model.glass]) {
    m.onBeforeCompile = (shader) => {
      shader.uniforms.store = town.signs
      shader.uniforms.skyline = town.windows
      shader.uniforms.darkness = night
      shader.uniforms.finish = { value: m === model.paint ? 0.166 : 0.257 }
      shader.fragmentShader =
        'uniform sampler2D store,skyline; uniform float darkness,finish;\n' +
        shader.fragmentShader.replace(
          '#include <opaque_fragment>',
          `
    vec3 ray=inverseTransformDirection(reflect(-normalize(vViewPosition),normal), viewMatrix);
    vec3 pos=cameraPosition-inverseTransformDirection(vViewPosition,viewMatrix)*length(vViewPosition);
    float t=13./max(.03,length(ray.xz));
    float u=atan(ray.z,ray.x)*10.+(pos.z+pos.x)*.32;
    float h=ray.y*t+pos.y;
    vec3 city=texture2D(skyline,vec2(u/8.,h*.023)).rgb;
    float row=mod(floor(u/3.),8.);
    if(h>2.9&&h<4.6)city=texture2D(store,vec2(fract(u*.084),1.-(row+1.-(h-2.9)/1.7)/16.)).rgb*2.2;
    float top=18.+14.*fract(sin(floor(u*.34)*17.1)*95.);
    float a=step(0.,h)*step(h,top);
    outgoingLight=outgoingLight*(1.-a*.55)+a*city*finish*(1.+darkness*.36);
    #include <opaque_fragment>
   `,
        )
    }
  }
}
