// Web Audio only. Engine harmonics, filtered rain and a generative score.
export function sound() {
  let ctx,
    bus,
    motor,
    rain,
    skid,
    seq = 0,
    next = 0,
    enabled = true,
    music = true
  function tone(hz, time, len, gain = 0.12, type = 'sine', end = hz) {
    if (!ctx) return
    const o = ctx.createOscillator(),
      v = ctx.createGain()
    o.type = type
    o.frequency.setValueAtTime(hz, time)
    o.frequency.exponentialRampToValueAtTime(end, time + len)
    v.gain.setValueAtTime(0.0001, time)
    v.gain.exponentialRampToValueAtTime(gain, time + 0.022)
    v.gain.exponentialRampToValueAtTime(0.0001, time + len)
    o.connect(v).connect(bus)
    o.start(time)
    o.stop(time + len + 0.01)
  }
  function start() {
    if (ctx) {
      ctx.resume()
      return
    }
    ctx = new AudioContext()
    bus = ctx.createGain()
    bus.gain.value = 0.66
    bus.connect(ctx.destination)
    const buf = ctx.createBuffer(1, ctx.sampleRate * 3, ctx.sampleRate)
    const a = buf.getChannelData(0)
    for (let i = 0; i < a.length; i++) a[i] = Math.random() * 2 - 1
    function noise(freq, type, volume) {
      const o = ctx.createBufferSource(),
        f = ctx.createBiquadFilter(),
        g = ctx.createGain()
      f.type = type
      f.frequency.value = freq
      g.gain.value = volume
      o.buffer = buf
      o.loop = true
      o.connect(f).connect(g).connect(bus)
      o.start()
      return g
    }
    rain = noise(1250, 'lowpass', 0.069)
    skid = noise(2410, 'bandpass', 0)
    motor = [1, 2, 3, 4.04].map((a, i) => {
      const o = ctx.createOscillator(),
        g = ctx.createGain(),
        f = ctx.createBiquadFilter()
      o.type = i ? 'triangle' : 'sawtooth'
      g.gain.value = 0
      f.frequency.value = 270
      o.connect(f).connect(g).connect(bus)
      o.start()
      return { o, g, f, a }
    })
  }
  function effect(key) {
    if (!ctx) return
    const t = ctx.currentTime
    if (key === 'crash') tone(162, t, 0.34, 0.38, 'triangle', 22)
    if (key === 'door') {
      tone(87, t, 0.19, 0.39, 'triangle', 33)
      tone(120, t + 0.12, 0.146, 0.3, 'sine', 39)
    }
    if (key === 'step') tone(126, t, 0.124, 0.103, 'triangle', 38)
    if (key === 'money')
      for (const [i, f] of [440, 659, 880, 1318].entries()) tone(f, t + i * 0.102, 0.78, 0.12)
    if (key === 'ok') tone(640, t, 0.265, 0.079, 'sine', 922)
  }
  function update(speed, gas, drift, on, wet, paused) {
    if (!ctx) return
    const t = ctx.currentTime
    bus.gain.setTargetAtTime(enabled ? (paused ? 0.18 : 0.64) : 0, t, 0.08)
    rain.gain.setTargetAtTime((wet ? 0.103 : 0.016) + speed * 0.0013, t, 0.32)
    skid.gain.setTargetAtTime(drift * 0.17, t, 0.07)
    const gear = 1 + Math.floor(speed / 12)
    for (const { o, g, a, f } of motor) {
      o.frequency.setTargetAtTime(a * (29 + (speed * 6) / (0.6 + gear * 0.44) + (gas ? 9 : 0)), t, 0.083)
      f.frequency.setTargetAtTime(149 + speed * 9 + (gas ? 175 : 0), t, 0.1)
      g.gain.setTargetAtTime(on ? (0.079 + (gas ? 0.071 : 0.006)) / a : 0, t, 0.09)
    }
    if (t > next && music && !paused) {
      next = t + 0.222
      const chord = [
        [55, 65.406, 82.407, 123.47],
        [43.654, 65.406, 82.407, 110],
        [49, 73.416, 98, 123.47],
        [41.203, 61.735, 82.407, 98],
      ][Math.floor(seq / 16) % 4]
      if (seq % 8 === 0)
        chord.forEach((f, i) => tone(f * (i ? 2 : 1), t + 0.04 * i, 3.2, i ? 0.046 : 0.139, 'triangle'))
      if (on && seq % 4 === 0) tone(122, t, 0.24, 0.23, 'sine', 38)
      if ([2, 5, 8, 14].includes(seq % 16)) tone(chord[(seq * 3) % 4] * (seq % 3 ? 4 : 8), t, 1.69, 0.039)
      seq++
    }
  }
  return {
    start,
    effect,
    update,
    mute() {
      return (enabled = !enabled)
    },
    radio() {
      return (music = !music)
    },
  }
}
