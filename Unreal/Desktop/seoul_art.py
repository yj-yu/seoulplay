"""Prints for the Gangnam night shelter and Seoul's outdoor art programme."""
import math
from random import Random

from PIL import Image, ImageDraw


def river(kr, dusk):
    rng = Random(230 + dusk)
    image = Image.new("RGB", (512, 896))
    d = ImageDraw.Draw(image)
    if dusk:
        sky, fog, disc = (26, 36, 82), (242, 145, 121), "#fff4c6"
        hills = ("#b27388", "#915e79", "#684e70", "#384364", "#233256")
        horizon, ink, glint = "#182444", "#fef4cf", "#ffbf78"
    else:
        sky, fog, disc = (12, 72, 91), (168, 215, 182), "#ffd482"
        hills = ("#71b2a5", "#438f90", "#2a7180", "#175166", "#143b54")
        horizon, ink, glint = "#082e40", "#fff1cb", "#ffcd7f"
    for y in range(896):
        f = max(0, 1 - abs(y - 495) / 515)
        d.line((0, y, 511, y), tuple(round(a + (b-a)*f) for a, b in zip(sky, fog)))
    cx = 174 if dusk else 331
    d.ellipse((cx-109, 244, cx+109, 462), disc)
    for i in range(6):
        d.arc((cx-120-i*9, 233-i*9, cx+120+i*9, 473+i*9), 191, 324, "#e6c790")
    for i in range(57):
        x, y = rng.randrange(512), rng.randrange(288, 455)
        d.line((x, y, x+rng.randrange(20, 122), y), "#f2d1a6", rng.choice([1, 1, 2]))
    for k, color in enumerate(hills):
        points = []
        for x in range(-10, 540, 5):
            y = 402 + k*37 + 37*math.sin(x*.013 + k*2 + dusk*3) + 11*math.cos(x*.036-k)
            points.append((x, y + rng.uniform(-4, 4)))
        d.polygon([(0, 662), *points, (512, 662)], color)
    # Namsan ridge, communications tower and both banks of the Han.
    tx = 378 if dusk else 132
    d.polygon([(tx-124, 580), (tx-33, 485), (tx, 473), (tx+23, 481), (tx+148, 583)], hills[3])
    d.line((tx, 339, tx, 489), hills[4], 6)
    d.line((tx, 283, tx, 365), hills[4], 2)
    d.rectangle((tx-12, 355, tx+12, 372), hills[4])
    d.rectangle((tx-17, 368, tx+17, 372), glint)
    d.ellipse((tx-2, 282, tx+2, 286), glint)
    for k in range(3):
        for x in range(-6, 515, 12):
            y = rng.randrange(515, 584) + 27*k
            w = rng.randrange(8, 28)
            d.rectangle((x, y, x+w, 662), [hills[3], hills[4], horizon][k])
            for j in range(9):
                a, b = rng.randrange(x, x+w), rng.randrange(y, 662)
                d.line((a, b, a+2, b), glint)
    for x in range(-106, 520, 136):
        d.arc((x, 624, x+136, 691), 180, 360, glint, 4)
        d.rectangle((x-6, 647, x+6, 670), horizon)
    d.line((0, 647, 512, 647), glint, 4)
    for y in range(662, 896):
        for i in range(7):
            x = rng.randrange(-64, 512)
            color = glint if abs(x-cx) < rng.randrange(18, 74) else rng.choice(hills[2:])
            d.line((x, y, x+rng.randrange(2, 65), y), color, rng.randrange(1, 4))
    d.rectangle((0, 785, 511, 895), horizon)
    d.text((36, 24), "달의 강" if dusk else "숨 쉬는 서울", font=kr(65), fill=ink)
    d.text((40, 122), "MOON RIVER" if dusk else "SEOUL  IN  BREATH", font=kr(23), fill=ink)
    d.line((41, 186, 470, 186), ink, 2)
    d.text((38, 809), "한강 미디어전", font=kr(34), fill=ink)
    d.text((471, 815), "02   /   35" if dusk else "01   /   35", anchor="ra", font=kr(24), fill=glint)
    return image


def civic_atlas(signs, kr):
    atlas = Image.new("RGBA", (2048, 4096), "#112833")
    atlas.paste(signs)
    for i in range(2):
        atlas.paste(river(kr, i), (1024, i*896))
    # The same shelter has four public notices. They intentionally omit names.
    states = [
        ("막차 연계 예약", "잔여 1석   ·   현장 대기 0명", "주소 확인 후 대기 등록", "#f9c57a"),
        ("예약자 입실", "잔여 0석   ·   현장 대기 0명", "막차 지연분 자동 연장", "#a0e4ca"),
        ("현장 배정 완료", "다음 쉼터까지 도보 43분", "예약자 도착 확인 중", "#f9c57a"),
        ("대기실 야간 개방", "2명 입실   ·   당직자 1명", "위치 기록 보관 기간 1년", "#a0e4ca"),
    ]
    for i, (title, note, detail, accent) in enumerate(states):
        img = Image.new("RGB", (512, 448), "#0e2534")
        d = ImageDraw.Draw(img)
        d.rounded_rectangle((26, 30, 80, 84), 27, accent)
        for x in (41, 52, 63):
            d.line((x, 57, x, 69), "#0d2936", 5)
        d.line((36, 54, 53, 44, 70, 54), "#0d2936", 4)
        d.text((94, 33), "강남  /  야간 쉼터", font=kr(32), fill="#cededb")
        d.text((482, 40), "G-07", anchor="ra", font=kr(24), fill=accent)
        d.line((27, 109, 485, 109), "#587783", 2)
        d.text((25, 128), title, font=kr(55), fill="#fff9df")
        d.text((27, 229), note, font=kr(34), fill=accent)
        d.rounded_rectangle((25, 316, 487, 410), 10, "#1b4050")
        d.text((256, 359), detail, font=kr(31), fill="#eef6ed", anchor="mm")
        atlas.paste(img, (1024, 1792 + i*448))
    # Wide illuminated nameboard and four changes of the local weather strip.
    d = ImageDraw.Draw(atlas)
    d.text((1280, 3642), "시간의 방", anchor="mm", font=kr(82), fill="#fff3cb")
    d.text((1280, 3720), "SEOUL    /    NIGHT    SHELTER", anchor="mm", font=kr(23), fill="#b5d7c9")
    for i, (label, caption) in enumerate([("맑음", "그늘 쉼터 운영"), ("노을", "야간 접수 시작"),
                                          ("비", "빗길 주의"), ("밤", "심야 운영 중")]):
        y = 3776 + i*80
        d.rectangle((1024, y, 1535, y+79), "#164351")
        d.text((1048, y+35), "강남역   ·   "+label, anchor="lm", font=kr(29), fill="#fbd58f")
        d.text((1512, y+35), caption, anchor="rm", font=kr(29), fill="#e1f2e9")
    # The audit print has its own column, independent of street art and bed availability.
    notices = [
        ("0번 대기표", "그날 밤을 아시나요", "제보   /   입구 소라", "#ee9663"),
        ("도착 확인 AI", "막차 승객 자동 등록", "승차 기록 보관   1년", "#92d0c7"),
        ("익명 번호표", "주소 없이 접수 가능", "분실 시 재발급 불가", "#f0c975"),
        ("야간 당번표", "금요일 새벽  02 — 04", "문밖까지 확인합니다", "#b4cea1"),
    ]
    ink, paper = "#142f38", "#f6eedb"
    for i, (title, note, rule, color) in enumerate(notices):
        img = Image.new("RGB", (512, 896), ink)
        d = ImageDraw.Draw(img)
        d.text((35, 34), "서울   /   야간 쉼터", font=kr(29), fill=paper)
        d.text((478, 36), "2035", font=kr(26), fill=color, anchor="ra")
        d.line((36, 97, 476, 97), paper, 2)
        d.text((30, 123), title, font=kr(69), fill=paper)
        d.text((35, 230), note, font=kr(36), fill=color)
        # Overlapping punched tickets. Each policy prints a different serial.
        d.rounded_rectangle((97, 315, 420, 648), 25, color)
        d.rounded_rectangle((60, 353, 380, 693), 25, paper)
        for x in (60, 380):
            d.ellipse((x-25, 575, x+25, 625), fill=ink if x == 60 else color)
        for x in range(96, 350, 18):
            d.line((x, 600, x+8, 600), ink, 3)
        d.text((220, 462), f"{i:02}", font=kr(182), anchor="mm", fill=ink, stroke_width=4)
        for j in range(37):
            x = 93+j*7
            d.line((x, 633, x, 660), ink, 1+(7*j+i)%5)
        d.line((36, 755, 476, 755), paper, 2)
        d.text((35, 790), rule, font=kr(36), fill=paper)
        atlas.paste(img, (1536, i*896))
    # Vertical wayfinding blade. Store it sideways in the spare strip
    # underneath the four ticket posters, without resizing the atlas.
    sign = Image.new("RGB", (256, 1024), "#10453e")
    d = ImageDraw.Draw(sign)
    ivory, gold = "#fbf7e9", "#ffc15d"
    d.rounded_rectangle((73, 44, 183, 153), 26, ivory)
    d.rounded_rectangle((83, 63, 173, 112), 9, "#10453e")
    for x in (100, 156):
        d.ellipse((x-7, 122, x+7, 136), "#10453e")
        d.line((x, 144, x+(x-128)//2, 166), ivory, 8)
    d.line((25, 200, 231, 200), ivory, 2)
    d.text((128, 287), "11", font=kr(130), fill=gold, anchor="mm", stroke_width=3)
    d.text((128, 389), "출입구", font=kr(38), fill=ivory, anchor="mm")
    for i, char in enumerate("강남역"):
        d.text((128, 494+i*102), char, font=kr(97), fill=ivory, anchor="mm")
    d.text((128, 793), "Gangnam", font=kr(37), fill=ivory, anchor="mm")
    for y, name, tone in [(882, "2 호선", "#348442"), (955, "신분당", "#b34143")]:
        d.rounded_rectangle((37, y-30, 219, y+30), 30, tone, ivory, 2)
        d.text((128, y-1), name, font=kr(32), fill=ivory, anchor="mm")
    atlas.paste(sign.transpose(Image.Transpose.ROTATE_90).resize((512, 128), Image.Resampling.LANCZOS),
                (1536, 3584))
    return atlas
