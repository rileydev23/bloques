"""Lienzo ligero para formas.py (sin Blender): recoge conectores, colisión e impresos, y una nube de puntos de la silueta."""
import math, numpy as np
import formas
L = np.linalg.norm
TIPO = {k: i for i, k in enumerate('STUD ANTI PIN HOLE AXLE AXHOLE BAR BARHOLE TUBE TUBEHOLE SCREW SCREWHOLE HINGE HINGEHOLE PERNO HUECO VIDRIO RANURA'.split())}
LETRAS = {  # trazos en caja 0..1 x 0..1
 'L': [[(0, 1), (0, 0), (.8, 0)]], 'E': [[(.8, 1), (0, 1), (0, 0), (.8, 0)], [(0, .5), (.65, .5)]], 'G': [[(.85, .82), (.65, 1), (.2, 1), (0, .8), (0, .2), (.2, 0), (.65, 0), (.85, .2), (.85, .48), (.5, .48)]],
 'O': [[(.2, 0), (0, .2), (0, .8), (.2, 1), (.65, 1), (.85, .8), (.85, .2), (.65, 0), (.2, 0)]], 'A': [[(0, 0), (.42, 1), (.85, 0)], [(.17, .38), (.68, .38)]], 'M': [[(0, 0), (0, 1), (.45, .4), (.9, 1), (.9, 0)]],
 'F': [[(.8, 1), (0, 1), (0, 0)], [(0, .5), (.65, .5)]], 'N': [[(0, 0), (0, 1), (.8, 0), (.8, 1)]],
 '0': [[(0, 0), (0, 1), (.6, 1), (.6, 0), (0, 0)]], '1': [[(.1, .8), (.35, 1), (.35, 0)]], '2': [[(0, 1), (.6, 1), (.6, .5), (0, .5), (0, 0), (.6, 0)]], '4': [[(0, 1), (0, .45), (.6, .45)], [(.6, 1), (.6, 0)]],
 '5': [[(.6, 1), (0, 1), (0, .5), (.6, .5), (.6, 0), (0, 0)]], '6': [[(.6, 1), (0, 1), (0, 0), (.6, 0), (.6, .5), (0, .5)]], '7': [[(0, 1), (.6, 1), (.2, 0)]], '8': [[(0, 0), (0, 1), (.6, 1), (.6, 0), (0, 0)], [(0, .5), (.6, .5)]], '9': [[(.6, .5), (0, .5), (0, 1), (.6, 1), (.6, 0), (0, 0)]]}

class Trazos:
    def __init__(s): s.con = []; s.cajas = []; s.tr = []; s.nube = []; s.bb = ([1e9] * 3, [-1e9] * 3)
    def pon(s, g, mat=0):
        if not g: return
        for p in g: s.nube.append(p); [s.bb[0].__setitem__(i, min(s.bb[0][i], p[i])) or s.bb[1].__setitem__(i, max(s.bb[1][i], p[i])) for i in range(3)]
    def _p(s, eje, u, v, a): return {'x': (a, v, u), 'y': (u, a, v), 'z': (u, v, a)}[eje]
    def loft(s, an, bis=0):
        o = []
        for a, b in zip(an, an[1:]):
            n = len(a)
            for i in range(n):
                p, q, r, t = (np.array(x, float) for x in (a[i], a[(i + 1) % n], b[i], b[(i + 1) % n])); k = 1 + int(L(q - p) / 6); h = 1 + int(L(r - p) / 6)
                for x in range(k):
                    for y in range(h + 1): o.append(tuple((p + (q - p) * x / k) * (1 - y / h) + (r + (t - r) * x / k) * y / h))
        return o
    def caja(s, x0, x1, y0, y1, z0, z1, bis=0): return [(x0 + (x1 - x0) * i / 6, y0 + (y1 - y0) * j / 4, z0 + (z1 - z0) * k / 6) for i in range(7) for j in range(5) for k in range(7) if i in (0, 6) or j in (0, 4) or k in (0, 6)]
    def prisma(s, pl, eje, a, b, bis=0): return s.loft([[s._p(eje, u, v, h) for u, v in pl] for h in (a, b)])
    def torno(s, eje, c, perfil, n=24):
        i = {'x': (2, 1), 'y': (0, 2), 'z': (0, 1)}[eje]; return [s._p(eje, c[i[0]] + r * math.cos(2 * math.pi * k / 16), c[i[1]] + r * math.sin(2 * math.pi * k / 16), h) for r, h in perfil for k in range(16)]
    def cil(s, eje, c, r, a, b, n=24, bis=0): return s.torno(eje, c, [(r, a + (b - a) * k / 5) for k in range(6)] + [(r / 2, a), (r / 2, b)])
    def tubo(s, eje, c, r, ri, a, b, n=20): return s.torno(eje, c, [(r, a), (r, (a + b) / 2), (r, b), (ri, a), (ri, b)])
    def esfera(s, c, r, n=24): return [(c[0] + r * math.sin(t) * math.cos(u), c[1] + r * math.cos(t), c[2] + r * math.sin(t) * math.sin(u)) for t in np.linspace(0, math.pi, 9) for u in np.linspace(0, 6.28, 14)]
    def casco(s, pts, bis=0): return list(pts)
    def restar(s, a, cs): return a
    def encoger(s, pl, d):
        n = len(pl); A = sum(pl[i][0] * pl[(i + 1) % n][1] - pl[(i + 1) % n][0] * pl[i][1] for i in range(n)); sg = 1 if A > 0 else -1; out = []
        for i in range(n):
            a, b, c = np.array(pl[i - 1]), np.array(pl[i]), np.array(pl[(i + 1) % n]); e, f = (b - a), (c - b)
            if L(e) < 1e-6 or L(f) < 1e-6: continue
            e = e / L(e); f = f / L(f); n1 = np.array((-e[1], e[0])) * sg; n2 = np.array((-f[1], f[0])) * sg; m = n1 + n2; k = m @ n1
            out.append(tuple(b + m * (d / max(k, .3))))
        return out
    def _c(s, t, c, a, l): s.con.append((TIPO[t], *c, *a, l))
    def anti(s, x, y, z, eje=(0, -1, 0)): s._c('ANTI', (x, y, z), eje, 4)
    def antis(s, X, Z, y, cx=0, cz=0):
        for x in formas.celdas(X):
            for z in formas.celdas(Z): s.anti(cx + x, y, cz + z)
    def lin(s, t, c, a, l):
        s._c(t, c, a, l)
        if t == 'HOLE' and l >= 8:
            for g in (-1, 1): s._c('ANTI', tuple(c[i] + a[i] * g * l / 2 for i in range(3)), tuple(a[i] * g for i in range(3)), 4)
    def col(s, x0, x1, y0, y1, z0, z1): s.cajas.append((x0, y0, z0, x1, y1, z1))
    def stud(s, x, y, z, eje=(0, 1, 0), hueco=False):
        c = (x, y, z); k = [i for i in range(3) if eje[i]][0]; b = c[k]; s.pon(s.torno('xyz'[k], c, [(6, b), (6, b + eje[k] * 4), (3, b + eje[k] * 4)])); s._c('STUD', c, eje, 4)
        if hueco: s._c('BARHOLE', c, eje, 8)
    def trazo(s, pts, w, plano, a, mat=1):
        for p, q in zip(pts, pts[1:]):
            p, q = np.array(p, float), np.array(q, float); d = q - p; d = d / L(d) * w / 2; n = np.array((-d[1], d[0])); p, q = p - d, q + d; f = {'y': lambda v: (v[0], a, v[1]), 'z': lambda v: (v[0], v[1], a), '-z': lambda v: (-v[0], v[1], a)}[plano]
            c = np.array([f(v) for v in (p + n, p - n, q - n, q + n)]); o = {'y': (0, 1, 0), 'z': (0, 0, 1), '-z': (0, 0, -1)}[plano]
            if np.cross(c[1] - c[0], c[2] - c[0]) @ np.array(o) < 0: c = c[::-1]
            s.tr += [(c[[0, 1, 2]], mat), (c[[0, 2, 3]], mat)]
    def texto(s, t, x, y, z, alto, w, plano, giro=0, aire=1.15):
        an = alto * .62; tot = (len(t) - 1) * an * aire + an * .85; cx, cy = (x, z) if plano == 'y' else (x, y); a = y if plano == 'y' else z
        r = math.radians(giro)
        for i, ch in enumerate(t):
            for tr in LETRAS.get(ch, []):
                q2 = []
                for u, v in tr:
                    lx = -tot / 2 + i * an * aire + u * an; ly = (v - .5) * alto
                    if plano == 'y': ly = -ly
                    q2.append((cx + lx * math.cos(r) - ly * math.sin(r), cy + lx * math.sin(r) + ly * math.cos(r)))
                s.trazo(q2, w, plano, a)
