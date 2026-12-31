"""Conectores y colisión sacados de la propia geometría de LDraw, para las piezas Technic (sin función en formas.py).
Desde cada eje candidato (cilindros, círculos y pernos de la pieza) se lanzan rayos radiales, a pasos de 1 LDU:
  agujero redondo r=6 -> HOLE | agujero en cruz -> AXHOLE | agujero r=4 -> BARHOLE | cilindro r=6 -> PIN | cruz maciza -> AXLE | cilindro r=4 -> BAR
La colisión son cajas que llenan el cuerpo macizo (agujeros incluidos, como en formas.py) sin los machos."""
import re, numpy as np
DBG = 0; NA = 24; ANG = np.arange(NA) * 2 * np.pi / NA + .06
def _rayos(T, O, D):
    """Distancias ordenadas a todas las caras: lista por rayo. T Nx3x3, O y D Mx3"""
    a, e1, e2 = T[:, 0], T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]; out = []
    for o, d in zip(O, D):
        h = np.cross(d, e2); k = (e1 * h).sum(1); ok = np.abs(k) > 1e-7; k = np.where(ok, k, 1); s = o - a; u = (s * h).sum(1) / k; q = np.cross(s, e1); v = (q @ d) / k; t = (e2 * q).sum(1) / k
        m = ok & (u >= -1e-5) & (v >= -1e-5) & (u + v <= 1 + 1e-5) & (t > 1e-3); i = np.argsort(t[m]); out.append((t[m][i], k[m][i] > 0))  # k>0: la cara mira hacia el origen, o sea que se venía por el aire
    return out
def _base(a):
    u = np.cross(a, [0, 0, 1.] if abs(a[2]) < .9 else [1., 0, 0]); u /= np.linalg.norm(u); return u, np.cross(a, u)
def ejes(pr):
    """Rectas candidatas: ejes de las primitivas circulares de radio 3 a 9 y de los ejes en cruz."""
    o = []
    for n, m in pr:
        if not re.match(r'(\d+-\d+(cyl|edge|ring|disc|ndis|con)|stud|axle|axl|conn|confric|peghole|beamhole|bush)', n): continue
        L = np.linalg.norm(m[:3, :3], axis=0); a = m[:3, 1]
        if L[1] < 1e-6: a = np.cross(m[:3, 0], m[:3, 2]); L[1] = np.linalg.norm(a)
        if L[1] < 1e-6: continue
        if re.match(r'\d', n) and (abs(L[0] - L[2]) > .3 or not 1 <= L[0] <= 9.6): continue
        a = a / np.linalg.norm(a); i = np.argmax(np.abs(a) > 1e-3 + 0 * a); a = a * (1 if a[np.argmax(np.abs(a).round(3))] > 0 else -1); p = m[:3, 3]; p = p - a * (p @ a)
        if not any(abs(a @ b) > .9995 and np.linalg.norm(p - q) < .35 for b, q in o): o.append((a, p))
    return o
def conectores(T, pr):
    con = []; machos = []; V = T.reshape(-1, 3)
    for a, p in ejes(pr):
        s = V @ a; r = np.linalg.norm(V - p - np.outer(s, a), axis=1); s = s[r < 10.5]
        if not len(s): continue
        lo, hi = s.min(), s.max(); u, v = _base(a); U, Q = (T - p) @ u, (T - p) @ v; W = T[(U.min(1) < 12) & (U.max(1) > -12) & (Q.min(1) < 12) & (Q.max(1) > -12)]; A0, A1 = (W @ a).min(1), (W @ a).max(1)
        # el ángulo se alinea con la cruz probando 3 giros; H = primer choque, F = salida del macizo que contiene al eje
        S = np.arange(lo + .5, hi, 1.); D0 = np.cos(ANG)[:, None] * u + np.sin(ANG)[:, None] * v; tipo = []
        for x in S:
            R = _rayos(W[(A0 <= x) & (A1 >= x)], np.repeat([p + a * x], NA, 0), D0); H = np.array([t[0] if len(t) else 99 for t, _ in R]); par = np.array([len(t) > 0 and not g[0] for t, g in R])
            near = [t[t < 9.8] for t, _ in R]; X = np.array([t[-1] if len(t) else 0 for t in near]); t = '.'
            def cruz(q): g = q.reshape(4, -1); m = np.median(g, 0); return (np.abs(g - m) < .8).mean() > .74 and 5.2 < m.max() < 6.7 and 2.4 < m.min() < 4.3
            if par.mean() < .35:  # el eje está al aire
                if cruz(H): t = 'X'
                elif np.mean(np.abs(H - 6) < .55) > .7: t = 'H'
                elif np.mean(np.abs(H - 4) < .45) > .7: t = 'B'
            if t in '.B' and np.mean(np.array([len(q[q > 7.2]) for q in near]) > 0) < .15:
                if np.mean(np.abs(X - 6) < .5) > .6: t = 'P'
                elif par.mean() > .6 and cruz(X): t = 'E'
                elif np.mean(np.abs(X - 4) < .4) > .7: t = 'V'
            if t == '.' and H.min() > 2: t = ',' if H.min() < 5.3 else ';'  # ventana lateral: el agujero sigue
            tipo.append(t)
        tipo = ''.join(tipo); DBG and print(np.round(a,2)+0, np.round(p,1)+0, tipo); tipo = re.sub(r'(?<=(\w))[.,;]{1,2}(?=\1)', lambda m: m[1] * len(m[0]), tipo)
        tipo = re.sub(r'(?<=X)[,;]{1,14}(?=X)', lambda m: 'X' * len(m[0]), tipo); tipo = re.sub(r'(?<=H);{1,14}(?=H)', lambda m: 'H' * len(m[0]), tipo)
        for m in re.finditer(r'(\w)\1*', tipo):
            k = m[1]; n = m.end() - m.start()
            if n < {'H': 5, 'X': 6, 'P': 7, 'E': 9, 'V': 9, 'B': 6}[k]: continue
            x0, x1 = S[m.start()] - .5, S[m.end() - 1] + .5
            if k in 'HXB':  # el reborde de la boca también es agujero; el fondo se redondea al módulo
                x0, x1 = _boca(x0, lo, -1), _boca(x1, hi, 1); l = x1 - x0; n10 = round(l / 10) * 10
                if .3 < n10 - l < 2.6: x0, x1 = (lo, lo + n10) if abs(x0 - lo) < .1 else (hi - n10, hi) if abs(x1 - hi) < .1 else ((x0 + x1 - n10) / 2, (x0 + x1 + n10) / 2)
            else:  # el tramo útil llega hasta el centro del collarín: múltiplos de 10 desde la punta libre
                n10 = max(10, round((x1 - x0 + 1) / 10) * 10); f0, f1 = x0 - lo < 1.6, hi - x1 < 1.6
                if k == 'E': lo -= .5; hi += .5
                if f0 and not f1: x0 = lo; x1 = lo + n10
                elif f1 and not f0: x1 = hi; x0 = hi - n10
                elif f0 and f1: x0, x1 = lo, hi
                if k == 'E': lo += .5; hi -= .5
            c = p + a * (x0 + x1) / 2; con.append(({'H': 'HOLE', 'X': 'AXHOLE', 'P': 'PIN', 'E': 'AXLE', 'V': 'BAR', 'B': 'BARHOLE'}[k], c, a, x1 - x0))
            if k in 'PEV': machos.append((c, a, (x1 - x0) / 2))
    con.sort(key=lambda c: -c[3]); u = []
    for c in con:  # ejes casi iguales (ranuras a 0,6 del centro): queda el más largo
        if not any(c[0] == d[0] and abs(c[2] @ d[2]) > .995 and np.linalg.norm(np.cross(c[1] - d[1], d[2])) < 1.5 and abs((c[1] - d[1]) @ d[2]) < (c[3] + d[3]) / 2 - 2 for d in u): u.append(c)
    return u, machos
def _boca(x, tope, s): return tope if 0 <= (tope - x) * s <= 2.6 else x
def cajas(T, con, machos, st=(), paso=2.5, techo=70):
    """Cajas que llenan el macizo con los agujeros tapados y sin los machos."""
    V = T.reshape(-1, 3); lo, hi = V.min(0), V.max(0); n = np.maximum(1, np.round((hi - lo) / paso).astype(int)); h = (hi - lo) / n; G = np.zeros(n)
    c = [lo[i] + h[i] * (np.arange(n[i]) + .5) for i in range(3)]
    for ax in range(3):
        i, j = [k for k in range(3) if k != ax]; d = np.zeros(3); d[ax] = 1; I, J = np.meshgrid(range(n[i]), range(n[j]), indexing='ij'); O = np.zeros((I.size, 3)); O[:, i] = c[i][I.ravel()] + .013; O[:, j] = c[j][J.ravel()] + .017; O[:, ax] = lo[ax] - 5
        tl, th = T.min(1), T.max(1)
        for o, a, b in zip(O, I.ravel(), J.ravel()):
            W = T[(tl[:, i] <= o[i]) & (th[:, i] >= o[i]) & (tl[:, j] <= o[j]) & (th[:, j] >= o[j])]
            if not len(W): continue
            t = _rayos(W, [o], [d])[0][0]; t = t[np.r_[True, np.diff(t) > .02]] if len(t) else t
            if len(t) % 2: continue
            z = c[ax] - lo[ax] + 5; g = np.zeros(n[ax])
            for q in range(0, len(t), 2): g[(z > t[q]) & (z < t[q + 1])] = 1
            if ax == 0: G[:, a, b] += g
            elif ax == 1: G[a, :, b] += g
            else: G[a, b, :] += g
    M = G >= 2; P = np.stack(np.meshgrid(*c, indexing='ij'), -1)
    for k, q, a, l in con:
        w = P - q; x = w @ a; r = np.linalg.norm(w - x[..., None] * a, axis=-1)
        if k in ('HOLE', 'AXHOLE', 'BARHOLE'): M |= (np.abs(x) < l / 2 - .3) & (r < (6.3 if k != 'BARHOLE' else 4.2))
        elif k in ('PIN', 'AXLE', 'BAR'): M &= ~((np.abs(x) < l / 2 + .4) & (r < 7))
    for q, d, hu in st:  # los studs no cuentan: entran en la pieza de encima
        w = P - q; x = w @ d; M &= ~((x > -.2) & (x < 5) & (np.linalg.norm(w - x[..., None] * d, axis=-1) < 7.5))
    out = []
    for k, q, a, l in con:  # alrededor de cada agujero, un bloque entero si ahí la pieza es casi maciza
        if k not in ('HOLE', 'AXHOLE') or np.abs(a).max() < .999: continue
        i = np.argmax(np.abs(a)); e = np.full(3, 7.2); e[i] = l / 2; I = tuple(slice(max(0, int(np.ceil((q[j] - e[j] - lo[j]) / h[j] - .5))), max(0, int(np.floor((q[j] + e[j] - lo[j]) / h[j] + .5)))) for j in range(3))
        if M[I].size and M[I].mean() > .72: out.append((*np.maximum(q - e, lo), *np.minimum(q + e, hi))); M[I] = False
    while M.any() and len(out) < techo:
        best = None
        for s in np.argwhere(M)[::max(1, int(M.sum() // 60))]:
            a, b = s.copy(), s + 1; vivo = True
            while vivo:
                vivo = False
                for k in range(3):
                    for lado in (0, 1):
                        a2, b2 = a.copy(), b.copy()
                        if lado: b2[k] += 1
                        else: a2[k] -= 1
                        if a2[k] < 0 or b2[k] > n[k]: continue
                        if M[tuple(slice(x, y) for x, y in zip(a2, b2))].all(): a, b = a2, b2; vivo = True
            v = np.prod(b - a)
            if best is None or v > best[0]: best = (v, a, b)
        v, a, b = best; M[tuple(slice(x, y) for x, y in zip(a, b))] = False
        if (v < 8 or min((b - a) * h) < 1.5) and len(out) > 1: continue
        out.append((*(lo + a * h), *(lo + b * h)))
    return out

def studs(pr):
    """[(posición, dirección, hueco)] de los studs macho, en ejes de la pieza"""
    o = []
    for n, m in pr:
        if not re.match(r'stud(?!3|4|12|16|.*s2$)', n): continue
        d = -m[:3, 1]; d = d / np.linalg.norm(d); p = m[:3, 3]
        if not any(np.linalg.norm(p - q) < 1 and d @ e > .9 for q, e, _ in o): o.append((p, d, n.startswith(('stud2', 'studp', 'stud10', 'stud15'))))
    return o
def antis(T, st):
    """Agarres de la base (y mínima): celdas de 20x20 donde cabe un stud hacia arriba y hay pared alrededor. Devuelve [(centro, altura del hueco)]"""
    V = T.reshape(-1, 3); lo, hi = V.min(0), V.max(0); X, Z = [max(1, round((hi[i] - lo[i]) / 20)) for i in (0, 2)]; o = []
    cx, cz = [round((lo[i] + hi[i]) / 20) * 10 for i in (0, 2)]; up = np.array([0, 1., 0])
    fx, fz = ((min(((p[i] - 10 - c0) % 20 for p, d, _ in st if abs(d[1]) > .9), default=None)) for i, c0 in ((0, 0), (2, 0)))
    gx = [cx - X * 10 + 10 + 20 * i for i in range(X)] if fx is None else [x for x in np.arange(np.floor(lo[0] / 20) * 20 - 20 + fx + 10, hi[0] + 1, 20) if x - 8 > lo[0] - 3 and x + 8 < hi[0] + 3]
    gz = [cz - Z * 10 + 10 + 20 * i for i in range(Z)] if fz is None else [z for z in np.arange(np.floor(lo[2] / 20) * 20 - 20 + fz + 10, hi[2] + 1, 20) if z - 8 > lo[2] - 3 and z + 8 < hi[2] + 3]
    A = np.arange(16) * np.pi / 8 + .1; D = np.c_[np.cos(A), 0 * A, np.sin(A)]
    for x in gx:
        for z in gz:
            o0 = np.array([x, lo[1] - 1, z]); alto = _rayos(T, [o0 + [a, 0, b] for a, b in ((.1, .1), (4, .2), (-4, .1), (.2, 4), (.1, -4))], [up] * 5); h = min(t[0] - 1 if len(t) else 99 for t, _ in alto)
            if DBG: print('  celda', x, z, 'alto', round(h, 1))
            if not 3.4 < h < 60: continue
            pie = min(t[0] - 1 if len(t) else 99 for t, _ in _rayos(T, [o0 + [8.4 * a + .03, 0, 8.4 * b + .02] for a in (-1, -.5, 0, .5, 1) for b in (-1, -.5, 0, .5, 1) if max(abs(a), abs(b)) == 1], [up] * 16)); y0 = lo[1] + 8 * max(0, round(pie / 8)) if pie < 40 else lo[1]; h -= y0 - lo[1]  # piezas con escalón: la celda empieza más arriba
            if h < 3.4: continue
            R = _rayos(T, [np.array([x + .01, y0 + 2, z + .013])] * 16, D); H = np.array([t[0] if len(t) else 99 for t, _ in R])
            if DBG: print('     radial', H.min().round(1), (H < 15).mean())
            if H.min() > 4.9 and (H < 15).mean() > .18: o.append((np.array([x, y0, z]), h))
    return o
