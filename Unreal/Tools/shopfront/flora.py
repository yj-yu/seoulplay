"""Yuri Flowers. Irregular stems and curling petals, kept in batched meshes."""

from math import cos, sin, sqrt, tau

from clinic import poster
from fixtures import credenza, kiosk, pendant, plant, room
from lettering import notice
from solids import OAK, colour

PETALS = (
    (0xE6DDC2, 0xF4EACC, 0xE5C387),
    (0xBB4734, 0xD06345, 0xC83521),
    (0xEBA883, 0xE2A188, 0xE88A77),
    (0xBD6888, 0xE498A2, 0xA44259),
    (0xEBBD4A, 0xE89C31, 0xF2CB73),
    (0xDFB6BF, 0xB189AA, 0xD09196),
)
LEAVES = (0x485E33, 0x38593C, 0x73904B, 0x3B6D44, 0x799B59)
POT = (0x99654B, 0xA47953, 0x735F51, 0x676F57, 0xBCB19D, 0x334137)


def blade(s, p, yaw, length, width, rise, c):
    x, y, z = p
    u, v = cos(yaw), sin(yaw)
    pts = []
    for k in range(5):
        t = k / 4
        for d in (-1, 0, 1):
            w = width * (0.014 + sin(t * tau / 2)) ** 0.68
            pts.append(
                (
                    x + length * u * t - d * w * v,
                    y + length * v * t + d * w * u,
                    z + t * rise + width * (0.45 * abs(d) + 1.29 * sin(t * tau / 2)),
                )
            )
    s.batch("foliage").add(
        pts, [(i, i + 3, i + 4, i + 1) for n in range(4) for i in (3 * n, 3 * n + 1)], c
    )


def flower(s, p, r, c, rose):
    # Tilt the bloom and fold each petal up around its own midrib.
    tilt = s.r.uniform(0.125, 1.497)
    yaw = s.r.uniform(-1.434, 1.434)
    u, v = cos(yaw), sin(yaw)
    h, l = cos(tilt), sin(tilt)

    def local(x, y, z):
        a = y * h - z * l
        return p[0] + x * u - a * v, p[1] + x * v + a * u, p[2] + y * l + z * h

    count = 15 if rose else 9
    start = s.r.random() * tau
    for j in range(count):
        small = 1.0 - j / count
        a = start + 2.39996 * j if rose else start + tau * j / count
        dx, dy = cos(a), sin(a)
        flare = 0.52 + 0.52 * small if rose else s.r.uniform(0.826, 1.122)
        pts = []
        for k in range(4):
            t = k / 3
            w = (
                r
                * (0.219 + 0.42 * small if rose else 0.429)
                * (0.041 + sin(0.81 * t * tau / 2))
            )
            lip = t * t * 0.36 * r
            lift = t * r * (0.959 - 0.664 * small if rose else 0.094)
            for d in (-1, 0, 1):
                x = r * (t * flare + 0.061) - 0.123 * w * abs(d)
                pts.append(
                    local(
                        x * dx - d * w * dy,
                        x * dy + d * w * dx,
                        lift + lip + 0.34 * w * abs(d),
                    )
                )
        s.batch("paint").add(
            pts,
            [(i, i + 3, i + 4, i + 1) for i in (0, 1, 3, 4, 6, 7)],
            colour(c, s.r.uniform(0.85, 1.12)),
        )
    center = local(0, 0, r * (0.88 if rose else 0.139))
    s.ball(
        *center,
        r * 0.346,
        r * 0.341,
        r * 0.326,
        colour(c, 0.77) if rose else 0xBE7C22,
        "satin",
        7,
    )


def bucket(s, x, y, z, size, tone, blooms=13, rose=True):
    c = s.r.choice(POT)
    r = 0.172 * size
    h = 0.37 * size
    s.profile(
        (x, y, z),
        (x, y, z + h),
        [
            (0, 0.75 * r),
            (0.073, 0.83 * r),
            (0.82, 0.964 * r),
            (0.919, r),
            (0.935, 1.071 * r),
            (1, 1.071 * r),
        ],
        c,
        "satin",
        24,
    )
    s.cyl(x, y, z + h, 0.983 * r, 0.004, 0x293325)
    for j in range(blooms):
        stretch = sqrt(j / blooms)
        a = 2.39996 * j + s.r.uniform(-0.171, 0.171)
        u, v = cos(a), sin(a)
        radial = 0.279 * size * stretch
        height = h + size * (s.r.uniform(0.481, 0.639) - 0.226 * stretch)
        head = (x + radial * u, y + radial * v, z + height)
        base = (x + 0.343 * radial * u, y + 0.343 * radial * v, z + h * 0.99)
        s.rod(base, head, 0.0041 * size, 0x445738, "foliage", 5)
        for sign in (-1, 1):
            w = s.r.uniform(0.24, 0.459)
            p = tuple(b * (1.0 - w) + f * w for b, f in zip(base, head))
            blade(
                s,
                p,
                a + sign * 0.613,
                0.237 * size,
                0.053 * size,
                s.r.uniform(0.021, 0.273) * size,
                s.r.choice(LEAVES),
            )
        flower(
            s, head, s.r.uniform(0.059, 0.094) * size, s.r.choice(PETALS[tone]), rose
        )


def basket(s, x, y, h, k):
    for j in range(3):
        a = j * tau / 3
        s.rod(
            (x, y, 3.156),
            (x + 0.219 * cos(a), y + 0.219 * sin(a), h + 0.095),
            0.006,
            0x4D4231,
            "cloth",
        )
    s.profile(
        (x, y, h - 0.086),
        (x, y, h + 0.15),
        [(0, 0.068), (0.17, 0.153), (0.661, 0.234), (1, 0.224)],
        POT[k],
        "satin",
        20,
    )
    for i in range(14):
        a = tau * i / 14
        hang = s.r.uniform(0.183, 0.731)
        x0 = x + 0.207 * cos(a)
        y0 = y + 0.207 * sin(a)
        p = (x0, y0, h + 0.15)
        for j in range(6):
            d = j / 5
            r = 0.146 * sin(tau * 0.257 * d)
            q = (
                x0 + r * cos(a) + 0.05 * sin(d * 9.0),
                y0 + r * sin(a),
                h + 0.153 - hang * d + 0.064 * sin(tau * d),
            )
            s.rod(p, q, 0.003, 0x577340, "foliage", 5)
            blade(
                s,
                q,
                a + 0.972 * (-1 if j % 2 else 1),
                0.112,
                0.038,
                -0.075,
                s.r.choice(LEAVES),
            )
            p = q


def florist(s):
    room(s, 0x98A587, 0x74694B, 0x9A7F69)
    box = s.box
    s.section = "rear"
    credenza(s, 0, 4.808, 8.346, 0.688, 0.835, 0x674A2A, 0xB19370)
    for i in range(6):
        x = (i - 2.5) * 1.352
        box(x, 5.154, 1.789, 1.343, 0.108, 2.174, 0x233931, "wood")
        for sign in (-1, 1):
            box(x + 0.632 * sign, 4.894, 1.772, 0.081, 0.469, 2.224, OAK, "wood", 0.006)
        for j in range(3):
            z = 0.719 + 0.677 * j
            box(x, 4.877, z, 1.267, 0.587, 0.046, 0x996533, "wood", 0.006)
            for n in range(3):
                px = x + 0.389 * (n - 1)
                if (n + 2 * j + 3 * i) % 3 == 0:
                    bucket(s, px, 4.826, z + 0.023, 0.584, (i + j) % 6, 7, False)
                else:
                    plant(
                        s,
                        px,
                        4.822,
                        z + 0.023,
                        s.r.uniform(0.481, 0.719),
                        s.r.choice(POT),
                        13,
                    )
            box(x, 4.581, z, 0.22, 0.013, 0.043, 0xB2996F)
            s.area(
                (x, 4.47, z + 0.568), (x, 4.875, z + 0.241), 0.969, 0.059, 6, 0xFFF2D7
            )
        box(x, 4.779, 2.791, 1.273, 0.329, 0.138, OAK, "wood")
        box(x, 4.692, 2.712, 1.106, 0.087, 0.037, 0xF4D8AD, "lamp")
    for sign in (-1, 1):
        for i in range(3):
            poster(
                s,
                sign,
                1.0 + 1.427 * i,
                ("화분", "꽃다발", "분갈이")[i],
                "유리꽃집",
                "#F3DAB1",
                "#764935",
                0.749,
                0.589,
            )
            plant(s, sign * 3.982, 1.0 + 1.427 * i, 0.0, 1.186, s.r.choice(POT), 26)
    s.section = "counter"
    credenza(s, -0.203, 3.171, 3.683, 0.943, 0.786, 0xA9744C, 0xCA945C)
    box(-0.203, 2.764, 0.511, 1.901, 0.042, 0.529, 0x9D7653, "wood", 0.012)
    s.print(
        -0.203,
        2.735,
        0.511,
        1.841,
        0.479,
        notice(
            "유 리 꽃 집", "꽃 다 발   ·   화 분", "#424329", "#F1DDBA", (682, 163), "S"
        ),
        "sign",
    )
    kiosk(s, -1.622, 3.084, 0.943)
    bucket(s, 0.904, 3.156, 0.943, 1.167, 2, 14)
    bucket(s, 0.264, 3.229, 0.943, 0.87, 0, 11, False)
    for j in range(7):
        box(
            -0.67,
            3.067,
            0.947 + j * 0.01,
            0.655,
            0.358,
            0.01,
            colour(0xBC9D75, 0.8 + s.r.uniform(0, 0.26)),
            "paint",
            0,
            0.042 * j,
        )
    for v in (-1, 1):
        x = v * 2.934
        plant(s, x, 3.121, 0, 2.461, 0x744835, 47)
        for j in (-1, 1):
            plant(s, x + 0.413 * j, 2.726, 0, 1.41, s.r.choice(POT), 23)
    pendant(s, 0.0, 3.014, 2.148, 0.29, 0x826342)
    for i in range(4):
        basket(s, -3.362 + 2.196 * i, 3.006, s.r.uniform(2.151, 2.566), i)
    s.section = "near"
    for v in (-1, 1):
        x = 2.658 * v
        s.area((x, 0.23, 2.545), (x, 1.066, 0.8), 1.61, 0.241, 48, 0xFFF0DC)
        credenza(s, x, 1.11, 2.619, 0.377, 0.997, 0x704826, 0xBD8F68)
        box(x, 1.349, 0.611, 2.606, 0.453, 0.479, 0x715332, "wood")
        for j in range(4):
            cx = x + (j - 1.5) * 0.626
            bucket(
                s,
                cx,
                1.38,
                0.851,
                s.r.uniform(0.916, 1.17),
                (j + v + 1) % 6,
                15,
                j % 2 == 0,
            )
            bucket(
                s,
                cx,
                0.831,
                0.38,
                s.r.uniform(0.693, 0.854),
                (j + v + 4) % 6,
                13,
                j % 2 == 1,
            )
        for n in (-1, 1):
            basket(s, x + n * 0.688, 1.226, 2.614 - 0.151 * n, (n + v + 3) % 6)
