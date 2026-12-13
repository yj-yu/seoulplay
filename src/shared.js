import * as T from 'three'
import { mergeGeometries } from 'three/addons/utils/BufferGeometryUtils.js'

export const pi = Math.PI,
  TAU = 2 * pi,
  { sin, cos, abs, sqrt, hypot, min, max, atan2 } = Math
export const clamp = T.MathUtils.clamp,
  mix = T.MathUtils.lerp,
  damp = T.MathUtils.damp
export const angle = (a, b, t) => a + atan2(sin(b - a), cos(b - a)) * t
export const C = (c) => new T.Color(c),
  V = (...a) => new T.Vector3(...a)
export const mesh = (g, m, p, x = 0, y = 0, z = 0) => {
  const o = new T.Mesh(g, m)
  o.position.set(x, y, z)
  p.add(o)
  return o
}
export const group = (p, x = 0, y = 0, z = 0) => {
  const o = new T.Group()
  o.position.set(x, y, z)
  p?.add(o)
  return o
}
export function rng(seed) {
  return () => (seed = (Math.imul(1664525, seed) + 1013904223) >>> 0) / 4294967296
}
export function canvas(w, h, paint, srgb = true) {
  const c = document.createElement('canvas')
  c.width = w
  c.height = h
  paint(c.getContext('2d'), w, h)
  const tex = new T.CanvasTexture(c)
  tex.anisotropy = 4
  if (srgb) tex.colorSpace = T.SRGBColorSpace
  return tex
}
export const flat = (color, ex = 1) => new T.MeshBasicMaterial({ color: C(color).multiplyScalar(ex) })
export const metal = (color, metalness = 0.1, roughness = 0.65) =>
  new T.MeshStandardMaterial({ color, roughness, metalness })
export const unit = new T.BoxGeometry(),
  quad = new T.PlaneGeometry()
export function box(p, m, x, y, z, w, h, d, rot = 0) {
  const b = mesh(unit, m, p, x, y, z)
  b.scale.set(w, h, d)
  b.rotation.y = rot
  return b
}
export function batch(p) {
  const sets = new Map()
  p.updateWorldMatrix(true, true)
  const inv = p.matrixWorld.clone().invert()
  p.traverse((o) => {
    if (!o.isMesh) return
    const g = o.geometry.index ? o.geometry.toNonIndexed() : o.geometry.clone()
    if (!g.attributes.uv)
      g.setAttribute('uv', new T.BufferAttribute(new Float32Array(g.attributes.position.count * 2), 2))
    g.applyMatrix4(new T.Matrix4().multiplyMatrices(inv, o.matrixWorld))
    if (!sets.has(o.material)) sets.set(o.material, [])
    sets.get(o.material).push(g)
  })
  p.clear()
  for (const [m, gs] of sets) mesh(mergeGeometries(gs), m, p)
  return p
}
export function haloTexture() {
  return canvas(128, 128, (c) => {
    const g = c.createRadialGradient(64, 64, 0, 64, 64, 64)
    for (const [p, a] of [
      [0, 1],
      [0.08, 0.64],
      [0.23, 0.26],
      [0.5, 0.067],
      [1, 0],
    ])
      g.addColorStop(p, 'rgba(255,255,255,' + a + ')')
    c.fillStyle = g
    c.fillRect(0, 0, 128, 128)
  })
}
export const glowMap = haloTexture()
export function spot(p, x, y, z, w, h, color, opacity = 1, add = true) {
  const m = new T.MeshBasicMaterial({
    map: glowMap,
    color,
    transparent: true,
    opacity,
    blending: add ? T.AdditiveBlending : T.NormalBlending,
    depthWrite: false,
  })
  const o = mesh(quad, m, p, x, y, z)
  o.rotation.x = -pi / 2
  o.scale.set(w, h, 1)
  return o
}
