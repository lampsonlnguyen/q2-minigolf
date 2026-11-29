#!/usr/bin/env python3
"""Generate original Mini Golf card icons; requires Pillow on host only."""
from pathlib import Path
from PIL import Image, ImageDraw
root = Path(__file__).resolve().parent.parent
for size,name,pane in [(52,'icon.png',False),(40,'icon-40.png',False),(96,'pane.png',True)]:
    im = Image.new('RGBA',(384,384)); d=ImageDraw.Draw(im)
    if not pane:
        d.rounded_rectangle((12,12,372,372),radius=75,fill='#15734c')
        d.ellipse((38,220,346,344),fill='#65ba72')
    color='white'
    d.ellipse((178,250,294,298),fill=color if pane else '#12362d')
    d.rounded_rectangle((229,57,244,273),radius=6,fill=color)
    d.polygon([(244,58),(339,94),(244,134)],fill=color if pane else '#ffd56a')
    d.ellipse((61,201,130,270),fill=color)
    im.resize((size,size),Image.Resampling.LANCZOS).save(root/name)
