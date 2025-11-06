# N-Body benchmark from the Computer Language Benchmarks Game.
# Adapted to exclude unsupported features for this project.

# Original comments:
# The Computer Language Benchmarks Game
# https://salsa.debian.org/benchmarksgame-team/benchmarksgame/
#
# originally by Kevin Carson
# modified by Tupteq, Fredrik Johansson, and Daniel Nanz
# modified by Maciej Fijalkowski
# 2to3

def combinations(l):
    result = []
    for x in range(len(l) - 1):
        ls = []
        for i in range(x + 1, len(l)):
            ls.append(l[i])
        for y in ls:
            result.append((l[x], y))
    return result


PI = 3.14159265358979323
SOLAR_MASS = 4 * PI * PI
DAYS_PER_YEAR = 365.24

BODIES = {
    'sun': ([0.0, 0.0, 0.0], [0.0, 0.0, 0.0], SOLAR_MASS),

    'jupiter': ([4.84143144246472090e+00,
                 -1.16032004402742839e+00,
                 -1.03622044471123109e-01],
                [1.66007664274403694e-03 * DAYS_PER_YEAR,
                 7.69901118419740425e-03 * DAYS_PER_YEAR,
                 -6.90460016972063023e-05 * DAYS_PER_YEAR],
                9.54791938424326609e-04 * SOLAR_MASS),

    'saturn': ([8.34336671824457987e+00,
                4.12479856412430479e+00,
                -4.03523417114321381e-01],
               [-2.76742510726862411e-03 * DAYS_PER_YEAR,
                4.99852801234917238e-03 * DAYS_PER_YEAR,
                2.30417297573763929e-05 * DAYS_PER_YEAR],
               2.85885980666130812e-04 * SOLAR_MASS),

    'uranus': ([1.28943695621391310e+01,
                -1.51111514016986312e+01,
                -2.23307578892655734e-01],
               [2.96460137564761618e-03 * DAYS_PER_YEAR,
                2.37847173959480950e-03 * DAYS_PER_YEAR,
                -2.96589568540237556e-05 * DAYS_PER_YEAR],
               4.36624404335156298e-05 * SOLAR_MASS),

    'neptune': ([1.53796971148509165e+01,
                 -2.59193146099879641e+01,
                 1.79258772950371181e-01],
                [2.68067772490389322e-03 * DAYS_PER_YEAR,
                 1.62824170038242295e-03 * DAYS_PER_YEAR,
                 -9.51592254519715870e-05 * DAYS_PER_YEAR],
                5.15138902046611451e-05 * SOLAR_MASS)}


SYSTEM = [
    ([0.0, 0.0, 0.0], [0.0, 0.0, 0.0], SOLAR_MASS),
    (
        [4.84143144246472090e00, -1.16032004402742839e00, -1.03622044471123109e-01],
        [
            1.66007664274403694e-03 * DAYS_PER_YEAR,
            7.69901118419740425e-03 * DAYS_PER_YEAR,
            -6.90460016972063023e-05 * DAYS_PER_YEAR,
            ],
        9.54791938424326609e-04 * SOLAR_MASS,
    ),
    (
        [8.34336671824457987e00, 4.12479856412430479e00, -4.03523417114321381e-01],
        [
            -2.76742510726862411e-03 * DAYS_PER_YEAR,
            4.99852801234917238e-03 * DAYS_PER_YEAR,
            2.30417297573763929e-05 * DAYS_PER_YEAR,
            ],
        2.85885980666130812e-04 * SOLAR_MASS,
    ),
    (
        [1.28943695621391310e01, -1.51111514016986312e01, -2.23307578892655734e-01],
        [
            2.96460137564761618e-03 * DAYS_PER_YEAR,
            2.37847173959480950e-03 * DAYS_PER_YEAR,
            -2.96589568540237556e-05 * DAYS_PER_YEAR,
            ],
        4.36624404335156298e-05 * SOLAR_MASS,
    ),
    (
        [1.53796971148509165e01, -2.59193146099879641e01, 1.79258772950371181e-01],
        [
            2.68067772490389322e-03 * DAYS_PER_YEAR,
            1.62824170038242295e-03 * DAYS_PER_YEAR,
            -9.51592254519715870e-05 * DAYS_PER_YEAR,
            ],
        5.15138902046611451e-05 * SOLAR_MASS,
    ),
]
PAIRS = combinations(SYSTEM)


def advance(dt, n, bodies, pairs):
    for i in range(n):
        for p in pairs:
            a = p[0]
            b = p[1]
            x1 = a[0][0]
            y1 = a[0][1]
            z1 = a[0][2]
            v1 = a[1]
            m1 = a[2]
            x2 = b[0][0]
            y2 = b[0][1]
            z2 = b[0][2]
            v2 = b[1]
            m2 = b[2]
            dx = x1 - x2
            dy = y1 - y2
            dz = z1 - z2
            mag = dt * ((dx * dx + dy * dy + dz * dz) ** (-1.5))
            b1m = m1 * mag
            b2m = m2 * mag
            v1[0] -= dx * b2m
            v1[1] -= dy * b2m
            v1[2] -= dz * b2m
            v2[0] += dx * b1m
            v2[1] += dy * b1m
            v2[2] += dz * b1m
        for c in bodies:
            r = c[0]
            vx = c[1][0]
            vy = c[1][1]
            vz = c[1][2]
            r[0] += dt * vx
            r[1] += dt * vy
            r[2] += dt * vz


def report_energy(bodies, pairs, e):

    for a in pairs:
        b = a[0]
        c = a[1]
        x1 = b[0][0]
        y1 = b[0][1]
        z1 = b[0][2]
        m1 = b[2]

        x2 = c[0][0]
        y2 = c[0][1]
        z2 = c[0][2]
        m2 = c[2]
        dx = x1 - x2
        dy = y1 - y2
        dz = z1 - z2
        e -= (m1 * m2) / ((dx * dx + dy * dy + dz * dz) ** 0.5)
    for a in bodies:
        v = a[1]
        m = a[2]
        vx = v[0]
        vy = v[1]
        vz = v[2]
        e += m * (vx * vx + vy * vy + vz * vz) / 2.0
    print(round(e, 9))


def offset_momentum(ref, bodies, px, py, pz):
    for a in bodies:
        v = a[1]
        m = a[2]
        vx = v[0]
        vy = v[1]
        vz = v[2]
        px -= vx * m
        py -= vy * m
        pz -= vz * m

    v = ref[1]
    m = ref[2]
    v[0] = px / m
    v[1] = py / m
    v[2] = pz / m


def main(n, ref):
    offset_momentum(BODIES[ref], SYSTEM, 0.0, 0.0, 0.0)
    report_energy(SYSTEM, PAIRS, 0.0)
    advance(0.01, n, SYSTEM, PAIRS)
    report_energy(SYSTEM, PAIRS, 0.0)

main(20000, 'sun')

