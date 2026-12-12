"""Generates every asset used by Skyward Ruins, so the project contains no
third-party art or audio.

    python tools/gen_assets.py

Writes:
  assets/models/player.obj|.mtl   the scavenger: a hooded wanderer with a lantern staff (faces +Z, feet at y = 0)
  assets/models/scarf_tail.obj|.mtl  one tail of the scavenger's scarf, drawn twice and swung by the game
  assets/models/lantern.obj|.mtl     the scavenger's lantern, which swings from its staff
  assets/models/eyes.obj|.mtl        the scavenger's eyes (separate so they can blink)
  assets/models/cloud_puff.obj|.mtl  a fluffy cloud, drawn in place of the box for cloud platforms (cosy pass)
  assets/models/lamp_post.obj|.mtl   a little lamp post that stands on some platforms (cosy pass)
  assets/models/bunting_pole.obj|.mtl and bunting.obj|.mtl  poles and a garland of flags along platform edges
  assets/models/crystal.obj|.mtl  hexagonal bipyramid collectable
  assets/models/portal.obj|.mtl   exit portal ring with a glowing core
  assets/models/heart.obj|.mtl    extra-life pick-up (playtest round 1)
  assets/models/lighthouse.obj|.mtl       lighthouse tower at the end of each level (Lightkeeper update)
  assets/models/lighthouse_lamp.obj|.mtl  its lamp, drawn separately so it can light up
  assets/models/orb.obj|.mtl      a light particle (also used for glow halos)
  assets/models/beam.obj|.mtl     open cone for the lighthouse beam (drawn with additive blending)
  assets/sounds/*.wav             synthesised 16-bit mono sound effects
"""

import math
import os
import random
import struct
import wave

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "assets")


# --------------------------------------------------------------------------- OBJ writing

class ObjBuilder:
    def __init__(self):
        self.v, self.vn, self.groups = [], [], []  # groups: (material, [faces])

    def material(self, name):
        self.groups.append((name, []))

    def tri(self, a, b, c, n=None):
        """Adds a triangle (counter-clockwise seen from outside)."""
        if n is None:
            u = [b[i] - a[i] for i in range(3)]
            w = [c[i] - a[i] for i in range(3)]
            n = norm([u[1] * w[2] - u[2] * w[1], u[2] * w[0] - u[0] * w[2], u[0] * w[1] - u[1] * w[0]])
            ns = [n, n, n]
        else:
            ns = n
        idx = []
        for p, nn in zip((a, b, c), ns):
            self.v.append(p)
            self.vn.append(nn)
            idx.append(len(self.v))
        self.groups[-1][1].append(idx)

    def quad(self, a, b, c, d):
        self.tri(a, b, c)
        self.tri(a, c, d)

    def tri_out(self, a, b, c, outward, normals=None):
        """A triangle that faces `outward`: the winding is swapped if needed."""
        u = [b[i] - a[i] for i in range(3)]
        w = [c[i] - a[i] for i in range(3)]
        n = [u[1] * w[2] - u[2] * w[1], u[2] * w[0] - u[0] * w[2], u[0] * w[1] - u[1] * w[0]]
        if sum(n[i] * outward[i] for i in range(3)) < 0:
            b, c = c, b
            if normals is not None:
                normals = [normals[0], normals[2], normals[1]]
        self.tri(a, b, c, normals)

    def frustum(self, y0, y1, r0, r1, seg=16, caps=True, centre=(0.0, 0.0)):
        """A (possibly tapered) cylinder around a vertical axis through (x, z) = centre, with smooth sides."""
        slope = (r0 - r1) / max(y1 - y0, 1e-6)
        cx, cz = centre
        for i in range(seg):
            a0, a1 = 2 * math.pi * i / seg, 2 * math.pi * (i + 1) / seg
            def pt(r, y, a):
                return (cx + r * math.cos(a), y, cz + r * math.sin(a))
            def nrm(a):
                return norm([math.cos(a), slope, math.sin(a)])
            p00, p01 = pt(r0, y0, a0), pt(r0, y0, a1)
            p10, p11 = pt(r1, y1, a0), pt(r1, y1, a1)
            mid = (a0 + a1) / 2
            out = (math.cos(mid), 0, math.sin(mid))
            self.tri_out(p00, p01, p11, out, [nrm(a0), nrm(a1), nrm(a1)])
            self.tri_out(p00, p11, p10, out, [nrm(a0), nrm(a1), nrm(a0)])
            if caps:
                self.tri_out((cx, y1, cz), p10, p11, (0, 1, 0), [[0, 1, 0]] * 3)
                self.tri_out((cx, y0, cz), p00, p01, (0, -1, 0), [[0, -1, 0]] * 3)

    def cone(self, base, r, apex, seg=10):
        """An open cone from a horizontal circle (centre `base`, radius r) to a point `apex`,
        which can lean in any direction."""
        bx, by, bz = base
        for i in range(seg):
            a0, a1 = 2 * math.pi * i / seg, 2 * math.pi * (i + 1) / seg
            p0 = (bx + r * math.cos(a0), by, bz + r * math.sin(a0))
            p1 = (bx + r * math.cos(a1), by, bz + r * math.sin(a1))
            mid = (a0 + a1) / 2
            self.tri_out(p0, p1, apex, (math.cos(mid), 0.3, math.sin(mid)))

    # ---- Smooth surfaces (milestone 1.5 polish). Each is a grid of points P(u, v), with
    # u and v running 0..1. Normals come from the grid itself (the cross product of the
    # two directions along the surface), so the shading is smooth across the triangles.
    def surface(self, P, nu, nv, inside, wrap_u=True):
        """`P(u, v)` gives a point; `inside` is a point the surface should face away from."""
        def pt(i, j):
            return P((i % nu) / nu if wrap_u else i / nu, j / nv)
        def normal(i, j):
            e = 1e-3
            u, v = ((i % nu) / nu if wrap_u else i / nu), j / nv
            du = [P(u + e, v)[k] - P(u - e, v)[k] for k in range(3)]
            dv = [P(u, min(v + e, 1.0))[k] - P(u, max(v - e, 0.0))[k] for k in range(3)]
            n = [du[1] * dv[2] - du[2] * dv[1], du[2] * dv[0] - du[0] * dv[2], du[0] * dv[1] - du[1] * dv[0]]
            p = pt(i, j)
            out = [p[k] - inside[k] for k in range(3)]
            if sum(x * x for x in n) < 1e-14:
                # At a pole (e.g. the top of a sphere) the grid squeezes to a point and has
                # no direction of its own: point the normal straight away from the inside.
                return norm(out)
            if sum(n[k] * out[k] for k in range(3)) < 0:
                n = [-x for x in n]
            return norm(n)
        for i in range(nu if wrap_u else nu):
            for j in range(nv):
                a, b, c, d = pt(i, j), pt(i + 1, j), pt(i + 1, j + 1), pt(i, j + 1)
                na, nb, nc, nd = normal(i, j), normal(i + 1, j), normal(i + 1, j + 1), normal(i, j + 1)
                mid = [(a[k] + c[k]) / 2 for k in range(3)]
                out = [mid[k] - inside[k] for k in range(3)]
                if sum((a[k] - c[k]) ** 2 for k in range(3)) > 1e-12:
                    self.tri_out(a, b, c, out, [na, nb, nc])
                if sum((a[k] - c[k]) ** 2 for k in range(3)) > 1e-12:
                    self.tri_out(a, c, d, out, [na, nc, nd])

    def lathe(self, profile, seg=24, folds=0, fold_amp=0.0, centre=(0.0, 0.0)):
        """A surface of revolution through (radius, y) points, bottom to top, with optional
        cloth-like folds: the radius ripples `folds` times around, more near the bottom."""
        cx, cz = centre
        ys = [p[1] for p in profile]
        y0, y1 = ys[0], ys[-1]
        def radius_at(v):
            t = v * (len(profile) - 1)
            k = min(int(t), len(profile) - 2)
            f = t - k
            f = f * f * (3 - 2 * f)  # smooth between profile points
            r = profile[k][0] * (1 - f) + profile[k + 1][0] * f
            y = profile[k][1] * (1 - f) + profile[k + 1][1] * f
            return r, y
        def P(u, v):
            r, y = radius_at(min(max(v, 0.0), 1.0))
            a = 2 * math.pi * u
            lower = 1.0 - (y - y0) / max(y1 - y0, 1e-6)
            r *= 1.0 + fold_amp * lower * math.sin(folds * a)
            return (cx + r * math.cos(a), y, cz + r * math.sin(a))
        self.surface(P, seg, (len(profile) - 1) * 4, (cx, (y0 + y1) / 2, cz))
        return P

    def ellipsoid(self, centre, radii, nu=20, nv=12):
        cx, cy, cz = centre
        rx, ry, rz = radii
        def P(u, v):
            th, ph = math.pi * min(max(v, 0.0), 1.0), 2 * math.pi * u
            return (cx + rx * math.sin(th) * math.cos(ph), cy - ry * math.cos(th), cz + rz * math.sin(th) * math.sin(ph))
        self.surface(P, nu, nv, centre)

    def tube(self, p0, p1, r0, r1, seg=10, caps=True):
        """A smooth (possibly tapered) tube between any two points."""
        axis = [p1[k] - p0[k] for k in range(3)]
        ax = norm(axis)
        ref = [0, 1, 0] if abs(ax[1]) < 0.9 else [1, 0, 0]
        s1 = norm([ax[1] * ref[2] - ax[2] * ref[1], ax[2] * ref[0] - ax[0] * ref[2], ax[0] * ref[1] - ax[1] * ref[0]])
        s2 = [ax[1] * s1[2] - ax[2] * s1[1], ax[2] * s1[0] - ax[0] * s1[2], ax[0] * s1[1] - ax[1] * s1[0]]
        def P(u, v):
            v = min(max(v, 0.0), 1.0)
            a = 2 * math.pi * u
            r = r0 + (r1 - r0) * v
            return tuple(p0[k] + axis[k] * v + r * (math.cos(a) * s1[k] + math.sin(a) * s2[k]) for k in range(3))
        mid = [(p0[k] + p1[k]) / 2 for k in range(3)]
        # For each strip, push "inside" back onto the axis so long tubes shade correctly.
        for j in range(4):
            v0, v1 = j / 4, (j + 1) / 4
            seg_mid = tuple(p0[k] + axis[k] * (v0 + v1) / 2 for k in range(3))
            self.surface(lambda u, v, v0=v0, v1=v1: P(u, v0 + (v1 - v0) * v), seg, 1, seg_mid)
        if caps:
            for end, r, sgn in ((p1, r1, 1), (p0, r0, -1)):
                if r <= 1e-4:
                    continue
                for i in range(seg):
                    a0, a1 = 2 * math.pi * i / seg, 2 * math.pi * (i + 1) / seg
                    q0 = tuple(end[k] + r * (math.cos(a0) * s1[k] + math.sin(a0) * s2[k]) for k in range(3))
                    q1 = tuple(end[k] + r * (math.cos(a1) * s1[k] + math.sin(a1) * s2[k]) for k in range(3))
                    n = [sgn * x for x in ax]
                    self.tri_out(tuple(end), q0, q1, n, [n, n, n])

    def torus(self, centre, R, r, seg=24, side=8, axis="y", scale=(1.0, 1.0)):
        """A ring around `axis` through `centre`. `scale` squashes the ring (x, z) or (x, y)."""
        cx, cy, cz = centre
        def P(u, v):
            a, b = 2 * math.pi * u, 2 * math.pi * v
            ring = R + r * math.cos(b)
            if axis == "y":
                return (cx + ring * math.cos(a) * scale[0], cy + r * math.sin(b), cz + ring * math.sin(a) * scale[1])
            return (cx + ring * math.cos(a) * scale[0], cy + ring * math.sin(a) * scale[1], cz + r * math.sin(b))
        # Normals for a torus point away from the tube's own centre line, not the ring's centre.
        def strip(i):
            u0 = i / seg
            a = 2 * math.pi * (u0 + 0.5 / seg)
            if axis == "y":
                core = (cx + R * math.cos(a) * scale[0], cy, cz + R * math.sin(a) * scale[1])
            else:
                core = (cx + R * math.cos(a) * scale[0], cy + R * math.sin(a) * scale[1], cz)
            self.surface(lambda u, v: P(u0 + u / seg, v), 1, side, core, wrap_u=False)
        for i in range(seg):
            strip(i)

    def sphere(self, centre, r, lat=10, lon=16):
        cx, cy, cz = centre
        def pt(i, j):
            th, ph = math.pi * i / lat, 2 * math.pi * j / lon
            n = [math.sin(th) * math.cos(ph), math.cos(th), math.sin(th) * math.sin(ph)]
            return (cx + r * n[0], cy + r * n[1], cz + r * n[2]), n
        for i in range(lat):
            for j in range(lon):
                (a, na), (b, nb) = pt(i, j), pt(i + 1, j)
                (c, nc), (d, nd) = pt(i + 1, j + 1), pt(i, j + 1)
                out = [(na[k] + nb[k] + nc[k] + nd[k]) / 4 for k in range(3)]
                if i != lat - 1:
                    self.tri_out(a, b, c, out, [na, nb, nc])
                if i != 0:
                    self.tri_out(a, c, d, out, [na, nc, nd])

    def box(self, lo, hi):
        x0, y0, z0 = lo
        x1, y1, z1 = hi
        self.quad((x1, y0, z1), (x1, y0, z0), (x1, y1, z0), (x1, y1, z1))  # +X
        self.quad((x0, y0, z0), (x0, y0, z1), (x0, y1, z1), (x0, y1, z0))  # -X
        self.quad((x0, y1, z1), (x1, y1, z1), (x1, y1, z0), (x0, y1, z0))  # +Y
        self.quad((x0, y0, z0), (x1, y0, z0), (x1, y0, z1), (x0, y0, z1))  # -Y
        self.quad((x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1))  # +Z
        self.quad((x1, y0, z0), (x0, y0, z0), (x0, y1, z0), (x1, y1, z0))  # -Z

    def save(self, name, materials):
        base = os.path.join(ROOT, "models", name)
        with open(base + ".mtl", "w") as f:
            f.write("# Generated by tools/gen_assets.py\n")
            for mname, (kd, ke) in materials.items():
                f.write(f"newmtl {mname}\nKd {kd[0]:.3f} {kd[1]:.3f} {kd[2]:.3f}\n")
                f.write(f"Ke {ke[0]:.3f} {ke[1]:.3f} {ke[2]:.3f}\nKs 0.3 0.3 0.3\nNs 40\n\n")
        with open(base + ".obj", "w") as f:
            f.write(f"# Generated by tools/gen_assets.py\nmtllib {name}.mtl\n")
            for p in self.v:
                f.write(f"v {p[0]:.5f} {p[1]:.5f} {p[2]:.5f}\n")
            for n in self.vn:
                f.write(f"vn {n[0]:.5f} {n[1]:.5f} {n[2]:.5f}\n")
            for mname, faces in self.groups:
                f.write(f"usemtl {mname}\n")
                for a, b, c in faces:
                    f.write(f"f {a}//{a} {b}//{b} {c}//{c}\n")
        print("wrote", base + ".obj", len(self.v) // 3, "triangles")


def norm(v):
    l = math.sqrt(sum(x * x for x in v)) or 1.0
    return [x / l for x in v]


def make_player():
    """The scavenger (Lightkeeper update, polished in milestone 1.5): a small, friendly hooded
    wanderer in a long, folded teal cloak with a cream shoulder cape, a belt, a red scarf,
    and a staff. A round face peeks out of the hood, with rosy cheeks and a small smile;
    its eyes are a separate model (eyes) so the game can make them blink. The lantern hangs from
    the staff's hook at LANTERN_HOOK; it is a separate model (lantern) so the game can let
    it swing. The scarf's tails are separate too (scarf_tail). Faces +Z, feet at y = 0."""
    o = ObjBuilder()
    cloak_profile = [(0.45, 0.07), (0.43, 0.18), (0.37, 0.42), (0.30, 0.66), (0.235, 0.86), (0.19, 1.0)]
    o.material("cloak")
    o.lathe(cloak_profile, seg=40, folds=7, fold_amp=0.07)              # long cloak with folds
    o.material("shadow")
    o.lathe([(0.41, 0.071), (0.0, 0.072)], seg=24)                       # dark underside: no hole when you look up
    o.material("trim")
    o.lathe([(0.462, 0.055), (0.452, 0.10), (0.442, 0.135)], seg=40, folds=7, fold_amp=0.07)  # worn gold hem
    o.material("cape")
    o.lathe([(0.345, 0.66), (0.33, 0.74), (0.29, 0.86), (0.23, 0.97), (0.205, 1.02)], seg=36, folds=5, fold_amp=0.06)  # shoulder cape
    o.material("belt")
    o.lathe([(0.333, 0.55), (0.325, 0.60)], seg=32, folds=7, fold_amp=0.02)  # belt
    o.material("trim")
    o.box((-0.045, 0.548, 0.30), (0.045, 0.602, 0.345))                   # buckle

    o.material("cloak")
    o.ellipsoid((0.0, 1.19, -0.045), (0.28, 0.28, 0.27), 24, 14)         # a big, round hood
    o.tube((0.0, 1.32, -0.16), (0.0, 1.38, -0.40), 0.14, 0.03, 12, caps=False)  # its point, drooping back
    o.material("cape")
    o.ellipsoid((0.0, 1.38, -0.42), (0.055, 0.055, 0.055), 10, 8)         # ...with a pom-pom on the end
    o.torus((0.0, 1.165, 0.215), 0.185, 0.04, 28, 8, axis="z", scale=(1.0, 1.05))  # cream rim around the face
    o.material("face")
    o.ellipsoid((0.0, 1.165, 0.205), (0.19, 0.19, 0.07), 24, 14)          # a round, friendly face filling the hood
    o.material("cheeks")
    o.ellipsoid((-0.105, 1.105, 0.258), (0.035, 0.022, 0.012), 8, 6)     # rosy cheeks
    o.ellipsoid((0.105, 1.105, 0.258), (0.035, 0.022, 0.012), 8, 6)
    o.material("mouth")
    for i in range(6):                                                    # a small smile
        a0, a1 = math.pi * (1.2 + 0.6 * i / 6), math.pi * (1.2 + 0.6 * (i + 1) / 6)
        q0 = (0.05 * math.cos(a0), 1.115 + 0.035 * math.sin(a0) + 0.035, 0.273)
        q1 = (0.05 * math.cos(a1), 1.115 + 0.035 * math.sin(a1) + 0.035, 0.273)
        o.tube(q0, q1, 0.006, 0.006, 6, caps=True)

    o.material("scarf")
    o.torus((0.0, 1.0, 0.0), 0.205, 0.058, 32, 10, axis="y", scale=(1.0, 1.0))  # scarf round the neck
    o.ellipsoid((-0.13, 0.98, -0.16), (0.07, 0.065, 0.06), 12, 8)         # its knot at the back

    o.material("cape")
    o.tube((0.17, 0.90, 0.02), (0.30, 0.79, 0.12), 0.085, 0.07, 12)       # sleeve reaching for the staff
    o.material("boots")
    o.ellipsoid((0.33, 0.785, 0.14), (0.06, 0.055, 0.06), 10, 8)          # gloved hand on the staff
    o.ellipsoid((-0.11, 0.055, 0.18), (0.075, 0.06, 0.12), 12, 8)         # boot toes under the cloak
    o.ellipsoid((0.11, 0.055, 0.18), (0.075, 0.06, 0.12), 12, 8)

    o.material("wood")
    o.tube((0.33, 0.02, 0.14), (0.33, 1.47, 0.14), 0.024, 0.019, 10)      # staff
    o.ellipsoid((0.33, 1.49, 0.14), (0.034, 0.034, 0.034), 10, 8)         # its knob
    o.material("metal")
    o.tube((0.33, 1.455, 0.15), (0.33, 1.47, 0.32), 0.012, 0.012, 8)      # hook reaching forward
    o.tube((0.33, 1.47, 0.32), (0.33, 1.44, 0.335), 0.012, 0.012, 8)      # ...and curling down
    o.save("player", {
        "cloak": ((0.13, 0.44, 0.46), (0, 0, 0)),
        "cape": ((0.88, 0.80, 0.64), (0, 0, 0)),
        "trim": ((0.62, 0.47, 0.24), (0, 0, 0)),
        "belt": ((0.24, 0.15, 0.09), (0, 0, 0)),
        "shadow": ((0.03, 0.03, 0.04), (0, 0, 0)),
        "face": ((0.96, 0.80, 0.66), (0.10, 0.06, 0.04)),
        "cheeks": ((0.98, 0.55, 0.52), (0.10, 0.04, 0.03)),
        "mouth": ((0.35, 0.16, 0.14), (0, 0, 0)),
        "scarf": ((0.68, 0.14, 0.10), (0, 0, 0)),
        "boots": ((0.14, 0.10, 0.08), (0, 0, 0)),
        "wood": ((0.38, 0.25, 0.14), (0, 0, 0)),
        "metal": ((0.22, 0.20, 0.18), (0, 0, 0)),
    })

    # The eyes: big and round, with a white highlight each. A separate model so the game
    # can squash them flat for a moment to blink. In the player model's own space, centred
    # on EYES_CENTRE = (0, 1.175, 0.27).
    e = ObjBuilder()
    e.material("eye")
    e.ellipsoid((-0.062, 1.175, 0.27), (0.03, 0.04, 0.014), 10, 8)
    e.ellipsoid((0.062, 1.175, 0.27), (0.03, 0.04, 0.014), 10, 8)
    e.material("shine")
    e.ellipsoid((-0.052, 1.19, 0.282), (0.009, 0.011, 0.005), 6, 4)
    e.ellipsoid((0.072, 1.19, 0.282), (0.009, 0.011, 0.005), 6, 4)
    e.save("eyes", {"eye": ((0.07, 0.05, 0.06), (0, 0, 0)), "shine": ((1.0, 1.0, 1.0), (0.8, 0.8, 0.8))})

    # The lantern. Origin = where it hangs from the hook; it hangs down (-Y), with the
    # middle of its glass (where the game draws the light) at (0, -0.21, 0).
    l = ObjBuilder()
    l.material("metal")
    l.torus((0.0, -0.035, 0.0), 0.03, 0.007, 12, 6, axis="z")              # handle ring
    l.lathe([(0.105, -0.115), (0.085, -0.095), (0.03, -0.07), (0.012, -0.06)], seg=24)  # roof
    l.lathe([(0.10, -0.125), (0.10, -0.112)], seg=24)                       # roof rim
    l.lathe([(0.10, -0.33), (0.10, -0.31), (0.075, -0.295)], seg=24)        # base
    for i in range(6):                                                      # six thin frame posts
        a = 2 * math.pi * (i + 0.5) / 6
        x, z = 0.085 * math.cos(a), 0.085 * math.sin(a)
        l.tube((x, -0.30, z), (x, -0.12, z), 0.008, 0.008, 6, caps=False)
    l.save("lantern", {"metal": ((0.22, 0.20, 0.18), (0, 0, 0))})

    # One tail of the scarf: a strip hanging down from the origin that tapers and curls
    # back a little towards its end, with a gold stripe and a fringe. The game hangs two
    # from the back of the neck and swings them back as the player runs.
    t = ObjBuilder()
    def strip(v0, v1, mat):
        t.material(mat)
        def P(u, v):
            v = v0 + (v1 - v0) * min(max(v, 0.0), 1.0)
            w = 0.065 - 0.02 * v                       # tapers
            y = -0.62 * v
            z = -0.10 * v * v                          # curls back towards the end
            # u goes round the flat strip's edge: front face, side, back face, side
            a = 2 * math.pi * u
            return (w * math.cos(a), y, z + 0.014 * math.sin(a))
        t.surface(P, 16, 6, (0.0, -0.62 * (v0 + v1) / 2, -0.1 * ((v0 + v1) / 2) ** 2))
    strip(0.0, 0.76, "scarf")
    strip(0.76, 0.86, "stripe")
    strip(0.86, 1.0, "scarf")
    for i in range(5):                                  # fringe
        x = -0.04 + 0.02 * i
        t.material("scarf")
        t.tube((x, -0.615, -0.10), (x * 1.1, -0.68, -0.115), 0.005, 0.003, 5, caps=False)
    t.save("scarf_tail", {"scarf": ((0.68, 0.14, 0.10), (0, 0, 0)), "stripe": ((0.88, 0.72, 0.42), (0, 0, 0))})


def make_crystal():
    o = ObjBuilder()
    o.material("crystal")
    top, bottom, r, sides = (0, 0.55, 0), (0, -0.55, 0), 0.32, 6
    ring = [(r * math.cos(2 * math.pi * i / sides), 0.0, r * math.sin(2 * math.pi * i / sides)) for i in range(sides)]
    for i in range(sides):
        a, b = ring[i], ring[(i + 1) % sides]
        o.tri(top, b, a)
        o.tri(bottom, a, b)
    o.save("crystal", {"crystal": ((0.30, 0.90, 1.00), (0.15, 0.55, 0.75))})


def make_portal():
    o = ObjBuilder()
    R, r, seg, side = 1.3, 0.16, 48, 12

    def torus_point(i, j):
        u, v = 2 * math.pi * i / seg, 2 * math.pi * j / side
        cx, cy = math.cos(u), math.sin(u)
        n = [cx * math.cos(v), cy * math.cos(v), math.sin(v)]
        p = [(R + r * math.cos(v)) * cx, (R + r * math.cos(v)) * cy, r * math.sin(v)]
        return p, n

    for i in range(seg):
        o.material("rune_a" if (i // 4) % 2 == 0 else "rune_b")
        for j in range(side):
            (a, na), (b, nb) = torus_point(i, j), torus_point(i + 1, j)
            (c, nc), (d, nd) = torus_point(i + 1, j + 1), torus_point(i, j + 1)
            o.tri(a, b, c, [na, nb, nc])
            o.tri(a, c, d, [na, nc, nd])

    o.material("core")  # thin double-sided disc filling the ring
    rd, n = 1.18, 40
    for i in range(n):
        u0, u1 = 2 * math.pi * i / n, 2 * math.pi * (i + 1) / n
        p0 = (rd * math.cos(u0), rd * math.sin(u0), 0.0)
        p1 = (rd * math.cos(u1), rd * math.sin(u1), 0.0)
        o.tri((0, 0, 0.01), p0, p1, [[0, 0, 1]] * 3)
        o.tri((0, 0, -0.01), p1, p0, [[0, 0, -1]] * 3)

    o.save("portal", {
        "rune_a": ((0.75, 0.60, 1.00), (0.20, 0.10, 0.35)),
        "rune_b": ((0.32, 0.28, 0.45), (0.0, 0.0, 0.0)),
        "core": ((0.25, 0.12, 0.50), (0.30, 0.12, 0.60)),
    })


def make_heart():
    """A puffy heart: the classic heart curve, extruded and bevelled. Faces +Z."""
    o = ObjBuilder()
    o.material("heart")
    n, depth, scale = 48, 0.16, 0.034
    outline = []
    for i in range(n):
        t = 2 * math.pi * i / n
        x = 16 * math.sin(t) ** 3
        y = 13 * math.cos(t) - 5 * math.cos(2 * t) - 2 * math.cos(3 * t) - math.cos(4 * t)
        outline.append((x * scale, (y + 1.0) * scale))
    centre_front = (0.0, 0.0, depth * 1.6)  # the faces bulge out towards the centre
    centre_back = (0.0, 0.0, -depth * 1.6)
    for i in range(n):
        (x0, y0), (x1, y1) = outline[i], outline[(i + 1) % n]
        f0, f1 = (x0, y0, depth), (x1, y1, depth)
        b0, b1 = (x0, y0, -depth), (x1, y1, -depth)
        # The outline runs clockwise seen from the front, so these windings face outwards.
        o.tri(centre_front, f1, f0)
        o.tri(centre_back, b0, b1)
        o.quad(f0, f1, b1, b0)
    o.save("heart", {"heart": ((1.00, 0.25, 0.35), (0.45, 0.05, 0.10))})


def make_lighthouse():
    """Lightkeeper update: a striped lighthouse tower, feet at y = 0. The lamp is a separate
    model (lighthouse_lamp) so the game can light it up on its own."""
    o = ObjBuilder()
    o.material("stone")
    o.frustum(0.0, 0.3, 1.05, 1.0, 20)                      # plinth
    bands = [(0.3, 1.1), (1.1, 1.9), (1.9, 2.7), (2.7, 3.5), (3.5, 4.4)]
    for k, (y0, y1) in enumerate(bands):                     # tapering striped tower
        r0 = 0.85 - 0.25 * (y0 - 0.3) / 4.1
        r1 = 0.85 - 0.25 * (y1 - 0.3) / 4.1
        o.material("white" if k % 2 == 0 else "red")
        o.frustum(y0, y1, r0, r1, 20, caps=False)
    o.material("metal")
    o.frustum(4.4, 4.55, 0.98, 0.98, 20)                    # gallery
    o.frustum(4.55, 4.62, 0.45, 0.45, 12)                   # lamp floor
    for i in range(8):                                       # lantern-room posts (the lamp shows between them)
        a = 2 * math.pi * i / 8
        x, z = 0.48 * math.cos(a), 0.48 * math.sin(a)
        o.box((x - 0.035, 4.55, z - 0.035), (x + 0.035, 5.35, z + 0.035))
    o.material("red")
    o.frustum(5.35, 5.45, 0.62, 0.62, 16)                   # roof rim
    o.frustum(5.45, 6.0, 0.62, 0.05, 16)                    # roof cone
    o.material("metal")
    o.sphere((0, 6.05, 0), 0.08, 6, 8)
    o.material("window")                                     # two small windows and a door
    o.box((-0.12, 1.5, 0.74), (0.12, 1.85, 0.80))
    o.box((-0.10, 3.0, 0.66), (0.10, 3.3, 0.72))
    o.box((-0.22, 0.3, 0.80), (0.22, 1.0, 0.88))
    o.save("lighthouse", {
        "stone": ((0.42, 0.40, 0.38), (0, 0, 0)),
        "white": ((0.88, 0.86, 0.80), (0, 0, 0)),
        "red": ((0.72, 0.16, 0.14), (0, 0, 0)),
        "metal": ((0.16, 0.17, 0.20), (0, 0, 0)),
        "window": ((0.10, 0.09, 0.08), (0.35, 0.22, 0.08)),
    })

    lamp = ObjBuilder()
    lamp.material("lamp")
    lamp.sphere((0, 0, 0), 0.3, 10, 16)
    lamp.save("lighthouse_lamp", {"lamp": ((1.0, 0.92, 0.70), (1.0, 0.80, 0.45))})


def make_orb():
    """A light particle: a small glowing sphere. Also used, scaled up, for soft glow halos."""
    o = ObjBuilder()
    o.material("light")
    o.sphere((0, 0, 0), 0.2, 10, 16)
    o.save("orb", {"light": ((1.0, 0.95, 0.80), (1.0, 0.85, 0.55))})


def make_beam():
    """An open cone, tip at the origin, 1 long along +X, radius 1 at the end. Scaled by the
    game into a lighthouse beam and drawn with additive blending."""
    o = ObjBuilder()
    o.material("beam")
    seg = 24
    for i in range(seg):
        a0, a1 = 2 * math.pi * i / seg, 2 * math.pi * (i + 1) / seg
        p0 = (1.0, math.cos(a0), math.sin(a0))
        p1 = (1.0, math.cos(a1), math.sin(a1))
        n0 = norm([-0.7, math.cos(a0), math.sin(a0)])
        n1 = norm([-0.7, math.cos(a1), math.sin(a1)])
        mid = (a0 + a1) / 2
        o.tri_out((0, 0, 0), p0, p1, (0, math.cos(mid), math.sin(mid)), [norm([-0.7, math.cos(mid), math.sin(mid)]), n0, n1])
    o.save("beam", {"beam": ((1.0, 0.9, 0.6), (1.0, 0.9, 0.6))})


def make_cozy_decor():
    """Cosy pass (Little Lantern): a fluffy cloud for cloud platforms, a lamp post, and
    bunting. All face +Z with their base at y = 0 unless noted."""
    # A cloud made of overlapping puffs, filling the cube -1..1 (so the game scales it to
    # the platform's half-size exactly like the box it replaces). The top is fairly flat,
    # so standing on it looks right.
    c = ObjBuilder()
    c.material("cloud")
    c.ellipsoid((0.0, 0.05, 0.0), (0.95, 0.85, 0.95), 24, 14)
    for x, z, r in ((-0.55, -0.5, 0.55), (0.6, -0.45, 0.5), (-0.5, 0.55, 0.5), (0.55, 0.55, 0.55),
                    (0.0, -0.75, 0.42), (0.0, 0.75, 0.42), (-0.8, 0.0, 0.45), (0.8, 0.05, 0.45)):
        c.ellipsoid((x, 0.15, z), (r, r * 0.75, r), 16, 10)
    for x, z in ((-0.35, -0.2), (0.3, 0.25), (0.25, -0.35), (-0.3, 0.35)):
        c.ellipsoid((x, 0.45, z), (0.45, 0.48, 0.45), 16, 10)   # bumps on top
    c.save("cloud_puff", {"cloud": ((0.97, 0.90, 1.00), (0.10, 0.08, 0.12))})

    # A small lamp post: a dark iron post with a little lamp at the top (about 1.6 tall).
    l = ObjBuilder()
    l.material("iron")
    l.lathe([(0.12, 0.0), (0.11, 0.06), (0.05, 0.10)], seg=16)    # foot
    l.tube((0.0, 0.08, 0.0), (0.0, 1.38, 0.0), 0.035, 0.028, 10)  # post
    l.lathe([(0.10, 1.38), (0.10, 1.41)], seg=16)                  # lamp base
    for i in range(4):
        a = math.pi / 4 + i * math.pi / 2
        x, z = 0.075 * math.cos(a), 0.075 * math.sin(a)
        l.tube((x, 1.41, z), (x, 1.56, z), 0.008, 0.008, 5, caps=False)
    l.lathe([(0.12, 1.56), (0.10, 1.59), (0.03, 1.65), (0.0, 1.68)], seg=16)  # roof
    l.material("glow")
    l.ellipsoid((0.0, 1.485, 0.0), (0.055, 0.07, 0.055), 10, 8)     # the flame
    l.save("lamp_post", {"iron": ((0.16, 0.15, 0.16), (0, 0, 0)), "glow": ((1.0, 0.85, 0.55), (1.0, 0.75, 0.40))})

    # Bunting: a wooden pole (1.3 tall), and one garland piece from x = 0 to x = 1 that
    # sags in the middle with three little flags. The game repeats the piece along an edge.
    pole = ObjBuilder()
    pole.material("wood")
    pole.tube((0.0, 0.0, 0.0), (0.0, 1.3, 0.0), 0.03, 0.025, 8)
    pole.ellipsoid((0.0, 1.32, 0.0), (0.04, 0.04, 0.04), 8, 6)
    pole.save("bunting_pole", {"wood": ((0.40, 0.27, 0.15), (0, 0, 0))})

    b = ObjBuilder()
    def sag(t):
        return -0.14 * 4 * t * (1 - t)
    b.material("string")
    steps = 8
    for i in range(steps):
        t0, t1 = i / steps, (i + 1) / steps
        b.tube((t0, sag(t0), 0.0), (t1, sag(t1), 0.0), 0.006, 0.006, 5, caps=False)
    for k, t in enumerate((0.2, 0.5, 0.8)):
        b.material(("flag_a", "flag_b", "flag_c")[k])
        w = 0.09
        top0, top1 = (t - w, sag(t - w), 0.0), (t + w, sag(t + w), 0.0)
        tip = (t, sag(t) - 0.2, 0.0)
        b.tri(top0, tip, top1)                                # front
        b.tri(top1, tip, top0)                                # and back, so both sides show
    b.save("bunting", {
        "string": ((0.85, 0.80, 0.70), (0, 0, 0)),
        "flag_a": ((0.85, 0.25, 0.22), (0.05, 0.01, 0.01)),
        "flag_b": ((0.95, 0.85, 0.55), (0.05, 0.04, 0.02)),
        "flag_c": ((0.20, 0.55, 0.55), (0.01, 0.03, 0.03)),
    })


# --------------------------------------------------------------------------- WAV synthesis

RATE = 22050


def save_wav(name, samples):
    path = os.path.join(ROOT, "sounds", name)
    peak = max(1e-6, max(abs(s) for s in samples))
    scale = 0.85 / peak
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(b"".join(struct.pack("<h", int(max(-1, min(1, s * scale)) * 32767)) for s in samples))
    print("wrote", path, f"{len(samples) / RATE:.2f}s")


def env(t, length, attack=0.005):
    """Short attack then exponential-ish decay to zero at `length`."""
    if t < attack:
        return t / attack
    return max(0.0, 1.0 - (t - attack) / (length - attack)) ** 2


def sweep(f0, f1, length, wave_fn=math.sin, vibrato=0.0):
    out, phase = [], 0.0
    for i in range(int(RATE * length)):
        t = i / RATE
        f = f0 + (f1 - f0) * (t / length)
        f *= 1.0 + vibrato * math.sin(2 * math.pi * 18 * t)
        phase += 2 * math.pi * f / RATE
        out.append(wave_fn(phase) * env(t, length))
    return out


def square(p):
    return 1.0 if math.sin(p) >= 0 else -1.0


def notes(freqs, note_len, overlap=1.0):
    total = int(RATE * (note_len * len(freqs) + note_len * overlap))
    out = [0.0] * total
    for k, f in enumerate(freqs):
        start = int(RATE * note_len * k)
        for i in range(int(RATE * note_len * (1 + overlap))):
            t = i / RATE
            s = math.sin(2 * math.pi * f * t) + 0.3 * math.sin(4 * math.pi * f * t)
            out[start + i] += s * env(t, note_len * (1 + overlap))
    return out


def noise_burst(length, lowpass=0.1, seed=1):
    rnd = random.Random(seed)
    out, y = [], 0.0
    for i in range(int(RATE * length)):
        y += lowpass * (rnd.uniform(-1, 1) - y)
        out.append(y * env(i / RATE, length, 0.002))
    return out


def wind_loop(length=6.0, seed=7):
    """Filtered noise with slow swells; cross-faded so it loops seamlessly."""
    rnd = random.Random(seed)
    n = int(RATE * length)
    fade = int(RATE * 0.5)
    raw, y = [], 0.0
    for i in range(n + fade):
        y += 0.02 * (rnd.uniform(-1, 1) - y)
        t = i / RATE
        swell = 0.6 + 0.4 * math.sin(2 * math.pi * t / length * 2) * math.sin(2 * math.pi * t / length * 3 + 1)
        raw.append(y * swell)
    out = raw[:n]
    for i in range(fade):  # blend the tail into the head
        a = i / fade
        out[i] = raw[i] * a + raw[n + i] * (1 - a)
    return out


def main():
    os.makedirs(os.path.join(ROOT, "models"), exist_ok=True)
    os.makedirs(os.path.join(ROOT, "sounds"), exist_ok=True)
    make_player()
    make_crystal()
    make_portal()
    make_heart()
    make_lighthouse()
    make_orb()
    make_beam()
    make_cozy_decor()

    save_wav("jump.wav", sweep(320, 720, 0.16, square))
    save_wav("land.wav", noise_burst(0.12, 0.08, seed=2))
    save_wav("collect.wav", notes([988, 1319, 1976], 0.06, overlap=2.0))
    save_wav("bounce.wav", sweep(180, 900, 0.35, math.sin, vibrato=0.08))
    save_wav("fall.wav", sweep(700, 120, 0.6, math.sin))
    save_wav("portal.wav", notes([523, 659, 784, 1047, 1319], 0.08, overlap=3.0))
    save_wav("win.wav", notes([523, 659, 784, 1047, 784, 1047, 1319, 1568], 0.11, overlap=2.0))
    save_wav("wind_loop.wav", wind_loop())
    # Added after playtest round 1
    save_wav("extra_life.wav", notes([659, 880, 1319, 1760], 0.07, overlap=2.5))
    save_wav("crumble.wav", noise_burst(0.45, 0.05, seed=5))
    save_wav("game_over.wav", notes([523, 466, 392, 311, 262], 0.16, overlap=1.5))


if __name__ == "__main__":
    main()
