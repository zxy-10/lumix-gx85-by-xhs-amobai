import numpy as np
from PIL import Image, ImageFilter
def sim(W,H,bx,by,bw,bh,ds):
    mask=np.zeros((H,W),np.uint8); mask[by:by+bh,bx:bx+bw]=255
    def box3(a,r):
        im=Image.fromarray(a)
        for _ in range(3): im=im.filter(ImageFilter.BoxBlur(r))
        return np.asarray(im)
    r1=max(2,W//58); r2=max(2,W//24); r3=max(2,W//10)
    t1=box3(mask,r1); t2=box3(mask,r2); t3=box3(mask,r3)
    h=(115*t1.astype(np.uint32)+84*t2.astype(np.uint32)+56*t3.astype(np.uint32))>>8
    p=np.minimum((h*950)>>8,255)
    print('W',W,'radii',r1,r2,r3,[(d,int(p[by+bh//2,bx+bw+d])) for d in ds if bx+bw+d<W])
for W in (200,400,600,800,1200,1920):
    sim(W,1080,860 if W>=1200 else (W-200)//2,440,200,200,(5,20,40,60,100))
