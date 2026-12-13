"""Build the native pedestrian rig from cross-sections in metres, facing local +X."""
from math import cos, sin, tau, hypot
import struct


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

    def loft(color, rings, dx=0, dy=0, sides=10):
        # Each pair of rings shares the edge normals around its circumference.
        def normal(a, b, c, s):
            za, ra, sa, xa = a
            zb, rb, sb, xb = b
            x, y = c * (sa + sb), s * (ra + rb)
            nx, ny = x * (zb - za), y * (zb - za)
            nz = -x * (xb - xa + c * (rb - ra)) - y * s * (sb - sa)
            length = max(1e-9, hypot(nx, ny, nz))
            return nx / length, ny / length, nz / length

        for row, (a, b) in enumerate(zip(rings, rings[1:])):
            for i in range(sides):
                points = []
                for j in (i, i + 1):
                    theta = tau * j / sides
                    c, s = cos(theta), sin(theta)
                    for k, (z, r, w, shift) in enumerate((a, b), row):
                        nl = normal(rings[max(0, k-1)], rings[k], c, s)
                        nr = normal(rings[k], rings[min(k+1, len(rings)-1)], c, s)
                        n = [u + v for u, v in zip(nl, nr)]
                        if hypot(*n) < .01:
                            n = normal(a, b, c, s)
                        points.append(struct.pack("<8f4B", dx + shift + r * c, dy + w * s, z,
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
        loft(ink, [(.408,.127,.216,.015),(.464,.108,.161,.018),(.476,.093,.147,.012)])
        capsule(ink, -.005, 0, .47, .123, .15, .067)
        capsule(skin, .023, 0, .526, .063, .059, .094)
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
                       (-.046,.08,.072,0),(.022,.078,.067,0),(.065,.061,.055,0),(.088,0,0,0)])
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

    # Local origin is the grip. Shallow domed canopy and a contrasting trim.
    loft(metal, [(-.13, .011, .011, 0), (.86, .008, .008, 0)], sides=6)
    loft((242, 240, 223, 0), [(.601, .658, .658, 0), (.622, .648, .648, 0)], sides=16)
    loft((255, 255, 255, 12), [(.622, .648, .648, 0), (.735, .525, .525, 0),
                                (.806, .309, .309, 0), (.84, .055, .055, 0), (.847, 0, 0, 0)], sides=16)
    part("Canopy", (0, 0, 0))
