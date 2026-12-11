"""Validate packaged art and verify published full-size pixels when requested."""
from pathlib import Path
from PIL import Image,ImageChops
import io,json,os,sys,urllib.request
STORE=os.environ.get('PINSTANT_STORE','https://pinstant.ezmuze.co.uk')
ROOT=Path(__file__).resolve().parents[1]
SIZES={'icon':(512,512),'hero':(1920,620),'card':(1280,720),'cover':(600,900)}
paths=[ROOT/'pin.json',*sorted((ROOT/'games').glob('*/pin.json'))]
for path in paths:
    m=json.loads(path.read_text())['manifest'];folder=path.parent
    for kind,rel in m['media'].items():
        im=Image.open(folder/rel);im.load()
        assert im.format=='PNG'
        if kind=='logo':
            assert im.width<=1280 and im.height<=400 and im.mode=='RGBA'
            assert im.getbbox()==(0,0,im.width,im.height)
        else:assert im.size==SIZES[kind] and im.mode=='RGB'
    if '--published' in sys.argv:
        meta=json.load(urllib.request.urlopen(STORE+'/api/v1/games/'+m['id']))
        assert meta['latest_version']==m['version']==2
        for kind,rel in m['media'].items():
            key='full' if kind=='logo' else str(SIZES[kind][0])
            url=meta['media'][kind][key]
            remote=Image.open(io.BytesIO(urllib.request.urlopen(STORE+url).read())).convert('RGBA')
            local=Image.open(folder/rel).convert('RGBA')
            assert local.size==remote.size and local.tobytes()==remote.tobytes(),(m['id'],kind)
    print(m['id'],': art sizes/transparency valid'+('; store pixels match v2' if '--published' in sys.argv else ''))
