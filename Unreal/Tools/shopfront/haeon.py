"""The hand and rising sun mark at the overnight fitting room in Gangnam."""

from math import sin

CEDAR = "#522F26"
INK = "#0F3434"
LAKE = "#095356"
AQUA = "#85EAD5"
BRASS = "#EAC990"
CREAM = "#F3ECD8"
JADE = "#6FBDB2"
SHEET = "#162A31"
ASH = "#9CAFA9"


def sunrise(box, dot, line, x, y, scale, color, accent):
    def point(u, v):
        return x + scale * u, y + scale * v

    for finger, height in enumerate((21, 34, 41, 35, 24)):
        u = finger * 15 - 30
        box(*point(u - 4, -height), *point(u + 4, -2), color, 4 * scale)
        dot(*point(u, -height), 4 * scale, color)
        curve = [(u, 6), (u * 0.82, 19 - abs(u) * 0.14), (u * 0.53, 31 - abs(u) * 0.24)]
        line([point(*q) for q in curve], color, 6 * scale)
    line([point(t, 42 - t * t * 0.018) for t in range(-21, 22)], accent, 4 * scale)
    dot(*point(-48, -7), 7 * scale, accent)


def letterhead(board, n):
    bg = [INK, CREAM, SHEET, "#123C40"][n]
    text, box, dot, line, done = board(2048, 256, bg)
    if n == 0:
        sunrise(box, dot, line, 148, 122, 1.91, AQUA, BRASS)
        text(304, 121, "해 온 의 원", 157, CREAM, "lm", "S")
        box(1113, 45, 1116, 199, "#407470")
        text(1197, 89, "HAEON", 102, CREAM, "lm")
        text(1200, 177, "C L I N I C    /    S E O U L", 38, JADE, "lm")
        dot(1898, 122, 76, BRASS)
        box(1886, 81, 1910, 163, INK, 3)
        box(1857, 110, 1939, 134, INK, 3)
    elif n == 1:
        sunrise(box, dot, line, 133, 121, 1.68, LAKE, CEDAR)
        text(276, 122, "야간 의수 조정실", 154, INK, "lm")
        text(1922, 86, "해온의원", 71, LAKE, "rm", "S")
        text(1920, 168, "HAEON  /  01", 39, INK, "rm")
    elif n == 2:
        text(92, 76, "시 험 용    /    H – 0 3", 45, AQUA, "lm")
        text(87, 160, "손가락 압력", 70, CREAM, "lm")
        for j in range(3):
            x = 647 + j * 455
            for k in range(5):
                box(x + k * 74, 45, x + k * 74 + 2, 199, "#305051")
            for k in range(4):
                box(x, 44 + k * 51, x + 370, 46 + k * 51, "#305051")
            curve = []
            for k in range(187):
                p = 0.49 + 0.46 * sin(k * 0.081 + j * 1.4)
                curve.append((x + k * 2, 172 - 115 * p ** (2 + j) - 16 * sin(k * 0.094)))
            line(curve, (BRASS, AQUA, CREAM)[j], 6)
            dot(*curve[-1], 10, (BRASS, AQUA, CREAM)[j])
    else:
        for i, (a, b) in enumerate([("01", "맞춰 보기"), ("02", "신호 구분"), ("03", "동의 범위")]):
            x = 90 + i * 666
            dot(x + 47, 121, 69, LAKE)
            text(x + 47, 121, a, 51, AQUA)
            text(x + 180, 121, b, 87, CREAM, "lm")
            if i != 2:
                line([(x + 553, 105), (x + 568, 121), (x + 553, 137)], JADE, 7)
    return done()


def wayfinding(board, n):
    label, sub = [
        ("야간 진료", "NIGHT CLINIC   22 — 06"),
        ("의수 조정", "PROSTHETICS   /   1F"),
        ("들어오세요", "ENTRANCE"),
        ("부품 보관", "PARTS   01 — 30"),
        ("개인 보관", "LOCKERS   31 — 60"),
        ("손짓 연구회", "HAEON    /    N42"),
        ("근전도", "MUSCLE   SIGNAL"),
        ("시내버스 연동", "REQUEST   TO   STOP"),
    ][n]
    text, box, dot, line, done = board(512, 128, INK if n < 3 else SHEET)
    if n < 6:
        sunrise(box, dot, line, 60, 58, 0.815, AQUA, BRASS)
    else:
        dot(62, 58, 33, CREAM)
        text(62, 58, "A" if n == 6 else "B", 43, INK)
    text(139, 43, label, 51, CREAM, "lm")
    text(142, 92, sub, 18, JADE, "lm")
    if n in (0, 1, 2):
        x = 456
        line([(x - 16, 53), (x, 35), (x + 16, 53)], BRASS, 7)
        box(x - 3, 35, x + 3, 81, BRASS)
    return done()


def kiosk(board, n):
    text, box, _dot, _line, done = board(512, 256, SHEET)
    label, key, sub, ink = [
        ("해온   /   손짓 연구회", "의수 시험대", "모형으로 세 동작을 맞춰 보세요", AQUA),
        ("강물교통   /   N42", "신호 대기", "버스를 세우려면 어떻게 할까요?", CREAM),
        ("개인 인증   /   기기 보관", "두 번 누르기", "수신한 요청은 정차 후 지웁니다", BRASS),
        ("공동 학습   /   N42", "손바닥 펴기", "연구회가 신호 표본을 보관합니다", AQUA),
    ][n]
    text(27, 32, label, 23, ink, "lm")
    box(28, 58, 473, 59, "#41605B")
    text(25, 121, key, 54, CREAM, "lm")
    text(26, 204, sub, 24, ASH, "lm")
    for i in range(6):
        x = 381 + 15 * i
        box(x, 148 - (1 + (3 * i + n) % 5) * 13, x + 8, 148, ink if i < 4 else LAKE, 4)
    return done()


def plate(board, n):
    # The four tendon plates are visible at human eye level from a seat.
    paper = n % 2 == 0
    bg = CREAM if paper else INK
    shade, outlined = (LAKE, "#C1CCB4") if paper else (AQUA, "#245654")
    accent = "#B75939" if paper else BRASS
    text, box, dot, line, done = board(512, 512, bg)
    for i in range(12):
        box(23, 98 + i * 29, 477, 98.7 + i * 29, outlined)
    dot(269, 273, 149, outlined)
    dot(269, 273, 147.4, bg)
    fingers = [
        [(196, 332), (155, 294), (133, 243), (117, 228)],
        [(208, 249), (202, 203), (198, 163), (193, 133)],
        [(254, 237), (254, 184), (255, 139), (256, 108)],
        [(302, 244), (313, 197), (319, 161), (326, 132)],
        [(345, 257), (363, 222), (372, 193), (377, 169)],
    ]
    if n == 2:
        for j in (1, 2, 3, 4):
            for k in (2, 3):
                x, y = fingers[j][k - 1]
                fingers[j][k] = (x + 5, y + 22)
    dot(254, 374, 27, shade)
    dot(254, 374, 22, bg)
    for f, joints in enumerate(fingers):
        p = (230 + f * 13, 389)
        w = 15 - abs(f - 2)
        for j, q in enumerate(joints):
            line([p, q], shade, 2 * w)
            line([p, q], bg, 2 * w - 6)
            line([p, q], accent if (n < 2 or f == 2) else shade, 3)
            p = q
            w -= 1.7
        for j, q in enumerate(joints):
            dot(*q, 14 - j, shade)
            dot(*q, 11 - j, bg)
            dot(*q, 4, accent)
    box(206, 372, 305, 397, shade, 6)
    box(220, 377, 292, 389, bg, 4)
    for i, xy in enumerate([(117, 228), (345, 257), (254, 385)]):
        x, y = xy
        end = 36 if i == 0 else 463
        line([(x, y), (x + (-26 if i == 0 else 26), y - 23), (end, y - 23)], accent, 2)
        dot(end, y - 23, 4, accent)
    title, subtitle = [
        ("손의 구조", "손가락마다 힘이 다르게 전해져요"),
        ("의수와 신호", "기계가 읽은 움직임은 누구의 것일까요"),
        ("내 손 안에", "두 번 누른 요청만 기사에게 전달해요"),
        ("함께 쓰는 손짓", "내가 내어 준 동작이 다른 손을 도와요"),
    ][n]
    text(22, 48, title, 46, shade, "lm", "S")
    text(472, 54, "H    /    0" + str(n + 1), 23, accent, "rm")
    text(24, 460, subtitle, 26, shade, "lm")
    return done()


def arrange(im, board):
    for i in range(4):
        im.paste(letterhead(board, i), (0, 2048 + 256 * i))
        im.paste(kiosk(board, i), (512 * i, 3328))
        im.paste(plate(board, i), (512 * i, 3584))
    for i in range(8):
        im.paste(wayfinding(board, i), (512 * (i % 4), 3072 + 128 * (i // 4)))
