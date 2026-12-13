// Rebuild with Node 22 from the pinned KoreaWorld checkout. No remote API.
import fs from 'node:fs'
import path from 'node:path'
import { pathToFileURL, fileURLToPath } from 'node:url'
import { createHash } from 'node:crypto'
import { execFile } from 'node:child_process'
import { promisify } from 'node:util'
import assert from 'node:assert/strict'
import { ShapeUtils, Vector2 } from 'three'
const source = path.resolve(process.argv[2] || '.')
const revision = '9ddefa089653f4688212ea89f2d37bea2f646f27'
assert.equal(
  (await promisify(execFile)('git', ['-C', source, 'rev-parse', 'HEAD'])).stdout.trim(),
  revision,
)
const load = (p) => import(pathToFileURL(path.join(source, 'src', p)))
const { decodeChunk, decodeTerrainTile } = await load('chunk-decode.js')
const han = await load('han-geo.js')
const read = (p) => fs.readFileSync(path.join(source, 'public', p))
function bin(p) {
  const b = read('chunks/' + p)
  return b.buffer.slice(b.byteOffset, b.byteOffset + b.length)
}
const manifest = JSON.parse(read('chunks/manifest.json')),
  river = JSON.parse(read('data/han-river.json'))
const out = fileURLToPath(new URL('../Content/Seoul/Metro/', import.meta.url))
fs.mkdirSync(out, { recursive: true })
assert.equal(manifest.chunkSize, 500)
assert.deepEqual(manifest.origin, { lat: 37.5665, lon: 126.978, kx: 88237.38064104556, kz: 110950 })
han.setHanBridgePacked(river.packed, river.rail)
const stats = {
  revision,
  origin: manifest.origin,
  districts: manifest.stats.districts,
  sourceChunks: 0,
  terrain: 0,
  degenerate: [],
  excluded: [],
  indexDrift: [],
  buildings: 0,
  estimatedHeights: 0,
  roads: 0,
  bridges: [],
  packs: {},
}
const tiles = new Map(),
  dem = new Map(),
  key = (x, z) => x + ',' + z
const floor = Math.floor
for (const k of manifest.terrain.tiles) {
  const t = decodeTerrainTile(bin('height_' + k.replace(',', '_') + '.bin'))
  assert.equal(k, key(t.tx, t.tz))
  assert.equal(t.cell, 10)
  assert.equal(t.halo, 2)
  dem.set(k, t)
  stats.terrain++
  for (let i = 0; i < 4; i++) {
    const x = 2 * t.tx + (i & 1),
      z = 2 * t.tz + (i >> 1)
    tiles.set(key(x, z), { x, z, t, buildings: [], lines: [] })
  }
}
const sourceCell = (x, z) => tiles.get(key(floor(x / 500), floor(z / 500)))
// Always take a shared edge from its positive-side tile if present.
function grid(x, z, fallback) {
  const t = dem.get(key(floor(x / 1000), floor(z / 1000))) || fallback
  assert(t)
  const i = Math.round((z - t.z0) / 10) * t.n + Math.round((x - t.x0) / 10)
  return [t.heights[i], t.cover[i]]
}
function ground(x, z) {
  const a = floor(x / 10) * 10,
    b = floor(z / 10) * 10,
    s = (x - a) / 10,
    t = (z - b) / 10
  const d = sourceCell(x, z)?.t
  if (!d) return 0
  const h = (u, v) => grid(u, v, d)[0]
  return (
    (1 - t) * ((1 - s) * h(a, b) + s * h(a + 10, b)) +
    t * ((1 - s) * h(a, b + 10) + s * h(a + 10, b + 10))
  )
}
// Each path carries absolute elevations in decimetres. Divide long paths at
// shared vertices, so a road never depends on a distant owner's visibility.
function addLine(points, c, w, f) {
  let run
  for (let i = 1; i < points.length; i++) {
    const a = points[i - 1],
      b = points[i],
      cell = sourceCell((a[0] + b[0]) / 2, (a[1] + b[1]) / 2)
    if (!cell) {
      run = null
      continue
    }
    if (!run || run.cell !== cell) {
      run = { cell, c, w, f, points: [a] }
      cell.lines.push(run)
    }
    run.points.push(b)
  }
}
const rounds = (x) => Math.round(x * 10) / 10
const work = [],
  ends = new Map(),
  ptKey = (x, z) => key(rounds(x), rounds(z))
for (const [k, meta] of Object.entries(manifest.chunks)) {
  const q = decodeChunk(bin(meta.file))
  assert.equal(k, key(q.tx, q.tz))
  if (q.roads.length !== meta.r || q.buildings.length !== meta.b)
    stats.indexDrift.push({ k, roads: q.roads.length, listed: meta.r })
  const cell = tiles.get(k)
  if (!cell) {
    stats.excluded.push({
      k,
      b: q.buildings.length,
      r: q.roads.length,
      reason: 'outside elevation grid',
    })
    continue
  }
  stats.sourceChunks++
  for (const [id, b] of q.buildings.entries()) {
    const points = []
    for (let i = 0; i < b.pts.length; i += 2)
      points.push(new Vector2(rounds(b.pts[i]), rounds(b.pts[i + 1])))
    if (ShapeUtils.isClockWise(points)) points.reverse()
    const roof = ShapeUtils.triangulateShape(points, []).flat()
    if (!roof.length) {
      stats.degenerate.push([k, id])
      continue
    }
    assert(points.length >= 3 && points.length <= 65535)
    const x = points.reduce((v, p) => v + p.x, 0) / points.length,
      z = points.reduce((v, p) => v + p.y, 0) / points.length
    cell.buildings.push({
      id,
      points,
      roof,
      h: b.h,
      kind: b.k + (b.hEst ? 128 : 0),
      flags: b.flags,
      base: ground(x, z),
    })
    stats.buildings++
    stats.estimatedHeights += b.hEst
  }
  for (const r of q.roads) {
    stats.roads++
    if (r.flags & 1)
      for (const i of [0, r.pts.length - 2]) {
        const e = ptKey(r.pts[i], r.pts[i + 1])
        ends.set(e, (ends.get(e) || 0) + 1)
      }
    work.push(r)
  }
}
for (const { c, w, flags: f, pts: p } of work) {
  let len = 0
  for (let i = 2; i < p.length; i += 2) len += Math.hypot(p[i] - p[i - 2], p[i + 1] - p[i - 1])
  if (len < 0.1) continue
  const br = !!(f & 1),
    rise = f & 128 ? [6.5, 13, 19.5, 0.45][(f >> 5) & 3] : 5.8
  const start = ends.get(ptKey(p[0], p[1])) > 1,
    end = ends.get(ptKey(p.at(-2), p.at(-1))) > 1
  const a = [],
    sm = (t) => Math.min(1, Math.max(0, t))
  let dist = 0
  for (let i = 2; i < p.length; i += 2) {
    const dx = p[i] - p[i - 2],
      dz = p[i + 1] - p[i - 1],
      l = Math.hypot(dx, dz),
      n = Math.max(1, Math.ceil(l / 9))
    for (let j = i === 2 ? 0 : 1; j <= n; j++) {
      const x = rounds(p[i - 2] + (dx * j) / n),
        z = rounds(p[i - 1] + (dz * j) / n),
        s = dist + (l * j) / n
      const g = ground(x, z),
        h = br ? han.bridgeSurfaceAt(x, z, 4) : null
      const offset = br ? rise * Math.min(start ? 1 : sm(s / 50), end ? 1 : sm((len - s) / 50)) : 0
      a.push([x, z, h ?? g + offset])
    }
    dist += l
  }
  addLine(a, c, w, f)
}
// Separate physical bridge decks, including the lower level on double bridges.
// 16 = road deck, 17 = railway, 18 = lower deck. Flags hold the bridge index.
for (const [i, b] of han.HAN_BRIDGE_PROFILES.entries()) {
  const rail = [1, 6, 10, 20].includes(i) // Bridge index, rail metadata also includes shared road crossings.
  stats.bridges.push({ id: i, name: river.bridges[i][0], rail, decks: b.decks.length })
  for (const [j, d] of b.decks.entries()) {
    const points = [],
      n = Math.ceil((d.sB - d.sA) / 8)
    for (let k = 0; k <= n; k++) {
      const s = d.sA + ((d.sB - d.sA) * k) / n,
        o = han.offsetAt(b.curve, s)
      points.push([b.x1 + s * b.ux - o * b.uz, b.z1 + s * b.uz + o * b.ux, han.deckYAt(d, s)])
    }
    addLine(points, rail || (j && i === 18) ? 17 : j ? 18 : 16, d.w, i)
  }
}
const groups = new Map()
for (const q of tiles.values()) {
  const a = floor(q.x / 8),
    b = floor(q.z / 8),
    name = 'm_' + a + '_' + b + '.bin'
  if (!groups.has(name)) groups.set(name, Array(64).fill(null))
  groups.get(name)[(q.z - b * 8) * 8 + q.x - a * 8] = q
}
function encode(q) {
  const b = Buffer.allocUnsafe(2 ** 21)
  let at = 0
  const u8 = (x) => (at = b.writeUInt8(x, at)),
    u16 = (x) => (at = b.writeUInt16LE(x, at)),
    i16 = (x) => (at = b.writeInt16LE(x, at))
  const dm = (x) => Math.round(10 * x)
  const xy = (x, z) => {
    i16(dm(x - 500 * q.x))
    i16(dm(z - 500 * q.z))
  }
  i16(q.x)
  i16(q.z)
  u16(q.buildings.length)
  u16(q.lines.length)
  for (let j = 0; j <= 50; j++)
    for (let i = 0; i <= 50; i++) {
      const [h, c] = grid(q.x * 500 + 10 * i, q.z * 500 + 10 * j, q.t)
      i16(dm(h))
      u8(c)
    }
  for (const a of q.buildings) {
    u16(a.id)
    u16(dm(a.h))
    i16(dm(a.base))
    u8(a.kind)
    u8(a.flags)
    u16(a.points.length)
    u16(a.roof.length)
    for (const p of a.points) xy(p.x, p.y)
    for (const i of a.roof) (a.points.length > 256 ? u16 : u8)(i)
  }
  for (const l of q.lines) {
    u8(l.c)
    u8(l.f)
    u16(dm(l.w))
    u16(l.points.length)
    for (const [x, z, h] of l.points) {
      xy(x, z)
      i16(dm(h))
    }
  }
  return b.subarray(0, at)
}
let total = 0
for (const [name, group] of groups) {
  const header = Buffer.alloc(264)
  header.write('SPM1')
  const payload = [header]
  let off = 264
  for (const [i, q] of group.entries()) {
    header.writeUInt32LE(off, 4 + i * 4)
    if (q) {
      const bytes = encode(q)
      payload.push(bytes)
      off += bytes.length
    }
  }
  header.writeUInt32LE(off, 260)
  const data = Buffer.concat(payload)
  stats.packs[name] = createHash('sha256').update(data).digest('hex')
  fs.writeFileSync(path.join(out, name), data)
  total += data.length
}
stats.bytes = total
fs.writeFileSync(path.join(out, 'index.json'), JSON.stringify(stats, null, 2) + '\n')
console.log({
  ...stats,
  degenerate: stats.degenerate.length,
  packs: groups.size,
  bridges: stats.bridges.length,
})
