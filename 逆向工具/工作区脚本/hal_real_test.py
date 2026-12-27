import ctypes, os, numpy as np
from PIL import Image
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
src=os.path.join(WS,'card_jpg_b360_halation','P1170082.JPG')
im=Image.open(src).convert('YCbCr'); ycbcr=np.asarray(im); h,w=ycbcr.shape[:2]; print('size',w,h)
A=np.ascontiguousarray(ycbcr[:,:,0].copy())
hc=(h+1)//2; Cb=np.ascontiguousarray(ycbcr[::2,::2,1]); Cr=np.ascontiguousarray(ycbcr[::2,::2,2])
hc=Cb.shape[0]; wc=Cb.shape[1]
C=np.zeros((hc,w),np.int8)
C[:,0::2]=(Cb.astype(np.int16)-128).astype(np.int8); C[:,1::2]=(Cr.astype(np.int16)-128).astype(np.int8)
# pad width to w if odd chroma width
if wc < (w+1)//2: pass
old=ctypes.CDLL(os.path.join(WS,'opt','base.dll')); old.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_int]; old.host_halation.restype=None
new=ctypes.CDLL(os.path.join(WS,'libg9g_new.dll')); new.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint,P,P]; new.host_halation.restype=None
def yccrgb(y,cbytes):
    hh,ww=y.shape; cb=cbytes[:,0::2].astype(np.float32); cr=cbytes[:,1::2].astype(np.float32)
    cb=np.repeat(np.repeat(cb,2,0),2,1)[:hh,:ww]; cr=np.repeat(np.repeat(cr,2,0),2,1)[:hh,:ww]; yy=y.astype(np.float32)
    return np.clip(np.stack([yy+1.402*cr,yy-0.344136*cb-0.714136*cr,yy+1.772*cb],-1),0,255).astype(np.uint8)
hb=h//2
for name,fn in (('b360', 'old'),('b361', 'new')):
    D=A.copy(); Dc=C.copy()
    for y in (0,hb):
        bh=hb; cy=y//2
        if fn=='old': old.host_halation(A[y:].ctypes.data,C[cy:cy+(bh+1)//2].ctypes.data,D[y:].ctypes.data,Dc[cy:cy+(bh+1)//2].ctypes.data,w,bh,w,1,1,0,1 if y else 0)
        else: new.host_halation(A[y:].ctypes.data,C[cy:cy+(bh+1)//2].ctypes.data,D[y:].ctypes.data,Dc[cy:cy+(bh+1)//2].ctypes.data,w,bh,w,1,1,0,y,h,A.ctypes.data,C.ctypes.data)
    dy=D.astype(int)-A.astype(int); dcr=Dc[:,1::2].astype(int)-C[:,1::2].astype(int)
    print(name,'Yadd mean',round(float(dy.mean()),3),'max',int(dy.max()),'pixels Yadd>2',int((dy>2).sum()),'fraction',round(float((dy>2).mean()),3),'maxCr',int(dcr.max()),'Cr>5 frac',round(float((dcr>5).mean()),3))
    Image.fromarray(yccrgb(D,Dc)).resize((1400,int(1400*h/w))).save(os.path.join(WS,f'hal_real_{name}.jpg'),quality=88)

