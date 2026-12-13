"""Original illustrated Seoul negatives for the afternoon studio's light table."""

from random import Random
from PIL import Image, ImageDraw


def print_roll():
    roll = Image.new("RGBA", (4 * 768, 512))
    for version in range(4):
        rng = Random(2035)
        x = 768 * version
        draw = ImageDraw.Draw(roll)

        def color(rgb):
            if version != 2:
                return rgb
            # The old paper has less contrast and a warm cast.
            r, g, b = bytes.fromhex(rgb[1:])
            grey = int(.26 * r + .44 * g + .12 * b)
            return grey + 42, grey + 28, grey + 10

        def shape(points, rgb):
            draw.polygon([(x + u, v) for u, v in points], color(rgb))

        def oval(a, b, c, d, rgb):
            draw.ellipse((x + a, b, x + c, d), color(rgb))

        def rect(a, b, c, d, rgb):
            draw.rectangle((x + a, b, x + c, d), color(rgb))

        def stroke(points, rgb, width=2):
            draw.line([(x + u, v) for u, v in points], color(rgb), width)

        if version == 3:
            # Permanent companion print on the left, a night bus by the river.
            for y in range(512):
                rect(0, y, 767, y, '#' + bytes((16 + y // 14, 26 + y // 6, 59 + y // 5)).hex())
            oval(501, 53, 627, 179, "#ffe2a1")
            for _ in range(94):
                u, v = rng.randrange(764), rng.randrange(192)
                rect(u, v, u + 2, v + 2, "#eddcb9")
            for u in range(0, 730, 39):
                top = rng.randrange(130, 245) if u < 460 else rng.randrange(210, 272)
                rect(u, top, u + 36, 292, "#162541")
                for v in range(top + 9, 280, 14):
                    for j in (6, 16, 26):
                        if rng.random() < .43:
                            rect(u + j, v, u + j + 4, v + 5, "#ffb763")
            for _ in range(330):
                u, v = rng.randrange(733), rng.randrange(295, 512)
                rect(u, v, u + rng.randrange(4, 34), v + 2, "#88bbc5" if u < 510 else "#d9ac85")
            for u in range(0, 700, 160):
                rect(u, 406, u + 18, 511, "#111933")
            rect(0, 392, 767, 414, "#111933")
            rect(153, 311, 419, 379, "#df553c")
            for u in range(166, 412, 34):
                rect(u, 321, u + 23, 351, "#ffdb92")
            for u in (183, 359):
                oval(u, 362, u + 30, 392, "#121634")
            stroke([(654, 392), (654, 245), (612, 245)], "#121634", 6)
            rect(600, 247, 624, 254, "#ffdb92")
            continue

        for y in range(300):
            t = y / 300
            tone = (int(62 + t * 193), int(129 + t * 62), int(153 - t * 49))
            rect(0, y, 767, y, '#' + bytes(tone).hex())
        oval(101, 88, 249, 236, "#ffe4ad")
        for i in range(31):
            u, v = rng.randrange(670), rng.randrange(30, 212)
            rect(u, v, u + rng.randrange(19, 95), v + 1, "#e5bb9b")
        shape([(0, 258), (84, 208), (151, 236), (333, 174), (381, 183),
               (560, 247), (713, 179), (767, 211), (767, 334), (0, 334)], "#796e7b")
        shape([(0, 277), (120, 254), (240, 212), (317, 199), (370, 221),
               (510, 278), (767, 234), (767, 366), (0, 366)], "#475975")
        # Namsan observation deck and antenna
        rect(304, 112, 312, 217, "#33435a")
        rect(292, 101, 324, 117, "#34455c")
        rect(295, 104, 321, 108, "#efa971")
        rect(306, 52, 310, 100, "#354059")
        rect(307, 26, 308, 61, "#242e46")
        for row, shade in enumerate(("#405675", "#273f56", "#152d40")):
            for u in range(0, 752, 22):
                top = rng.randrange(200 + row * 20, 297 + row * 23)
                rect(u, top, u + 20, 369, shade)
                for w in range(u + 3, u + 18, 6):
                    for v in range(top + 6, 362, 9):
                        if rng.random() < .33:
                            rect(w, v, w + 2, v + 4, "#ffc078")
        rect(0, 365, 767, 511, "#31617a")
        for i in range(490):
            u, v = rng.randrange(728), rng.randrange(367, 512)
            rect(u, v, u + rng.randrange(6, 35), v + 1,
                 "#fdbe7a" if abs(u - 147) < rng.randrange(12, 87) else "#70909a")
        for u in range(0, 741, 104):
            rect(u, 351, u + 13, 401, "#142d40")
            stroke([(u, 352), (u + 56, 325), (u + 104, 352)], "#ce7047", 5)
        rect(0, 348, 767, 356, "#142633")
        if version:
            # Three-quarter portrait in a vermilion coat. Only the reconstruction smiles.
            oval(391, 64, 603, 314, "#162b38")
            oval(526, 131, 657, 284, "#182734")
            shape([(429, 210), (559, 228), (578, 343), (459, 395), (403, 339),
                   (456, 314)], "#c87c60")
            oval(387, 90, 566, 301, "#eeb586")
            shape([(391, 169), (463, 144), (497, 169), (524, 247), (554, 227),
                   (574, 142), (512, 88), (410, 97)], "#202d3e")
            shape([(374, 164), (389, 103), (451, 62), (509, 73), (435, 142)], "#1c3241")
            oval(514, 197, 541, 240, "#e19b70")
            oval(525, 231, 536, 243, "#ffe5b5")
            stroke([(405, 183), (421, 177), (432, 180)], "#684239", 5)
            stroke([(451, 178), (469, 173), (484, 180)], "#684239", 5)
            for u in (419, 463):
                stroke([(u - 10, 197), (u, 193), (u + 10, 195)], "#362935", 4)
                oval(u - 5, 193, u + 2, 200, "#252334")
            stroke([(438, 200), (428, 225), (439, 227)], "#ac5748", 3)
            stroke([(422, 250), (440, 254), (460, 245)] if version == 1
                   else [(420, 253), (440, 250), (458, 251)], "#983e3d", 5)
            shape([(262, 511), (320, 401), (426, 324), (465, 370), (562, 289),
                   (682, 362), (753, 511)], "#ba4940")
            shape([(424, 319), (443, 364), (577, 284), (598, 325), (444, 417),
                   (394, 347)], "#f5c580")
            shape([(442, 417), (597, 325), (543, 419), (557, 511), (418, 511)], "#762f38")
            for y in (430, 463, 496):
                oval(459, y - 5, 470, y + 6, "#f1c987")
                oval(462, y - 2, 466, y + 2, "#583342")
            if version == 2:
                for i in range(75):
                    u = rng.randrange(8, 760)
                    v = rng.randrange(14, 400)
                    stroke([(u, v), (u + 1, v + rng.randrange(7, 88))], "#baa78c", 1)
        # Fine grain on the family prints.
        for _ in range(25000):
            u, v = x + rng.randrange(768), rng.randrange(512)
            d = rng.randint(-16, 16)
            roll.putpixel((u, v), tuple(min(255, max(0, c + d)) for c in roll.getpixel((u, v))[:3]) + (255,))
    return roll
