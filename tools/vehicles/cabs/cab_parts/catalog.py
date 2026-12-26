from PIL import Image,ImageDraw,ImageFont
from pathlib import Path
import os
os.chdir(Path(__file__).parent)
for label,dirs in [('Garage',['examples','cabin','looks','signs']),('Equipment',['gear']),('Damage',['damage','yard'])]:
    files=[p for d in dirs for p in sorted(Path(d).glob('*.png'))]
    cols=3 if label!='Damage' else 2
    w=560 if cols==3 else 760
    h=int(w*580/840)
    image=Image.new('RGB',(w*cols,100+((len(files)+cols-1)//cols)*(h+50)),'#151C28')
    draw=ImageDraw.Draw(image)
    def caption(x,y,t,size,c):draw.text((x,y),t,font=ImageFont.truetype('DejaVuSans-Bold.ttf',size),fill=c)
    caption(24,26,'LAST CALL    /    '+label.upper(),37,'#FFBC41')
    for i,f in enumerate(files):
        x,y=w*(i%cols),100+(i//cols)*(h+50)
        image.paste(Image.open(f).resize((w-3,h)),(x,y))
        text=f.stem.replace('_',' ').replace('plumbers',"plumber’s").title()
        prefix={'examples':'Loadout','gear':'','cabin':'Cabin','yard':'Pound','signs':'Sign','damage':'Damage','looks':'Looks'}[f.parent.name]
        caption(x+18,y+h+11,(prefix+'   /   ' if prefix else '')+text,21,'#E4E9EB')
    image.save(label+'.jpg',quality=93)
