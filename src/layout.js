// Tangent plane anchored at the two carriageways of Eulji-ro.
// Preserve the road spacing in the core, straighten the lanes for the game.
export function streets(data) {
  const ends = (name) =>
    data.segments
      .filter((s) => s.name === name)
      .flatMap((s) => s.g.c.map(([lat, lon]) => [(lon - 126.992) * 88200, (37.566 - lat) * 111100]))
  const crossings = (name) => ends(name).filter(([, z]) => Math.abs(z + 40) < 16)
  const avg = (ar) => ar.reduce((a, b) => a + b) / ar.length
  const [x, z] = [0, 1].map((i) => avg(crossings('충무로').map((p) => p[i])))
  const offset = (name) => Math.round(avg(crossings(name).map((p) => p[0])) - x)
  const south = Math.round(avg(ends('마른내로').map((p) => p[1])) - z)
  const X = [-495, -370, offset('수표로'), -151, 0, offset('을지로15길'), 201, 350, 490]
  const Z = [-361, -246, -129, 0, 91, south, 347]
  const WX = [8, 5, 7, 4, 8, 4, 6, 8, 7],
    WZ = [8, 5, 6, 11, 4, 7, 8]
  const blocks = []
  for (let i = 0; i < X.length - 1; i++)
    for (let j = 0; j < Z.length - 1; j++) {
      const x1 = X[i] + WX[i] + 4.4,
        x2 = X[i + 1] - WX[i + 1] - 4.4
      const z1 = Z[j] + WZ[j] + 4.4,
        z2 = Z[j + 1] - WZ[j + 1] - 4.4
      blocks.push({ x1, x2, z1, z2, i, j })
    }
  return { X, Z, WX, WZ, blocks }
}
export function nearest(arr, x) {
  let k = 0
  for (let i = 1; i < arr.length; i++) if (Math.abs(arr[i] - x) < Math.abs(arr[k] - x)) k = i
  return k
}
export function blocked(map, x, z, r) {
  return (
    x < map.X[0] - 8 + r ||
    x > map.X.at(-1) + 8 - r ||
    z < map.Z[0] - 8 + r ||
    z > map.Z.at(-1) + 8 - r ||
    map.blocks.some((b) => x > b.x1 - r && x < b.x2 + r && z > b.z1 - r && z < b.z2 + r)
  )
}
export function route(map, x, z, tx, tz) {
  const { X, Z } = map
  const i = nearest(X, x),
    j = nearest(Z, z),
    u = nearest(X, tx),
    v = nearest(Z, tz)
  const vertical = Math.abs(X[i] - x) < Math.abs(Z[j] - z),
    endVertical = Math.abs(X[u] - tx) < Math.abs(Z[v] - tz)
  const points = [[x, z]]
  if (vertical) points.push([X[i], z], [X[i], Z[v]])
  else points.push([x, Z[j]], [endVertical ? X[u] : X[i], Z[j]])
  if (vertical === endVertical) {
    if (vertical) points[2][1] = i === u ? tz : Z[nearest(Z, (z + tz) * 0.5)]
    else points[2][0] = j === v ? tx : X[nearest(X, (x + tx) * 0.5)]
    points.push(vertical ? [X[u], points[2][1]] : [points[2][0], Z[v]])
  }
  points.push(endVertical ? [X[u], tz] : [tx, Z[v]], [tx, tz])
  return points
}
