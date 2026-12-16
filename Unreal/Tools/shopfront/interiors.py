"""Each cell corresponds to the street sign of the same index."""

from agency import office, studio
from atelier import karaoke, workshop
from cafe import cafe
from clinic import dentist, optical, pharmacy
from flora import florist
from kitchen import diner
from press import books, presses
from vinyl import record_shop

SETS = {
    0: studio,
    1: record_shop,
    2: pharmacy,
    3: office,
    4: diner,
    5: florist,
    6: dentist,
    7: books,
    8: books,
    9: cafe,
    10: office,
    11: karaoke,
    12: presses,
    13: optical,
    14: diner,
    15: workshop,
}


def furnish(stage):
    SETS[stage.shop](stage)
