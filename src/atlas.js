import { canvas, TAU, rng } from './shared.js'
import * as T from 'three'

const names = [
  '을지다방',
  '청계전기',
  '현대인쇄',
  '대성 공구',
  '골목포차',
  '스튜디오 37',
  '을지로극장',
  '산호약국',
  '종로시계',
  'TOKKI',
  '한강상사',
  '노래연습장',
  '동명카메라',
  '삼일식당',
  'FILM LAB',
  '낙원상가',
  '세운조명',
  '목련국수',
  '서울 레코드',
  '대광타일',
  '청춘맥주',
  '비 오는 날',
  '야간작업실',
  '한빛치과',
  '호프광장',
  '인화사진관',
  '미래서점',
  '을지세탁',
  '인현철물',
  'AFTER RAIN',
  '일신전자',
  '을지냉면',
]
const colors = ['#ff5d38', '#26b7cb', '#ffb949', '#fb4060', '#b6e5f9', '#97e497', '#df453b', '#ff8249']
export function signs() {
  const rand = rng(389)
  return canvas(2048, 2048, (c, w, h) => {
    function cell(i, bg, fg, txt, sub) {
      c.save()
      c.translate((i % 4) * 512, Math.floor(i / 4) * 128)
      c.fillStyle = bg
      c.fillRect(0, 0, 512, 128)
      c.fillStyle = fg
      c.textAlign = 'center'
      c.font = '900 78px "Noto Sans CJK KR", sans-serif'
      c.fillText(txt, 256, sub ? 84 : 94, 470)
      if (sub) {
        c.font = 'bold 19px sans-serif'
        c.fillText(sub, 256, 115, 470)
        c.fillRect(23, 105, 94, 2)
        c.fillRect(393, 105, 94, 2)
      }
      c.restore()
    }
    names.forEach((s, i) => {
      const col = colors[i % 8]
      cell(
        i,
        i % 3 === 2 ? col : i % 4 === 0 ? '#cc1f11' : '#111728',
        i % 3 === 2 ? '#101723' : i % 4 === 0 ? '#ffeda8' : col,
        s,
        i % 2 ? '02. 03' + (34 + i) + '   /   ' + (1882 + i) : '',
      )
    })
    ;[
      '을지로3가역   ③',
      '충무로   ↑',
      '← 종로   시청 →',
      '남산터널   ↑',
      '← 명동    동대문 →',
      '을지로   乙支路',
      '← 청계천   종로 →',
      '을지로3가   ↑',
    ].forEach((s, i) =>
      cell(
        i + 32,
        i === 0 ? '#137758' : i === 5 ? '#13568a' : '#00654d',
        '#edfefe',
        s,
        [
          'Euljiro 3-ga',
          'Chungmu-ro',
          'Jongno    City Hall',
          'Namsan Tunnel',
          'Myeongdong   Dongdaemun',
          'Eulji-ro',
          'Cheonggyecheon   Jongno',
          'Euljiro 3-ga',
        ][i],
      ),
    )
    for (let i = 40; i < 64; i++) {
      c.save()
      c.translate((i % 4) * 512, Math.floor(i / 4) * 128)
      let color = ['#ffa958', '#ffdb88', '#9ce6ff', '#ffc292', '#e6dac1'][i % 5]
      c.fillStyle = '#131d26'
      c.fillRect(0, 0, 512, 128)
      for (let k = 0; k < 8; k++) {
        c.fillStyle = color
        c.globalAlpha = 0.25 + rand() * 0.54
        c.fillRect(64 * k + 3, 3, 58, 122)
        c.fillStyle = '#091324'
        c.globalAlpha = 0.92
        c.fillRect(64 * k + 4, 18, 56, 103)
        c.globalAlpha = 0.6
        c.fillStyle = color
        c.fillRect(64 * k + 7, 22, 51, 96)
        for (let j = 0; j < 5; j++) {
          c.fillStyle = '#221e23'
          c.globalAlpha = 0.86
          c.fillRect(64 * k + 6, 33 + j * 17, 54, 3)
          for (let l = 0; l < 8; l++) {
            c.fillStyle = ['#141025', '#5d2d22', '#f8aa55', '#ffe7b0', '#56342b'][Math.floor(rand() * 5)]
            c.globalAlpha = rand()
            c.fillRect(64 * k + 7 + l * 6.3, 35 + j * 17, 6, rand() * 15)
          }
        }
        c.globalAlpha = 1
        c.fillStyle = '#ffe8c5'
        c.fillRect(64 * k + 8, 9, 45, 3)
      }
      if (i % 4 === 2) {
        c.fillStyle = '#28343b'
        c.fillRect(0, 0, 512, 128)
        for (let j = 0; j < 31; j++) {
          c.fillStyle = 'rgba(187,192,184,.22)'
          c.fillRect(0, j * 4, 512, 1.6)
        }
        c.fillStyle = '#adb1b6'
        c.font = 'bold 18px sans-serif'
        c.fillText('출입구 앞 주차금지', 157, 76)
      }
      if (i % 4 === 3 || i % 4 === 0) {
        c.fillStyle = i % 4 ? '#301d1b' : '#1b293a'
        c.fillRect(0, 0, 512, 128)
        for (let j = 0; j < 11; j++) {
          c.fillStyle = color
          c.globalAlpha = 0.9
          c.fillRect(13 + 46 * j, 13, 27, 2)
          c.beginPath()
          c.moveTo(25 + 46 * j, 13)
          c.lineTo(-5 + 46 * j, 95)
          c.lineTo(65 + 46 * j, 95)
          c.globalAlpha = 0.09
          c.fill()
          c.globalAlpha = 0.94
          c.fillStyle = '#0e1619'
          c.fillRect(46 * j, 0, 3, 128)
          c.fillRect(46 * j + 9, 79, 29, 4)
          c.fillRect(46 * j + 12, 83, 3, 45)
          c.fillRect(46 * j + 33, 83, 3, 45)
          c.fillStyle = color
          c.fillRect(46 * j + 15, 74, 5, 5)
        }
        c.fillStyle = '#121219'
        c.fillRect(0, 99, 512, 29)
        c.fillStyle = color
        c.fillRect(0, 94, 512, 3)
      }
      c.restore()
    }
  })
}
export function offices() {
  const rand = rng(407)
  const m = canvas(1024, 1024, (c, w, h) => {
    for (let y = 0; y < 16; y++)
      for (let x = 0; x < 8; x++) {
        c.save()
        c.translate(x * 128, y * 64)
        const on = rand() < 0.37
        const col = on ? ['#f6a563', '#ffe1ac', '#ffcd9d', '#cfedff'][Math.floor(rand() * 4)] : '#4c6982'
        c.fillStyle = col
        c.fillRect(0, 0, 128, 64)
        c.fillStyle = 'rgba(0,5,10,.47)'
        c.fillRect(0, 13, 128, 51)
        c.fillStyle = '#0e1a24'
        c.globalAlpha = 0.3 + rand() * 0.56
        c.fillRect(rand() * 111, 0, rand() * 42, 64)
        c.fillRect(0, 48, 128, 16)
        for (let j = 0; j < 14; j++) c.fillRect(rand() * 122, 38 + rand() * 19, rand() * 23, 27)
        if (on) {
          c.globalAlpha = 0.9
          c.fillStyle = '#fffce1'
          for (let i = 0; i < 3; i++) c.fillRect(i * 42 + 3, 7 + rand() * 6, 31, 2)
        }
        if (rand() < 0.44) {
          c.fillStyle = col
          c.globalAlpha = 0.68
          const n = rand() * 20
          for (let k = 0; k < n; k++) c.fillRect(0, k * 3, 128, 2)
        }
        c.globalAlpha = 1
        c.fillStyle = '#142433'
        c.fillRect(0, 0, 3, 64)
        c.fillRect(64, 0, 2, 64)
        c.fillRect(0, 0, 128, 3)
        c.fillRect(0, 60, 128, 4)
        c.restore()
      }
  })
  m.wrapS = m.wrapT = T.RepeatWrapping
  return m
}
export function crown() {
  const rand = rng(89)
  return canvas(512, 512, (c) => {
    function branch(x, y, l, a, n) {
      const u = x + Math.cos(a) * l,
        v = y + Math.sin(a) * l
      c.beginPath()
      c.moveTo(x, y)
      c.lineTo(u, v)
      c.lineWidth = n * n * 0.44 + 0.6
      c.strokeStyle = '#241e20'
      c.stroke()
      if (n > 0)
        for (const k of [-1, 0, 1])
          branch(u, v, l * (0.55 + rand() * 0.22), a + k * (0.36 + rand() * 0.76), n - 1)
      if (n < 3)
        for (let i = 0; i < 41; i++) {
          const f = rand(),
            r = rand() * 35,
            t = rand() * TAU
          c.fillStyle = 'hsl(' + (31 + rand() * 35) + ' 66% ' + (56 - v * 0.096 + rand() * 19) + '%)'
          c.beginPath()
          c.ellipse(
            x + (u - x) * f + Math.cos(t) * r,
            y + (v - y) * f + Math.sin(t) * r,
            2 + rand() * 4,
            1.9,
            t,
            0,
            TAU,
          )
          c.fill()
        }
    }
    for (const a of [-2.42, -1.68, -1.28, -0.72]) branch(256, 504, 161, a, 4)
  })
}
