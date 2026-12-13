import { route, nearest } from './layout.js'
import { sin, cos, pi, TAU, hypot, clamp, V } from './shared.js'
import { rolls } from './story.js'
export const el = (id) => document.getElementById(id)
export function district(map, p) {
  const i = nearest(map.X, p.x),
    j = nearest(map.Z, p.z)
  return Math.abs(map.X[i] - p.x) < Math.abs(map.Z[j] - p.z)
    ? ['삼일대로', '관철길', '수표로', '인현길', '충무로', '을지로15길', '세운길', '배오개길', '장충길'][i]
    : ['종로', '청계천로', '청계 남길', '을지로', '인현시장길', '마른내로', '퇴계로'][j]
}
export function minimap(map, p, car, driving, target, found, yaw, large = false) {
  const c = el(large ? 'atlas' : 'mini').getContext('2d'),
    w = c.canvas.width,
    h = c.canvas.height
  const scale = large ? 1.1 : driving ? 1.26 : 2.32
  c.fillStyle = '#0a141def'
  c.fillRect(0, 0, w, h)
  c.save()
  c.translate(w / 2, h / 2)
  if (!large) c.rotate(yaw)
  c.scale(scale, scale)
  if (!large) c.translate(-p.x, -p.z)
  c.fillStyle = '#40525e'
  c.fillRect(-509, -374, 1013, 734)
  for (const b of map.blocks) {
    c.fillStyle = '#172530'
    c.fillRect(b.x1 - 2, b.z1 - 2, b.x2 - b.x1 + 4, b.z2 - b.z1 + 4)
    if (large) {
      c.fillStyle = '#202e39'
      c.fillRect(b.x1 + 4, b.z1 + 4, b.x2 - b.x1 - 8, b.z2 - b.z1 - 8)
    }
  }
  if (target) {
    const line = route(map, p.x, p.z, ...target)
    c.beginPath()
    for (const v of line) c.lineTo(...v)
    c.lineWidth = 5 / scale
    c.strokeStyle = '#d1ff43'
    c.stroke()
  }
  const dot = (x, z, r, color) => {
    c.beginPath()
    c.arc(x, z, r / scale, 0, TAU)
    c.fillStyle = color
    c.fill()
    c.strokeStyle = '#101418'
    c.lineWidth = 3 / scale
    c.stroke()
  }
  rolls.forEach(([x, z], i) => {
    if (!found.includes(i)) dot(x, z, 7, '#ffae33')
  })
  if (!driving) dot(car.x, car.z, 10, '#55d7ff')
  if (target) dot(...target, 11, '#d1ff43')
  if (large) {
    c.fillStyle = '#b3c7d6'
    c.textAlign = 'center'
    c.font = 'bold 18px sans-serif'
    for (const [string, x, z] of [
      ['종로', -200, -298],
      ['청계천', 98, -275],
      ['세운상가', 261, -63],
      ['을지로3가', -74, 53],
      ['명동', -312, 265],
      ['충무로', 108, 274],
    ])
      c.fillText(string, x, z)
  }
  c.translate(p.x, p.z)
  c.rotate(-p.yaw)
  c.scale(1 / scale, 1 / scale)
  c.beginPath()
  c.moveTo(0, -18)
  c.lineTo(13, 13)
  c.lineTo(0, 8)
  c.lineTo(-13, 13)
  c.closePath()
  c.fillStyle = 'white'
  c.strokeStyle = '#142132'
  c.lineWidth = 4
  c.stroke()
  c.fill()
  c.restore()
}
export function mark(camera, p, target) {
  const o = el('marker')
  const d = target ? hypot(p.x - target[0], p.z - target[1]) : 0
  o.hidden = d < 5
  if (o.hidden) return
  const point = V(target[0], 2.5 + d * 0.019, target[1]).project(camera)
  o.style.left = clamp(50 + point.x * 50 * (point.z > 1 ? -500 : 1), 6, 94) + '%'
  o.style.top = (point.z > 1 ? 62 : clamp(50 - point.y * 50, 25, 71)) + '%'
  o.lastElementChild.innerText = Math.round(d) + ' m'
}
