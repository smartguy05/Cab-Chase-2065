"""Makes the pictures that the city needs in the game: billboards, their words and the graffiti. Run it before game/tools/import_city.sh.

The words stay in files of their own, so that they are sharp and can be translated. They come from content/.
Font: DejaVu, whose licence allows selling what is made with it.
"""
import csv
import json
import re
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT/'game'/'Saved'/'CityLook'
FONTS = Path('/usr/share/fonts/truetype/dejavu')
STRIP = .22     # The part at the bottom of each advert that is kept free for words
LONG = 1536     # Pixels along the longer side
LEFT_OUT = {'e': (1,)}     # Looks too much like somebody from a film
# The share of the width for the words, and how much higher the slogan stands, where the picture has a frame of its own
FRAMED = {'madame_static': (.76, .1)}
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
    # It has no name of its own, only what everybody calls it
    out['own_the_road'] = out['own_the_road'][1], ''
    out['last_call'] = out.pop('nana')
    out['constabulary'] = out.pop('foreman')
    for i in '123':
        out['gleam_'+i] = out['gleam']
    return out


def lettering(size, name, slogan, wide=.9, higher=0):
    """White on black: how much ink each spot gets."""
    page = Image.new('L', size)
    draw = ImageDraw.Draw(page)
    w,h = size
    lines = [(name.upper(), 'DejaVuSans-Bold.ttf', .5 if slogan else .62, .4 if slogan else .5)]
    if slogan:
        lines.append((slogan, 'DejaVuSerif-Bold.ttf', .24, .76-higher))
    for text,font,high,middle in lines:
        points = int(h*high)
        while True:
            f = ImageFont.truetype(str(FONTS/font), points)
            l,t,r,b = draw.textbbox((0,0), text, font=f)
            if r-l < w*wide:
                break
            points -= 2
        draw.text((w/2,h*middle), text, font=f, fill=255, anchor='mm')
    return page


def cut_out(sheet, dark=56):
    """The paint without the black round it. Black inside a picture stays, because no way leads to it from the edge."""
    r, g, b = sheet.split()
    most = ImageChops.lighter(ImageChops.lighter(r, g), b)
    way = most.point(lambda v: 255 if v < dark else 0)
    # From every line between the cells, so that no picture shuts another one in
    draw, w = ImageDraw.Draw(way), way.width
    for i in range(4):
        at = min(w-1, i*w//3)
        draw.line((at,0,at,w), fill=255)
        draw.line((0,at,w,at), fill=255)
    ImageDraw.floodfill(way, (0,0), 128)
    outside = way.point(lambda v: 255 if v == 128 else 0)
    alpha = Image.composite(most.point(lambda v: min(255, v*255//dark)), Image.new('L', sheet.size, 255), outside)
    sheet.putalpha(alpha)
    return sheet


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
        lettering((w,int(h*STRIP)//4*4), *said[name], *FRAMED.get(name, ())).save(OUT/f'{name}_words.png')
        below = picture.crop((0,int(h*(1-STRIP)),w,h)).convert('L').resize((1,1)).getpixel((0,0))
        about[name] = dict(wide=w > h, ink='dark' if below > 120 else 'light')
    # What the police put over them, for wide and for tall ones
    with open(ROOT/'content'/'text.csv', newline='') as f:
        texts = {row['id']: row['text'] for row in csv.DictReader(f)}
    for kind,size in dict(wide=(1536,224), tall=(1024,336)).items():
        lettering(size, texts['sign.wanted'], texts['sign.wanted.small']).save(OUT/f'wanted_{kind}_words.png')
    folder = ROOT/'art'/'graffiti'
    # Six sheets with nine pieces each, side by side: nine across and six down
    wide,high = 1365,1024
    both = Image.new('RGB', (4096,2048))
    for i,name in enumerate('bcdefg'):
        one = Image.open(max(folder.glob(f'graffiti_{name}_v*.png'))).convert('RGB').resize((wide,high), Image.LANCZOS)
        for n in LEFT_OUT.get(name, ()):
            one.paste(0, (n%3*wide//3,n//3*high//3,(n%3+1)*wide//3,(n//3+1)*high//3))
        both.paste(one, (i%3*wide,i//3*high))
    both.save(OUT/'graffiti.png')
    cut_out(Image.open(max(folder.glob('graffiti_a_v*.png'))).convert('RGB').resize((2048,2048), Image.LANCZOS)).save(OUT/'murals.png')
    (OUT/'billboards.json').write_text(json.dumps(about, indent=1)+'\n')
    print(len(about), 'billboards and seven sheets of graffiti')


if __name__ == '__main__':
    main()
