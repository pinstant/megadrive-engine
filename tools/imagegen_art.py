"""Fit ImageGen masters to store formats and add deterministic typography.
Original scenes and exact generation prompts are preserved in artwork/.
"""
from PIL import Image, ImageDraw, ImageFont, ImageOps
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).parent))
from setup import ROOT,GAMES
FONT=Path('C:/Windows/Fonts/consolab.ttf')
if not FONT.exists():FONT=Path('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf')
def font(n):return ImageFont.truetype(str(FONT),n)
BG=(8,10,25)
GOLD=(255,198,102)
WHITE=(247,243,229)
def centered(d,text,y,w,size,fill=WHITE):
    while d.textbbox((0,0),text,font=font(size))[2]>w*.89:size-=1
    box=d.textbbox((0,0),text,font=font(size))
    d.text(((w-box[2])//2,y-box[1]),text,font=font(size),fill=fill,stroke_width=1,stroke_fill=BG)
def make(folder,title,slug,source=None,label=None):
    folder.mkdir(parents=True,exist_ok=True)
    src=Image.open(source or ROOT/'artwork'/f'{slug}.png').convert('RGB')
    label=label or ('CARTRIDGE ENGINE' if slug=='engine' else '16-BIT HOMEBREW')
    for kind,(w,h) in {'icon':(512,512),'card':(1280,720),'cover':(600,900),'hero':(1920,620)}.items():
        out=Image.new('RGB',(w,h),BG);d=ImageDraw.Draw(out)
        if kind=='hero':
            art=ImageOps.contain(src,(1000,620),Image.Resampling.LANCZOS)
            out.paste(art,(w-art.width-50,(h-art.height)//2))
        elif kind=='card':
            art=ImageOps.fit(src,(1280,620),Image.Resampling.LANCZOS,centering=(.5,.54))
            out.paste(art,(0,0));d.rectangle((0,620,w,h),fill=BG)
            d.line((80,620,w-80,620),fill=GOLD,width=2);centered(d,title,646,w,54)
        elif kind=='icon':
            art=ImageOps.contain(src,(512,380),Image.Resampling.LANCZOS)
            out.paste(art,((w-art.width)//2,20+(380-art.height)//2))
            centered(d,title,415,w,42);d.line((80,485,w-80,485),fill=GOLD,width=3)
        else:
            centered(d,label,62,w,22,GOLD)
            art=ImageOps.contain(src,(600,480),Image.Resampling.LANCZOS)
            out.paste(art,((w-art.width)//2,145+(480-art.height)//2))
            words=title.split();lines=[' '.join(words)]
            if len(title)>13:lines=[' '.join(words[:-1]),words[-1]]
            for i,line in enumerate(lines):centered(d,line,650+i*67,w,58)
            d.line((80,810,w-80,810),fill=GOLD,width=2);centered(d,'PINSTANT',840,w,20)
        out.save(folder/f'{kind}.png')
    f=font(110);box=f.getbbox(title);logo=Image.new('RGBA',(box[2]+8,box[3]-box[1]+8))
    ImageDraw.Draw(logo).text((4,4-box[1]),title,font=f,fill=WHITE+(255,))
    logo=logo.crop(logo.getbbox());logo.thumbnail((1280,400),Image.Resampling.LANCZOS);logo.save(folder/'logo.png')
def main():
    make(ROOT/'media','MEGA DRIVE','engine')
    make(ROOT/'media/systems/megadrive','MEGA DRIVE','engine')
    for slug,(title,_) in GAMES.items():make(ROOT/'games'/slug/'media',title.upper(),slug)
    sheet=Image.new('RGB',(1280,4*400),BG)
    paths=[ROOT/'media/card.png']+[ROOT/'games'/s/'media/card.png' for s in GAMES]
    for i,p in enumerate(paths):sheet.paste(Image.open(p).resize((640,360)),((i%2)*640,(i//2)*400))
    (ROOT/'build').mkdir(exist_ok=True);sheet.save(ROOT/'build/artwork-preview.png')
    covers=Image.new('RGB',(7*300,450),BG)
    for i,p in enumerate(paths):covers.paste(Image.open(p.parent/'cover.png').resize((300,450)),(i*300,0))
    covers.save(ROOT/'build/covers-preview.png')
if __name__=='__main__':main()
