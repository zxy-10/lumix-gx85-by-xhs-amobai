import sys, os
sys.path.insert(0, r'D:\19426\MyDocuments\deepseek-harness\default-workspace')
from compare_new_m8 import *
from PIL import Image, ImageDraw, ImageFont
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'
old=Image.open(os.path.join(WS,'cmp_old.png')); new13=Image.open(os.path.join(WS,'cmp_new.png')); new4=Image.open(os.path.join(WS,'new_gain400.jpg'))
font=ImageFont.truetype(r'C:\Windows\Fonts\msyh.ttc',18)
def panel(im, text, w=900):
    im=im.convert('RGB').resize((w,round(im.height*w/im.width)),Image.Resampling.LANCZOS)
    d=ImageDraw.Draw(im); d.rectangle([0,0,im.width,34],fill=(0,0,0)); d.text((10,6),text,fill=(255,255,255),font=font); return im
ps=[panel(old,'b369: grain -> 160-grid halo (gain400)'),panel(new13,'new spec: m8 halo -> grain (gain1300)'),panel(new4,'new spec with tuned gain400')]
W=sum(p.width for p in ps)+8*(len(ps)+1); H=max(p.height for p in ps)+16
canvas=Image.new('RGB',(W,H),(24,24,24)); x=8
for p in ps: canvas.paste(p,(x,8)); x+=p.width+8
canvas.save(os.path.join(WS,'compare_order_gain.jpg'),quality=90)
print('saved')
# Grain visibility metric: high-pass std in a halo patch, high/coarse outputs old2/new2 crop from file? recompute if needed
