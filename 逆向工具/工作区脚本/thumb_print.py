from PIL import Image
import numpy as np, os
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; BS=12; GAP=3; N=20
def overlay_thumb(path, side, band):
    a=np.asarray(Image.open(path).convert('YCbCr')); h,w=a.shape[:2]; y=a[:,:,0]; span=N*BS+(N-1)*GAP; top=band=='top'; y0=24 if top else (h-24-span-16-BS)
    t=np.zeros((N,N),np.float32)
    for iy in range(N):
        for ix in range(N):
            bx=(24 if side=='full' else 344)+ix*(BS+GAP); by=y0+iy*(BS+GAP); t[iy,ix]=y[by+4:by+8,bx+4:bx+8].mean()
    return t
def scene_thumb(path):
    a=np.asarray(Image.open(path).convert('YCbCr')); h,w=a.shape[:2]; y=a[:,:,0]; t=np.zeros((N,N),np.float32)
    for iy in range(N):
        for ix in range(N): t[iy,ix]=y[min((iy*h)//N,h-1),min((ix*w)//N,w-1)]
    return t
def show(t):
    for row in t: print(' '.join(f'{int(v):3d}' for v in row))
for dbg,cur,prev in (('P1170095.JPG','P1170095.JPG','P1170094.JPG'),('P1170096.JPG','P1170096.JPG','P1170095.JPG')):
    ft=overlay_thumb(os.path.join(WS,'card_jpg_dbg_overlay',dbg),'full','top')
    print('===',dbg,'full[5] top thumbnail')
    show(ft)
    print('--- current scene thumb'); show(scene_thumb(os.path.join(WS,'card_jpg_b363_halation_test',cur) if os.path.exists(os.path.join(WS,'card_jpg_b363_halation_test',cur)) else os.path.join(WS,'card_jpg_dbg_overlay',cur)))
    print('--- prev scene thumb'); show(scene_thumb(os.path.join(WS,'card_jpg_b363_halation_test',prev) if os.path.exists(os.path.join(WS,'card_jpg_b363_halation_test',prev)) else os.path.join(WS,'card_jpg_dbg_overlay',prev)))
