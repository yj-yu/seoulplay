import * as T from 'three'
import { nearest } from './layout.js'

// A moving exposure of the courier's car from the photograph. Round corners
// with circular arcs so the chase can be followed on the actual road network.
export function pursuit(map, car) {
  const { X, Z } = map
  const i = nearest(X, car.x),
    j = nearest(Z, car.z)
  const slope = Math.abs(Math.sin(car.yaw)) > 0.7
  const left = slope ? Math.sin(car.yaw) > 0 : car.x < X[i]
  const north = slope ? car.z < Z[j] : Math.cos(car.yaw) > 0
  const column = T.MathUtils.clamp(i - (left ? 2 : 0), 0, X.length - 3)
  const row = T.MathUtils.clamp(j - (north ? 2 : 0), 0, Z.length - 3)
  const x = X[column] + 2,
    z = Z[row] + 2,
    u = X[column + 2] - 2,
    v = Z[row + 2] - 2,
    r = 10
  const track = new T.Path()
  track.moveTo(x + r, z)
  track.lineTo(u - r, z)
  track.absarc(u - r, z + r, r, -Math.PI / 2, 0)
  track.lineTo(u, v - r)
  track.absarc(u - r, v - r, r, 0, Math.PI / 2)
  track.lineTo(x + r, v)
  track.absarc(x + r, v - r, r, Math.PI / 2, Math.PI)
  track.lineTo(x, z + r)
  track.absarc(x + r, z + r, r, Math.PI, Math.PI * 1.5)
  const length = track.getLength()
  let distance = Infinity,
    progress = 0
  const vec = new T.Vector2(car.x, car.z)
  for (let k = 0; k < length; k += 3) {
    const h = track.getPoint(k / length).distanceTo(vec)
    if (h < distance) {
      distance = h
      progress = k
    }
  }
  const sign =
    track.getTangent(progress / length).dot(new T.Vector2(-Math.sin(car.yaw), -Math.cos(car.yaw))) > 0
      ? 1
      : -1
  progress += sign * 21
  const next = (d) => track.getPoint(T.MathUtils.euclideanModulo(progress + d * sign, length) / length)
  const state = { target: [0, 0], yaw: 0, caught: 0, clock: 80 }
  function update(dt, p, driving) {
    const a = next(0),
      b = next(1),
      c = next(12)
    const gap = Math.hypot(p.x - a.x, p.z - a.y)
    const curve = Math.abs(c.clone().sub(b).normalize().dot(b.clone().sub(a).normalize()))
    state.target = [a.x, a.y]
    state.yaw = Math.atan2(a.x - b.x, a.y - b.y)
    const speed = curve < 0.985 ? 8 : gap > 65 ? 10 : 18 + 4 * Math.sin(state.clock * 0.59)
    progress += dt * sign * speed
    if (driving && gap < 30) state.caught = Math.min(12, state.caught + dt)
    state.clock -= dt
    return state.caught >= 12 ? 'won' : state.clock <= 0 ? 'lost' : 'racing'
  }
  update(0, car, true)
  return { state, update }
}
