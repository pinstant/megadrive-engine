"""Create reproducible manifests and fetch the pinned upstream ROM release."""
import hashlib, json, pathlib, urllib.request, zipfile, io, shutil, subprocess
ROOT = pathlib.Path(__file__).resolve().parents[1]
GAMES = {'tank-battle':('Tank Battle','Top-down tank combat for one or two players.'),
         'battle-4tris':('Battle 4Tris','A falling-block puzzle with competitive two-player battles.'),
         'pong':('Pong','A paddle-and-ball game for one or two players.'),
         'snake':('Snake Arena','Collect food and survive in a competitive snake arena.'),
         'space-shooter':('Space Shooter','A vertical space shooter with two-player co-op.'),
         'breakout':('Breakout','Break bricks with a paddle and ball.')}
def sources():
    core = sorted(str(p.relative_to(ROOT)).replace('\\','/') for p in (ROOT/'vendor/clownmdemu/source').glob('*.c') if p.name != 'mega-cd-boot-rom.c')
    return ['src/emulator.c','src/main.c',*core,
        'vendor/clownmdemu/libraries/clown68000/source/common/opcode.c',
        'vendor/clownmdemu/libraries/clown68000/source/interpreter/clown68000.c',
        'vendor/clownmdemu/libraries/clownz80/source/common.c',
        'vendor/clownmdemu/libraries/clownz80/source/interpreter.c']
def media(prefix='media'):
    return {k:f'{prefix}/{k}.png' for k in ['icon','hero','logo','card','cover']}
def manifest(gid,title,description,license='MIT'):
    return dict(id=gid,title=title,version=1,version_name='0.1.0',
        creator={'id':'madninja','name':'mad ninja'},category='Arcade',
        age_rating={'system':'PEGI','value':3},description=description,license=license,
        links=[],media=media())
def write(path,obj):
    path.parent.mkdir(parents=True,exist_ok=True)
    path.write_text(json.dumps(obj,indent=2)+'\n')
def main():
    m=manifest('org.pinstant.engine.megadrive','Mega Drive Engine',
        'Mega Drive / Genesis cartridge emulator powered by ClownMDEmu. Experimental Pinstant port; hardware performance has not been verified. Supports raw cartridges up to 4 MiB, two six-button controllers, FM/PSG audio, battery saves and four save-state slots. No Sega CD, 32X, compressed or interleaved ROMs. Keyboard: arrows, Z/X/C, A/S/D, Enter. Home opens the system menu.', 'AGPL-3.0-or-later')
    m.update(type='engine',category='Engines',provides=[dict(format='megadrive',name='Mega Drive / Genesis',kind='system',extensions=['.bin','.md','.gen'],format_api=1,
        system=dict(name='Mega Drive / Genesis',maker='Sega',year=1988,generation=4,
            description='Sega introduced the 16-bit Mega Drive in Japan in 1988 and released it as the Genesis in North America in 1989. It combines a Motorola 68000 processor, a Z80 sound processor, FM and PSG audio, and a tile-and-sprite video processor. Independent developers continue to create new cartridge games for it.',
            media={k:v for k,v in media('media/systems/megadrive').items() if k!='cover'}))])
    m['links']=[{'type':'source','url':'https://pinstant.ezmuze.co.uk/files/packages/org.pinstant.engine.megadrive/org.pinstant.engine.megadrive-1.tar.zst','label':'Complete source included in source/engine-source.zip inside this package'},
                {'type':'website','url':'https://github.com/Clownacy/clownmdemu-core','label':'ClownMDEmu upstream'}]
    write(ROOT/'pin.json',dict(sdk='1.0.0',manifest=m,build=dict(sources=sources(),include=['src','vendor/clownmdemu/source'],defines=['CC_USE_C99_INTEGERS'],cflags=['-Wall','-O2','-include','src/inttypes_compat.h'],stack_size=2097152,libs=[],data=[{'from':'source/engine-source.zip','to':'source/engine-source.zip'}],licenses=['LICENSE','licenses/clown68000.txt','licenses/clownz80.txt','licenses/clowncommon.txt'])))
    shutil.copyfile(ROOT/'vendor/clownmdemu/LICENCE.txt',ROOT/'LICENSE')
    for name in ['clown68000','clownz80','clowncommon']:
        folder=ROOT/'vendor/clownmdemu/libraries'/name
        license=next(folder.glob('LICEN*'))
        shutil.copyfile(license,ROOT/f'licenses/{name}.txt')
    release='build-27'
    zpath=ROOT/'downloads'/f'free-retro-games-{release}.zip'
    if not zpath.exists(): urllib.request.urlretrieve(f'https://github.com/monteslu/retro-homebrew-games/releases/download/{release}/free-retro-games.zip',zpath)
    z=zipfile.ZipFile(zpath)
    print(z.namelist())
    evidence=[]
    for slug,(title,description) in GAMES.items():
        folder=ROOT/'games'/slug
        (folder/'content').mkdir(parents=True,exist_ok=True)
        data=z.read(f'{slug}.bin')
        (folder/'content'/f'{slug}.bin').write_bytes(data)
        shutil.copyfile(ROOT/'rom-sources/retro-homebrew-games/LICENSE',folder/'homebrew-MIT.txt')
        gm=manifest(f'org.pinstant.megadrive.{slug}',title,description+' Open-source homebrew by Luis Montes, packaged for Pinstant by mad ninja. Requires the Mega Drive Engine. '+ 'Use the D-pad or arrows and Start/Enter; Z/X/C map to A/B/C. Experimental engine: not yet verified on console hardware.')
        gm.update(requires={'format':'megadrive','format_api':1},content=[f'content/{slug}.bin'],tags=['homebrew'])
        gm['links']=[{'type':'source','url':f'https://github.com/monteslu/retro-homebrew-games/tree/{release}/genesis/{slug}','label':'Original game by Luis Montes'}]
        write(folder/'pin.json',dict(sdk='1.0.0',manifest=gm,build=dict(data=[{'from':'content','to':'content'}],licenses=['homebrew-MIT.txt','sgdk-license.txt'])))
        evidence.append(dict(game=slug,release=release,bytes=len(data),sha256=hashlib.sha256(data).hexdigest(),license='MIT',source=gm['links'][0]['url']))
    write(ROOT/'ROM-PROVENANCE.json',evidence)
if __name__=='__main__': main()
