import ctypes, os, numpy as np
from PIL import Image
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
ycc=np.asarray(Image.open(os.path.join(WS,'card_jpg_b362_halation_test','P1170091.JPG')).convert('YCbCr')); h,w=ycc.shape[:2]; A=np.ascontiguousarray(ycc[:,:,0].copy()); C=np.zeros((h//2,w),np.int8); C[:,0::2]=(ycc[::2,::2,1].astype(np.int16)-128).astype(np.int8); C[:,1::2]=(ycc[::2,::2,2].astype(np.int16)-128).astype(np.int8)
def rgb(y,cbytes):
    hh,ww=y.shape; cb=cbytes[:,0::2].astype(np.float32); cr=cbytes[:,1::2].astype(np.float32); cb=np.repeat(np.repeat(cb,2,0),2,1)[:hh,:ww]; cr=np.repeat(np.repeat(cr,2,0),2,1)[:hh,:ww]; yy=y.astype(np.float32); return np.clip(np.stack([yy+1.402*cr,yy-0.344136*cb-0.714136*cr,yy+1.772*cb],-1),0,255).astype(np.uint8)
for name in ('s6','s7','s8','s9'):
    d=ctypes.CDLL(os.path.join(WS,f'opt/soft_{name}.dll')); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
    D=A.copy(); Dc=C.copy(); hb=h//2
    for y0 in (0,hb):
        bh=hb; d.host_halation(A[y0:].ctypes.data,C[y0//2:y0//2+(bh+1)//2].ctypes.data,D[y0:].ctypes.data,Dc[y0//2:y0//2+(bh+1)//2].ctypes.data,w,bh,w,1,2,0,y0,h)
    dy=D.astype(int)-A.astype(int); print(name,'maxY',int(dy.max()),'frac>2',round(float((dy>2).mean()),3))
    img=Image.fromarray(rgb(D,Dc)); img.crop((1750,950,2750,1950)).save(os.path.join(WS,f'soft_{name}_crop.jpg'),quality=88)
    img.resize((1400,int(1400*h/w))).save(os.path.join(WS,f'soft_{name}_full.jpg'),quality=86)
    # R40 center/ring quick
    A2=np.full((1080,1920),16,np.uint8); yy,xx=np.mgrid[0:1080,0:1920]; rad=np.sqrt((xx-960)**2+(yy-540)**2).astype(int); A2[rad<=40]=230; C2=np.zeros((540,1920),np.int8); D2=A2.copy(); Dc2=C2.copy(); hb2=540
    for y0 in (0,hb2): d.host_halation(A2[y0:].ctypes.data,C2[y0//2:y0//2+(hb2+1)//2].ctypes.data,D2[y0:].ctypes.data,Dc2[y0//2:y0//2+(hb2+1)//2].ctypes.data,1920,hb2,1920,1,2,0,y0,1080)
    dy2=D2.astype(int)-A2.astype(int); peak=max(float(dy2[(rad>=r)&(rad<r+4)].mean()) for r in range(40,160,4)); center=float(dy2[rad<38].mean()); print('  R40 ring',round(peak,2),'center',round(center,2),'ratio',round(peak/center,1) if center>0 else 'inf')
