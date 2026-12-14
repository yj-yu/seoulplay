"""Build the native pedestrian rig from cross-sections in metres, facing local +X."""
import struct
from itertools import pairwise
from math import cos, hypot, sin, tau

from cats import cats
from faces import portraits
from keepsakes import build as player_accessories
from relay import build as build_relay


def residents(file):
    data = bytearray()
    # A fourth byte selects a tint group in actor.frag.
    textile = (245, 245, 245, 8)
    denim = (58, 66, 84, 9)
    skin = (228, 175, 142, 10)
    hair = (46, 35, 40, 11)
    sole = (232, 228, 210, 0)
    ink = (29, 29, 36, 0)
    metal = (158, 155, 149, 6)

    def part(name, pivot):
        assert data and len(data) % 108 == 0
        file.write(struct.pack("<24s3fI", ("Local" + name).encode(), *pivot, len(data) // 36))
        file.write(data)
        data.clear()

    def loft(color, rings, dx=0, dy=0, sides=10, sweep=None):
        # Each pair of rings shares the edge normals around its circumference.
        def normal(a, b, c, s, i):
            za, ra, sa, xa = a
            zb, rb, sb, xb = b
            x, y = c * (sa + sb), s * (ra + rb)
            nx, ny = x * (zb - za), y * (zb - za)
            nz = -x * (xb - xa + c * (rb - ra)) - y * s * (sb - sa)
            if sweep and 0 <= i < len(sweep)-1:
                nz -= y * (sweep[i+1]-sweep[i])
            length = max(1e-9, hypot(nx, ny, nz))
            return nx / length, ny / length, nz / length

        for row, (a, b) in enumerate(pairwise(rings)):
            for i in range(sides):
                points = []
                for j in (i, i + 1):
                    theta = tau * j / sides
                    c, s = cos(theta), sin(theta)
                    for k, (z, r, w, shift) in enumerate((a, b), row):
                        nl = normal(rings[max(0, k-1)], rings[k], c, s, k-1)
                        nr = normal(rings[k], rings[min(k+1, len(rings)-1)], c, s, k)
                        n = [u + v for u, v in zip(nl, nr)]
                        if hypot(*n) < .01:
                            n = normal(a, b, c, s, row)
                        y = dy + w * s + (sweep[k] if sweep else 0.)
                        points.append(struct.pack("<8f4B", dx + shift + r * c, y, z,
                                                  *n, j / sides, z, *color))
                for k in (0, 2, 3, 3, 1, 0):
                    data.extend(points[k])

    def capsule(color, x, y, z, r, w, h, sides=8):
        loft(color, [(z + h * t, r * scale, w * scale, x)
                     for t, scale in [(-1, 0), (-.6, .85), (.06, 1), (.68, .77), (1, 0)]], dy=y, sides=sides)

    # Ribbed hem, padded shell, collar, zip, shoulder bag.
    for slim in (0, 1):
        width = 1 - slim * .14
        shell = [(z, r, w * width, x) for z, r, w, x in [
            (-.153, 0, 0, -.012), (-.15, .124, .185, -.012), (-.12, .128, .19, -.012),
            (-.1, .147, .207, -.012), (-.055, .142, .204, -.01), (-.012, .137, .196, -.006),
            (.034, .146, .195, -.003), (.115, .126, .177, .003), (.128, .132, .18, .005),
            (.14, .13, .183, .006), (.215, .148, .195, .014), (.28, .152, .20, .018),
            (.36, .139, .218, .016), (.414, .12, .217, .018), (.47, .089, .15, .01), (.5, .07, .09, .02)]]
        loft(textile, shell, sides=18)
        loft(ink, [(z, .005, .009, x + r) for z, r, w, x in shell[1:-1]], sides=6)
        capsule(metal, .155, 0, .362, .009, .006, .024)
        for side in (-1, 1):
            loft(ink, [(-.089,.005,.009,.117),(.039,.005,.009,.124)],dy=.087*side,sides=5)
        capsule(sole,.15,-.104,.287,.006,.03,.012)
        capsule(ink,.155,-.098,.287,.005,.016,.006)
        # Knit neckline, double turned storm collar and inset shoulder yoke.
        charcoal = (63, 67, 75, 0)
        for side in (-1, 1):
            loft(charcoal, [(.321,.006,.003,.155), (.37,.007,.006,.151),
                            (.412,.007,.007,.132), (.456,.006,.003,.100)],
                 sides=8, sweep=[side * width * t for t in (.075,.081,.106,.118)])
            capsule(metal,.134,.104*side,.401,.004,.006,.006)
        loft(ink, [(.393,.128,.205*width,.014),(.423,.126,.184*width,.014),
                   (.459,.105,.151*width,.016),(.47,.098,.136*width,.011)], sides=20)
        loft(charcoal, [(.423,.127,.187*width,.014),(.429,.124,.181*width,.015)], sides=20)
        loft(ink, [(.427,.113,.141,.012),(.463,.105,.132,.007),
                   (.49,.092,.117,0),(.506,.083,.094,.001),(.506,.062,.065,.012)], sides=20)
        loft(charcoal, [(.487,.096,.12,0),(.496,.09,.112,.001)], sides=20)
        capsule(skin, .023, 0, .526, .060, .057, .094, 16)
        if not slim:
            shell_copy = data[:]
            part("Shell", (0, 0, .994))
            data.extend(shell_copy)
        if slim:
            capsule((127, 66, 42, 0), -.046, -.20, -.056, .137, .055, .122)
            capsule(ink, -.019, -.156, .187, .032, .029, .282)
        else:
            capsule(ink, -.162, 0, .162, .095, .154, .249)
            capsule((66, 73, 81, 0), -.226, 0, .094, .043, .13, .13)
        part("Body" + str(slim), (0, 0, .994))

    portraits(loft, capsule, part)

    for style in (0, 1, 2):
        loft(skin, [(-.095, 0, 0, .05), (-.08, .053, .052, .047), (-.02, .089, .078, .024),
                    (.05, .102, .091, .015), (.127, .087, .079, .01), (.17, 0, 0, .006)], sides=16)
        for side in (-1, 1):
            capsule(skin, .0, .086 * side, .014, .018, .015, .033)
            capsule(sole, .110, .036 * side, .04, .005, .015, .006)
            capsule(ink, .115, .034 * side, .041, .005, .006, .006)
            capsule(ink, .111, .036 * side, .046, .005, .015, .002)
            capsule(sole, .120, .032 * side, .043, .001, .0014, .0014, 5)
            capsule(hair, .109, .041 * side, .062, .006, .022, .004, 6)
        capsule(skin, .113, 0, .015, .016, .013, .025)
        capsule((149, 77, 70, 0), .112, 0, -.031, .006, .022, .004, 6)
        capsule(hair, -.043, 0, .065, .074, .093, .115, 12)
        capsule(hair, -.004, 0, .122, .124, .107, .084, 12)
        capsule(hair, .071, -.033, .116, .052, .073, .046)
        for i in range(9):
            y = (i - 4) * .019
            capsule(hair, .111 - 6.4*y*y, y, .109 + .009*sin(i*2.1), .015, .017, .042)
        if style == 1:
            capsule(hair, -.083, 0, .014, .055, .112, .153)
            for side in (-1, 1):
                capsule(hair, -.002, side * .094, -.031, .051, .022, .163)
        if style == 2:
            capsule(textile, .0, 0, .167, .123, .111, .067)
            capsule(ink, .111, 0, .123, .098, .105, .012)
        part("Head" + str(style), (.039, 0, 1.552))

    for sign, side in [(-1, "L"), (1, "R")]:
        loft(denim, [(-.48, .056, .063, .015), (-.43, .078, .073, .018),
                     (-.30, .089, .077, 0), (-.089, .105, .085, -.012),
                     (.016, .087, .081, -.005), (.044, 0, 0, -.008)])
        part("Hip" + side, (0, .092 * sign, .946))
        loft(denim, [(-.412, .057, .058, -.015), (-.396, .068, .062, -.015),
                     (-.178, .075, .069, -.017), (-.06, .064, .069, .003),
                     (.027, .073, .067, .008), (.061, 0, 0, .011)])
        part("Knee" + side, (.012, .092 * sign, .514))
        loft(sole, [(-.096, 0, 0, .058), (-.096, .142, .065, .058), (-.066, .146, .067, .058)])
        loft(ink, [(-.066, .145, .066, .058), (-.015, .134, .067, .053),
                   (.029, .082, .061, .006), (.052, .06, .057, .002)])
        part("Boot" + side, (-.007, .092 * sign, .099))
        loft(textile, [(-.296,.054,.055,.004),(-.265,.07,.061,0),(-.24,.065,.068,.003),
                       (-.207,.074,.073,0),(-.112,.079,.077,0),(-.066,.084,.077,0),
                       (-.046,.08,.072,0),(.006,.081,.068,0),(.036,.075,.062,0),
                       (.058,.061,.057,.002),(.075,.047,.045,.005),(.085,.027,.024,.005),(.088,0,0,.005)],
             sides=16, sweep=[sign*t for t in (.024,.022,.021,.019,.013,.008,.005,0,-.006,-.017,-.035,-.05,-.061)])
        loft(charcoal, [(-.041,.082,.075,0),(-.034,.082,.074,0)], sides=16,dy=.005*sign)
        loft(ink, [(-.062,.086,.078,0),(-.046,.083,.074,0)])
        part("Arm" + side, (.01, .211 * sign, 1.39))
        loft(textile, [(-.262, .046, .044, .0), (-.243, .056, .052, .0),
                       (-.16, .068, .059, 0), (.004, .065, .058, 0), (.052, 0, 0, 0)])
        loft(ink, [(-.27,.047,.046,0),(-.245,.057,.055,0)])
        capsule(skin, .004, 0, -.304, .042, .028, .058)
        capsule(skin, .045, -.011*sign, -.302, .013, .01, .031)
        for i in range(4):
            capsule(skin, .031-.018*i, 0, -.351, .01, .015, .034-.009*abs(i-1), 5)
        part("Hand" + side, (.006, .216 * sign, 1.128))

    # Portrait rig. Independent wrists let both palms share one contact plane.
    for mechanical in (False, True):
        prefix = "Alloy" if mechanical else "Photo"
        shell = (55, 67, 77, 6) if mechanical else textile
        ivory = (205, 212, 200, 6) if mechanical else skin
        loft(shell, [(-.257, .045, .042, 0), (-.224, .057, .048, 0),
                     (-.157, .064, .055, .003), (-.05, .069, .065, 0),
                     (.016, .064, .058, 0), (.061, 0, 0, 0)], sides=18)
        loft(ink, [(-.259, .043, .046, 0), (-.247, .049, .048, 0), (-.219, .054, .053, 0)])
        if mechanical:
            for z in (-.224, -.102, -.061):
                loft(metal, [(z, .067, .063, 0), (z + .009, .068, .064, 0)])
            loft((89, 218, 203, 13), [(-.245, .051, .05, 0), (-.24, .051, .05, 0)])
        part(prefix + "Sleeve", (0, 0, 0))
        # Local +Z runs up the fingers and +X is the palm normal.
        for peace in (False, True):
            loft(ivory, [(-.047, .022, .03, 0), (0, .022, .033, 0), (.032, .024, .044, 0),
                         (.073, .017, .041, 0), (.088, 0, 0, 0)], sides=16)
            for i in range(4):
                y = (i - 1.5) * .021
                length = (.079, .091, .083, .065)[i]
                tilt = (-.026, .027, 0, 0)[i] if peace else y * .49
                if peace and i >= 2:
                    capsule(ivory, .018, y, .068, .019, .011, .028, 12)
                    continue
                loft(ivory, [(.064, .011, .011, 0), (.087, .011, .010, 0),
                             (.071 + length * .56, .009, .009, .002),
                             (.071 + length, .008, .008, .007), (.079 + length, 0, 0, .008)],
                     dy=y, sides=12, sweep=[0, .002, tilt * .55, tilt, tilt])
                if mechanical:
                    capsule(ink, .002, y + tilt * .55, .071 + length * .56, .011, .011, .004, 10)
            loft(ivory, [(.003, .012, .009, .003), (.024, .016, .014, .014),
                         (.051, .012, .012, .026), (.07, .009, .009, .035), (.074, 0, 0, .035)],
                 sides=12, sweep=[-.019, -.034, -.027 if peace else -.056,
                                  -.009 if peace else -.069, -.008 if peace else -.07])
            part(prefix + ("Peace" if peace else "Palm"), (0, 0, 0))

    # Acoustic guitar in its own frame. The neck follows +X, soundboard faces +Z.
    maple = (209, 137, 65, 0)
    rosewood = (93, 43, 28, 0)
    cream = (244, 207, 148, 0)
    for center, radius in [(-.094, .197), (.092, .152)]:
        loft(rosewood, [(-.06,0,0,center),(-.055,radius,radius,center),
                        (.041,radius,radius,center)], sides=32)
        loft(cream, [(.041,radius,radius,center), (.048,radius,radius,center)], sides=32)
        loft(maple, [(.048,radius,radius,center), (.048,0,0,center)], sides=32)
    for z, radius, color in [(.052,.061,rosewood),(.055,.056,cream),(.058,.049,ink)]:
        loft(color, [(z,radius,radius,.035),(z+.0005,0,0,.035)], sides=32)
    capsule(rosewood, .412, 0, .018, .333, .037, .032)
    capsule(ink, .385, 0, .05, .288, .034, .009)
    capsule(rosewood, .683, 0, .033, .077, .047, .019)
    for i in range(16):
        capsule(metal, .164+.027*i, 0, .059, .002, .032, .002)
    capsule(ink, -.125, 0, .054, .017, .078, .008)
    for i in range(6):
        capsule(cream, .245, (i-2.5)*.008, .063, .372, .0011, .0011, 5)
        capsule(metal, .648+.034*(i//2), .046*(1 if i%2 else -1), .037, .011, .019, .009)
    part("Guitar", (0, 0, .994))

    # Duri courier. Service covers, recessed optics and a sealed cargo pod.
    ceramic = (218, 216, 198, 0)
    orange = (226, 135, 43, 0)
    graphite = (59, 70, 78, 6)
    indicator = (127, 223, 216, 13)
    def drum(color, low, high, rx, ry, x=0, y=0):
        bevel = min(.024, (high-low)*.24)
        loft(color, [(low,0,0,x),(low,rx*.79,ry*.79,x),(low+bevel,rx,ry,x),
                     (high-bevel,rx,ry,x),(high,rx*.79,ry*.79,x),(high,0,0,x)],dy=y,sides=12)
    # Equipment shares the torso joint and does not affect other pedestrians.
    brass = (202, 153, 85, 0)
    spruce = (39, 76, 69, 0)
    orange = (221, 91, 43, 0)
    ivory = (230, 215, 172, 0)
    storm = (34, 54, 74, 0)
    player_accessories(loft, capsule, drum, part, data)
    cats(loft, capsule, drum, part, data)
    # The post bag replaces the everyday rucksack. Each route adds one enamel pin.
    leather = (143, 61, 32, 0)
    canvas = (211, 116, 52, 0)
    drum(leather, -.031, .258, .092, .227, -.179)
    drum(canvas, .096, .264, .103, .226, -.187)
    drum(ink, .085, .114, .017, .19, -.274)
    for s in (-1, 1):
        drum(leather, .04, .22, .014, .021, -.288, s*.146)
        drum(brass, .067, .106, .017, .024, -.302, s*.146)
    for k in range(22):
        t = k/21
        capsule(leather, -.113, .152-.267*t, .46-.35*t, .035, .028, .031, 6)
        capsule(leather, .12, .152-.295*t, .46-.45*t, .035, .029, .033, 6)
    capsule(leather, .0, .15, .45, .138, .031, .022, 8)
    part("PostBag", (0, 0, .994))
    for j, tint in enumerate([(119, 211, 197, 13), (247, 195, 89, 13), (230, 148, 155, 13)]):
        y = (j-1)*.067
        capsule(ink, -.289, y, .183, .009, .031, .031)
        capsule(tint, -.297, y, .183, .009, .023, .023)
        part("Pin"+str(j), (0,0,.994))
    # Loaned survey sash. Two reflective bands frame the light meter on the back.
    reflector = (216, 201, 147, 13)
    for side in (-1, 1):
        for i in range(10):
            t = i / 9.
            capsule(orange, -.108, side * (.085 + .042*t), .08 + .36*t, .035, .028, .045, 7)
        capsule(orange, -.05, .13*side, .448, .094, .028, .02)
    drum(storm, .08, .34, .046, .142, -.138)
    drum(orange, .103, .31, .034, .123, -.16)
    for z in (.14, .264):
        drum(reflector, z, z+.019, .022, .117, -.181)
    drum(ink, .169, .252, .027, .071, -.185)
    for j in range(3):
        drum(indicator, .188, .2+.014*j, .005, .008, -.213, .029*(j-1))
    part("Meter", (0, 0, .994))
    for outfit in (1, 2, 3):
        panel = (ink, spruce, storm, (125, 47, 38, 0))[outfit]
        accent = (ink, orange, ivory, brass)[outfit]
        if outfit == 1:
            # Framed hiking pack with roll top and side canisters.
            drum(spruce, -.075, .475, .125, .191, -.212)
            drum(ink, -.07, .022, .13, .198, -.214)
            drum(orange, .33, .46, .131, .203, -.219)
            drum(spruce, .06, .31, .048, .149, -.335)
            drum(ivory, .19, .204, .051, .148, -.337)
            for side in (-1, 1):
                drum(metal, -.03, .22, .051, .046, -.204, side * .191)
                drum(ink, .212, .25, .03, .033, -.204, side * .191)
                capsule(ink, -.35, .113 * side, .341, .013, .019, .11)
                drum(brass, .275, .34, .016, .026, -.357, .113 * side)
        if outfit == 2:
            # Wrap-around survey vest, reflective piping and battery pouch.
            loft(storm, [(-.11,.16,.217,-.012),(.105,.151,.206,.001),
                         (.24,.174,.216,.009),(.37,.16,.221,.009),(.427,.141,.215,.009)], sides=20)
            for z0, r, w in [(-.04,.165,.221), (.296,.178,.224)]:
                loft(ivory, [(z0,r,w,0),(z0+.024,r,w,0)], sides=20)
            drum(storm, .018, .216, .058, .152, -.163)
            drum(orange, .153, .192, .061, .15, -.163)
            for i in range(3):
                capsule(ivory, -.225, -.04 + i * .04, .096, .007, .01, .018)
        if outfit == 3:
            # Folded scarf and a small leather cross-body satchel.
            loft(panel, [(.389,.15,.201,.002),(.42,.156,.213,.002),
                         (.486,.139,.17,.003),(.509,.12,.145,.003)], sides=18)
            drum(panel, .005, .245, .078, .189, -.168)
            drum((169, 88, 51, 0), .112, .252, .085, .192, -.171)
            capsule(brass, -.255, 0, .144, .013, .026, .031)
        for side in (-1, 1):
            if outfit != 3:
                capsule(panel, .131, side * .111, .298, .034, .035, .163)
                drum(accent, .267, .305, .038, .037, .13, side * .111)
                drum(panel, .014, .173, .046, .077, .144, side * .087)
                drum(accent, .136, .151, .049, .077, .144, side * .087)
            elif side == 1:
                for i in range(32):
                    t = i / 31
                    capsule(panel, .137 - .024 * abs(t - .5), .27*t-.135, .42-.43*t,
                            .014, .024, .019, 6)
        part("Gear" + str(outfit), (0, 0, .994))
    for i in range(4):
        capsule(brass, .155, -.026, .03+i*.086, .013, .015, .015)
    part("Buttons", (0, 0, .994))

    # Portrait details share the head/torso joints in conversation and on the street.
    for side in (-1, 1):
        for i in range(24):
            a = tau*i/24
            capsule(ink, .132, .039*side+.035*cos(a), .04+.026*sin(a), .003, .0055, .0045, 5)
        capsule(ink, .069, .078*side, .047, .067, .004, .004)
    capsule(brass, .131, 0, .047, .004, .014, .004)
    part("Specs", (.039, 0, 1.552))

    for i in range(25):
        a = tau*i/48
        capsule(ink, .004, .134*cos(a), .048+.193*sin(a), .022, .014, .017)
    for side in (-1, 1):
        capsule(storm, .008, .131*side, .03, .06, .035, .071)
        capsule(orange, .008, .162*side, .03, .042, .009, .05)
    part("Phones", (.039, 0, 1.552))

    amber = (238, 163, 42, 0)
    loft(amber, [(.105,.15,.132,.004),(.116,.155,.139,.004),(.133,.132,.121,.004),
                 (.198,.126,.118,.004),(.243,.065,.063,.004),(.245,0,0,.004)], sides=20)
    drum(ivory, .144, .163, .134, .125)
    part("Helmet", (.039, 0, 1.552))

    for side in (-1, 1):
        for i in range(18):
            t = i/17
            capsule(spruce, .145+.022*sin(t*3), (.12-.097*t)*side, .46-.252*t, .012, .012, .017, 6)
    drum(ivory, .083, .216, .015, .093, .18)
    drum(spruce, .177, .212, .016, .091, .184)
    for i in range(3):
        drum(storm, .105+.02*i, .112+.02*i, .006, .043, .198)
    part("Pass", (0, 0, .994))

    drum(ink, .02, .196, .061, .126, .197)
    drum(metal, .165, .192, .065, .122, .198)
    drum(ink, .182, .223, .031, .043, .205)
    for x,r,c in [(.258,.071,metal),(.289,.067,ink),(.31,.049,storm),(.316,.033,(49,97,124,6))]:
        capsule(c, x, 0, .096, .026, r, r, 16)
    for side in (-1, 1):
        capsule(ink,.158,.114*side,.308,.019,.009,.186)
    part("Camera", (0, 0, .994))

    leather = (135, 69, 38, 0)
    loft(leather, [(-.29,.174,.214,.011),(-.06,.166,.207,.012),
                   (.15,.162,.165,.021),(.33,.106,.121,.09),(.34,0,0,.09)], sides=18)
    for side in (-1, 1):
        capsule(leather, .17,.089*side,.379,.016,.018,.108)
        capsule(brass,.178,.088*side,.306,.014,.014,.014)
    drum(rosewood, -.174,.032,.019,.131,.177)
    drum(ivory,.022,.032,.021,.131,.177)
    part("Apron", (0, 0, .994))

    drum(graphite, -.14, .50, .102, .136)
    drum(ceramic, .12, .422, .158, .202)
    drum(orange,.19,.22,.16,.204)
    drum(ink,-.14,.02,.127,.166)
    drum(graphite,-.12,.39,.155,.225,-.26)
    drum(orange,.31,.40,.158,.229,-.26)
    drum(sole,.235,.27,.158,.229,-.26)
    for i in range(4):
        capsule(ink,.157,0,.26+.023*i,.005,.071,.007)
    part("BotBody",(0,0,.994))
    drum(graphite,-.115,.12,.136,.143)
    drum(ceramic,.078,.17,.15,.157)
    drum(ceramic,-.124,-.063,.13,.145)
    capsule(ink,.1,0,.012,.068,.146,.084,16)
    for side in [-1,1]:
        capsule(indicator,.164,side*.048,.02,.007,.011,.026)
        capsule(orange,0,side*.142,.007,.053,.019,.063)
    part("BotHead",(.039,0,1.552))
    for sign,side in [(-1,"L"),(1,"R")]:
        for name,height,span in [("Hip",.946,.432),("Knee",.514,.415),("Arm",1.39,.262),("Hand",1.128,.245)]:
            leg = name in ("Hip","Knee")
            radius = .07 if leg else .054
            capsule(graphite,0,0,0,radius,radius*1.16,radius)
            drum(metal,-span,0,radius*.59,radius*.59)
            drum(ceramic,-span+.048,-.045,radius,radius*.91)
            drum(orange,-span+.06,-span+.085,radius+.002,radius)
            drum(ink,-span+.095,-span+.108,radius+.002,radius)
            if name=="Hand":
                drum(graphite,-.317,-.24,.043,.034)
                for k in range(4):
                    capsule(metal,.033-.021*k,0,-.338,.009,.012,.04)
                capsule(ink,.045,-.02*sign,-.309,.014,.015,.034)
            part("Bot"+name+side, ((.012 if name=="Knee" else 0) if leg else .01,
                                   (.092 if leg else .216)*sign,height))
        drum(graphite,-.095,.03,.133,.069,.044)
        drum(ink,-.096,-.07,.136,.07,.044)
        part("BotBoot"+side,(-.007,.092*sign,.099))

    # Local origin is the grip. Shallow domed canopy and a contrasting trim.
    loft(metal, [(-.13, .011, .011, 0), (.86, .008, .008, 0)], sides=6)
    loft((242, 240, 223, 0), [(.601, .658, .658, 0), (.622, .648, .648, 0)], sides=16)
    loft((255, 255, 255, 12), [(.622, .648, .648, 0), (.735, .525, .525, 0),
                                (.806, .309, .309, 0), (.84, .055, .055, 0), (.847, 0, 0, 0)], sides=16)
    part("Canopy", (0, 0, 0))

    # MOA field recorder, 92 cm across. Floating mic mounts, rubber seals,
    # circular prop guards and a separate pair of rotors around each local hub.
    shell = (238, 230, 201, 14)
    safety = (242, 93, 28, 14)
    glass = (19, 41, 52, 5)
    loft(shell, [(-.185,0,0,0), (-.174,.132,.146,0), (-.11,.201,.222,0),
                 (.03,.224,.24,0), (.128,.197,.218,0), (.182,.131,.166,0),
                 (.191,0,0,0)], sides=32)
    drum(safety,-.172,-.118,.199,.22)
    drum(graphite,-.194,-.166,.145,.164)
    drum(ink,-.202,-.188,.108,.118)
    capsule(graphite,.144,0,.023,.105,.224,.141,32)
    capsule(glass,.166,0,.026,.09,.209,.123,32)
    drum(ink,.182,.207,.091,.097)
    drum(safety,.204,.224,.071,.078)
    drum(metal,.218,.32,.009,.009,-.032)
    capsule(indicator,-.032,0,.32,.018,.018,.018)
    for i in range(9):
        capsule(ink,.198,(i-4)*.016,-.142,.007,.004,.012,6)
    for side in (-1,1):
        capsule(indicator,.251,side*.067,.032,.01,.018,.05,12)
        capsule(sole,.249,side*.101,-.011,.005,.011,.004)
        capsule(safety,.009,side*.233,.071,.083,.034,.091,16)
        drum(graphite,.092,.204,.016,.016,.009,side*.234)
        capsule(ink,.009,side*.234,.201,.037,.036,.051,12)
        for i in range(4):
            capsule(metal,.042,side*.234,.179+.012*i,.003,.018,.002)
        capsule(graphite,-.04,side*.235,-.072,.05,.093,.018)
        y = side*.337
        loft(shell, [(-.09,.114,.114,0), (-.09,.124,.124,0), (-.041,.124,.124,0),
                     (-.041,.114,.114,0), (-.09,.114,.114,0)], -.04, y, 24)
        loft(safety,[(-.084,.125,.125,0),(-.071,.125,.125,0)],-.04,y,24)
        drum(graphite,-.1,-.041,.035,.035,-.04,y)
        drum(indicator,-.047,-.039,.019,.019,-.04,y)
    part("Moa", (0, 0, 0))
    capsule(graphite,0,0,0,.109,.018,.004)
    capsule(graphite,0,0,0,.018,.109,.004)
    part("MoaFan", (0, 0, 0))
    build_relay(data, part, drum, capsule)
