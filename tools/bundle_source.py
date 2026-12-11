"""Ship Corresponding Source alongside the executable in every engine package."""
from pathlib import Path
import subprocess
import zipfile
ROOT=Path(__file__).resolve().parents[1]
def main():
    dest=ROOT/'source/engine-source.zip'; dest.parent.mkdir(exist_ok=True)
    roots=['src','tools','host','licenses','vendor/clownmdemu','pinstant-sdk','media','artwork']
    files=[ROOT/p for p in ['pin.json','README.md','ARTWORK.md','LICENSE','THIRD_PARTY.md','ROM-PROVENANCE.json']]
    files += [p for root in roots for p in (ROOT/root).rglob('*') if p.is_file() and not any(x in {'.git','build','lib','__pycache__'} for x in p.relative_to(ROOT/root).parts)]
    with zipfile.ZipFile(dest,'w',zipfile.ZIP_DEFLATED) as z:
        for p in sorted(set(files)):
            if p.exists():z.write(p,p.relative_to(ROOT).as_posix())
        # The commit this bundle was made from ('+dirty': tracked files differed).
        head=subprocess.run(['git','-C',str(ROOT),'rev-parse','HEAD'],capture_output=True,text=True).stdout.strip()
        dirty=subprocess.run(['git','-C',str(ROOT),'status','--porcelain','--untracked-files=no'],capture_output=True,text=True).stdout.strip()
        if head:z.writestr('SOURCE-COMMIT',head+('+dirty' if dirty else '')+'\n')
    print(f'Corresponding Source: {dest.stat().st_size} bytes')
if __name__=='__main__':main()
