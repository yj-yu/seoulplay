"""Art direction for the original cast. Numeric keys are visual IDs, never save data."""

from dataclasses import dataclass

import numpy as np
from dentition import lip_contact
from landmarks import FOR_ID, sculpt_planes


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
    bridge: float
    fullness: float
    chin: float
    asymmetry: float
    # Optional weights for the additional CC0 macro target sets.
    extra: tuple[str, float] | None = None

    @property
    def material(self):
        return 3 * int(self.masculine >= 0.5) + int(self.age > 0.3) + int(self.age > 0.73)


# Sex and age are continuous morph weights. Signed columns control local shapes.
# District order follows Encounters. Keep the two hard hats close-cropped.
# fmt: off
PEOPLE = {
    9: Look("진우", 0.91, 0.04, 1, 0, 2, "oval", -0.31, -0.12, 0.13, -0.10, -0.11, 1, 0.46, -0.12, 0.23, 0.12),
    10: Look("정임", 0.07, 0.87, 2, 4, 6, "round", 0.27, 0.32, -0.04, 0.14, -0.18, 2, -0.11, 0.56, 0.07, -0.11),
    11: Look("현수", 0.87, 0.17, 0, 1, 1, "diamond", -0.12, 0.23, -0.10, 0.14, -0.13, 0, 0.15, 0.07, 0.34, -0.07),
    12: Look("가을", 0.03, 0.06, 1, 2, 4, "oval", -0.24, 0.08, 0.22, -0.14, 0.17, 3, 0.31, -0.025, 0.12, 0.12),
    13: Look("기석", 0.98, 0.96, 2, 4, 0, "square", 0.28, 0.28, -0.15, 0.23, -0.31, 1, 0.51, 0.39, 0.19, -0.23),
    14: Look("도윤", 0.93, 0.55, 1, 0, 3, "rectangular", 0.26, -0.12, -0.04, 0.17, -0.13, 2, 0.52, -0.41, 0.28, 0.15),
    15: Look("연화", 0.11, 0.44, 1, 3, 6, "diamond", -0.12, 0.29, -0.09, -0.04, 0.20, 1, 0.22, -0.15, 0.19, -0.18),
    16: Look("은채", 0.06, 0.08, 0, 1, 5, "round", -0.21, 0.16, 0.14, -0.21, -0.04, 0, -0.03, 0.35, -0.08, 0.16),
    17: Look("시온", 0.33, 0.02, 1, 2, 4, "invertedtriangular", -0.12, -0.14, 0.22, 0.06, 0.20, 3, 0.33, -0.27, 0.18, 0.14),
    18: Look("명호", 0.98, 0.50, 2, 3, 1, "square", 0.40, 0.30, -0.05, 0.22, -0.11, 1, 0.13, 0.54, 0.17, 0.19),
    19: Look("보라", 0.02, 0.05, 1, 0, 7, "oval", -0.29, -0.07, 0.17, -0.10, 0.21, 0, 0.52, -0.15, 0.14, -0.11),
    20: Look("태식", 0.96, 0.68, 2, 3, 0, "rectangular", 0.12, 0.16, -0.20, 0.26, 0.02, 1, 0.12, -0.28, -0.14, 0.19),
    21: Look("순영", 0.06, 0.93, 1, 4, 5, "round", 0.18, 0.34, 0.06, -0.08, -0.12, 2, 0.26, 0.35, -0.24, -0.14),
    22: Look("미란", 0.13, 0.52, 2, 3, 4, "diamond", 0.13, 0.32, -0.07, 0.06, 0.24, 0, 0.09, 0.24, 0.06, -0.23),
    23: Look("지후", 0.76, 0.02, 0, 2, 2, "oval", -0.27, -0.26, 0.24, -0.26, 0.17, 3, 0.27, -0.19, 0.13, 0.12),
    24: Look("수안", 0.04, 0.13, 1, 0, 6, "invertedtriangular", -0.18, 0.28, 0.17, -0.13, 0.21, 2, 0.22, 0.29, 0.15, -0.07),
    25: Look("찬희", 0.11, 0.07, 1, 2, 7, "round", -0.22, -0.08, 0.16, 0.03, 0.19, 3, 0.44, 0.16, 0.1, 0.12),
    26: Look("광수", 0.98, 0.47, 2, 1, 3, "square", 0.23, 0.13, -0.12, 0.17, -0.15, 1, 0.35, -0.16, 0.255, -0.15),
    27: Look("나리", 0.13, 0.16, 1, 2, 1, "diamond", -0.22, 0.21, 0.14, -0.14, 0.27, 2, 0.12, -0.13, 0.03, -0.07),
    28: Look("유경", 0.03, 0.06, 0, 0, 5, "oval", -0.14, -0.26, 0.20, 0.08, -0.08, 0, 0.52, -0.18, 0.21, -0.13),
    29: Look("산호", 0.90, 0.81, 2, 4, 0, "triangular", 0.14, -0.22, -0.01, 0.08, -0.14, 3, 0.43, 0.22, 0.28, 0.24),
    30: Look("다정", 0.08, 0.11, 0, 1, 6, "round", -0.24, 0.07, 0.15, -0.18, 0.20, 2, 0.33, 0.17, 0.15, 0.14),
    31: Look("영식", 1.0, 0.91, 2, 4, 1, "rectangular", 0.26, 0.04, -0.18, 0.15, -0.07, 1, 0.63, -0.44, 0.36, 0.22),
    32: Look("해진", 0.14, 0.45, 1, 3, 4, "oval", -0.08, 0.28, -0.03, -0.14, 0.07, 3, 0.46, 0.11, -0.11, -0.18),
    33: Look("도하", 0.78, 0.17, 2, 0, 0, "diamond", -0.18, 0.14, 0.12, -0.17, 0.25, 1, 0.33, -0.06, 0.18, 0.21),
    # Dressing room. Pigments come from the saved mirror profile.
    34: Look("내린 앞머리", 0.72, 0.07, 1, 0, 2, "oval", -0.12, 0.08, 0.17, -0.05, 0.12, 1, 0.31, -0.16, 0.16, 0.11),
    35: Look("단발", 0.03, 0.05, 1, 0, 5, "round", -0.16, -0.05, 0.21, -0.11, 0.18, 2, 0.15, 0.22, 0.04, 0.14),
    36: Look("웨이브", 0.36, 0.14, 1, 0, 4, "diamond", -0.21, 0.18, 0.15, 0.06, 0.17, 3, 0.41, -0.1, 0.23, -0.13),
    37: Look("비녀 올림머리", 0.11, 0.17, 1, 0, 6, "oval", -0.19, 0.21, 0.13, -0.08, 0.11, 0, 0.26, 0.08, 0.09, 0.14),
    38: Look("짧은 머리", 0.95, 0.19, 1, 0, 0, "square", 0.14, 0.18, -0.11, 0.09, -0.08, 1, 0.46, 0.2, 0.26, -0.13),
    # Street requests. Duri (45) and Maru retain their mechanical shells.
    39: Look("정윤", 0.86, 0.49, 1, 3, 0, "rectangular", 0.18, 0.10, 0.06, 0.09, 0.12, 1, 0.36, -0.24, 0.36, 0.16),
    40: Look("하람", 0.34, 0.03, 2, 1, 2, "round", -0.15, -0.01, 0.21, -0.17, 0.13, 3, 0.23, 0.11, 0.16, -0.12),
    41: Look("수빈", 0.05, 0.16, 0, 1, 6, "diamond", -0.23, 0.18, 0.14, -0.08, 0.25, 2, 0.41, -0.15, 0.21, 0.11),
    42: Look("재현", 0.88, 0.11, 1, 0, 1, "square", 0.13, -0.03, -0.08, 0.07, -0.03, 1, 0.2, 0.1, 0.11, 0.12),
    43: Look("덕수", 0.97, 0.89, 2, 4, 3, "triangular", 0.27, 0.35, -0.15, 0.21, -0.17, 0, 0.39, 0.33, -0.09, -0.24),
    44: Look("유리", 0.07, 0.11, 1, 2, 4, "invertedtriangular", -0.21, 0.14, 0.15, -0.10, 0.26, 2, 0.48, 0.19, 0.24, 0.11),
    46: Look("연우", 0.22, 0.21, 2, 0, 1, "oval", -0.09, 0.19, -0.03, 0.06, 0.12, 0, 0.31, -0.13, 0.16, -0.11),
    47: Look("소라", 0.02, 0.12, 1, 1, 5, "oval", -0.20, 0.08, 0.15, -0.08, 0.16, 2, 0.36, 0.025, 0.16, 0.14),
    48: Look("재호", 0.97, 0.42, 2, 3, 3, "square", 0.17, 0.12, -0.09, 0.18, -0.16, 1, 0.51, -0.38, 0.21, -0.22),
    # Commuters are distinct from named contacts and never occupy a save slot.
    # Three groups of eight with deliberately different silhouettes and ages.
    49: Look("시우", 0.92, 0.20, 3, 0, 0, "square", 0.25, 0.42, -0.14, 0.12, 0.05, 1, 0.26, -0.15, 0.41, 0.14),
    50: Look("수아", 0.08, 0.03, 4, 5, 7, "invertedtriangular", -0.21, -0.14, 0.25, -0.11, 0.27, 3, 0.45, -0.22, 0.15, -0.13),
    51: Look("유민", 0.25, 0.41, 1, 1, 1, "round", 0.09, 0.29, 0.05, 0.15, -0.09, 0, 0.12, 0.51, -0.14, 0.17),
    52: Look("기준", 0.99, 0.78, 2, 4, 3, "diamond", -0.14, 0.17, -0.18, 0.34, -0.23, 2, 0.58, -0.37, 0.35, -0.11),
    53: Look("하진", 0.76, 0.06, 0, 6, 2, "oval", -0.29, 0.10, 0.14, -0.17, 0.14, 1, 0.33, 0.03, 0.24, -0.06),
    54: Look("루시", 0.05, 0.34, 4, 7, 4, "diamond", -0.29, 0.19, 0.07, -0.10, 0.17, 0, 0.35, -0.18, -0.08, 0.15, ("caucasian", .74)),
    55: Look("재은", 0.86, 0.52, 3, 1, 6, "rectangular", 0.21, 0.13, -0.08, 0.15, -0.15, 1, 0.41, -0.25, 0.31, 0.17),
    56: Look("연경", 0.08, 0.24, 1, 0, 5, "round", -0.18, 0.26, 0.21, -0.17, 0.16, 3, 0.04, 0.39, 0.07, -0.09),
    57: Look("정국", 0.83, 0.24, 5, 0, 3, "oval", 0.14, 0.14, 0.09, 0.19, 0.12, 0, 0.07, -0.22, 0.05, 0.17, ("african", .86)),
    58: Look("보영", 0.04, 0.64, 0, 3, 6, "triangular", 0.13, 0.34, -0.17, 0.20, -0.11, 2, 0.01, 0.46, 0.03, 0.21),
    59: Look("영진", 0.88, 0.34, 4, 1, 2, "rectangular", 0.12, 0.13, -0.22, -0.12, 0.03, 1, 0.61, -0.34, 0.28, -0.18),
    60: Look("세영", 0.07, 0.07, 3, 8, 4, "diamond", -0.23, 0.24, 0.17, -0.03, 0.17, 3, 0.41, 0.06, 0.16, 0.16),
    61: Look("우빈", 0.99, 0.86, 1, 4, 0, "round", 0.46, 0.13, -0.21, 0.22, -0.24, 2, 0.24, 0.52, 0.20, -0.17),
    62: Look("어진", 0.33, 0.15, 0, 0, 1, "oval", -0.13, 0.18, -0.04, -0.15, -0.06, 0, 0.30, -0.14, 0.31, -0.08),
    63: Look("지선", 0.06, 0.43, 4, 5, 5, "oval", -0.24, -0.13, -0.01, 0.03, 0.27, 3, 0.39, -0.08, -0.04, 0.14),
    64: Look("태오", 0.81, 0.26, 1, 1, 7, "triangular", 0.14, 0.21, -0.06, 0.15, -0.04, 1, 0.44, 0.16, 0.19, -0.22),
    65: Look("나봄", 0.02, 0.06, 3, 0, 6, "oval", -0.15, 0.33, 0.19, 0.04, 0.18, 1, 0.24, -0.14, 0.06, 0.15, ("african", .52)),
    66: Look("호준", 0.86, 0.41, 1, 2, 1, "square", 0.33, 0.19, -0.02, 0.26, -0.04, 1, 0.46, 0.36, 0.04, -0.20),
    67: Look("보람", 0.14, 0.62, 4, 3, 2, "round", 0.12, 0.36, -0.11, 0.03, 0.11, 2, -0.02, 0.38, -0.18, -0.15),
    68: Look("산", 0.93, 0.08, 6, 0, 0, "invertedtriangular", -0.24, 0.29, 0.18, -0.04, 0.15, 0, 0.13, -0.16, 0.23, 0.13, ("african", .47)),
    69: Look("로빈", 0.91, 0.45, 4, 7, 3, "rectangular", 0.22, 0.09, 0.15, 0.01, -0.21, 2, 0.31, -0.28, 0.22, 0.16, ("caucasian", .72)),
    70: Look("예림", 0.09, 0.29, 1, 8, 7, "diamond", -0.18, 0.12, 0.05, -0.16, 0.21, 3, 0.36, -0.14, 0.01, -0.21),
    71: Look("경숙", 0.16, 0.89, 3, 4, 4, "triangular", 0.15, 0.21, -0.08, 0.19, -0.15, 0, 0.22, 0.29, 0.13, 0.11),
    72: Look("로아", 0.17, 0.06, 0, 6, 5, "oval", -0.31, 0.11, 0.16, -0.13, 0.08, 2, 0.06, 0.12, 0.24, 0.13),
    # Field witnesses. Mira returns at both ends of the investigation.
    73: Look("미라", 0.04, 0.25, 1, 1, 7, "diamond", -0.14, 0.24, 0.09, -0.04, 0.19, 3, 0.43, -0.11, 0.15, 0.14),
    74: Look("차운", 0.94, 0.73, 2, 3, 0, "square", 0.36, 0.22, -0.13, 0.29, -0.22, 1, 0.27, 0.18, 0.22, -0.09),
    75: Look("명자", 0.16, 0.92, 3, 4, 5, "round", 0.14, 0.32, -0.07, 0.08, -0.17, 2, -0.04, 0.62, -0.11, 0.16),
    76: Look("이경", 0.18, 0.15, 0, 8, 4, "oval", -0.19, 0.16, 0.24, -0.11, 0.12, 1, 0.21, 0.07, 0.22, -0.18),
    77: Look("재민", 0.96, 0.39, 3, 0, 3, "rectangular", 0.18, 0.07, -0.14, 0.14, -0.07, 2, 0.52, -0.21, 0.31, 0.13),
    78: Look("태경", 0.79, 0.18, 6, 0, 2, "round", 0.14, 0.16, 0.15, -0.09, 0.12, 1, 0.26, -0.04, 0.01, 0.17),
    79: Look("현지", 0.07, 0.09, 4, 1, 6, "triangular", -0.12, -0.11, 0.27, -0.23, 0.22, 0, 0.35, -0.26, 0.19, 0.16),
    80: Look("동철", 0.98, 0.84, 2, 4, 1, "triangular", 0.27, 0.14, -0.18, 0.34, -0.11, 0, 0.19, 0.35, -0.11, -0.24),
    81: Look("문선", 0.09, 0.61, 1, 1, 4, "diamond", -0.14, 0.46, -0.18, -0.05, 0.21, 3, 0.57, -0.26, 0.35, 0.18),
    82: Look("혜옥", 0.05, 0.72, 3, 3, 6, "square", 0.31, 0.26, -0.12, 0.18, -0.15, 2, -0.03, 0.22, 0.07, 0.14),
    83: Look("비나", 0.12, 0.38, 5, 0, 6, "oval", -0.07, 0.38, 0.14, 0.07, 0.26, 3, 0.30, -0.18, 0.04, -0.25, ("african", 0.74)),
    84: Look("성호", 0.99, 0.43, 2, 6, 0, "square", 0.43, 0.25, -0.08, 0.16, 0.04, 1, 0.37, 0.35, 0.42, 0.15),
    85: Look("중섭", 0.93, 0.53, 3, 1, 3, "rectangular", 0.19, 0.21, 0.12, 0.34, -0.22, 2, 0.53, -0.14, 0.17, -0.18),
    86: Look("소진", 0.03, 0.31, 0, 0, 5, "invertedtriangular", -0.23, 0.04, 0.21, -0.12, 0.08, 2, 0.26, 0.07, 0.18, 0.13),
    87: Look("윤준", 0.88, 0.16, 1, 6, 1, "oval", -0.21, 0.09, 0.15, -0.11, 0.08, 0, 0.49, -0.17, 0.27, -0.15),
    88: Look("김솔", 0.29, 0.21, 1, 1, 2, "square", 0.19, 0.05, -0.11, 0.06, 0.09, 1, 0.34, -0.17, 0.12, 0.06),
    89: Look("경환", 0.91, 0.81, 0, 4, 3, "diamond", 0.04, 0.19, -0.18, 0.18, -0.24, 1, 0.62, -0.32, 0.38, 0.18),
    90: Look("하은", 0.09, 0.02, 4, 0, 7, "round", -0.14, 0.21, 0.27, -0.04, 0.15, 3, 0.15, 0.28, -0.13, 0.14),
    91: Look("채린", 0.16, 0.17, 3, 2, 1, "diamond", -0.28, 0.27, 0.01, 0.07, 0.18, 1, 0.29, 0.11, 0.04, -0.12),
    92: Look("강우", 0.96, 0.36, 1, 0, 0, "oval", 0.08, 0.14, -0.17, 0.08, 0.02, 1, 0.27, -0.27, 0.21, 0.22),
    93: Look("세진", 0.14, 0.47, 2, 0, 6, "square", 0.23, 0.26, -0.13, 0.12, -0.03, 0, 0.19, 0.27, 0.18, -0.08),
    94: Look("희준", 0.92, 0.49, 4, 3, 2, "invertedtriangular", -0.22, 0.13, 0.04, -0.16, -0.18, 0, 0.46, -0.37, 0.26, -0.24),
    95: Look("영아", 0.04, 0.54, 0, 3, 4, "oval", -0.17, 0.08, 0.13, 0.12, 0.27, 2, 0.48, 0.16, 0.09, 0.13),
}

# Percent of each sculpt. Keep lid shape independent of aperture and age.
# Crease, crease angle, outer canthus, outer height, nasal bridge width,
# rotation at the tip, nose length and Cupid's bow width.
CONTOUR = {
    PEOPLE[9]: (-27, -23,  27,  12,  13,  -7,  15, -21),
    PEOPLE[10]: ( 29, -22, -44,  26,  43,  19, -13,  17),
    PEOPLE[11]: (-32,  22, -15,  -9, -23,  13,  18,  -7),
    PEOPLE[12]: ( 22,  26,  32,  22, -37,  26, -21,  11),
    PEOPLE[13]: (-11,   8, -35, -22,  43, -12,  19, -16),
    PEOPLE[14]: ( 38,  17,  27, -11, -16, -14,  29, -19),
    PEOPLE[15]: ( 27,  -8, -48,  31, -22,   5,  17,  -9),
    PEOPLE[16]: (-51, -17,  -5,  28,  22,  41, -22,  18),
    PEOPLE[17]: ( 16,  31,  35,  17, -16,  -5,  15, -13),
    PEOPLE[18]: (-19, -28, -14,  -4,  43,  14, -11,  29),
    PEOPLE[19]: ( 34,   8,  29,  31, -48,  -6,  11,  -8),
    PEOPLE[20]: ( 21, -16,  -7, -14,  17, -14,  24,  12),
    PEOPLE[21]: (-29,   6, -41,  -8,  25,  34, -23, -15),
    PEOPLE[22]: ( 43, -16,  32,  12, -27,  -8,   3,  26),
    PEOPLE[23]: (-39, -28,  37,  30, -18,  24, -16,  23),
    PEOPLE[24]: (  9,  37,  -7,   8, -17,  19,   8, -26),
    PEOPLE[25]: (-19,  22, -31,  16,  14,  32,  -9, -22),
    PEOPLE[26]: (-42, -13,  19, -15,  39,  12,  -5,  33),
    PEOPLE[27]: ( 23,  -7,  -8,  31, -31,  26, -19,  11),
    PEOPLE[28]: (-16, -23,  23,   7, -27,  -9,  29,   9),
    PEOPLE[29]: ( 32, -12, -42,  -8,  38,  16,  -6,  13),
    PEOPLE[30]: ( -7,  36, -31,  28,  -7,  32,  -8, -16),
    PEOPLE[31]: ( 22, -35, -37,  -7,  26, -15,  25,  -7),
    PEOPLE[32]: (-47,  24,  38,   3,  18,  19, -23,  22),
    PEOPLE[33]: ( 28, -22, -29,  29, -15,   3,  18, -28),
    PEOPLE[34]: (-28, -11,  21,  23, -26,   6,  11, -33),
    PEOPLE[35]: ( 21,  22,  -7,  21,  21,  23, -13,  11),
    PEOPLE[36]: ( -6,  19, -22,   7, -37,  -5,  17,  29),
    PEOPLE[37]: (-34,  13,  32,  16, -16,  18, -17, -13),
    PEOPLE[38]: (-16, -23,  -6,   1,  29,   9,  -3,  19),
    PEOPLE[39]: ( 22,  14, -32,  11,   6,  -9,  24,  14),
    PEOPLE[40]: (-43,   4,  29,  15, -23,  21, -15,  -5),
    PEOPLE[41]: ( 14, -24, -17,  33,   7,  12, -12,  19),
    PEOPLE[42]: ( -8,  35,  19,  -6, -12,  -9,   9, -16),
    PEOPLE[43]: ( 32,  -5, -37, -13,  47,  11,  21,  31),
    PEOPLE[44]: (-39, -28,  28,   9,  26,  -4,  27, -12),
    PEOPLE[46]: ( 41,  18,  -7,  19, -26,  24, -11,  18),
    PEOPLE[47]: ( 11, -13,  -9,  25, -15,  25, -11, -24),
    PEOPLE[48]: (-31, -21,  22,   3,  12, -12,  27,  -9),
    PEOPLE[49]: (-42,  19,  35, -12,  21,  13,  -6,   9),
    PEOPLE[50]: ( 33,  16,   7,  25, -22,  -4,  17,  11),
    PEOPLE[51]: ( -6, -29, -23,  11,  27,  26, -15,  24),
    PEOPLE[52]: ( 16, -34, -16,   6,   6,  -5,  19,  11),
    PEOPLE[53]: (-37,  12,  22,  19, -27, -11,  23,  -4),
    PEOPLE[54]: ( 33,  31,  13,   5, -34,   8, -21,  -7),
    PEOPLE[55]: (-19,  14,  -8,  -6,  26,  24,  -7,  21),
    PEOPLE[56]: (-14, -35, -16,  26,  13,  27, -18, -22),
    PEOPLE[57]: (  6,  27, -18,   4,  11,   4,   9,  33),
    PEOPLE[58]: (-33, -28,  29, -11,  25,  18,  -9,  13),
    PEOPLE[59]: ( 27, -31, -25,   9, -18, -14,  23, -16),
    PEOPLE[60]: ( 19,  29,  36,  27,  19,   4,  -3,  21),
    PEOPLE[61]: (-19, -24, -36, -12,  37,  15, -26,  19),
    PEOPLE[62]: ( -7,  19,  33,   6, -37,  12,  18, -32),
    PEOPLE[63]: ( 37,  25, -12,  21,   9,  -9,  17,  16),
    PEOPLE[64]: (-27, -14, -26,   6,  27,   7,  -9, -16),
    PEOPLE[65]: ( 21, -17,  -7,  16,  17,  23, -12, -21),
    PEOPLE[66]: (-32,  12,  32, -16,  12, -12,  12,  33),
    PEOPLE[67]: ( 18,  26, -25,  13,  28,  16, -26,  17),
    PEOPLE[68]: (-27,  -9,  23,  18, -31,  25, -13,  11),
    PEOPLE[69]: ( 36,  16, -16,   7, -14, -13,  24, -19),
    PEOPLE[70]: (-26,  33,  19,   9, -13,  34, -21, -28),
    PEOPLE[71]: ( 13, -29, -39,  13,  27,   4,   5,  18),
    PEOPLE[72]: (-21, -12,  34,  11,  -4,  24, -14,  17),
    PEOPLE[73]: ( 32, -26,  19,  16, -17,  -4,  16,   9),
    PEOPLE[74]: ( 15,  24, -32,   9,  39,  15, -11,  24),
    PEOPLE[75]: (-27,  12, -39,  -6,  28,  26, -14,  17),
    PEOPLE[76]: (-19,  36,  28,  32, -25,  18, -11,  -9),
    PEOPLE[77]: (-18, -16,  16, -12,  24, -16,  27,  21),
    PEOPLE[78]: ( 17, -16, -18,  31, -12,  17, -16, -22),
    PEOPLE[79]: ( 23,  31,  32,  15, -31,  12,  -9,  13),
    PEOPLE[80]: ( 29,  26, -41,  -5,  23,  28, -15,  28),
    PEOPLE[81]: (-25,  26,  36, -16, -11, -14,  23, -12),
    PEOPLE[82]: ( 33, -18, -26,  14,  28,  18, -20,  34),
    PEOPLE[83]: ( 17,  31,  14,  22, -19,  22, -14,  18),
    PEOPLE[84]: (-28,  21, -15,  -8,  31,   5,  13, -18),
    PEOPLE[85]: ( 13, -37, -16,  21,  19, -11,  25,  29),
    PEOPLE[86]: ( 39, -19,  33,  11, -31,  14,  -8, -26),
    PEOPLE[87]: ( 18,  25, -24,   6, -36,  -4,  15, -25),
    PEOPLE[88]: (-47,   6,  36,  -9,  17, -11,  17,  12),
    PEOPLE[89]: ( 26,  17, -29,   4, -21, -15,  26,  15),
    PEOPLE[90]: (-12, -27, -23,  24, -15,  23, -14,  14),
    PEOPLE[91]: ( 23, -19,  31,   8,  17,  21, -18, -34),
    PEOPLE[92]: (-16,  24,  18,  -7,  26,   7,  13,  24),
    PEOPLE[93]: (-27,  15, -26,  -5,  29,  23, -15,  15),
    PEOPLE[94]: ( 21, -16, -34,  12, -39,  -7,  14,  23),
    PEOPLE[95]: ( 29, -28,  25,  17,  17,  23, -12,  11),
}
# fmt: on

KEY = {look: key for key, look in PEOPLE.items()}
LANDMARKS = {look: FOR_ID[key] for look, key in KEY.items()}

# sRGB reference swatches, in the same domain as Mirror::pigments.
SKINS = (0xFFCEB1, 0xEEAC8C, 0xCD8C6A, 0xDC9C78, 0xF1B499, 0x8B4C31, 0xB77048)
DYES = (0x231F23, 0x392629, 0x6C3627, 0x524D49, 0xAAA699, 0x493027, 0x514654, 0x976847, 0x532A32)


def sculpt(archive, look):
    p = np.zeros_like(archive.base)
    for sex, weight in (("female", 1 - look.masculine), ("male", look.masculine)):
        for age, proportion in (("young", 1 - look.age), ("old", look.age)):
            if weight * proportion:
                basis = archive.morph(sex, age)
                if look.extra:
                    target, mix = look.extra
                    basis = basis + mix * (archive.morph(sex, age, target) - basis)
                p += weight * proportion * basis

    def shape(name, value, ends=("decr", "incr")):
        target = name + "-" + ends[int(value > 0)]
        return archive.target(target) * abs(value)

    crease, angle, tilt, height, ridge, tip, length, cupid = np.array(CONTOUR[look]) * 0.01
    p += shape("nose-width1", ridge)
    p += shape("nose-width2", ridge * 0.66 + look.cheek * 0.34)
    p += shape("nose-width3", look.nose * 0.69 - ridge * 0.19)
    p += shape("nose-point", tip, ("down", "up"))
    p += shape("nose-scale-vert", length)
    p += shape("nose-nostrils-width", look.nose * 0.97 + 0.14)
    p += shape("nose-nostrils-angle", 0.52 * tip + 0.025, ("down", "up"))
    p += shape("mouth-cupidsbow-width", cupid)
    p += 0.51 * archive.target("head-" + look.outline)
    p += shape("chin-width", look.jaw) + shape("chin-height", 0.38 * look.jaw)
    p += shape("nose-scale-horiz", look.nose) + shape("nose-point-width", 0.4 * look.nose)
    p += shape("mouth-lowerlip-volume", look.lips) + shape("mouth-upperlip-volume", look.lips)
    p += shape("mouth-scale-horiz", 0.17 + 0.79 * look.jaw + 0.25 * look.cheek)
    p += shape("mouth-scale-vert", -0.09 + look.lips * 0.22)
    p += shape("mouth-cupidsbow", 0.18 + 0.45 * look.lips)
    p += shape("mouth-philtrum-volume", 0.4 * look.lips)
    # Shape the bridge, nostrils and jaw in profile.
    p += shape("nose-scale-depth", look.bridge) + shape("nose-greek", 0.30 * look.bridge)
    p += shape("nose-hump", look.bridge * 0.36 + look.age * 0.19 - 0.05)
    p += shape("nose-flaring", look.nose * 0.63)
    p += shape("nose-septumangle", look.nose * 1.2)
    p += shape("chin-prominent", look.chin)
    p += shape("chin-jaw-drop", 0.41 * look.jaw)
    p += shape("head-fat", 0.38 * look.fullness)
    p += shape("head-age", 0.36 * look.age)
    marks = LANDMARKS[look]
    p += shape("mouth-angles", marks.corners, ("down", "up"))
    p += shape("mouth-upperlip-height", marks.lip)
    p += shape("mouth-lowerlip-height", -0.52 * marks.lip + 0.19 * look.lips)
    p += shape("mouth-upperlip-width", -0.48 * marks.lip)
    p += shape("mouth-lowerlip-width", 0.71 * marks.lip + 0.30 * look.jaw)
    p += shape("mouth-laugh-lines", 0.18 - 0.57 * look.age, ("in", "out"))
    p += shape("chin-prognathism", -0.47 * marks.cheek + 0.23 * marks.lip)
    p += shape("chin-bones", 0.34 * marks.cheek + 0.13 * look.jaw)
    p += shape("chin-cleft", 0.68 * marks.lobe + 0.22 * look.masculine)
    p += shape("forehead-temple", 0.21 * look.jaw - 0.41 * marks.cheek + 0.22 * marks.spacing)
    for side in ("l-", "r-"):
        left = side == "l-"
        a = look.asymmetry if left else -look.asymmetry
        # Translate the lid and globe as a pair. A separate scale changes
        # the opening, keeping the iris and its UV Jacobian intact.
        p += shape(side + "eye-trans", marks.spacing, ("in", "out"))
        p += shape(side + "eye-scale", marks.aperture + 0.09 * a)
        p += shape(side + "eye-eyefold", marks.fold + 0.13 * a, ("down", "up"))
        p += shape(side + "cheek-inner", marks.cheek + 0.32 * a)
        p += shape(side + "cheek-trans", -0.58 * marks.cheek + 0.42 * look.cheek, ("down", "up"))
        p += shape(side + "ear-lobe", marks.lobe + 0.11 * a)
        p += shape(side + "ear-wing", marks.flare + 0.15 * a)
        p += shape(side + "ear-scale", 0.31 * marks.lobe + 0.16 * marks.flare)
        p += shape(side + "cheek-bones", look.cheek + a * 0.36)
        p += shape(side + "cheek-volume", 0.87 * look.fullness + a * 0.27)
        p += shape(side + "eye-bag", 0.05 + 0.39 * look.age + a * 0.15)
        p += shape(side + "eye-bag-height", 0.32 * look.age + a * 0.11)
        p += shape(side + "eye-eyefold", crease + 0.18 * a, ("convex", "concave"))
        p += shape(side + "eye-eyefold-angle", angle - 0.24 * a, ("down", "up"))
        p += shape(side + "eye-epicanthus", 0.33 * crease - 0.04, ("in", "out"))
        p += shape(side + "eye-corner1", tilt + 0.22 * a, ("down", "up"))
        p += shape(side + "eye-height3", height + 0.11 * a)
        p += shape(side + "eye-height1", 0.36 * look.eyes + a * 0.33 - 0.08)
        unit = "Left" if left else "Right"
        p += (0.089 + a * 0.38 - 0.024 * look.age) * archive.target("mouthSmile" + unit)
        p += (0.04 + a * 0.13) * archive.target("cheekSquint" + unit)
        p += (0.08 + a * 0.18) * archive.target("eyeSquint" + unit)
        p += shape(side + "eye-height2", look.eyes)
        p += shape(side + "eye-corner2", 0.12 + 0.46 * look.cheek - 0.21 * tilt, ("down", "up"))
    # Keep the lips just in contact at rest. Preserve the philtrum and chin.
    p += 0.063 * archive.target("mouthClose")
    sculpt_planes(archive, p, look, KEY[look])
    p += lip_contact(archive)
    return p
