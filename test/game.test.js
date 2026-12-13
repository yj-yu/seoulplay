import test from 'node:test'
import assert from 'node:assert/strict'
import { readFileSync } from 'node:fs'
import { streets, blocked, route } from '../src/layout.js'
import { chapters, rolls, deliveries } from '../src/story.js'
import { drive, spawn, exitPosition } from '../src/drive.js'
const map = streets(JSON.parse(readFileSync('assets/euljiro.json')))
const steps = chapters.flatMap((c) => c.steps).map((o) => [o[1], o[2]])
test('All objectives and rolls can be reached without entering a facade', () => {
  for (const [x, z] of [...steps, ...rolls, ...deliveries]) assert.ok(!blocked(map, x, z, 0.6), x + ',' + z)
})
test('Navigation between missions stays on connected streets', () => {
  for (const [x, z] of [...steps, ...rolls, ...deliveries]) {
    for (const [u, v] of [...steps, ...rolls, ...deliveries]) {
      const r = route(map, x, z, u, v)
      for (let i = 1; i < r.length; i++) {
        const [a, b] = r[i - 1],
          [c, d] = r[i]
        assert.ok(a === c || b === d)
        for (let k = 0; k < 1; k += 0.03)
          assert.ok(!blocked(map, a + (c - a) * k, b + (d - b) * k, 0.28), JSON.stringify(r))
      }
    }
  }
})
function run(car, input, seconds) {
  for (let i = 0; i < seconds * 100; i++)
    drive(map, car, { turn: 0, forward: 0, back: 0, ...input }, 0.01, [], 0)
}
test('Accelerate toward first objective, brake, exit', () => {
  const c = spawn()
  run(c, { forward: 1 }, 3.0)
  run(c, { brake: 1 }, 2.3)
  assert.ok(Math.abs(c.z + 31) < 11)
  assert.equal(c.speed, 0)
  const p = exitPosition(map, c)
  assert.ok(!blocked(map, p.x, p.z, 0.5))
})
test('Buildings stop the coupe at speed and boost recovers', () => {
  const c = spawn()
  c.yaw = -Math.PI / 2
  run(c, { forward: 1, boost: true }, 2)
  assert.ok(c.x < 11)
  assert.ok(c.energy < 1)
  run(c, { brake: true }, 10)
  assert.equal(c.energy, 1)
})
test('Positive steering turns left and reverse stays bounded', () => {
  const c = spawn()
  run(c, { forward: 1, turn: 1 }, 0.84)
  assert.ok(c.x < 5.73 && c.yaw > 0)
  run(c, { back: 1 }, 3)
  assert.ok(c.speed >= -10)
})
import { pursuit } from '../src/echo.js'
test('Ghost stays on paved routes and requires a moving pursuit', () => {
  for (const yaw of [0, Math.PI * 0.5, Math.PI, -Math.PI * 0.5]) {
    const p = { ...spawn(), yaw },
      race = pursuit(map, p)
    let result
    for (let i = 0; i < 810; i++) {
      result = race.update(0.1, p, false)
      assert.ok(!blocked(map, ...race.state.target, 1.15))
    }
    assert.equal(result, 'lost')
    const other = pursuit(map, p)
    for (let i = 0; i < 121; i++) {
      const [x, z] = other.state.target
      result = other.update(0.1, { x, z }, true)
    }
    assert.equal(result, 'won')
  }
})
import { pickup } from '../src/drive.js'
test('Recalling from either sidewalk returns a reachable car, clear of walls', () => {
  for (const [x, z] of [...steps, ...rolls, ...deliveries]) {
    const c = pickup(map, { x, z })
    assert.ok(Math.hypot(c.x - x, c.z - z) < 5.95)
    for (const s of [-1.24, 1.24])
      assert.ok(!blocked(map, c.x + s * Math.sin(c.yaw), c.z + s * Math.cos(c.yaw), 1.05))
  }
})
