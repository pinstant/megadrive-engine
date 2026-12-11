import pathlib,subprocess,sys,json
ROOT=pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tools'))
from setup import sources
out=ROOT/'build/host'; out.mkdir(parents=True,exist_ok=True)
src=[]
for pattern in sources():
    if pattern=='src/main.c': continue
    src.extend(str(p) for p in ROOT.glob(pattern))
exe=out/'smoke.exe'
subprocess.run(['clang','-O2','-D_CRT_SECURE_NO_WARNINGS','-DCC_USE_C99_INTEGERS','-I'+str(ROOT/'src'),'-I'+str(ROOT/'vendor/clownmdemu/source'),str(ROOT/'host/smoke.c'),*src,'-o',str(exe)],check=True)
for rom in sorted((ROOT/'games').glob('*/content/*.bin')):
    subprocess.run([str(exe),str(rom),str(out/rom.stem)],check=True,timeout=90)
frontend=out/'frontend.exe'
subprocess.run(['clang','-O2','-D_CRT_SECURE_NO_WARNINGS','-DCC_USE_C99_INTEGERS','-I'+str(ROOT/'src'),'-I'+str(ROOT/'pinstant-sdk/include'),'-I'+str(ROOT/'vendor/clownmdemu/source'),str(ROOT/'host/platform.c'),str(ROOT/'src/main.c'),*src,'-o',str(frontend)],check=True)
subprocess.run([str(frontend),str(ROOT/'games/battle-4tris/content/battle-4tris.bin')],check=True,timeout=90)
