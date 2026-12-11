"""Original geometric store identity; game imagery comes from actual host renders."""
from PIL import Image,ImageDraw,ImageFont
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).parent))
from setup import ROOT,GAMES
FONT=Path('C:/Windows/Fonts/consolab.ttf')
if not FONT.exists(): FONT=Path('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf')
def font(n): return ImageFont.truetype(str(FONT),n)
SIZES={'icon':(512,512),'hero':(1920,620),'card':(1280,720),'cover':(600,900)}
def create(folder,title,slug=None):
    folder.mkdir(parents=True,exist_ok=True)
    shot=Image.open(ROOT/'build/host'/f'{slug}.ppm').convert('RGB') if slug else None
    for kind,(w,h) in SIZES.items():
        im=Image.new('RGB',(w,h),(9,15,29)); d=ImageDraw.Draw(im)
        for i in range(-h,w,48): d.line((i,0,i+h,h),fill=(14,28,46),width=2)
        accent=(53,225,209) if not slug else (255,179,70)
        if shot:
            sw=int(w*.80) if kind!='hero' else 790
            sh=int(sw*.75)
            limit=.70 if kind=='hero' else .48
            if sh>h*limit: sh=int(h*limit); sw=int(sh*4/3)
            x=(w-sw)//2 if kind!='hero' else w-sw-100
            y=int(h*.11)
            d.rectangle((x-6,y-6,x+sw+6,y+sh+6),fill=accent)
            im.paste(shot.resize((sw,sh),Image.Resampling.NEAREST),(x,y))
        else:
            scale=min(w/800,h/600)
            cx=int(w*.66) if kind=='hero' else w//2; cy=int(h*.42)
            bw=int(430*scale); bh=int(270*scale)
            d.rounded_rectangle((cx-bw//2,cy-bh//2,cx+bw//2,cy+bh//2),radius=int(22*scale),fill=(25,40,62),outline=accent,width=max(3,int(5*scale)))
            for j in range(3):
                xx=cx-int(120*scale)+j*int(120*scale)
                d.rectangle((xx,cy-int(62*scale),xx+int(60*scale),cy+int(62*scale)),fill=accent)
            d.line((cx-bw//3,cy+bh//2+12,cx+bw//3,cy+bh//2+12),fill=(255,179,70),width=max(3,int(12*scale)))
        if kind!='hero':
            lines=title.split(' ') if kind=='cover' else [title]
            size=min(int(w*.072),72)
            while max(d.textbbox((0,0),s,font=font(size))[2] for s in lines)>w*.9: size-=1
            y=int(h*.69)
            for s in lines:
                box=d.textbbox((0,0),s,font=font(size)); d.text(((w-box[2])//2,y),s,font=font(size),fill=(241,246,255)); y+=size+6
            if kind in ('card','cover'):
                d.text((int(w*.06),h-int(h*.07)), '16-BIT / HOMEBREW' if slug else 'CARTRIDGE ENGINE / PINSTANT',font=font(max(14,int(w*.019))),fill=accent)
        im.save(folder/f'{kind}.png')
    f=font(100); box=f.getbbox(title); logo=Image.new('RGBA',(box[2]+12,box[3]-box[1]+12)); ImageDraw.Draw(logo).text((6,6-box[1]),title,font=f,fill=(245,250,255,255));
    if logo.width>1280: logo.thumbnail((1280,400))
    logo.save(folder/'logo.png')
def main():
    create(ROOT/'media','MEGA DRIVE')
    create(ROOT/'media/systems/megadrive','MEGA DRIVE')
    for slug,(title,_) in GAMES.items(): create(ROOT/'games'/slug/'media',title,slug)
    previews=Image.new('RGB',(1280,720*3))
    for i,p in enumerate([ROOT/'media/card.png',ROOT/'games/battle-4tris/media/card.png',ROOT/'games/space-shooter/media/card.png']):previews.paste(Image.open(p),(0,720*i))
    previews.resize((640,1080)).save(ROOT/'build/host/store-preview.png')
if __name__=='__main__':
    from imagegen_art import main as generated_art
    generated_art()
