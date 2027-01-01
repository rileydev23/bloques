"""Hornea las mallas 1:1 desde una copia de la biblioteca LDraw:  python biblioteca/hornear_ldraw.py <carpeta ldraw> [forma...]
La geometría sale de LDraw (tabla ldraw.tsv: forma, pieza, orientación); los conectores, la colisión y los impresos, de formas.py.
Comprueba que los studs y agujeros de LDraw coincidan con los conectores y avisa de las diferencias."""
import sys, os, re, struct, itertools, hashlib, inspect, numpy as np
sys.dont_write_bytecode = True; sys.stdout.reconfigure(encoding='utf8'); AQUI = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, AQUI)
import formas, auto; from ldraw import LDraw
from trazos import Trazos, TIPO
from scipy.spatial import cKDTree
ROT = []
for p in itertools.permutations(range(3)):
    for s in itertools.product((1, -1), repeat=3):
        M = np.zeros((3, 3)); M[range(3), p] = s
        if np.linalg.det(M) > 0: ROT.append(M)
rng = np.random.default_rng(1); YZ = np.diag([1., -1, -1])
def muestra(T, n):
    a = np.linalg.norm(np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]), axis=1); i = rng.choice(len(T), n, p=a / a.sum()); u, v = rng.random((2, n)); k = u + v > 1; u[k] = 1 - u[k]; v[k] = 1 - v[k]; t = T[i]; return t[:, 0] + (t[:, 1] - t[:, 0]) * u[:, None] + (t[:, 2] - t[:, 0]) * v[:, None]
def suaviza(T, mats, cos=.80):
    """Normales por esquina: media ponderada por área de las caras vecinas a menos de ~37°. Suelda vértices."""
    n = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]); ar = np.linalg.norm(n, axis=1); ok = ar > 1e-4; T, n, ar, mats = T[ok], n[ok], ar[ok], mats[ok]; u = n / ar[:, None]
    K = np.round(T.reshape(-1, 3) * 20).astype(np.int64); _, iv = np.unique(K, axis=0, return_inverse=True); iv = iv.ravel(); o = np.argsort(iv, kind='stable'); ini = np.r_[0, np.flatnonzero(np.diff(iv[o])) + 1, len(o)]; N = np.zeros((len(iv), 3)); f = np.arange(len(iv)) // 3
    for a, b in zip(ini[:-1], ini[1:]):
        c = o[a:b]; F = f[c]; U = u[F]; m = (U @ U.T) > cos; N[c] = m @ (U * ar[F][:, None])
    N /= np.maximum(np.linalg.norm(N, axis=1), 1e-9)[:, None]; V = np.c_[T.reshape(-1, 3), N, np.repeat(mats, 3)]; q = np.round(V * [500, 500, 500, 100, 100, 100, 1]).astype(np.int64); _, i, j = np.unique(q, axis=0, return_index=True, return_inverse=True); return V[i], j.ravel()
def dentro(P, T):
    r = np.array([.5773, .2113, .7887]); r /= np.linalg.norm(r); a, e1, e2 = T[:, 0], T[:, 1] - T[:, 0], T[:, 2] - T[:, 0]; h = np.cross(r, e2); d = (e1 * h).sum(1); k = np.abs(d) > 1e-9; a, e1, e2, h, d = a[k], e1[k], e2[k], h[k], d[k]; out = []
    for p in P: s = p - a; u = (s * h).sum(1) / d; q = np.cross(s, e1); v = (q @ r) / d; t = (e2 * q).sum(1) / d; out.append(((u >= 0) & (v >= 0) & (u + v <= 1) & (t > 0)).sum() % 2)
    return np.array(out, bool)
def impreso(nombre, r):
    """Triángulos y materiales de un impreso de formas.py; con r se enrolla (plano z) alrededor de un cilindro de ese radio."""
    p = Trazos(); formas.IMPRESOS[nombre](p); T = np.array([t for t, _ in p.tr], float); m = np.array([x for _, x in p.tr], float)
    while r:  # trozos pequeños para que sigan la curva
        d = np.ptp(T[..., 0], axis=1) > 3
        if not d.any(): x = T[..., 0] / r; q = r + T[..., 2]; T = np.stack([q * np.sin(x), T[..., 1], q * np.cos(x)], -1); break
        t = T[d]; a, b, c = (t[:, i] for i in range(3)); ab, bc, ca = (a + b) / 2, (b + c) / 2, (c + a) / 2; n = np.concatenate([np.stack(x, 1) for x in ((a, ab, ca), (ab, b, bc), (ca, bc, c), (ab, bc, ca))]); T = np.concatenate([T[~d], n]); m = np.r_[m[~d], np.tile(m[d], 4)]
    return T, m
def hornea_auto(L, out, fk, dat, giro, nombre, extra=''):
    tr, col, ar, pr = L.malla(dat + '.dat'); G = (ROT[int(giro)] if giro else np.eye(3)) @ YZ.T; T = tr @ G.T; mn, mx = T.reshape(-1, 3).min(0), T.reshape(-1, 3).max(0); of = -np.array([(mn[0] + mx[0]) / 2, mn[1], (mn[2] + mx[2]) / 2]); ex = dict(x.split('=', 1) for x in extra.split()); sis = 'sistema' in ex
    if sis: of[[0, 2]] = np.round(of[[0, 2]] / 10) * 10  # las piezas recortadas no llegan a la rejilla: el centro es el de la rejilla
    T = T + of; E = ar @ G.T + of; F = np.eye(4); F[:3, :3] = G; F[:3, 3] = of; pr = [(n, F @ m) for n, m in pr]; con, ma = auto.conectores(T, pr); st = auto.studs(pr); K = []
    an = auto.antis(T, st) if sis else []; con = [c for c in con if not (c[0] in ('PIN', 'BAR') and c[3] < 7) and not (sis and c[0] == 'HOLE') and not (sis and c[0] in ('PIN', 'BAR', 'BARHOLE') and any(np.linalg.norm(np.cross(c[1] - p, d)) < 1 for p, d, h in st))]
    for x in ex.get('sin', '').split(','): con = [c for c in con if c[0] != x]
    for x in ex.get('mas', '').split(';'):  # conectores añadidos a mano: TIPO,x,y,z,ax,ay,az,largo
        if x: t, *v = x.split(','); v = [float(q) for q in v]; con.append((t, np.array(v[:3]), np.array(v[3:6]), v[6]))
    for t, p, a, l in con:
        K.append((TIPO[t], *p, *a, l))
        if t == 'HOLE' and l >= 8: K += [(TIPO['ANTI'], *(p + a * g * l / 2), *(a * g), 4) for g in (-1, 1)]
    for p, d, h in st:
        K.append((TIPO['STUD'], *p, *d, 4))
        if h: K.append((TIPO['BARHOLE'], *p, *d, 8))
    if 'antis' in ex: an = [(np.array([float(q) for q in c.split(',')]), 4) for c in ex['antis'].split(';') if c]
    K += [(TIPO['ANTI'], *p, 0, -1, 0, 4) for p, h in an]
    if 'cajas' in ex: B = [tuple(float(q) for q in c.split(',')) for c in ex['cajas'].split(';')]
    else:
        cuerpo = T; B = auto.cajas(cuerpo, con, ma, st)
        B = [(*np.array(b[:3]) + 0, *np.array(b[3:])) for b in B] + [(p[0] - 8, p[1], p[2] - 8, p[0] + 8, p[1] + h, p[2] + 8) for p, h in an]
        for p, d, h in st: B = [b for b in B if not all(b[i] > p[i] + min(0, d[i] * 4) - (6.5 if abs(d[i]) < .1 else .3) and b[i + 3] < p[i] + max(0, d[i] * 4) + (6.5 if abs(d[i]) < .1 else .3) for i in range(3))]
    if 'radio' in ex: cy = T[..., 1].max() / 2; r = float(ex['radio']); B = [b for b in B if np.hypot((b[0] + b[3]) / 2, (b[1] + b[4]) / 2 - cy) < r]
    if sis:
        for X in (T, E):
            for i in (0, 2): v = X[..., i]; q = np.abs(v).max(); v[v > q - .01] -= .25; v[v < .01 - q] += .25
    mats = np.zeros(len(T)); 
    for cc, m in ((0, 1), (256, 1), (72, 2), (8, 2), (15, 3), (4, 0)): mats[col == cc] = m
    if 'imp' in ex: t, m = impreso(ex['imp'], float(ex.get('curva', 0))); T = np.concatenate([T, t]); mats = np.r_[mats, m]
    V, I = suaviza(T, mats); E = E.reshape(-1, 6); E = np.unique(np.round(E[np.linalg.norm(E[:, :3] - E[:, 3:], axis=1) > .05], 3), axis=0)
    with open(out + fk.replace(' ', '_') + '.pza', 'wb') as g:
        g.write(struct.pack('<4s5I', b'PZA2', len(V), len(I), len(K), len(B), len(E))); g.write(V.astype('<f4').tobytes()); g.write(I.astype('<u4').tobytes())
        for k in K: g.write(struct.pack('<8f', *k))
        for k in B: g.write(struct.pack('<6f', *k))
        g.write(E.astype('<f4').tobytes())
    import collections; print(f"auto {fk} [{dat}] {len(T)} tri, {len(B)} cajas, medidas {np.round(T.reshape(-1, 3).max(0) - T.reshape(-1, 3).min(0), 1)}:", dict(collections.Counter(list(TIPO)[k[0]] for k in K)), flush=True)
def main():
    L = LDraw(sys.argv[1]); solo = set(sys.argv[2:]); out = AQUI + '/mallas/'; tab = {}
    for l in open(AQUI + '/ldraw.tsv', encoding='utf8'):
        if l[0] != '#' and l.strip(): c = l.rstrip('\n').split('\t'); tab[c[0]] = c[1:]
    claves = sorted({l.split('\t')[1] for l in open(AQUI + '/elementos.tsv', encoding='utf8') if l[0] != '#'}); av = 0; filas = []
    AU = {c[0]: c[1:] for c in (l.rstrip('\n').split('\t') for l in open(AQUI + '/auto.tsv', encoding='utf8')) if c[0] and c[0][0] != '#'}
    for fk in claves:
        if fk in AU:  # conectores y colisión sacados de la geometría (auto.py)
            filas.append((fk, AU[fk][2], 'ldraw:' + AU[fk][0]))
            if not solo or fk in solo: hornea_auto(L, out, fk, *AU[fk])
            continue
        n, *a = fk.split(); f, nombre = formas.FORMAS[n]; a = [int(x) if x.isdigit() else x for x in a]; dat, *orient = tab[fk]; filas.append((fk, nombre.format(*(sorted(a[:2]) + a[2:] if n in ('placa', 'ladrillo', 'baldosa') else a)), 'ldraw:' + dat))
        if solo and fk not in solo: continue
        if dat == 'blender': continue
        p = Trazos(); f(p, *a); tr, col, ar, pr = L.malla(dat + '.dat'); msg = []
        # orientación: la fija ldraw.tsv o la que mejor casa con la silueta aproximada de la forma
        bruto = np.array(p.nube); lo, hi = np.array(p.bb[0]), np.array(p.bb[1]); B = muestra(tr, 3000) @ YZ; e0, e1 = (tr.reshape(-1, 3) @ YZ).min(0), (tr.reshape(-1, 3) @ YZ).max(0); st = [m @ [0, 0, 0, 1] for x, m in pr if re.match(r'stud(?!3|4|12|16|.*s2$)', x)]; St = np.array(st)[:, :3] @ YZ if st else np.zeros((0, 3)); mio = np.array([c[1:4] for c in p.con if c[0] == 0]).reshape(-1, 3); ka = cKDTree(bruto); mejor = None
        sist = any(k[0] == 1 and k[5] < -.9 for k in p.con)
        AG = [('HOLE' if re.match(r'(conn?hol|beamhol|peghole)', x) else 'AXHOLE', x, m) for x, m in pr if re.match(r'(conn?hol|beamhol|peghole)', x) or (re.match(r'(axlehol|axl\dhol)', x) and not re.match('eje|pin|cubo|cono', n))]
        def sinpar(M, of):
            o = []
            for t, x, m in AG:
                q = m[:3, 3] @ M.T + of; ax = m[:3, 1] @ M.T; ax = ax / max(np.linalg.norm(ax), 1e-9)
                if not any(k[0] == TIPO[t] and abs(np.array(k[4:7]) @ ax) > .97 and np.linalg.norm((w := q - np.array(k[1:4])) - np.array(k[4:7]) * (w @ np.array(k[4:7]))) < .7 for k in p.con): o.append(f'{t} {x} {np.round(q, 1)} eje {np.round(ax, 1)}')
            return o
        for r, M in enumerate(ROT):
            if orient and orient[0] not in ('', str(r)): continue
            if not (orient and orient[0]) and sist and M[1, 1] < .9: continue  # las piezas de sistema ya vienen derechas en LDraw
            q0, q1 = e0 @ M.T, e1 @ M.T; q0, q1 = np.minimum(q0, q1), np.maximum(q0, q1); Q = B @ M.T
            if not (orient and orient[0]) and np.abs((q1 - q0) - (hi - lo)).max() > 18: continue
            base = [(lo + hi) / 2 - (q0 + q1) / 2, lo - q0, hi - q1]
            if len(St) and len(mio): base = [mio[i] - St[0] @ M.T for i in range(min(len(mio), 40))]
            for of in {tuple(np.round(x, 2)) for x in base}:
                R = Q + of; c = (ka.query(R[::6])[0].mean() + cKDTree(R).query(bruto[::3])[0].mean()) / 2
                if len(St) and len(mio): c += 2 * np.minimum(cKDTree(mio).query(St @ M.T + of)[0], 6).mean()
                if AG: c += 3 * len(sinpar(M @ YZ.T, of)) / len(AG)
                if mejor is None or c < mejor[0] - 1e-3: mejor = (c, r, np.array(of))
        if mejor is None: print('SIN ORIENTACION', fk, dat, 'mide', e1 - e0, 'esperado', hi - lo); av += 1; continue
        c, r, of = mejor; M = ROT[r] @ YZ.T; 
        if len(orient) > 1 and orient[1]: of = np.array([float(x) for x in orient[1].split(',')])
        T = tr @ M.T + of; E = ar @ M.T + of; mn, mx = T.reshape(-1, 3).min(0), T.reshape(-1, 3).max(0)
        # holgura real entre piezas (0,1 mm por lado): sólo cuerpos de rejilla
        if any(k[0] == 1 for k in p.con) and re.match(r'placa|ladrillo|baldosa|rampa|curva|panel |panel_bajo|saltador|rejilla|lingote|esc_|bloque|arco', n):
            for X in (T, E):
                for i in (0, 2):
                    v = X[..., i]; g = v[np.abs(np.abs(v) - np.round(np.abs(v) / 10) * 10) < .01]
                    for q in (mn[i], mx[i]):
                        if abs(q / 10 - round(q / 10)) < .002: v[np.abs(v - q) < .01] = q + (.25 if q == mn[i] else -.25)
        # studs y agujeros de LDraw contra los conectores
        Sq = St @ ROT[r].T + of
        if len(Sq) or len(mio):
            k1 = cKDTree(mio) if len(mio) else None; d = k1.query(Sq)[0] if len(mio) and len(Sq) else np.array([9.] * len(Sq)); fal = [(nm, *np.round(x, 1).tolist()) for nm, x, z in zip([x for x, m in pr if re.match(r'stud(?!3|4|12|16|.*s2$)', x)], Sq, d) if z > 1]; d2 = cKDTree(Sq).query(mio)[0] if len(Sq) and len(mio) else np.array([9.] * len(mio)); sob = [tuple(np.round(x, 1)) for x, z in zip(mio, d2) if z > 1]
            if fal: msg.append(f'studs LDraw sin conector {fal[:4]}')
            if sob: msg.append(f'conectores stud sin geometría {sob[:4]}')
        msg += sinpar(M, of)
        pts = [];
        for b in p.cajas:
            b0, b1 = np.array(b[:3]) + 1.6, np.array(b[3:]) - 1.6
            for i in itertools.product((0, .5, 1), repeat=3): pts.append(b0 + (b1 - b0) * i)
        if pts:
            pts = np.array(pts); d = cKDTree(muestra(T, 5000)).query(pts)[0]; lej = pts[d > 3.5]; lej = lej[~dentro(lej, T)] if len(lej) else lej; lej = [x for x in lej if (x < mn - 1).any() or (x > mx + 1).any()]
            if len(lej): msg.append(f'colisión fuera de la pieza {np.round(lej[0], 1)} (+{len(lej)})')
        mats = np.zeros(len(T)); 
        for cc, m in ((0, 1), (256, 1), (72, 2), (8, 2), (15, 3), (4, 0)): mats[col == cc] = m
        if p.tr: T = np.concatenate([T, np.array([t for t, _ in p.tr])]); mats = np.r_[mats, [m for _, m in p.tr]]
        V, I = suaviza(T, mats); E = E.reshape(-1, 6); E = E[np.linalg.norm(E[:, :3] - E[:, 3:], axis=1) > .05]; E = np.unique(np.round(np.where((E[:, :3] > E[:, 3:]).any(1)[:, None] & False, E, E), 3), axis=0)
        # agarres que da la propia geometría: perno macizo (stud3) en stud hueco (stud2) y tubo (stud4) sobre un stud
        ya = [np.array(k[1:4]) for k in p.con if k[0] == TIPO['ANTI']]; huecos = []
        for x, m in pr:
            if x.startswith('stud2'):
                w = m[:3, 3] @ M.T + of
                for k in list(p.con):
                    if k[0] == TIPO['STUD'] and np.linalg.norm(w - np.array(k[1:4])) < 4.1 and not any(np.linalg.norm(w - h) < 1 for h in huecos): huecos.append(w); p.con.append((TIPO['HUECO'], *k[1:7], 4))
            elif re.match('stud[34]', x):
                w = (m @ [0, -4, 0, 1])[:3] @ M.T + of; d = -m[:3, 1] @ M.T; d = d / np.linalg.norm(d)
                if any(np.linalg.norm(w - v) < 2 for v in ya): continue
                if not any(k[0] == TIPO['ANTI'] and np.array(k[4:7]) @ d > .97 and abs((np.array(k[1:4]) - w) @ d) < 1 for k in p.con): msg.append(f'perno o tubo que no llega a la base {np.round(w, 1)}'); continue
                ya.append(w); p.con.append((TIPO['PERNO' if x[4] == '3' else 'ANTI'], *w, *d, 4))
        with open(out + fk.replace(' ', '_') + '.pza', 'wb') as g:
            g.write(struct.pack('<4s5I', b'PZA2', len(V), len(I), len(p.con), len(p.cajas), len(E))); g.write(V.astype('<f4').tobytes()); g.write(I.astype('<u4').tobytes())
            for k in p.con: g.write(struct.pack('<8f', *k))
            for k in p.cajas: g.write(struct.pack('<6f', *k))
            g.write(E.astype('<f4').tobytes())
        if c > 3.3: msg.append(f'parecido {c:.2f}')
        dm = np.abs(np.r_[mn - lo, mx - hi]).max()
        if dm > 3: msg.append(f'medidas LDraw {np.round(mn,1)}..{np.round(mx,1)} / forma {np.round(lo,1)}..{np.round(hi,1)}')
        if msg: av += 1; print(f'{fk} [{dat} r{r}]: ' + ' | '.join(msg[:6]))
    open(out + 'indice.tsv', 'w', encoding='utf8', newline='\n').write('# forma\tnombre\torigen\n' + ''.join('\t'.join(x) + '\n' for x in filas)); print(len(filas), 'formas,', av, 'con avisos')
main()
