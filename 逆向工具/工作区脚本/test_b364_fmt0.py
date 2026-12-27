import ctypes, os, numpy as np
from PIL import Image
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
d=ctypes.CDLL(os.path.join(WS,'libg9g_b364.dll')); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
def rgb_fmt0(y,cbytes):
    hh,ww=y.shape; cb=cbytes[:,0::2].astype(np.float32); cr=cbytes[:,1::2].astype(np.float32); cb=np.repeat(cb,2,1)[:hh,:ww]; cr=np.repeat(cr,2,1)[:hh,:ww]; yy=y.astype(np.float32)
    return np.clip(np.stack([yy+1.402*cr,yy-0.344136*cb-0.714136*cr,yy+1.772*cb],-1),0,255).astype(np.uint8)
for n in ('P1170090.JPG','P1170091.JPG'):
    ycc=np.asarray(Image.open(os.path.join(WS,'card_jpg_b362_halation_test',n)).convert('YCbCr')); h,w=ycc.shape[:2]; A=np.ascontiguousarray(ycc[:,:,0].copy())
    C=np.zeros((h,w),np.int8)
    Cb=ycc[:,::2,1].astype(np.int16)-128; Cr=ycc[:,::2,2].astype(np.int16)-128
    C[:,0::2]=np.clip(Cb, -128,127).astype(np.int8); C[:,1::2]=np.clip(Cr,-128,127).astype(np.int8)
    D=A.copy(); Dc=C.copy(); hb=h//2
    for y in (0,hb):
        bh=hb
        d.host_halation(A[y:].ctypes.data,C[y:y+bh].ctypes.data,D[y:].ctypes.data,Dc[y:y+bh].ctypes.data,w,bh,w,0,2,0,y,h)
    dy=D.astype(int)-A.astype(int); print(n,'fmt0 maxYadd',int(dy.max()),'frac>2',round(float((dy>2).mean()),3),'maxCr',int(Dc[:,1::2].max()))
    Image.fromarray(rgb_fmt0(D,Dc)).resize((1400,int(1400*h/w))).save(os.path.join(WS,f'b364_fmt0_{n[5:8]}.jpg'),quality=88)
