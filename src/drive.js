import { blocked, nearest } from './layout.js'
const { abs, sin, cos, min, max, hypot, sign } = Math
const clamp = (x, l, h) => min(max(x, l), h)
export const spawn = () => ({
  x: 5.73,
  z: 34,
  yaw: 0,
  speed: 0,
  side: 0,
  steer: 0,
  energy: 1,
  boost: false,
  hit: 0,
  drift: 0,
})
export function sidewalk(map, x, z) {
  const i = nearest(map.X, x),
    j = nearest(map.Z, z)
  return abs(x - map.X[i]) > map.WX[i] && abs(z - map.Z[j]) > map.WZ[j]
}
export function drive(map, car, input, dt, traffic, level, poles = []) {
  const gas = input.forward - input.back
  const brake = input.brake
  car.hit = max(0, car.hit - dt)
  car.boost = !!input.boost && car.energy > 0.025 && gas > 0 && car.speed > 1
  car.energy = clamp(car.energy + dt * (car.boost ? -0.35 : 0.082 + car.drift * 0.03), 0, 1)
  const s = abs(car.speed)
  const accel = gas * car.speed < 0 ? 22 : gas > 0 ? 10.2 + level * 1.4 : 6
  car.speed += dt * (accel * gas + (car.boost ? 19 : 0))
  if (brake || !gas) car.speed = sign(car.speed) * max(0, abs(car.speed) - dt * (brake ? 13 : 2.3))
  car.speed = clamp(car.speed * Math.exp(-(0.033 + 0.0042 * s) * dt), -10, car.boost ? 57 : 44 + level * 2)
  const walk = sidewalk(map, car.x, car.z)
  if (walk && s > 9) car.speed *= Math.exp(-dt * 2)
  car.steer += (input.turn - car.steer) * (1 - Math.exp(-dt * 9))
  const turn = (car.steer * clamp(car.speed * 0.193, -1.65, 1.65) * (brake ? 1.45 : 1)) / (1 + s * 0.017)
  const yaw = car.yaw + dt * turn
  car.side = (car.side + turn * dt * car.speed) * Math.exp(-dt * (brake ? 1.64 : 8.8))
  car.drift = clamp((abs(car.side) - 1.3) / 6, 0, 1)
  const vx = -sin(yaw) * car.speed + cos(yaw) * car.side,
    vz = -cos(yaw) * car.speed - sin(yaw) * car.side
  const x = car.x + dt * vx,
    z = car.z + dt * vz
  const collision = (px, pz, angle) => {
    for (const dir of [-1, 0, 1]) {
      const u = px + dir * 1.26 * sin(angle),
        v = pz + dir * 1.26 * cos(angle)
      if (blocked(map, u, v, 1.04)) return true
      for (const [x, z] of poles) {
        if (
          hypot(u - x, v - z) < 1.14 &&
          hypot(u - x, v - z) <
            hypot(car.x + dir * 1.26 * sin(car.yaw) - x, car.z + dir * 1.26 * cos(car.yaw) - z)
        )
          return true
      }
      for (const b of traffic) {
        const dx = abs(b.o.position.x - u),
          dz = abs(b.o.position.z - v)
        if ((b.vertical ? dx : dz) < 1.76 && (b.vertical ? dz : dx) < b.r + 0.81) {
          const oldU = car.x + dir * 1.26 * sin(car.yaw),
            oldV = car.z + dir * 1.26 * cos(car.yaw)
          if (hypot(dx, dz) < hypot(b.o.position.x - oldU, b.o.position.z - oldV)) return true
        }
      }
    }
    return false
  }
  if (!collision(x, z, yaw)) {
    car.x = x
    car.z = z
    car.yaw = yaw
  } else {
    if (s > 5 && car.hit === 0) car.hit = 0.38
    if (!collision(x, car.z, yaw)) {
      car.x = x
      car.yaw = yaw
    } else if (!collision(car.x, z, yaw)) {
      car.z = z
      car.yaw = yaw
    }
    car.speed *= -0.21
    car.side = 0
  }
}
export function exitPosition(map, car) {
  for (const side of [-1.81, 1.81, -2.65, 2.65]) {
    const x = car.x + cos(car.yaw) * side,
      z = car.z - sin(car.yaw) * side
    if (!blocked(map, x, z, 0.37)) return { x, z, yaw: car.yaw }
  }
  return { x: car.x, z: car.z, yaw: car.yaw }
}

// Place a recalled car on the player's side of the nearest road. The
// longitudinal clamp keeps the full body inside the map at dead ends.
export function pickup(map, p) {
  const { X, Z, WX, WZ } = map,
    i = nearest(X, p.x),
    j = nearest(Z, p.z)
  const dx = p.x - X[i],
    dz = p.z - Z[j]
  const vert = abs(dx) - WX[i] < abs(dz) - WZ[j]
  const side = (vert ? dx : dz) < 0 ? -1 : 1
  const offset = clamp(abs(vert ? dx : dz), 1.66, (vert ? WX[i] : WZ[j]) - 1.31)
  return {
    x: vert ? X[i] + side * offset : clamp(p.x, X[0] - 5, X.at(-1) + 5),
    z: vert ? clamp(p.z, Z[0] - 5, Z.at(-1) + 5) : Z[j] + side * offset,
    yaw: vert ? (side < 0 ? Math.PI : 0) : (-side * Math.PI) / 2,
  }
}
