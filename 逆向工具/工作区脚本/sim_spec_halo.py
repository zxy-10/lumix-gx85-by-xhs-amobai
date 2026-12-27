import numpy as np
from PIL import Image, ImageFilter
W,H=1920,1080
mask=np.zeros((H,W),np.uint8); mask[440:640,860:1060]=255
def box3(a,r):
    im=Image.fromarray(a)
    for _ in range(3):
        im=im.filter(ImageFilter.BoxBlur(r))
    return np.asarray(im)
t1=box3(mask, max(2,W//58)); t2=box3(mask, max(2,W//24)); t3=box3(mask, max(2,W//10))
h=(115*t1.astype(np.uint32)+84*t2.astype(np.uint32)+56*t3.astype(np.uint32))>>8
p=np.minimum((h*950)>>8,255)
print('radii',max(2,W//58),max(2,W//24),max(2,W//10))
for d in (5,20,40,60,100,150,200):
    x=1060+d if 1060+d<W else W-1; y=540
    print('d',d,'x',x,'t',t1[y,x],t2[y,x],t3[y,x],'h',h[y,x],'p',p[y,x])
# values across center row from block edge
print('profile')
for d in range(0,220,10):
    x=1060+d
    if x<W: print(d,int(p[540,x]),end='; ')
print()
