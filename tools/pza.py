"""Enseña los conectores y cajas de una malla:  python tools/pza.py <forma>..."""
import sys, struct, os
T = 'STUD ANTI PIN HOLE AXLE AXHOLE BAR BARHOLE TUBE TUBEHOLE SCREW SCREWHOLE HINGE HINGEHOLE PERNO HUECO VIDRIO RANURA'.split()
def leer(f):
    b = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '../biblioteca/mallas', f.replace(' ', '_') + '.pza'), 'rb').read(); m, nv, ni, nc, nb, ne = struct.unpack_from('<4s5I', b); o = 24
    V = list(struct.iter_unpack('<7f', b[o:o + 28 * nv])); o += 28 * nv; I = struct.unpack_from(f'<{ni}I', b, o); o += 4 * ni; C = list(struct.iter_unpack('<8f', b[o:o + 32 * nc])); o += 32 * nc; return V, I, [(T[int(c[0])], c[1:4], c[4:7], c[7]) for c in C], list(struct.iter_unpack('<6f', b[o:o + 24 * nb]))
if __name__ == '__main__':
    for f in sys.argv[1:]:
        V, I, C, B = leer(f); print(f, [round(min(v[i] for v in V), 1) for i in range(3)], [round(max(v[i] for v in V), 1) for i in range(3)], len(B), 'cajas')
        for t, p, a, l in C: print('  ', t, *(round(x, 1) + 0 for x in p), '|', *(round(x, 2) + 0 for x in a), '|', round(l, 1))
