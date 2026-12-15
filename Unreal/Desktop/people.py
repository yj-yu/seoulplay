"""Build the native pedestrian rig from cross-sections in metres, facing local +X."""
import struct
from itertools import pairwise
from math import cos, hypot, sin, tau

from cats import cats
from keepsakes import build as player_accessories
from relay import build as build_relay
from service_robot import build as service_robot, recorder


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
        ivory = (205, 212, 200, 6) if mechanical else skin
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
    orange = (226, 135, 43, 0)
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
            # Back of the guide vest. Its harness and reflective strips follow the skinned body.
            drum(storm, .018, .216, .058, .152, -.163)
            drum(orange, .153, .192, .061, .15, -.163)
            for i in range(3):
                capsule(ivory, -.225, -.04 + i * .04, .096, .007, .01, .018)
        if outfit == 3:
            # Small leather cross-body satchel.
            drum((125, 47, 38, 0), .005, .245, .078, .189, -.168)
            drum((169, 88, 51, 0), .112, .252, .085, .192, -.171)
            capsule(brass, -.255, 0, .144, .013, .026, .031)
        part("Gear" + str(outfit), (0, 0, .994))
    for i in range(4):
        capsule(brass, .155, -.026, .03+i*.086, .013, .015, .015)
    part("Buttons", (0, 0, .994))

    service_robot(data, part)

    # Local origin is the grip. Shallow domed canopy and a contrasting trim.
    loft(metal, [(-.13, .011, .011, 0), (.86, .008, .008, 0)], sides=6)
    loft((242, 240, 223, 0), [(.601, .658, .658, 0), (.622, .648, .648, 0)], sides=16)
    loft((255, 255, 255, 12), [(.622, .648, .648, 0), (.735, .525, .525, 0),
                                (.806, .309, .309, 0), (.84, .055, .055, 0), (.847, 0, 0, 0)], sides=16)
    part("Canopy", (0, 0, 0))

    recorder(data, part)
    build_relay(data, part, drum, capsule)
