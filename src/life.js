import * as T from 'three'
import {
  sin,
  cos,
  pi,
  TAU,
  hypot,
  abs,
  V,
  C,
  group,
  mesh,
  flat,
  metal,
  box,
  batch,
  rng,
  spot,
  clamp,
  mix,
} from './shared.js'
import { RoundedBoxGeometry } from 'three/addons/geometries/RoundedBoxGeometry.js'
import { nearest } from './layout.js'

export function pedestrian(color, umbrella, hair) {
  const p = group(),
    body = group(p),
    coat = metal(color),
    pant = metal(0x24242a),
    shoe = metal(0x151619),
    skin = metal(0xc69271)
  const shape = (o, m, x, y, z, w, h, d) =>
    mesh(new T.SphereGeometry(1, 9, 8), m, o, x, y, z).scale.set(w, h, d)
  shape(body, coat, 0, 1.15, 0, 0.222, 0.393, 0.144)
  shape(body, pant, 0, 0.904, 0, 0.174, 0.114, 0.132)
  shape(body, skin, 0, 1.57, 0, 0.104, 0.142, 0.125)
  shape(body, shoe, 0, 1.625, 0.034, 0.12, 0.128, 0.131)
  if (hair) shape(body, shoe, 0, 1.53, 0.093, 0.135, 0.168, 0.095)
  if (umbrella) {
    mesh(new T.CylinderGeometry(0.011, 0.011, 0.97, 6), pant, body, 0.257, 1.628, -0.174)
    mesh(
      new T.SphereGeometry(0.616, 12, 6, 0, TAU, 0, pi * 0.49),
      metal(umbrella),
      body,
      0.057,
      1.793,
      -0.08,
    ).scale.y = 0.4
    mesh(new T.CylinderGeometry(0.013, 0.013, 0.182, 6), shoe, body, 0.057, 2.011, -0.08)
    shape(body, coat, 0.221, 1.237, 0, 0.077, 0.191, 0.085)
    shape(body, coat, 0.244, 1.123, -0.083, 0.067, 0.081, 0.148)
    shape(body, skin, 0.256, 1.128, -0.198, 0.049, 0.064, 0.049)
  }
  batch(body)
  for (const s of [-1, 1]) {
    const leg = group(p, 0.089 * s, 0.886, 0)
    shape(leg, pant, 0, -0.211, 0, 0.085, 0.26, 0.107)
    shape(leg, pant, 0, -0.621, 0.012, 0.064, 0.219, 0.066)
    shape(leg, shoe, 0, -0.821, -0.041, 0.068, 0.066, 0.129)
    batch(leg)
    const arm = group(p, s * 0.206, 1.382, 0)
    if (s < 0 || !umbrella) {
      shape(arm, coat, 0.026 * s, -0.249, 0, 0.064, 0.292, 0.081)
      shape(arm, skin, 0.022 * s, -0.536, -0.02, 0.046, 0.088, 0.056)
      batch(arm)
    }
  }
  spot(p, 0, 0.022, 0, 1.7, 2, 0, 1, false)
  return p
}

function sedan(color, bus, taxi) {
  const root = group(),
    p = group(root),
    body = metal(color, 0.56, 0.27),
    rim = metal(0x98a1a9, 0.72, 0.31),
    black = metal(0x12151a),
    glass = metal(0x17263a, 0.57, 0.16)
  const red = flat(0xff1b18, 4),
    light = flat(0xfff3da, 3.1)
  const shape = (m, x, y, z, w, h, d, r) => mesh(new RoundedBoxGeometry(w, h, d, 1, r), m, p, x, y, z)
  const l = bus ? 4.7 : 2.22,
    w = bus ? 1.18 : 0.92
  if (bus) {
    shape(body, 0, 1.55, 0, 2 * w, 2.53, l * 2, 0.13)
    shape(glass, 0, 1.963, 0, 2 * w + 0.022, 1.11, l * 2 + 0.05, 0.091)
    for (let i = -4; i < 5; i++) box(p, black, 0, 2, i, 2 * w + 0.031, 1.14, 0.076)
    box(p, rim, 0, 2.86, 0, 1.85, 0.237, 6.25)
    for (const z of [-3, 1.5]) box(p, black, w, 0.96, z, 0.044, 1.71, 1.2)
    box(p, light, 0, 2.663, -l - 0.009, 1.67, 0.161, 0.018)
  } else {
    shape(body, 0, 0.569, 0, 1.84, 0.696, 4.44, 0.18)
    shape(glass, 0, 1.029, 0.126, 1.64, 0.737, 2.742, 0.333)
    shape(body, 0, 1.376, 0.126, 1.316, 0.082, 2.008, 0.04)
    box(p, black, 0, 1.138, 0.11, 1.65, 0.44, 0.123)
    if (taxi) shape(light, 0, 1.491, 0, 0.509, 0.146, 0.175, 0.047)
  }
  for (const s of [-1, 1]) {
    shape(light, s * (w - 0.25), 0.664, -l, 0.418, 0.124, 0.063, 0.031)
    shape(red, s * (w - 0.241), 0.697, l, 0.43, 0.13, 0.062, 0.031)
    for (const u of [-1, 1]) {
      const r = bus ? 0.426 : 0.327
      mesh(new T.CylinderGeometry(r, r, 0.234, 16), black, p, s * (w - 0.077), r, u * l * 0.64).rotation.z =
        pi / 2
      mesh(
        new T.CylinderGeometry(r * 0.65, r * 0.65, 0.246, 12),
        rim,
        p,
        s * (w - 0.077),
        r,
        u * l * 0.64,
      ).rotation.z = pi / 2
    }
  }
  box(p, black, 0, 0.427, -l, 0.801, 0.22, 0.035)
  box(p, rim, 0, 0.49, l, 0.48, 0.139, 0.039)
  batch(p)
  spot(root, 0, 0.016, 0, 5, 4.2 * l, 0, 1, false)
  spot(root, 0, 0.023, -l - 1, 3, 6, 0xd2f2ff, 0.37)
  spot(root, 0, 0.024, l, 3, 4, 0xff1924, 0.28)
  return root
}
export function life(scene, map, town) {
  const { X, Z, WX, WZ } = map,
    rand = rng(71)
  const walkers = [0x466b6e, 0x613343, 0x22232b, 0x845941, 0xb6a48c, 0x3c4564, 0x9f3221, 0x20252e].map(
    (c, i) => pedestrian(c, [0x24344e, 0xb53923, 0xffb62f, 0x222630, 0x454656][i], i % 2),
  )
  const people = Array.from({ length: 30 }, (_, i) => {
    const o = walkers[i % walkers.length].clone()
    scene.add(o)
    o.scale.setScalar(0.94 + rand() * 0.13)
    return o
  })
  const models = [0xd9d9d8, 0x323642, 0x818485, 0xfe8129, 0x154fc9, 0x2b8343].map((c, i) =>
    sedan(c, i >= 4, i === 3),
  )
  const traffic = []
  for (const [vertical, lanes, widths, axes] of [
    [true, X, WX, Z],
    [false, Z, WZ, X],
  ]) {
    lanes.forEach((l, i) => {
      for (const dir of [-1, 1]) {
        const len = axes.at(-1) - axes[0],
          n = Math.round(len / 164)
        for (let j = 0; j < n; j++) {
          let model = widths[i] >= 7 && rand() < 0.18 ? 4 + Math.floor(rand() * 2) : Math.floor(rand() * 4)
          const o = models[model].clone()
          scene.add(o)
          const lateral = l + (vertical ? -1 : 1) * dir * (widths[i] >= 6 ? 2.38 : 1.98)
          const axis = axes[0] + ((j + 0.15 + 0.51 * rand()) * len) / n
          o.rotation.y = vertical ? (dir === 1 ? pi : 0) : (-dir * pi) / 2
          traffic.push({
            o,
            vertical,
            dir,
            lateral,
            axis,
            axes,
            speed: 8,
            target: 8 + rand() * 5,
            r: model >= 4 ? 4.76 : 2.26,
          })
        }
      }
    })
  }
  const paths = town.walks.map(([x, z, u, v, a]) => ({
    x,
    z,
    u,
    v,
    a,
    len: hypot(x - u, z - v),
    offset: rand(),
    pace: 1 + rand() * 0.53,
  }))
  const near = [],
    nearPeople = []
  return function update(x, z, t, dt, car) {
    near.length = 0
    for (const b of traffic) {
      const { o, vertical, dir, lateral, axes } = b
      const dist = (vertical ? car.z : car.x) - b.axis
      const toPerson = dir * ((vertical ? z : x) - b.axis)
      const pedestrianAhead = abs((vertical ? x : z) - lateral) < 1.63 && toPerson > 0 && toPerson < b.r + 4
      const yieldToCar =
        pedestrianAhead ||
        (abs((vertical ? car.x : car.z) - lateral) < 2.19 && dir * dist > 0 && dir * dist < b.r + 5)
      const signal = (t + (vertical ? 0 : 12)) % 24 >= 11
      let wait = false
      if (signal)
        for (const cross of axes) {
          const until = (cross - b.axis) * dir - b.r
          if (until > 13 && until < 19) wait = true
        }
      b.speed = T.MathUtils.damp(
        b.speed,
        wait || yieldToCar ? 0 : b.target,
        wait || yieldToCar ? 6 : 1.2,
        dt,
      )
      b.axis += dir * b.speed * dt
      if (b.axis < axes[0] - 12) b.axis = axes.at(-1) + 12
      if (b.axis > axes.at(-1) + 12) b.axis = axes[0] - 12
      const u = vertical ? lateral : b.axis,
        v = vertical ? b.axis : lateral
      o.visible = abs(x - u) + abs(z - v) < 182
      if (!o.visible) continue
      o.position.set(u, 0, v)
      if (abs(u - x) + abs(v - z) < 15) near.push(b)
    }
    let i = 0
    for (const path of paths) {
      const { x: sx, z: sz, u, v, a, len, offset, pace } = path
      if (abs(x - sx) > len + 60 || abs(z - sz) > len + 60) continue
      for (let k = 0; k < 4; k++) {
        const f = ((t * pace) / len + offset + k * 0.495) % 2
        const d = 1 - abs(1 - f)
        const u0 = mix(sx, u, d) + sin(a) * (k % 2 ? -0.51 : 0.32),
          v0 = mix(sz, v, d) + cos(a) * (k % 2 ? -0.51 : 0.32)
        const dist = hypot(u0 - x, v0 - z)
        if (dist < 64) nearPeople.push([dist, u0, v0, a + (f < 1 ? -pi / 2 : pi / 2), pace, k])
      }
    }
    nearPeople.sort((a, b) => a[0] - b[0])
    for (const o of people) {
      const spec = nearPeople[i++]
      o.visible = !!spec
      if (!spec) continue
      const [, u, v, a, pace, k] = spec,
        cycle = (t * pace + k) * 5.2
      o.position.set(u, 0.109 + abs(sin(cycle)) * 0.026, v)
      o.rotation.y = a
      for (let j = 1; j <= 4; j++)
        o.children[j].rotation.x = sin(cycle) * (j === 1 || j === 4 ? 0.41 : -0.41)
    }
    nearPeople.length = 0
    return near
  }
}
