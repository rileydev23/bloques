"""Modela con Blender las formas que no están en LDraw:  blender -b --factory-startup -P biblioteca/hornear.py -- [forma...]
Salida: biblioteca/mallas/<forma>.pza (malla + conectores + colisión). El resto sale de hornear_ldraw.py."""
import bpy, bmesh, sys, os, struct, hashlib, math, inspect
from mathutils import Vector, Matrix, geometry
AQUI = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, AQUI); sys.dont_write_bytecode = True
import formas
TIPO = {k: i for i, k in enumerate('STUD ANTI PIN HOLE AXLE AXHOLE BAR BARHOLE TUBE TUBEHOLE SCREW SCREWHOLE HINGE HINGEHOLE PERNO HUECO VIDRIO RANURA'.split())}
LETRAS = {  # trazos en caja 0..1 x 0..1
 'L': [[(0, 1), (0, 0), (.8, 0)]], 'E': [[(.8, 1), (0, 1), (0, 0), (.8, 0)], [(0, .5), (.65, .5)]], 'G': [[(.85, .82), (.65, 1), (.2, 1), (0, .8), (0, .2), (.2, 0), (.65, 0), (.85, .2), (.85, .48), (.5, .48)]],
 'O': [[(.2, 0), (0, .2), (0, .8), (.2, 1), (.65, 1), (.85, .8), (.85, .2), (.65, 0), (.2, 0)]], 'A': [[(0, 0), (.42, 1), (.85, 0)], [(.17, .38), (.68, .38)]], 'M': [[(0, 0), (0, 1), (.45, .4), (.9, 1), (.9, 0)]],
 'F': [[(.8, 1), (0, 1), (0, 0)], [(0, .5), (.65, .5)]], 'N': [[(0, 0), (0, 1), (.8, 0), (.8, 1)]],
 '0': [[(0, 0), (0, 1), (.6, 1), (.6, 0), (0, 0)]], '1': [[(.1, .8), (.35, 1), (.35, 0)]], '2': [[(0, 1), (.6, 1), (.6, .5), (0, .5), (0, 0), (.6, 0)]], '4': [[(0, 1), (0, .45), (.6, .45)], [(.6, 1), (.6, 0)]],
 '5': [[(.6, 1), (0, 1), (0, .5), (.6, .5), (.6, 0), (0, 0)]], '6': [[(.6, 1), (0, 1), (0, 0), (.6, 0), (.6, .5), (0, .5)]], '7': [[(0, 1), (.6, 1), (.2, 0)]], '8': [[(0, 0), (0, 1), (.6, 1), (.6, 0), (0, 0)], [(0, .5), (.6, .5)]], '9': [[(.6, .5), (0, .5), (0, 1), (.6, 1), (.6, 0), (0, 0)]]}

class P:
    def __init__(s): s.sol = []; s.con = []; s.cajas = []
    # --- sólidos (bmesh) ---
    def _fin(s, bm, bis):
        bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-4); bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
        if bis:
            e = [e for e in bm.edges if len(e.link_faces) == 2 and e.calc_face_angle(0) > math.radians(35)]
            bmesh.ops.bevel(bm, geom=e, offset=bis, offset_type='OFFSET', segments=1, profile=.5, affect='EDGES', clamp_overlap=True)
        return bm
    def loft(s, anillos, bis=0):
        bm = bmesh.new(); V = [[bm.verts.new(p) for p in a] for a in anillos]; n = len(V[0])
        for a, b in zip(V, V[1:]):
            for i in range(n): bm.faces.new((a[i], a[(i + 1) % n], b[(i + 1) % n], b[i]))
        bm.faces.new(V[0][::-1]); bm.faces.new(V[-1]); return s._fin(bm, bis)
    def caja(s, x0, x1, y0, y1, z0, z1, bis=.6):
        g = .12 if bis else 0
        x0 += g; x1 -= g; z0 += g; z1 -= g
        return s.loft([[(x0, y, z0), (x1, y, z0), (x1, y, z1), (x0, y, z1)] for y in (y0, y1)], bis)
    def _p(s, eje, u, v, a): return {'x': (a, v, u), 'y': (u, a, v), 'z': (u, v, a)}[eje]
    def prisma(s, pl, eje, a, b, bis=.6): return s.loft([[s._p(eje, u, v, h) for u, v in pl] for h in (a, b)], bis)
    def torno(s, eje, c, perfil, n=24):
        """Revoluciona perfil [(r, h)] (cerrado) alrededor de `eje` por c. h es absoluta en el eje."""
        bm = bmesh.new(); V = []
        i = {'x': (2, 1), 'y': (0, 2), 'z': (0, 1)}[eje]
        for r, h in perfil:
            V.append([bm.verts.new(s._p(eje, c[i[0]] + r * math.cos(2 * math.pi * k / n), c[i[1]] + r * math.sin(2 * math.pi * k / n), h)) for k in range(n)] if r > 1e-6 else [bm.verts.new(s._p(eje, c[i[0]], c[i[1]], h))])
        for a, b in zip(V, V[1:] + V[:1]):
            for k in range(n):
                q = (k + 1) % n; f = [a[k % len(a)], a[q % len(a)], b[q % len(b)], b[k % len(b)]]; u = []
                [u.append(x) for x in f if x not in u]
                if len(u) > 2: bm.faces.new(u)
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces); return bm
    def cil(s, eje, c, r, a, b, n=24, bis=.4):
        b0 = min(bis, r * .3, (b - a) * .3); return s.torno(eje, c, [(0, a), (r - b0, a), (r, a + b0), (r, b - b0), (r - b0, b), (0, b)] if b0 else [(0, a), (r, a), (r, b), (0, b)], n)
    def tubo(s, eje, c, r, ri, a, b, n=20): return s.torno(eje, c, [(ri, a), (r - .3, a), (r, a + .3), (r, b), (ri, b)], n)
    def esfera(s, c, r, n=24):
        bm = bmesh.new(); bmesh.ops.create_uvsphere(bm, u_segments=n, v_segments=n // 2, radius=r); bmesh.ops.translate(bm, verts=bm.verts, vec=c); return bm
    def casco(s, pts, bis=0):
        bm = bmesh.new(); [bm.verts.new(p) for p in pts]; r = bmesh.ops.convex_hull(bm, input=bm.verts)
        x = list({g for g in r['geom_interior'] + r['geom_unused'] if isinstance(g, bmesh.types.BMVert)}); bmesh.ops.delete(bm, geom=x, context='VERTS')
        bmesh.ops.dissolve_limit(bm, angle_limit=.02, verts=bm.verts, edges=bm.edges); return s._fin(bm, bis)
    def encoger(s, pl, d):
        n = len(pl); A = sum(pl[i][0] * pl[(i + 1) % n][1] - pl[(i + 1) % n][0] * pl[i][1] for i in range(n)); sg = 1 if A > 0 else -1; out = []
        for i in range(n):
            a, b, c = Vector(pl[i - 1]), Vector(pl[i]), Vector(pl[(i + 1) % n]); e, f = (b - a), (c - b)
            if e.length < 1e-6 or f.length < 1e-6: continue
            e.normalize(); f.normalize(); n1 = Vector((-e.y, e.x)) * sg; n2 = Vector((-f.y, f.x)) * sg; m = n1 + n2; k = m.dot(n1)
            out.append(tuple(b + m * (d / max(k, .3))))
        return out
    def restar(s, a, cs):
        def ob(bm, nm):
            me = bpy.data.meshes.new(nm); bm.to_mesh(me); bm.free(); o = bpy.data.objects.new(nm, me); bpy.context.collection.objects.link(o); return o
        A = ob(a, 'a'); C = [ob(c, 'c') for c in cs]
        for sol in ('EXACT', 'MANIFOLD', 'FLOAT'):  # algún caso degenerado deja la malla vacía: probar otro método
            A.modifiers.clear()
            for c in C: m = A.modifiers.new('b', 'BOOLEAN'); m.operation = 'DIFFERENCE'; m.solver = sol; m.object = c
            dg = bpy.context.evaluated_depsgraph_get(); dg.update(); ev = A.evaluated_get(dg); me = ev.to_mesh(); bm = bmesh.new(); bm.from_mesh(me); ev.to_mesh_clear()
            if len(bm.faces) > 5: break
            bm.free()
        else: raise RuntimeError('booleana vacía')
        for o in [A] + C: me = o.data; bpy.data.objects.remove(o); bpy.data.meshes.remove(me)
        bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-3); return bm
    def pon(s, bm, mat=0): s.sol.append((bm, mat))
    # --- conectores y colisión ---
    def _c(s, t, c, a, l): s.con.append((TIPO[t], *c, *a, l))
    def stud(s, x, y, z, eje=(0, 1, 0), hueco=False):
        k = [i for i in range(3) if eje[i]][0]; sg = eje[k]; c = (x, y, z); b = c[k]; h = lambda t: b + sg * t
        pr = [(4, h(-.3)), (6, h(-.3)), (6, h(3.5)), (5.5, h(4)), (4, h(4)), (4, h(-.3))][:-1] if hueco else [(0, h(-.3)), (6, h(-.3)), (6, h(3.5)), (5.5, h(4)), (0, h(4))]
        s.pon(s.torno('xyz'[k], c, pr, 20))
        if hueco:
            n = 20; bm = s.torno('xyz'[k], c, [(0, h(-.2)), (4.2, h(-.2)), (4.2, h(.1)), (0, h(.1))], n); s.pon(bm)
        s._c('STUD', c, eje, 4)
        if hueco: s._c('BARHOLE', tuple(c[i] + eje[i] * 0 for i in range(3)), eje, 8)
    def anti(s, x, y, z, eje=(0, -1, 0)): s._c('ANTI', (x, y, z), eje, 4)
    def antis(s, X, Z, y, cx=0, cz=0):
        for x in formas.celdas(X):
            for z in formas.celdas(Z): s.anti(cx + x, y, cz + z)
    def lin(s, t, c, a, l):
        s._c(t, c, a, l)
        if t == 'HOLE' and l >= 8:
            for g in (-1, 1): s._c('ANTI', tuple(c[i] + a[i] * g * l / 2 for i in range(3)), tuple(a[i] * g for i in range(3)), 4)
    def col(s, x0, x1, y0, y1, z0, z1): s.cajas.append((x0, y0, z0, x1, y1, z1))
    # --- impresos ---
    def trazo(s, pts, w, plano, a, mat=1):
        for p, q in zip(pts, pts[1:]):
            p, q = Vector(p), Vector(q); d = (q - p).normalized() * w / 2; n = Vector((-d.y, d.x)); p, q = p - d, q + d
            c = [p + n, p - n, q - n, q + n]
            m = {'y': lambda v: (v.x, a, v.y), 'z': lambda v: (v.x, v.y, a), '-z': lambda v: (-v.x, v.y, a)}[plano]
            bm = bmesh.new(); f = bm.faces.new([bm.verts.new(m(v)) for v in c]); f.normal_update(); q2 = {'y': Vector((0, 1, 0)), 'z': Vector((0, 0, 1)), '-z': Vector((0, 0, -1))}[plano]
            if f.normal.dot(q2) < 0: f.normal_flip()
            s.pon(bm, mat)
    def texto(s, t, x, y, z, alto, w, plano, giro=0, aire=1.15):
        an = alto * .62; tot = (len(t) - 1) * an * aire + an * .85; cx, cy = (x, z) if plano == 'y' else (x, y); a = y if plano == 'y' else z
        r = math.radians(giro)
        for i, ch in enumerate(t):
            for tr in LETRAS.get(ch, []):
                P2 = []
                for u, v in tr:
                    lx = -tot / 2 + i * an * aire + u * an; ly = (v - .5) * alto
                    if plano == 'y': ly = -ly
                    P2.append((cx + lx * math.cos(r) - ly * math.sin(r), cy + lx * math.sin(r) + ly * math.cos(r)))
                s.trazo(P2, w, plano, a)
    # --- salida ---
    def exporta(s, ruta):
        V, I, idx = [], [], {}
        for bm, mat in s.sol:
            bm.faces.ensure_lookup_table(); bm.normal_update()
            fn = {f.index: (f.normal.copy(), f.calc_area()) for f in bm.faces}
            bm.verts.index_update(); bm.faces.index_update(); fn = {f.index: (f.normal.copy(), f.calc_area()) for f in bm.faces}
            cor = {}
            for f in bm.faces:
                n0 = fn[f.index][0]
                for v in f.verts:
                    a = Vector((0, 0, 0))
                    for g in v.link_faces:
                        n1, ar = fn[g.index]
                        if n1.dot(n0) > .62: a += n1 * ar
                    cor[f.index, v.index] = a.normalized() if a.length > 1e-9 else n0
            for t in bm.calc_loop_triangles():
                a, b, c = (l.vert.co for l in t)
                if (b - a).cross(c - a).length < 1e-5: continue
                for l in t:
                    n = cor[l.face.index, l.vert.index]; k = (*(round(x, 3) for x in l.vert.co), *(round(x, 2) for x in n), mat)
                    if k not in idx: idx[k] = len(V); V.append(k)
                    I.append(idx[k])
            bm.free()
        with open(ruta, 'wb') as f:
            f.write(struct.pack('<4s5I', b'PZA2', len(V), len(I), len(s.con), len(s.cajas), 0))
            for v in V: f.write(struct.pack('<7f', *v))
            f.write(struct.pack(f'<{len(I)}I', *I))
            for c in s.con: f.write(struct.pack('<8f', *c))
            for c in s.cajas: f.write(struct.pack('<6f', *c))
        return len(V), len(I) // 3

def archivo(fk): return fk.replace(' ', '_') + '.pza'
def main():
    """Hornea las formas que ldraw.tsv marca como «blender» (sin pieza LDraw equivalente), o las que se nombren."""
    arg = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
    claves = arg or [l.split('\t')[0] for l in open(os.path.join(AQUI, 'ldraw.tsv'), encoding='utf8') if l.rstrip().endswith('\tblender')]; err = []
    for o in list(bpy.data.objects): bpy.data.objects.remove(o)
    for fk in claves:
        n, *a = fk.split(); a = [int(x) if x.isdigit() else x for x in a]
        try: p = P(); formas.FORMAS[n][0](p, *a); print('OK', fk, *p.exporta(os.path.join(AQUI, 'mallas', archivo(fk))))
        except Exception as e: err.append(fk); print('ERROR', fk, repr(e))
    print(f'BIBLIOTECA: {len(claves)} formas en Blender, errores: {err}')
main()
