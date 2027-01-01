"""Hornea los iconos de la interfaz:  python -I tools/iconos.py <carpeta de Ionicons>   -> data/iconos.png + src/iconos.h
Dibuja los SVG en una rejilla con Edge sin ventana y guarda sólo su cobertura (blanco sobre transparente)."""
import sys,os,subprocess,tempfile,re,pathlib
from PIL import Image
D=sys.argv[1]; R=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); C,P,N=96,6,8
L='grid bag cube file-tray-full help-circle book shuffle bulb arrow-undo arrow-redo chevron-back chevron-forward expand contract checkmark-circle refresh add swap-horizontal layers close trash lock-closed search return-down-back reload scan hand-left information-circle albums move play download extension-puzzle volume-high volume-mute language'.split()
h='<style>*{margin:0}body{width:%dpx}svg{position:absolute;width:%dpx;height:%dpx}</style>'%(C*N,C-2*P,C-2*P)
for i,n in enumerate(L):
    s=re.sub(r'<title>.*?</title>|<\?xml.*?\?>','',open(f'{D}/{n}.svg',encoding='utf8').read()); s=re.sub(r'<svg ','<svg style="left:%dpx;top:%dpx" '%(i%N*C+P,i//N*C+P),s,count=1); h+=s
F=(len(L)+N-1)//N
with tempfile.TemporaryDirectory() as t:
    f=os.path.join(t,'a.html'); g=os.path.join(t,'a.png'); open(f,'w',encoding='utf8').write('<!doctype html><meta charset=utf8>'+h)
    e=os.environ.get('EDGE',r'C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe')
    subprocess.run([e,'--headless=new','--disable-gpu','--hide-scrollbars','--force-device-scale-factor=1','--user-data-dir='+os.path.join(t,'p'),f'--window-size={C*N},{C*F}',f'--screenshot={g}',pathlib.Path(f).as_uri()],timeout=60,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
    im=Image.open(g).convert('L').point(lambda v:255-v).crop((0,0,C*N,C*F)); im.load()
im.save(R+'/data/iconos.png',optimize=True)
open(R+'/src/iconos.h','w',newline='\n').write('// Generado por tools/iconos.py\n#pragma once\nnamespace bl { enum Ico { '+', '.join('I_'+n.upper().replace('-','_') for n in L)+f', I_N }}; const int ICO_COL = {N}, ICO_FIL = {F}; }}\n')
print(im.size,len(L))
