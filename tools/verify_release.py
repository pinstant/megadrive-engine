import hashlib,io,json,pathlib,tarfile,urllib.request,zipfile,zstandard,re
ROOT=pathlib.Path(__file__).resolve().parents[1]
import os
BASE=os.environ.get('PINSTANT_STORE','https://pinstant.ezmuze.co.uk')
ids=['org.pinstant.engine.megadrive']+[json.loads(p.read_text())['manifest']['id'] for p in sorted((ROOT/'games').glob('*/pin.json'))]
results=[]
for gid in ids:
    meta=json.load(urllib.request.urlopen(BASE+'/api/v1/games/'+gid))
    assert meta['versions'][-1]['status']=='published'
    data=urllib.request.urlopen(BASE+meta['full']['url']).read()
    assert hashlib.sha256(data).hexdigest()==meta['full']['sha256']
    with zstandard.ZstdDecompressor().stream_reader(io.BytesIO(data)) as reader:
        with tarfile.open(fileobj=reader,mode='r|') as t:
            found=False
            for member in t:
                if member.name.endswith('source/engine-source.zip'):
                    source=zipfile.ZipFile(io.BytesIO(t.extractfile(member).read()))
                    assert {'src/main.c','src/emulator.c','pin.json','LICENSE','pinstant-sdk/tools/pin.py','vendor/clownmdemu/source/clownmdemu.c'} <= set(source.namelist())
                    found=True
            if meta['type']=='engine':assert found
    results.append(dict(id=gid,version=meta['latest_version'],status='published',sha256=meta['full']['sha256'],bytes=len(data),download=BASE+meta['full']['url']))
    print(gid,': published; download SHA-256 verified')
report=ROOT/'build/release-verification.json';report.write_text(json.dumps(results,indent=2)+'\n')
html=urllib.request.urlopen(BASE+'/').read().decode()
print('Store route examples:',re.findall('href="([^"]*(?:games|game)[^"]*)"',html)[:6])
