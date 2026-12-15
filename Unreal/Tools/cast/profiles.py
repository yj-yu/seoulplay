"""Art direction for the original cast. Numeric keys are visual IDs, never save data."""

from dataclasses import dataclass

import numpy as np


@dataclass(frozen=True)
class Look:
    name: str
    masculine: float
    age: float
    skin: int
    dye: int
    cut: int
    outline: str
    jaw: float
    cheek: float
    eyes: float
    nose: float
    lips: float
    brow: int

    @property
    def material(self):
        return 3 * int(self.masculine >= 0.5) + int(self.age > 0.3) + int(self.age > 0.73)


# Sex and age are continuous morph weights. Signed columns control local shapes.
# District order follows Encounters. Keep the two hard hats close-cropped.
PEOPLE = {
    9: Look("진우", 0.91, 0.04, 1, 0, 2, "oval", -0.31, -0.12, 0.13, -0.10, -0.11, 1),
    10: Look("정임", 0.07, 0.87, 2, 4, 6, "round", 0.27, 0.32, -0.04, 0.14, -0.18, 2),
    11: Look("현수", 0.87, 0.17, 0, 1, 1, "diamond", -0.12, 0.23, -0.10, 0.14, -0.13, 0),
    12: Look("가을", 0.03, 0.06, 1, 2, 4, "oval", -0.24, 0.08, 0.22, -0.14, 0.17, 3),
    13: Look("기석", 0.98, 0.96, 2, 4, 0, "square", 0.28, 0.28, -0.15, 0.23, -0.31, 1),
    14: Look("도윤", 0.93, 0.55, 1, 0, 3, "rectangular", 0.26, -0.12, -0.04, 0.17, -0.13, 2),
    15: Look("연화", 0.11, 0.44, 1, 3, 6, "diamond", -0.12, 0.29, -0.09, -0.04, 0.20, 1),
    16: Look("은채", 0.06, 0.08, 0, 1, 5, "round", -0.21, 0.16, 0.14, -0.21, -0.04, 0),
    17: Look("시온", 0.33, 0.02, 1, 2, 4, "invertedtriangular", -0.12, -0.14, 0.22, 0.06, 0.20, 3),
    18: Look("명호", 0.98, 0.50, 2, 3, 1, "square", 0.40, 0.30, -0.05, 0.22, -0.11, 1),
    19: Look("보라", 0.02, 0.05, 1, 0, 7, "oval", -0.29, -0.07, 0.17, -0.10, 0.21, 0),
    20: Look("태식", 0.96, 0.68, 2, 3, 0, "rectangular", 0.12, 0.16, -0.20, 0.26, 0.02, 1),
    21: Look("순영", 0.06, 0.93, 1, 4, 5, "round", 0.18, 0.34, 0.06, -0.08, -0.12, 2),
    22: Look("미란", 0.13, 0.52, 2, 3, 4, "diamond", 0.13, 0.32, -0.07, 0.06, 0.24, 0),
    23: Look("지후", 0.76, 0.02, 0, 2, 2, "oval", -0.27, -0.26, 0.24, -0.26, 0.17, 3),
    24: Look("수안", 0.04, 0.13, 1, 0, 6, "invertedtriangular", -0.18, 0.28, 0.17, -0.13, 0.21, 2),
    25: Look("찬희", 0.11, 0.07, 1, 2, 7, "round", -0.22, -0.08, 0.16, 0.03, 0.19, 3),
    26: Look("광수", 0.98, 0.47, 2, 1, 3, "square", 0.23, 0.13, -0.12, 0.17, -0.15, 1),
    27: Look("나리", 0.13, 0.16, 1, 2, 1, "diamond", -0.22, 0.21, 0.14, -0.14, 0.27, 2),
    28: Look("유경", 0.03, 0.06, 0, 0, 5, "oval", -0.14, -0.26, 0.20, 0.08, -0.08, 0),
    29: Look("산호", 0.90, 0.81, 2, 4, 0, "triangular", 0.14, -0.22, -0.01, 0.08, -0.14, 3),
    30: Look("다정", 0.08, 0.11, 0, 1, 6, "round", -0.24, 0.07, 0.15, -0.18, 0.20, 2),
    31: Look("영식", 1.0, 0.91, 2, 4, 1, "rectangular", 0.26, 0.04, -0.18, 0.15, -0.07, 1),
    32: Look("해진", 0.14, 0.45, 1, 3, 4, "oval", -0.08, 0.28, -0.03, -0.14, 0.07, 3),
    33: Look("도하", 0.78, 0.17, 2, 0, 0, "diamond", -0.18, 0.14, 0.12, -0.17, 0.25, 1),
    # Dressing room. Pigments come from the saved mirror profile.
    34: Look("내린 앞머리", 0.72, 0.07, 1, 0, 2, "oval", -0.12, 0.08, 0.17, -0.05, 0.12, 1),
    35: Look("단발", 0.03, 0.05, 1, 0, 5, "round", -0.16, -0.05, 0.21, -0.11, 0.18, 2),
    36: Look("웨이브", 0.36, 0.14, 1, 0, 4, "diamond", -0.21, 0.18, 0.15, 0.06, 0.17, 3),
    37: Look("비녀 올림머리", 0.11, 0.17, 1, 0, 6, "oval", -0.19, 0.21, 0.13, -0.08, 0.11, 0),
    38: Look("짧은 머리", 0.95, 0.19, 1, 0, 0, "square", 0.14, 0.18, -0.11, 0.09, -0.08, 1),
    # Street requests. Duri (45) and Maru retain their mechanical shells.
    39: Look("정윤", 0.86, 0.49, 1, 3, 0, "rectangular", 0.18, 0.10, 0.06, 0.09, 0.12, 1),
    40: Look("하람", 0.34, 0.03, 2, 1, 2, "round", -0.15, -0.01, 0.21, -0.17, 0.13, 3),
    41: Look("수빈", 0.05, 0.16, 0, 1, 6, "diamond", -0.23, 0.18, 0.14, -0.08, 0.25, 2),
    42: Look("재현", 0.88, 0.11, 1, 0, 1, "square", 0.13, -0.03, -0.08, 0.07, -0.03, 1),
    43: Look("덕수", 0.97, 0.89, 2, 4, 3, "triangular", 0.27, 0.35, -0.15, 0.21, -0.17, 0),
    44: Look("유리", 0.07, 0.11, 1, 2, 4, "invertedtriangular", -0.21, 0.14, 0.15, -0.10, 0.26, 2),
    46: Look("연우", 0.22, 0.21, 2, 0, 1, "oval", -0.09, 0.19, -0.03, 0.06, 0.12, 0),
    47: Look("소라", 0.02, 0.12, 1, 1, 5, "oval", -0.20, 0.08, 0.15, -0.08, 0.16, 2),
    48: Look("재호", 0.97, 0.42, 2, 3, 3, "square", 0.17, 0.12, -0.09, 0.18, -0.16, 1),
}

# sRGB reference swatches, in the same domain as Mirror::pigments.
SKINS = (0xFFCEB1, 0xEEAC8C, 0xCD8C6A)
DYES = (0x231F23, 0x392629, 0x6C3627, 0x524D49, 0xAAA699)


def sculpt(archive, look):
    p = np.zeros_like(archive.base)
    for sex, weight in (("female", 1 - look.masculine), ("male", look.masculine)):
        for age, proportion in (("young", 1 - look.age), ("old", look.age)):
            if weight * proportion:
                p += weight * proportion * archive.morph(sex, age)

    def shape(name, value, ends=("decr", "incr")):
        target = name + "-" + ends[int(value > 0)]
        return archive.target(target) * abs(value)

    p += 0.36 * archive.target("head-" + look.outline)
    p += shape("chin-width", look.jaw) + shape("chin-height", 0.38 * look.jaw)
    p += shape("nose-scale-horiz", look.nose) + shape("nose-point-width", 0.4 * look.nose)
    p += shape("mouth-lowerlip-volume", look.lips) + shape("mouth-upperlip-volume", look.lips)
    p += shape("mouth-scale-horiz", 0.52 * look.jaw)
    for side in ("l-", "r-"):
        p += shape(side + "cheek-bones", look.cheek)
        p += shape(side + "eye-height2", look.eyes)
        p += shape(side + "eye-corner2", 0.45 * look.cheek, ("down", "up"))
    # Keep the lips just in contact at rest. Preserve the philtrum and chin.
    p += 0.045 * archive.target("mouthClose")
    return p
