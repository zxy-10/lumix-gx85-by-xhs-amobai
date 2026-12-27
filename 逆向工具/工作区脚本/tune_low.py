import ctypes, os, numpy as np
from PIL import Image
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
srcdir=os.path.join(WS,'card_jpg_b362_halation_test')
def rgb(y,cbytes):
    hh,ww=y.shape; cb=cbytes[:,0::2].astype(np.float32); cr=cbytes[:,1::2].astype(np.float32); cb=np.repeat(np.repeat(cb,2,0),2,1)[:hh,:ww]; cr=np.repeat(np.repeat(cr,2,0),2,1)[:hh,:ww]; yy=y.astype(np.float32)
    return np.clip(np.stack([yy+1.402*cr,yy-0.344136*cb-0.714136*cr,yy+1.772*cb],-1),0,255).astype(np.uint8)
for t in (188,200,210):
    d=ctypes.CDLL(os.path.join(WS,f'opt/tune_t{t}.dll')); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint,P,P]
    for n in ('P1170090.JPG','P1170091.JPG'):
        ycc=np.asarray(Image.open(os.path.join(srcdir,n)).convert('YCbCr')); h,w=ycc.shape[:2]; A=np.ascontiguousarray(ycc[:,:,0].copy()); C=np.zeros((h//2,w),np.int8); C[:,0::2]=(ycc[::2,::2,1].astype(np.int16)-128).astype(np.int8); C[:,1::2]=(ycc[::2,::2,2].astype(np.int16)-128).astype(np.int8)
        D=A.copy(); Dc=C.copy(); hb=h//2
        for y in (0,hb):
            bh=hb; cy=y//2; d.host_halation(A[y:].ctypes.data,C[cy:cy+(bh+1)//2].ctypes.data,D[y:].ctypes.data,Dc[cy:cy+(bh+1)//2].ctypes.data,w,bh,w,1,2,0,y,h,A.ctypes.data,C.ctypes.data)
        dy=D.astype(int)-A.astype(int); print('t',t,n,'max',int(dy.max()),'frac>2',round(float((dy>2).mean()),3))
        Image.fromarray(rgb(D,Dc)).resize((1400,int(1400*h/w))).save(os.path.join(WS,f'tune{t}_{n[5:7]}.jpg'),quality=86)
