// Evaluate the pinned open-source landmark builders at bake time only. The temp
// module keeps the geometry assembler and specs, without browser boot code.
import fs from 'node:fs'
import { pathToFileURL, fileURLToPath } from 'node:url'
import path from 'node:path'
import { execFile } from 'node:child_process'
import { promisify } from 'node:util'
import assert from 'node:assert/strict'
import { Color } from 'three'

const source = path.resolve(process.argv[2] || '.')
const root = fileURLToPath(new URL('./_work/', import.meta.url))
const out = fileURLToPath(new URL('../Content/Seoul/Metro/', import.meta.url))
const meta = JSON.parse(fs.readFileSync(out + 'index.json'))
assert.equal(
  (await promisify(execFile)('git', ['-C', source, 'rev-parse', 'HEAD'])).stdout.trim(),
  meta.revision,
)
fs.mkdirSync(root, { recursive: true })
const base = fs.mkdtempSync(root + 'model-')
const dir = base + '/landmarks/'
const data = (name) => JSON.parse(fs.readFileSync(path.join(source, 'public/data', name + '.json')))
const world = data('world-static')
fs.copyFileSync(path.join(source, 'public/data/seoul-street-trees.bin'), out + 'trees.grid')
fs.cpSync(source + '/src/landmarks', dir, { recursive: true })
fs.copyFileSync(source + '/src/districts.js', base + '/districts.js')
const original = fs.readFileSync(dir + 'index.js', 'utf8')
const slice = (from, to) => {
  const a = original.indexOf(from),
    b = original.indexOf(to, a + 1)
  assert(a >= 0 && b > a)
  return original.slice(a, b)
}
fs.writeFileSync(
  dir + 'index.js',
  [
    "import * as THREE from 'three';",
    "import {SEOUL_HERO_LANDMARKS, SEOUL_ORIGIN, GOCHEOK_DOME_FOOTPRINT} from '../districts.js';",
    'const LM=' + JSON.stringify(data('landmarks-meta')) + ';',
    slice('const BUCKETS', 'function createGlassFacadeTextures'),
    slice('const _tmpCol', 'const FAR_OP'),
    'export { HERO_REGIONS };',
  ].join('\n'),
)
const { setSeoulHeroLandmarks } = await import(pathToFileURL(base + '/districts.js'))
setSeoulHeroLandmarks(world.heroLandmarks)
const { LandmarkAssembler, HERO_REGIONS, SEOUL_TOP15_META } = await import(
  pathToFileURL(dir + 'index.js')
)
const files = new Map(),
  c = new Color(),
  list = []
const origin = meta.origin
for (const [id, loader] of Object.entries(HERO_REGIONS)) {
  const info =
    SEOUL_TOP15_META.find((m) => m.id === id) || world.heroLandmarks.find((m) => m.id === id)
  assert(info, id)
  const building = new LandmarkAssembler()
  const builders = await loader()
  builders[id](building)
  const east = (info.lon - origin.lon) * origin.kx,
    south = (origin.lat - info.lat) * origin.kz
  const tx = Math.floor(east / 500),
    tz = Math.floor(south / 500)
  const file = 'h_' + tx + '_' + tz + '.bin'
  if (!files.has(file)) files.set(file, [])
  const m = fs.readFileSync(out + 'm_' + Math.floor(tx / 8) + '_' + Math.floor(tz / 8) + '.bin')
  const start = m.readUInt32LE(4 + 4 * ((tx & 7) + 8 * (tz & 7)))
  const col = Math.round((east - tx * 500) / 10),
    row = Math.round((south - tz * 500) / 10)
  const dem = m.readInt16LE(start + 8 + 3 * (row * 51 + col)) * 0.1
  const baseY = (world.landmarkDemY[id] ?? dem) + (info.yOff || 0)
  assert(Number.isFinite(baseY))
  let triangles = 0
  for (const [name, b] of Object.entries(building.b)) {
    const count = b.pos.length / 3
    if (!count) continue
    const glass = name === 'glass'
    const buf = Buffer.alloc(5 + count * (glass ? 13 : 9))
    buf.writeUInt32LE(count)
    buf[4] = glass ? 2 : 3
    let off = 5
    const short = (x) => {
      assert(Number.isFinite(x))
      off = buf.writeInt16LE(Math.round(x), off)
    }
    for (let i = 0; i < count; i++) {
      const j = i - (i % 3) + [0, 2, 1][i % 3]
      short((east - tx * 500 + b.pos[3 * j]) * 25)
      short((south - tz * 500 + b.pos[3 * j + 2]) * 25)
      short((baseY + b.pos[3 * j + 1]) * 25)
      const hex = c.fromArray(b.col, j * 3).getHex()
      buf[off++] = hex >> 16
      buf[off++] = hex >> 8
      buf[off++] = hex
      if (glass) {
        short(b.uv[2 * j] * 64)
        short(-b.uv[2 * j + 1] * 64)
      }
    }
    files.get(file).push(buf)
    triangles += count / 3
  }
  list.push({ id, name: info.name, file, east, south, baseY, triangles })
}
for (const [name, parts] of files)
  fs.writeFileSync(out + name, Buffer.concat([Buffer.from('SPH1'), ...parts]))
fs.writeFileSync(out + 'landmarks.json', JSON.stringify(list, null, 2) + '\n')
console.log(
  'Landmarks:',
  list.length,
  'triangles:',
  list.reduce((s, m) => s + m.triangles, 0),
)
