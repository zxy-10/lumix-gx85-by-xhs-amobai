import ctypes, os, numpy as np
from PIL import Image
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
libs={}
for name,dll in (('b361','libg9g_new.dll'),('b362','libg9g_b362.dll')):
    d=ctypes.CDLL(os.path.join(WS,dll)); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint,P,P]; d.host_halation.restype=None; libs[name]=d
def rgb(y,cbytes):
    hh,ww=y.shape; cb=cbytes[:,0::2].astype(np.float32); cr=cbytes[:,1::2].astype(np.float32); cb=np.repeat(np.repeat(cb,2,0),2,1)[:hh,:ww]; cr=np.repeat(np.repeat(cr,2,0),2,1)[:hh,:ww]; yy=y.astype(np.float32)
    return np.clip(np.stack([yy+1.402*cr,yy-0.344136*cb-0.714136*cr,yy+1.772*cb],-1),0,255).astype(np.uint8)
im=Image.open(os.path.join(WS,'card_jpg_b362_halation_test','P1170091.JPG')).convert('YCbCr'); ycc=np.asarray(im); h,w=ycc.shape[:2]; A=np.ascontiguousarray(ycc[:,:,0].copy()); C=np.zeros((h//2,w),np.int8); C[:,0::2]=(ycc[::2,::2,1].astype(np.int16)-128).astype(np.int8); C[:,1::2]=(ycc[::2,::2,2].astype(np.int16)-128).astype(np.int8)
for name,d in libs.items():
    D=A.copy(); Dc=C.copy(); hb=h//2
    for y in (0,hb):
        bh=hb; cy=y//2
        d.host_halation(A[y:].ctypes.data,C[cy:cy+(bh+1)//2].ctypes.data,D[y:].ctypes.data,Dc[cy:cy+(bh+1)//2].ctypes.data,w,bh,w,1,2,0,y,h,A.ctypes.data,C.ctypes.data)
    dy=D.astype(int)-A.astype(int); dcr=Dc[:,1::2].astype(int)-C[:,1::2].astype(int)
    print(name,'Yadd mean',round(float(dy.mean()),4),'max',int(dy.max()),'frac>2',round(float((dy>2).mean()),4),'maxCr',int(dcr.max()),'Cr changed',int((dcr!=0).sum()))
    Image.fromarray(rgb(D,Dc)).resize((1400,int(1400*h/w))).save(os.path.join(WS,f'hal_led_{name}.jpg'),quality=88)
