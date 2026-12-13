import * as T from 'three'
import { load } from './assets.js'
import { city } from './city.js'
import { streets, blocked, nearest } from './layout.js'
import data from '../assets/euljiro.json'
import { coupe, lacquer } from './car.js'
import { road, atmosphere, compose } from './weather.js'
import {
  pi,
  TAU,
  V,
  group,
  mesh,
  flat,
  sin,
  cos,
  abs,
  max,
  min,
  atan2,
  hypot,
  angle,
  mix,
  damp,
  clamp,
  spot,
} from './shared.js'
import { drive, spawn, exitPosition, sidewalk, pickup } from './drive.js'
import { life, pedestrian } from './life.js'
import { pursuit } from './echo.js'
import { sound } from './sound.js'
import { chapters, rolls, deliveries, colors } from './story.js'
import { el, district, minimap, mark } from './navigation.js'

const map = streets(data),
  input = new Set(),
  audio = sound()
const distance = (p, x, z) => hypot(p.x - x, p.z - z)
const key = 'afterrain-01'
const cash = (v) => '₩ ' + v.toLocaleString('ko-KR')
const coarse = matchMedia('(pointer:coarse)').matches
const profile = { chapter: 0, cash: 0, engine: 0, color: 0, found: [], best: 0, trips: 0 }
try {
  Object.assign(profile, JSON.parse(localStorage.getItem(key)))
} catch {}
function save() {
  try {
    localStorage.setItem(key, JSON.stringify(profile))
  } catch {}
}
async function start() {
  const params = new URLSearchParams(location.search)
  const low = params.has('low') || (!params.has('high') && coarse)
  const renderer = new T.WebGLRenderer({ powerPreference: 'high-performance', antialias: false })
  document.body.prepend(renderer.domElement)
  const scene = new T.Scene(),
    camera = new T.PerspectiveCamera(60, 1, 0.075, 1650)
  const tex = await load(),
    weather = atmosphere(scene, tex.sky)
  const model = coupe(scene),
    town = city(scene, map, tex),
    u = road(scene, map, tex, low)
  const draw = compose(renderer, scene, camera, low),
    traffic = life(scene, map, town)
  lacquer(model, town, u.night)
  const rider = group(scene),
    hero = tex.hero
  rider.add(hero)
  const shadow = spot(scene, 0, 0.025, 0, 1.47, 1.6, 0, 0.89, false)
  const joint = {}
  for (const n of [
    'Pelvis',
    'Jacket',
    'Helmet',
    'ArmL',
    'ArmR',
    'GloveL',
    'GloveR',
    'HipL',
    'HipR',
    'KneeL',
    'KneeR',
    'BootL',
    'BootR',
  ])
    joint[n] = hero.getObjectByName(n)
  const loot = rolls.map(([x, z]) => {
    const o = group(scene, x, 1, z),
      m = flat(0xffaa1f, 2.5)
    mesh(new T.TorusGeometry(0.35, 0.031, 8, 32), m, o)
    mesh(new T.OctahedronGeometry(0.143), m, o)
    spot(o, 0, -0.9, 0, 3, 3, 0xffa118, 0.6)
    return o
  })
  const friend = pedestrian(0x424e76, 0xffc531, true)
  scene.add(friend)
  const ghost = group(scene)
  const afterimage = model.body.children[0].clone()
  afterimage.traverse((o) => {
    if (o.isMesh)
      o.material = new T.MeshBasicMaterial({
        color: o.material === model.paint ? 0x21cdfe : 0x69a1e3,
        transparent: true,
        opacity: 0.45,
        depthWrite: false,
        side: T.DoubleSide,
      })
  })
  ghost.add(afterimage)
  for (const tire of model.wheels) ghost.add(tire.clone())
  spot(ghost, 0, 0.026, 0, 5.2, 8.1, 0x2ccfff, 1.45)
  ghost.visible = false
  let race = null
  function chase() {
    if (mode !== 'free') {
      info('자유 주행에서 이용할 수 있어요')
      return
    }
    if (race) {
      race = null
      info('추격 중단')
      return
    }
    if (!driving) {
      info('먼저 차에 탑승하세요')
      return
    }
    delivery = 0
    waypoint = null
    race = pursuit(map, car)
    nightGoal = 1
    audio.effect('ok')
    say('사진 속 파란 차를 따라가세요. 30m 안에 머문 시간을 합산합니다.')
  }
  function updateRace(dt) {
    const result = race.update(dt, player(), driving)
    if (result === 'won') {
      race = null
      profile.cash += 40000
      save()
      audio.effect('money')
      info('잔상 추격 성공   +₩40,000', 4)
    } else if (result === 'lost') {
      race = null
      info('잔상을 놓쳤습니다', 4)
    }
  }
  const gate = group(scene)
  const green = flat(0xcfff31, 2.3)
  mesh(new T.RingGeometry(0.96, 1, 64), green, gate).rotation.x = -pi / 2
  spot(gate, 0, 0.01, 0, 2, 2, 0xb8fa34, 0.6)
  const car = spawn(),
    person = { x: 7.49, z: 36, yaw: 0 }
  let night = params.has('night') ? 1 : 0,
    nightGoal = night,
    t = 0,
    last = 0,
    mode = 'title',
    paused = false,
    photo = false,
    driving = false,
    rain = true,
    view = 0,
    camYaw = 0,
    pitch = 0.11,
    zoom = 1,
    orbit = 0
  let step = 0,
    remaining = 0,
    delivery = 0,
    waypoint = null,
    msgUntil = 0,
    subUntil = 0,
    move = 0,
    cycle = 0,
    jump = 0,
    vy = 0,
    camKick = 0,
    slide = 0
  let mouse = null,
    stick = null,
    axisX = 0,
    axisY = 0,
    occupation = 0,
    dialogue = ''
  const closePoles = []
  function nearby(x, z) {
    closePoles.length = 0
    for (const pole of town.poles) if (abs(pole[0] - x) + abs(pole[1] - z) < 16) closePoles.push(pole)
  }
  const player = () => (driving ? car : person)
  const chapter = () => chapters[profile.chapter]
  const objective = () => (mode === 'story' ? chapter()?.steps[step] : null)
  function info(s, secs = 2.6) {
    el('msg').innerText = s
    msgUntil = t + secs
    el('feedback').innerText = s
  }
  function say(s) {
    el('sub').innerText = s
    subUntil = t + 6
    dialogue = s
  }
  function goal() {
    if (race) return race.state.target
    const obj = objective()
    if (obj) return obj[3] === 'car' ? [car.x, car.z] : [obj[1], obj[2]]
    if (mode === 'free' && delivery) return deliveries[(delivery - 1) % deliveries.length].slice(0, 2)
    return null
  }
  function journey(free) {
    race = null
    if (!free && profile.chapter >= chapters.length) {
      profile.chapter = 0
      save()
    }
    mode = free ? 'free' : 'story'
    step = remaining = delivery = 0
    waypoint = null
    say(free ? '자유 주행  /  J로 심부름 받기　 M으로 지도 열기' : chapter().intro)
  }
  function begin(free) {
    if (mode !== 'title') return
    audio.start()
    audio.effect('ok')
    el('title').hidden = true
    el('play').hidden = false
    journey(free)
    nightGoal = free || !profile.chapter ? nightGoal : 1
    driving = free
    camYaw = 0
    pitch = 0.11
    zoom = 1
    last = performance.now()
  }
  function advance() {
    const job = chapter(),
      o = objective()
    if (!o) return
    step++
    audio.effect('ok')
    waypoint = null
    if (o[4]) say(o[4])
    if (step === job.steps.length) {
      if (job.seconds) {
        const time = job.seconds - remaining
        if (!profile.best || time < profile.best) profile.best = time
      }
      profile.cash += job.reward
      profile.chapter++
      save()
      step = remaining = 0
      audio.effect('money')
      info('완료  /  ' + job.title + '   +' + cash(job.reward), 4)
      if (chapter()) {
        nightGoal = 1
        if (!o[4]) say(chapter().intro)
        else {
          dialogue = chapter().intro
          subUntil = t + 10
        }
      } else {
        nightGoal = 0
        rain = false
        mode = 'free'
        info('엔딩  /  비 온 뒤의 서울   +' + cash(job.reward), 7)
      }
    }
  }
  function motionStatus() {
    el('shift').innerText = driving ? '부스트' : '달리기'
    el('speed').hidden = !driving
    document.querySelector('.interact').innerText = driving ? '내리기' : canSearch() ? '조사' : '타기'
    document.querySelector('.brake').innerText = driving ? '제동' : '점프'
  }
  function canSearch() {
    const o = objective()
    return o && o[3] === 'walk' && !driving && distance(person, o[1], o[2]) < 3.3
  }
  function interact() {
    if (occupation > 0) return
    if (canSearch()) {
      advance()
      return
    }
    if (driving) {
      if (abs(car.speed) > 4) {
        info('속도를 줄인 뒤 내리세요')
        return
      }
      Object.assign(person, exitPosition(map, car))
      driving = false
      car.speed = car.side = car.steer = car.drift = 0
      car.boost = false
    } else {
      if (distance(person, car.x, car.z) > 5.95) {
        info('R을 눌러 차를 부르세요')
        return
      }
      driving = true
      if (objective()?.[3] === 'car') advance()
    }
    view = 0
    occupation = 0.52
    jump = vy = 0
    audio.effect('door')
    orbit = 0
  }
  function summon() {
    race = null
    const { x, z, yaw } = pickup(map, player())
    Object.assign(car, spawn(), { x, z, yaw })
    if (!driving && distance(person, x, z) < 2.75) Object.assign(person, exitPosition(map, car))
    if (remaining > 0) {
      remaining = step = 0
      driving = false
      Object.assign(person, exitPosition(map, car))
    }
    camYaw = car.yaw
    info('차량이 도착했습니다')
    audio.effect('ok')
  }
  function pause(value) {
    paused = value
    el('pause').hidden = !paused
    el('play').hidden = paused || photo
    input.clear()
    mouse = stick = null
    axisX = axisY = 0
    el('stick').firstElementChild.style.transform = ''
    if (paused) {
      el('feedback').innerText = ''
      panel()
    }
  }
  function panel() {
    minimap(map, player(), car, driving, waypoint || goal(), profile.found, camYaw, true)
    el('stats').innerText =
      cash(profile.cash) +
      '　 필름 ' +
      profile.found.length +
      ' / ' +
      rolls.length +
      '\n엔진 Lv.' +
      profile.engine +
      (profile.engine < 3 ? '   개조 ' + cash(20000 * (profile.engine + 1)) : '   MAX') +
      '\n' +
      (mode === 'free' ? '자유 주행  /  심부름 ' + profile.trips + '회' : '이야기  /  ' + chapter().title) +
      (profile.best ? '　 최고 ' + profile.best.toFixed(1) + '초' : '')
  }
  function action(k) {
    if (mode === 'title') {
      if (k === 'Enter' || k === 'Space') begin(document.activeElement === el('free'))
      return
    }
    if (photo && k !== 'KeyP' && k !== 'Escape') return
    if (k === 'KeyP' || (photo && k === 'Escape')) {
      photo = !photo
      pause(false)
      el('photo').hidden = !photo
      orbit = 0
      return
    }
    if (k === 'Escape' || k === 'KeyM') {
      pause(!paused)
      return
    }
    if (k === 'KeyT') {
      journey(mode !== 'free')
      pause(false)
      return
    }
    if (k === 'KeyH') info(audio.mute() ? '소리 켜짐' : '소리 꺼짐')
    if (k === 'KeyB') info(audio.radio() ? '라디오 켜짐' : '라디오 꺼짐')
    if (k === 'KeyR') summon()
    if (k === 'KeyV') {
      profile.color = (profile.color + 1) % colors.length
      save()
      info('도색 변경  /  0' + (profile.color + 1))
    }
    if (k === 'KeyU') {
      const amount = 20000 * (profile.engine + 1)
      if (profile.engine === 3) info('엔진 최고 단계')
      else if (profile.cash < amount) info('개조 비용  ' + cash(amount))
      else {
        profile.cash -= amount
        profile.engine++
        audio.effect('money')
        save()
        info('개조 완료  Lv.' + profile.engine)
      }
    }
    if (k === 'KeyL') {
      nightGoal = 1 - nightGoal
      info(nightGoal ? '심야' : '해질녘')
    }
    if ((k === 'KeyJ' || k === 'KeyG') && paused) pause(false)
    if (k === 'KeyG') chase()
    if (k === 'KeyN') {
      rain = !rain
      info(rain ? '여우비' : '비 갬')
    }
    if (paused && k === 'KeyC') pause(false)
    if (paused) {
      panel()
      return
    }
    if (k === 'KeyJ' && mode !== 'free') info('자유 주행에서 이용할 수 있어요')
    if (k === 'KeyJ' && mode === 'free') {
      race = null
      delivery = delivery ? 0 : (profile.trips % deliveries.length) + 1
      say(
        delivery
          ? '심부름  /  ' + deliveries[delivery - 1][2] + '까지 소포 배달   +₩15,000'
          : '심부름 취소',
      )
    }
    if (k === 'KeyF' || k === 'KeyE') interact()
    if (k === 'Space' && !driving && jump === 0) vy = 5.3
    if (k === 'KeyC') {
      view = (view + 1) % 3
      zoom = 1
      pitch = 0.11
      orbit = 0
    }
  }
  el('begin').innerHTML =
    (profile.chapter === 3 ? '다시 시작' : profile.chapter ? '이어하기' : '이야기 시작') + ' <b>↗</b>'
  el('begin').onclick = () => begin(false)
  el('free').onclick = () => begin(true)
  el('photo').onclick = () => action('KeyP')
  el('menu').onclick = () => action('KeyM')
  el('atlas').onclick = (e) => {
    const b = e.target.getBoundingClientRect()
    let x = (((e.clientX - b.left) / b.width - 0.5) * 1200) / 1.1,
      z = (((e.clientY - b.top) / b.height - 0.5) * 880) / 1.1
    x = clamp(x, -495, 490)
    z = clamp(z, -361, 347)
    const i = nearest(map.X, x),
      j = nearest(map.Z, z)
    if (abs(map.X[i] - x) < abs(map.Z[j] - z)) x = map.X[i]
    else z = map.Z[j]
    waypoint = waypoint && hypot(waypoint[0] - x, waypoint[1] - z) < 20 ? null : [x, z]
    info(waypoint ? '경유지 지정  /  한 번 더 누르면 해제' : '경유지 해제')
    panel()
  }
  addEventListener('keydown', (e) => {
    if (e.ctrlKey || e.metaKey || e.altKey) return
    if (e.code === 'Space' || e.code.startsWith('Arrow') || (mode === 'title' && e.code === 'Enter'))
      e.preventDefault()
    input.add(e.code)
    if (!e.repeat) action(e.code)
  })
  addEventListener('keyup', (e) => input.delete(e.code))
  addEventListener('blur', () => {
    if (mode !== 'title' && !photo) pause(true)
    input.clear()
  })
  document.querySelectorAll('[data-key]').forEach((o) => {
    const k = o.dataset.key
    if (o.closest('#pause')) {
      o.onclick = () => action(k)
      return
    }
    o.onpointerdown = (e) => {
      o.setPointerCapture(e.pointerId)
      input.add(k)
      action(k)
    }
    o.onlostpointercapture = () => input.delete(k)
  })
  el('stick').onpointerdown = (e) => {
    e.target.setPointerCapture(e.pointerId)
    const b = el('stick').getBoundingClientRect()
    stick = { id: e.pointerId, x: b.left + b.width / 2, y: b.top + b.height / 2 }
  }
  const surface = renderer.domElement
  surface.onpointerdown = (e) => {
    if (!paused) {
      surface.setPointerCapture(e.pointerId)
      mouse = { id: e.pointerId, x: e.clientX, y: e.clientY }
    }
  }
  addEventListener('pointermove', (e) => {
    if (stick?.id === e.pointerId) {
      axisX = clamp((e.clientX - stick.x) / 37, -1, 1)
      axisY = clamp((stick.y - e.clientY) / 37, -1, 1)
      el('stick').firstElementChild.style.transform =
        'translate(' + axisX * 30 + 'px,' + -axisY * 30 + 'px)'
    }
    if (mouse?.id === e.pointerId) {
      camYaw -= (e.clientX - mouse.x) * 0.005
      pitch = clamp(pitch + (e.clientY - mouse.y) * 0.004, -0.22, 1.23)
      mouse.x = e.clientX
      mouse.y = e.clientY
      orbit = 2.2
    }
  })
  function release(e) {
    if (mouse?.id === e.pointerId) mouse = null
    if (stick?.id === e.pointerId) {
      stick = null
      axisX = axisY = 0
      el('stick').firstElementChild.style.transform = ''
    }
  }
  addEventListener('pointerup', release)
  addEventListener('pointercancel', release)
  surface.onwheel = (e) => {
    zoom = clamp(zoom * Math.exp(e.deltaY * 0.001), 0.46, photo ? 6 : 1.68)
  }
  surface.oncontextmenu = (e) => e.preventDefault()
  function controls() {
    const down = (...a) => +a.some((k) => input.has(k))
    return {
      forward: max(down('KeyW', 'ArrowUp'), axisY),
      back: max(down('KeyS', 'ArrowDown'), -axisY),
      turn: clamp(down('KeyA', 'ArrowLeft') - down('KeyD', 'ArrowRight') - axisX, -1, 1),
      brake: down('Space'),
      boost: down('ShiftLeft', 'ShiftRight'),
    }
  }
  function walk(dt, q) {
    const f = q.forward - q.back,
      s = q.turn,
      h = hypot(f, s)
    move = damp(move, min(h, 1) * (q.boost ? 6.27 : 2.98), 14, dt)
    if (h > 0.03) person.yaw = angle(person.yaw, camYaw + atan2(s, f), 1 - Math.exp(-dt * 14))
    const x = person.x - sin(person.yaw) * move * dt,
      z = person.z - cos(person.yaw) * move * dt
    const passable = (x, z) => {
      const dx = x - car.x,
        dz = z - car.z
      return (
        !blocked(map, x, z, 0.51) &&
        !closePoles.some(
          ([u, v]) => hypot(u - x, v - z) < 0.32 && hypot(u - x, v - z) < distance(person, u, v),
        ) &&
        (abs(dx * cos(car.yaw) - dz * sin(car.yaw)) > 1.27 ||
          abs(dx * sin(car.yaw) + dz * cos(car.yaw)) > 2.47)
      )
    }
    if (passable(x, person.z)) person.x = x
    if (passable(person.x, z)) person.z = z
    jump = max(0, jump + vy * dt)
    vy = jump ? vy - 14 * dt : 0
    const c = cycle
    cycle += dt * min(15, move * 3.35)
    if (jump === 0 && Math.floor(c / pi) !== Math.floor(cycle / pi)) audio.effect('step')
  }
  function animate() {
    const a = clamp(move * 0.29, 0, 1),
      b = clamp(move * 0.158, 0, 1),
      s = jump > 0.1
    hero.visible = !driving && !(view === 2 && !photo)
    shadow.visible = !driving
    const y = sidewalk(map, person.x, person.z) ? 0.104 : 0
    rider.position.set(person.x, y + jump + 0.027 * abs(sin(cycle)) * a, person.z)
    rider.rotation.y = person.yaw
    shadow.position.set(person.x, y + 0.021, person.z)
    joint.Jacket.rotation.x = -0.055 - b * 0.194
    joint.Jacket.rotation.y = sin(cycle) * b * 0.156 + sin(t * 1.7) * 0.027
    joint.Helmet.rotation.y = 0.108 * sin(t * 1.22)
    joint.Pelvis.position.y = 0.951 + 0.005 * sin(t * 2.73) - 0.041 * b
    for (const [leg, f] of [
      ['L', 1],
      ['R', -1],
    ]) {
      const swing = sin(cycle) * f,
        rise = max(0, -cos(cycle) * f)
      joint['Hip' + leg].rotation.x = s
        ? 0.48 + f * 0.54
        : 0.025 + f * 0.126 * (1 - a) + b * 0.154 + swing * b * 0.892
      joint['Hip' + leg].rotation.z = f * 0.085
      joint['Knee' + leg].rotation.x = s ? -1.14 : -0.048 - rise * b * 1.29
      joint['Boot' + leg].rotation.x = rise * b * 0.39
      joint['Arm' + leg].rotation.x = 0.024 - f * 0.14 * (1 - a) - swing * b * 0.86
      joint['Arm' + leg].rotation.z = f * (s ? 0.55 : 0.144)
      joint['Glove' + leg].rotation.x = 0.22 + 0.96 * b
    }
    const height = sidewalk(map, car.x, car.z) ? 0.108 : 0
    model.root.position.set(car.x, height, car.z)
    model.root.rotation.y = car.yaw
    model.paint.color.set(colors[profile.color])
    model.body.rotation.z = car.steer * min(abs(car.speed) / 25, 1) * 0.049
    model.body.rotation.x = 0.019 * sin(occupation * 6)
    model.light.visible = driving || mode === 'title'
    for (const wheel of model.wheels) wheel.rotation.y = wheel.position.z < 0 ? car.steer * 0.4 : 0
    u.vehicle.value.set(car.x, car.yaw, car.z)
    u.player.value.copy(rider.position)
    u.time.value = t
    u.rain.value = rain ? 1 : 0
  }
  function cameraPose(dt) {
    const p = player(),
      v = abs(car.speed),
      aspect = camera.aspect
    if (mode === 'title') {
      const a = 0.67 + sin(t * 0.17) * 0.072
      const near = aspect < 1.16
      camera.position.set(
        5.73 + sin(a) * (near ? 8.95 : 7.06),
        1.03 + 0.19 * cos(t * 0.22),
        34 - cos(a) * (near ? 8.95 : 7.06),
      )
      camera.lookAt(near ? 6.2 : 7.22, near ? 1.42 : 0.855, near ? 34.5 : 35.16)
      camera.fov = near ? Math.min(81, (64 * 0.57) / aspect + 17) : Math.max(50, 64 - aspect * 7)
    } else {
      if (driving && !mouse && orbit <= 0 && !photo) {
        camYaw = angle(camYaw, p.yaw, 1 - Math.exp(-dt * (3.2 + min(v * 0.31, 5))))
        pitch = damp(pitch, 0.141, 4, dt)
      }
      const first = view === 2 && !photo
      const fov = first ? 72 : driving ? 60 + v * 0.26 + (car.boost ? 7 : 0) : 58
      camera.fov = damp(camera.fov, fov, 9, dt)
      const radius =
        zoom * (driving ? (view === 1 ? 10.3 : 7.56) : view === 1 ? 5.74 : 4.32) * (aspect < 1 ? 1.34 : 1)
      const h = driving ? 1.134 : 1.282 + jump * 0.65
      const focus = V(p.x, h, p.z),
        dir = V(sin(camYaw) * cos(pitch), sin(pitch), cos(camYaw) * cos(pitch))
      if (first) {
        camera.position.copy(focus)
        camera.position.y = driving ? 1.365 : 1.639 + jump
        if (driving) camera.position.addScaledVector(V(-sin(p.yaw), 0, -cos(p.yaw)), 0.69)
        camera.lookAt(camera.position.clone().addScaledVector(dir, -7))
      } else {
        let len = radius
        for (let d = 0.35; d <= radius; d += 0.24) {
          if (blocked(map, p.x + dir.x * d, p.z + dir.z * d, 0.18)) {
            len = max(0.26, d - 0.32)
            break
          }
        }
        const side = driving ? 0 : 0.36
        camera.position.copy(focus).addScaledVector(dir, len)
        camera.position.y = max(0.28, camera.position.y + camKick * sin(t * 87))
        camera.position.x += cos(camYaw) * side
        camera.position.z -= sin(camYaw) * side
        focus.x += cos(camYaw) * side
        focus.z -= sin(camYaw) * side
        if (driving) focus.y -= 0.187
        camera.lookAt(focus)
        camera.rotateZ((driving ? -car.steer * min(0.037, v * 0.0013) : 0) + camKick * 0.061)
      }
    }
    camera.updateProjectionMatrix()
    camera.updateMatrixWorld()
  }
  function events() {
    const p = player(),
      o = objective(),
      g = goal()
    if (waypoint && distance(p, ...waypoint) < 8) {
      waypoint = null
      info('경유지 도착')
    }
    if (o && remaining >= 0) {
      const dist = distance(p, ...g)
      if ((o[3] === 'drive' || o[3] === 'gate') && driving && dist < 11) advance()
      if (o[3] === 'car' && driving) advance()
      if (chapter()?.seconds && step > 0 && remaining === 0) {
        remaining = chapter().seconds
      }
    } else if (delivery && distance(p, ...g) < 10) {
      profile.trips++
      profile.cash += 15000
      save()
      delivery = 0
      audio.effect('money')
      info('배달 완료   +₩15,000')
    }
    if (remaining < 0) {
      remaining = step = 0
      driving = false
      Object.assign(person, exitPosition(map, car))
      car.speed = car.side = 0
      info('시간 초과  /  다시 탑승해 재도전')
    }
    for (let i = 0; i < rolls.length; i++) {
      if (!profile.found.includes(i) && distance(p, ...rolls[i]) < 2.6) {
        profile.found.push(i)
        profile.cash += 10000
        save()
        audio.effect('money')
        info('필름 ' + profile.found.length + ' / ' + rolls.length + '   +₩10,000')
      }
    }
  }
  function hud() {
    const p = player(),
      o = objective(),
      g = waypoint || goal()
    const dist = distance(person, car.x, car.z)
    el('chapter').innerText =
      mode === 'story' ? '0' + (profile.chapter + 1) + '  /  ' + chapter().title : '자유 주행  /  SEOUL'
    el('task').innerText = o
      ? o[0]
      : race
        ? '잔상 추격  ' + race.state.caught.toFixed(1) + ' / 12초'
        : delivery
          ? deliveries[delivery - 1][2] + ' 배달'
          : 'J  심부름　 G  잔상 추격'
    el('timer').innerText = race
      ? race.state.clock.toFixed(1) + ' s'
      : remaining > 0
        ? remaining.toFixed(1) + ' s'
        : ''
    el('money').innerText = cash(profile.cash)
    el('num').innerText = String(Math.round(abs(car.speed) * 3.6)).padStart(3, '0')
    el('nitro').style.width = car.energy * 100 + '%'
    el('place').innerText = district(map, p)
    if (t > msgUntil) el('msg').innerText = ''
    if (t > subUntil) el('sub').innerText = ''
    else if (subUntil - t < 5) el('sub').innerText = dialogue
    el('prompt').innerHTML = canSearch()
      ? '<kbd>F</kbd>　조사하기'
      : !driving && dist < 5.95
        ? '<kbd>F</kbd>　차에 타기'
        : driving && o?.[3] === 'walk' && distance(car, ...goal()) < 19
          ? '<kbd>F</kbd>　내리기'
          : ''
    minimap(map, p, car, driving, g, profile.found, camYaw)
    motionStatus()
    mark(camera, p, g)
  }
  function frame(now) {
    const dt = clamp((now - last) / 1000, 0.001, 0.1)
    last = now
    const q = controls(),
      running = mode !== 'title'
    if (!paused && !photo) {
      t += dt
      if (running) {
        orbit -= dt
        occupation = max(0, occupation - dt)
        camKick *= Math.exp(-dt * 10)
        if (remaining > 0) remaining = remaining <= dt ? -0.01 : remaining - dt
        const p = player(),
          near = traffic(p.x, p.z, t, dt, car)
        nearby(p.x, p.z)
        if (driving) {
          const parts = Math.ceil(dt * 100)
          for (let i = 0; i < parts; i++) drive(map, car, q, dt / parts, near, profile.engine, closePoles)
          if (car.hit > 0.38 - dt && camKick < 0.021) {
            camKick = 0.152
            audio.effect('crash')
          }
          for (const wheel of model.wheels) wheel.rotation.x -= (dt * car.speed) / 0.35
          model.red.color.set(0xff1623).multiplyScalar(q.brake || q.back ? 16 : 5)
          slide += abs(car.speed) * dt * car.drift
          if (slide > 13) {
            slide -= 13
            profile.cash += 500
            info('드리프트   +₩500', 1)
            save()
          }
        } else walk(dt, q)
        if (race) updateRace(dt)
        events()
      } else traffic(car.x, car.z, t, dt, car)
    }
    audio.update(abs(car.speed), q.forward, car.drift, driving, rain, paused || photo)
    if (!paused) {
      const p = player()
      night = damp(night, nightGoal, 1.7, dt)
      u.night.value = night
      town.update(p.x, p.z, low, t, night)
      animate()
      cameraPose(dt)
      weather(p.x, p.z, t, rain, night)
      loot.forEach((o, i) => {
        o.visible = !profile.found.includes(i)
        o.rotation.y = t * 1.72
        o.position.y = 1 + sin(t * 2) * 0.092
      })
      const target = goal(),
        o = objective()
      friend.visible = o?.[3] === 'walk' && o[0].indexOf('필름') < 0 && distance(p, ...target) < 72
      if (friend.visible) {
        friend.position.set(target[0] + 0.44, 0.106, target[1] - 0.58)
        friend.rotation.y = atan2(friend.position.x - p.x, friend.position.z - p.z)
      }
      ghost.visible = !!race
      if (race) {
        ghost.position.set(race.state.target[0], 0.052, race.state.target[1])
        ghost.rotation.y = race.state.yaw
      }
      gate.visible = !race && !!target && o?.[3] !== 'car'
      if (gate.visible) {
        gate.position.set(target[0], sidewalk(map, ...target) ? 0.136 : 0.029, target[1])
        gate.scale.setScalar((o?.[3] === 'walk' ? 1.61 : 5.03) + sin(t * 3) * 0.095)
      }
      if (running && !photo) hud()
      draw(t, driving && !photo ? max(0, abs(car.speed) - 22) / 31 : 0)
    }
    requestAnimationFrame(frame)
  }
  el('title').hidden = false
  el('load').remove()
  frame(performance.now())
}
start().catch((e) => {
  console.error(e.stack)
  const o = el('load')
  if (o) o.innerText = '초기화 실패 / WebGL 2를 지원하는 브라우저가 필요합니다. ' + e.message
})
