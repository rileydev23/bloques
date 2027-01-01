"""Junta lo que el juego lee (mallas, sets, letra, sonidos, idiomas) en un solo archivo comprimido:  python -I web/empaqueta.py <raíz> <salida>
Formato, una vez descomprimido: una línea JSON [[ruta, bytes], ...] y detrás los archivos seguidos."""
import gzip,json,pathlib,sys
R=pathlib.Path(sys.argv[1]); F=[]
for p in ('biblioteca/mallas','biblioteca/colores.tsv','biblioteca/elementos.tsv','sets','data'):
    q=R/p; F+=sorted(x for x in q.rglob('*') if x.is_file() and x.suffix in('.pza','.tsv','.ttf','.png','.wav')) if q.is_dir() else [q]
D=[f.read_bytes() for f in F]; b=json.dumps([['/'+f.relative_to(R).as_posix(),len(d)] for f,d in zip(F,D)],ensure_ascii=False).encode()+b'\n'+b''.join(D)
z=gzip.compress(b,9,mtime=0); pathlib.Path(sys.argv[2]).write_bytes(z); print(len(F),'archivos',len(b)//1000,'->',len(z)//1000,'KB')
