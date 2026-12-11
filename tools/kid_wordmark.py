"""Use the sourced Kid Chameleon European wordmark on the licensed package."""
from pathlib import Path
from PIL import Image,ImageOps,ImageDraw,ImageFont
ROOT=Path(__file__).resolve().parents[1]
GAME=ROOT/'licensed-games/kid-chameleon'
def main():
    mark=Image.open(GAME/'artwork/wordmark-original.png').convert('RGBA')
    mark=mark.crop(mark.getbbox())
    logo=ImageOps.contain(mark,(1280,400),Image.Resampling.LANCZOS)
    logo=logo.crop(logo.getbbox());logo.save(GAME/'media/logo.png')
    art=Image.open(GAME/'artwork/key-art.png').convert('RGBA')
    for kind,size,bounds,pos in [
        ('card',(1280,720),(440,220),(35,465)),
        ('icon',(512,512),(380,195),(66,305)),
    ]:
        im=ImageOps.fit(art,size,Image.Resampling.LANCZOS,centering=(.5,.35))
        overlay=ImageOps.contain(mark,bounds,Image.Resampling.LANCZOS)
        im.alpha_composite(overlay,pos);im.convert('RGB').save(GAME/f'media/{kind}.png')
    im=Image.new('RGBA',(600,900),(8,10,25,255))
    picture=ImageOps.contain(art,(600,480),Image.Resampling.LANCZOS)
    im.alpha_composite(picture,((600-picture.width)//2,150+(480-picture.height)//2))
    overlay=ImageOps.contain(mark,(520,265),Image.Resampling.LANCZOS)
    im.alpha_composite(overlay,((600-overlay.width)//2,600))
    im.convert('RGB').save(GAME/'media/cover.png')
    preview=Image.new('RGB',(1280,1170),(8,10,25))
    preview.paste(Image.open(GAME/'media/card.png'),(0,0))
    preview.paste(Image.open(GAME/'media/cover.png').resize((300,450)),(0,720))
    preview.paste(Image.open(GAME/'media/icon.png').resize((400,400)),(330,745))
    preview.paste(ImageOps.contain(logo,(500,360)),(760,765),ImageOps.contain(logo,(500,360)))
    preview.save(ROOT/'build/kid-chameleon/wordmark-layout-preview.png')
if __name__=='__main__':main()
