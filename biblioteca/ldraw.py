"""Lector de LDraw (.dat): triángulos orientados, aristas y primitivas (studs, agujeros, ejes...), sólo con numpy.
Se devuelve en el sistema del proyecto: Y arriba (LDraw lleva Y hacia abajo), mismas unidades LDU."""
import os, numpy as np
class LDraw:
    def __init__(s, raiz): s.r = raiz; s.txt = {}; s.memo = {}
    def lineas(s, n):
        n = n.lower().replace('\\', '/')
        if n not in s.txt:
            s.txt[n] = None
            for d in ('parts/', 'p/', ''):
                try: s.txt[n] = [l.split() for l in open(os.path.join(s.r, d + n), encoding='utf8', errors='replace') if l.strip()]; break
                except OSError: pass
        return s.txt[n]
    def malla(s, n):
        """(tris Nx3x3, color N, aristas Mx2x3, primitivas [(nombre, 4x4)], condicionales) en ejes LDraw, color 16 = el de la pieza"""
        n = n.lower().replace('\\', '/')
        if n in s.memo: return s.memo[n]
        L = s.lineas(n)
        if L is None: raise FileNotFoundError(n)
        T, C, E, Q = [], [], [], []; ccw = True; inv = False; sub = []
        for a in L:
            t = a[0]
            if t == '0':
                if len(a) > 2 and a[1] == 'BFC':
                    if 'INVERTNEXT' in a: inv = True; continue
                    if 'CW' in a: ccw = False
                    if 'CCW' in a: ccw = True
                continue
            try:
                if t == '1':
                    v = [float(x) for x in a[2:14]]; M = np.eye(4); M[:3, 3] = v[:3]; M[:3, :3] = np.array(v[3:]).reshape(3, 3); sub.append((int(a[1], 0) if a[1].isdigit() else 16, M, ' '.join(a[14:]), inv))
                elif t == '2': E.append(np.array(a[2:8], float).reshape(2, 3))
                elif t in '34':
                    p = np.array(a[2:2 + 3 * int(t)], float).reshape(-1, 3); c = int(a[1]) if a[1].isdigit() else 16
                    if not ccw: p = p[::-1]
                    T.append(p[:3]); C.append(c)
                    if t == '4': T.append(p[[0, 2, 3]]); C.append(c)
            except (ValueError, IndexError): pass
            inv = False
        T = [np.array(T).reshape(-1, 3, 3)]; C = [np.array(C, int)]; E = [np.array(E).reshape(-1, 2, 3)]
        for c, M, f, iv in sub:
            try: t, k, e, q = s.malla(f)
            except FileNotFoundError: print('  falta', f, 'en', n); continue
            R = M[:3, :3].T; t = t @ R + M[:3, 3]
            if (np.linalg.det(M[:3, :3]) < 0) != iv: t = t[:, ::-1]
            T.append(t); C.append(np.where(k == 16, c, k)); E.append(e @ R + M[:3, 3]); g = os.path.basename(f.lower().replace('\\', '/'))[:-4]; Q.append((g, M)); Q += [(x, M @ m) for x, m in q]
        r = (np.concatenate(T), np.concatenate(C), np.concatenate(E), Q); s.memo[n] = r; return r
