"""Makes the pictures that the city needs in the game: billboards, their words and the graffiti. Run it before game/tools/import_city.sh.

The words stay in files of their own, so that they are sharp and can be translated. They come from content/.
Font: DejaVu, whose licence allows selling what is made with it.
"""
import json
import re
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT/'game'/'Saved'/'CityLook'
FONTS = Path('/usr/share/fonts/truetype/dejavu')
STRIP = .22     # The part at the bottom of each advert that is kept free for words
LONG = 1536     # Pixels along the longer side
SAME = {'old car advert': 'own_the_road'}


def newest(folder):
    found = {}
    for f in sorted(folder.glob('billboard_*_v*.png')):
        name = re.sub(r'_v\d+$', '', f.stem)[len('billboard_'):].replace('-', '_')
        found[name] = f
    return found


def words():
    """The name and the slogan of every advert."""
    data = json.loads((ROOT/'content'/'billboards.json').read_text())
    out = {b['id']: (b['name'], b['slogan']) for b in data['billboard_only']+data['easter_eggs']}
    for a in json.loads((ROOT/'content'/'radio.json').read_text())['advertisers']:
        out[a['voice'].removeprefix('ad_')] = a['name'], ''
    out['last_call'] = out.pop('nana')
    out['constabulary'] = out.pop('foreman')
    for i in '123':
        out['gleam_'+i] = out['gleam']
    return out


def lettering(size, name, slogan):
    """White on black: how much ink each spot gets."""
    page = Image.new('L', size)
    draw = ImageDraw.Draw(page)
    w,h = size
    lines = [(name.upper(), 'DejaVuSans-Bold.ttf', .5 if slogan else .62, .4 if slogan else .5)]
    if slogan:
        lines.append((slogan, 'DejaVuSerif-Bold.ttf', .24, .76))
    for text,font,high,middle in lines:
        points = int(h*high)
        while True:
            f = ImageFont.truetype(str(FONTS/font), points)
            l,t,r,b = draw.textbbox((0,0), text, font=f)
            if r-l < w*.9:
                break
            points -= 2
        draw.text((w/2,h*middle), text, font=f, fill=255, anchor='mm')
    return page


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    said = words()
    about = {}
    for name,file in newest(ROOT/'art'/'billboards').items():
        if name not in said:
            raise SystemExit(f'{file.name}: nobody called {name} advertises')
        picture = Image.open(file).convert('RGB')
        picture.thumbnail((LONG,LONG), Image.LANCZOS)
        # Whole blocks of four pixels, so that the graphics card can keep it packed
        picture = picture.resize(tuple(v//4*4 for v in picture.size))
        picture.save(OUT/f'{name}.jpg', quality=92)
        w,h = picture.size
        lettering((w,int(h*STRIP)//4*4), *said[name]).save(OUT/f'{name}_words.png')
        below = picture.crop((0,int(h*(1-STRIP)),w,h)).convert('L').resize((1,1)).getpixel((0,0))
        about[name] = dict(wide=w > h, ink='dark' if below > 120 else 'light')
    sheets = [Image.open(f).convert('RGB').resize((1536,1536), Image.LANCZOS) for f in sorted((ROOT/'art'/'graffiti').glob('graffiti_*.png'))]
    if sheets:
        both = Image.new('RGB', (1536*len(sheets),1536))
        for i,s in enumerate(sheets):
            both.paste(s, (1536*i,0))
        both.save(OUT/'graffiti.png')
    (OUT/'billboards.json').write_text(json.dumps(about, indent=1)+'\n')
    print(len(about), 'billboards,', len(sheets), 'sheets of graffiti')


if __name__ == '__main__':
    main()
