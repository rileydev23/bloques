"""Simula en Blender (Bullet) cómo caen las piezas en la caja.
blender -b --factory-startup -P tools/caja.py -- <set> <bolsa 0=todas> <semilla>   -> sets/<set>/monton/<bolsa>_<semilla>.tsv (id qx qy qz qw x y z, LDU, Y arriba)
Sin argumentos de bolsa (python -I tools/caja.py <set>) sólo reparte piezas en bolsas: sets/<set>/piezas.tsv"""
import sys,os,struct,random,math
RA=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
def tsv(p): return [l.rstrip('\n').split('\t') for l in open(p,encoding='utf8') if l.strip() and l[0]!='#']
def reparto(s):
    d=f'{RA}/sets/{s}/'; P=[]; libres={}
    for e,q in tsv(d+'inventario.tsv'):
        for _ in range(int(q)): libres.setdefault(e,[]).append(len(P)); P.append([e,1])
    for paso,pg,b,*it in tsv(d+'pasos.tsv'):
        for x in (it[0].split() if it else []):
            e,n=x.split(':')
            for _ in range(int(n)): P[libres[e].pop(0)][1]=int(b)
    open(d+'piezas.tsv','w').write('# id\telemento\tbolsa\n'+''.join(f'{i}\t{e}\t{b}\n' for i,(e,b) in enumerate(P))); print(len(P),'piezas; sin paso:',{k:len(v) for k,v in libres.items() if v})
a=sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else sys.argv[1:]
if len(a)==1: reparto(a[0]); sys.exit()
import bpy
s,B,sem=a[0],int(a[1]),int(a[2]); random.seed(sem*100+B); E=20.
for o in list(bpy.data.objects): bpy.data.objects.remove(o)
sc=bpy.context.scene; bpy.ops.rigidbody.world_add(); W=sc.rigidbody_world; W.substeps_per_frame=8; W.solver_iterations=20; sc.gravity=(0,0,-60)
fo={e:f for e,f,c in tsv(RA+'/biblioteca/elementos.tsv')}; P=[(int(i),e) for i,e,b in tsv(f'{RA}/sets/{s}/piezas.tsv') if B==0 or int(b)==B]
AX,AZ=25.,17.5  # semi-medidas interiores (en studs) = 1000 x 700 LDU
def pared(l,d):
    bpy.ops.mesh.primitive_cube_add(size=1,location=l); o=bpy.context.object; o.scale=d; bpy.ops.rigidbody.object_add(type='PASSIVE'); o.rigid_body.collision_shape='BOX'; o.rigid_body.friction=.4
H=600
pared((0,0,-2),(80,80,4))
for g in (-1,1): pared((g*(AX+2),0,H/2),(4,80,H)); pared((0,g*(AZ+2),H/2),(80,4,H))
import bmesh
ME={}
def malla(f):
    if f in ME: return ME[f]
    b=open(f'{RA}/biblioteca/mallas/{f.replace(" ","_")}.pza','rb').read(); n=struct.unpack_from('<4I',b,4)[0]
    V={tuple(round(c/E,2) for c in struct.unpack_from('<3f',b,24+28*i)) for i in range(n)}
    bm=bmesh.new(); [bm.verts.new((x,-z,y)) for x,y,z in V]; r=bmesh.ops.convex_hull(bm,input=bm.verts); bmesh.ops.delete(bm,geom=list({g for g in r['geom_interior']+r['geom_unused'] if isinstance(g,bmesh.types.BMVert)}),context='VERTS')
    bmesh.ops.dissolve_limit(bm,angle_limit=.15,verts=bm.verts,edges=bm.edges); bm.verts.ensure_lookup_table(); c=sum((v.co for v in bm.verts),bm.verts[0].co*0)/len(bm.verts); bmesh.ops.translate(bm,verts=bm.verts,vec=-c)
    m=bpy.data.meshes.new(f); bm.to_mesh(m); ME[f]=(m,c.copy(),max(v.co.length for v in bm.verts)); return ME[f]
random.shuffle(P); P.sort(key=lambda t:-malla(fo[t[1]])[2]+random.random()*9); obs=[]; z=2.; x=-AX;y=-AZ;fila=0;capa=0
for i,e in P:
    m,c,r=malla(fo[e]); r=min(r+.2,AZ-.1)
    if x+2*r>AX: x=-AX; y+=fila; fila=0
    if y+2*r>AZ: x=-AX; y=-AZ; z+=capa*.9+.3; capa=0; fila=0
    o=bpy.data.objects.new(str(i),m); sc.collection.objects.link(o); big=r>3.5; t=.35 if big else 3.1
    o.location=(x+r,y+r,z+(1 if big else r)); o.rotation_euler=(random.uniform(-t,t),random.uniform(-t,t),random.uniform(-3.1,3.1)); x+=2*r; fila=max(fila,2*r); capa=max(capa,3 if big else 2*r)
    obs.append((i,o,c))
bpy.ops.object.select_all(action='DESELECT')
for _,o,_ in obs: o.select_set(True)
bpy.context.view_layer.objects.active=obs[0][1]; bpy.ops.rigidbody.objects_add(type='ACTIVE')
for _,o,_ in obs: q=o.rigid_body; q.collision_shape='CONVEX_HULL'; q.friction=.35; q.restitution=.05; q.use_margin=True; q.collision_margin=.0; q.linear_damping=.08; q.angular_damping=.2; q.mass=1
N=150 if B else 330; W.point_cache.frame_end=N
for f in range(1,N+1): sc.frame_set(f)
os.makedirs(f'{RA}/sets/{s}/monton',exist_ok=True); fuera=0; top=0
with open(f'{RA}/sets/{s}/monton/{B}_{sem}.tsv','w') as g:
    for i,o,c in obs:
        M=o.matrix_world; q=M.to_quaternion(); p=M.translation-(q@c); t=M.translation; fuera+=abs(t.x)>AX+.5 or abs(t.y)>AZ+.5 or t.z<-.5; top=max(top,t.z)
        g.write(f'{i}\t{q.x:.5f}\t{q.z:.5f}\t{-q.y:.5f}\t{q.w:.5f}\t{p.x*E:.2f}\t{p.z*E:.2f}\t{-p.y*E:.2f}\n')
print(f'MONTON {B} {sem}: {len(obs)} piezas, fuera {fuera}, alto {top*E:.0f}')
