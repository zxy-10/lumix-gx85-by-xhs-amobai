"""Mock-up of the b503 GX85 compact side-bar HUD (same glyphs/coordinates as src/minihud.c)."""
import re
from PIL import Image, ImageDraw

src = open(r'D:/19426/桌面/NOVA_CN-main/src/minihud.c', encoding='utf-8').read()
chars = re.search(r'MH_CHARS\[\] = "([^"]+)"', src).group(1)
rows_text = re.search(r'MH_GLYPH\[\]\[5\] = \{(.*?)\n\};', src, re.S).group(1)
rows = [[int(x) for x in m.split(',')] for m in re.findall(r'\{([0-9,]+)\}', rows_text)]
assert len(chars) == len(rows), (len(chars), len(rows))

W, H = 720, 480
im = Image.new('RGB', (W, H), (132, 118, 98))  # stand-in for live view / native pixel area
d = ImageDraw.Draw(im)
BLACK=(0,0,0); WHITE=(250,250,252); SUB=(186,192,204); DIM=(126,132,146); ORANGE=(244,126,44); GOLD=(232,194,102); AMBER=(250,198,52); GREEN=(92,218,132)

def fill(x,y,w,h,c): d.rectangle([x,y,x+w-1,y+h-1],fill=c)
MW={0:[17,27,21,17,17],1:[17,17,21,27,17]}
def tw(s,sc): return sum((6 if ch.upper() in 'MW' else 5)*sc for ch in s)-sc if s else 0
def text(s,x,y,sc,c):
    cx=x
    for ch in s:
        gi=chars.find(ch.upper())
        if gi>=0:
            wide=ch.upper() in 'MW'; gw=5 if wide else 4; rr=MW[ch.upper()=='W'] if wide else rows[gi]
            for r,row in enumerate(rr):
                for col in range(gw):
                    if row & (1<<(gw-1-col)): fill(cx+col*sc,y+r*sc,sc,sc,c)
        cx+=(gw+1)*sc
    return cx-x
def textc(s,xc,y,sc,c): text(s,xc-tw(s,sc)//2,y,sc,c)

# transparent center; black bars; emulate preserved native Fn touch tabs on right in y=200..444
fill(0,0,40,480,BLACK); fill(680,0,40,200,BLACK); fill(680,445,40,35,BLACK)
for k,(yy,hh) in enumerate([(215,46),(270,46),(330,46)]):
    fill(686,yy,28,hh,(86,86,82)); textc(['Fn','<','ISO'][k] if k==2 else ['Fn','<','A'][k],700,yy+hh//2-5,2,(170,170,166))

# mode badge
for y in range(3,30):
    for x in range(7,34):
        dd=(x-20)**2+(y-16)**2
        if 100<=dd<=169: d.point((x,y),fill=ORANGE)
textc('A',20,11,2,WHITE)
textc('LUT',20,34,1,GOLD)
textc('AFS',20,44,2,WHITE)
textc('1A',20,59,2,SUB)
textc('JPG',20,74,2,SUB)
textc('AWB',20,89,2,SUB)
textc('MULT',20,104,2,SUB)
# flash bolt
bolt=[2,4,8,31,2,4,8]
for r,row in enumerate(bolt):
    for c in range(5):
        if row&(16>>c): fill(15+c*2,120+r,2,1,GOLD)
fill(4,136,32,1,(70,62,44))
textc('1/50',20,143,2,WHITE)
textc('F1.7',20,161,2,WHITE)
textc('ISO',20,178,1,DIM)
textc('500',20,187,2,GOLD)

# battery
bx,by,bw,bh=684,7,28,11
d.rectangle([bx,by,bx+bw-1,by+bh-1],outline=SUB)
fill(bx+bw,by+3,2,5,SUB)
fill(bx+2,by+2,78*(bw-4)//100,bh-4,GREEN)
textc('78%',700,23,1,SUB)

# EV vertical scale
rx=700; top=48; pitch=6
textc('+',rx,37,1,DIM)
for i in range(13):
    ty=top+i*pitch; major=(i%3)==0; zero=i==6
    lw=19 if zero else 12 if major else 6
    lh=2 if major else 1
    fill(705-lw//2,ty-lh//2,lw,lh, WHITE if zero else SUB if major else DIM)
textc('-',rx,top+12*pitch+1,1,DIM)
fill(rx-14,top+6*pitch-1,5,3,WHITE)
textc('0.0',rx,132,2,SUB)

textc('SHOTS',700,451,1,DIM)
textc('9999',700,461,2,SUB)

im.save('analysis_hud/minihud_preview.png')
im.resize((1440,960),Image.Resampling.NEAREST).save('analysis_hud/minihud_preview_2x.png')
