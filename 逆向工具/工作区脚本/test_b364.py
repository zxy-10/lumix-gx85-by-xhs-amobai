import ctypes, os, numpy as np
from PIL import Image
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
d=ctypes.CDLL(os.path.join(WS,'libg9g_b364.dll')); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
def band(full_y,C,w,h,row0,H,fmt=1,level=2,bw=0):
    D=full_y[row0:row0+h].copy(); Dc=C[row0//(1 if fmt==0 else 2):(row0//(1 if fmt==0 else 2))+((h+1)//2 if fmt==1 else h)].copy()
    d.host_halation(full_y[row0:].ctypes.data if full_y is not None else 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0) if False else None
    return D,Dc
def run_bands(A,C,w,h,fmt=1,level=2):
    D=A.copy(); Dc=C.copy(); hb=h//2
    for y in (0,hb):
        bh=hb; cy=(y if fmt==0 else y//2); ch=(bh if fmt==0 else (bh+1)//2)
        d.host_halation(A[y:].ctypes.data,C[cy:cy+ch].ctypes.data,D[y:].ctypes.data,Dc[cy:cy+ch].ctypes.data,w,bh,w,fmt,level,0,y,h)
    return D,Dc
def run_full(A,C,w,h,fmt=1,level=2):
    D=A.copy(); Dc=C.copy(); d.host_halation(A.ctypes.data,C.ctypes.data,D.ctypes.data,Dc.ctypes.data,w,h,w,fmt,level,0,0,h); return D,Dc
# synthetic: above-only light, below-only light, straddling
w,h=1920,1080; yy,xx=np.mgrid[0:h,0:w]; C=np.zeros((h//2,w),np.int8)
for name,mask in (('above',(xx-960)**2+(yy-470)**2<=20*20),('below',(xx-960)**2+(yy-610)**2<=20*20),('straddle',(xx-960)**2+(yy-540)**2<=20*20)):
    A=np.full((h,w),16,np.uint8); A[mask]=255
    Df,Cf=run_full(A,C,w,h); Db,Cb=run_bands(A,C,w,h)
    dy=(Db.astype(int)-Df.astype(int)); rowmax=np.abs(dy).max(axis=1)
    print(name,'max diff rows 500-580',[(y,int(rowmax[y])) for y in (500,520,530,539,540,541,550,560,580)],'max all',int(np.abs(dy).max()))
# clean photos fmt1
def rgb(y,cbytes):
    hh,ww=y.shape; cb=cbytes[:,0::2].astype(np.float32); cr=cbytes[:,1::2].astype(np.float32); cb=np.repeat(np.repeat(cb,2,0),2,1)[:hh,:ww]; cr=np.repeat(np.repeat(cr,2,0),2,1)[:hh,:ww]; yy=y.astype(np.float32)
    return np.clip(np.stack([yy+1.402*cr,yy-0.344136*cb-0.714136*cr,yy+1.772*cb],-1),0,255).astype(np.uint8)
for n in ('P1170090.JPG','P1170091.JPG','P1170092.JPG'):
    ycc=np.asarray(Image.open(os.path.join(WS,'card_jpg_b362_halation_test',n)).convert('YCbCr')); hh,ww=ycc.shape[:2]; A=np.ascontiguousarray(ycc[:,:,0].copy()); C2=np.zeros((hh//2,ww),np.int8); C2[:,0::2]=(ycc[::2,::2,1].astype(np.int16)-128).astype(np.int8); C2[:,1::2]=(ycc[::2,::2,2].astype(np.int16)-128).astype(np.int8)
    D,Dc=run_bands(A,C2,ww,hh); dy=D.astype(int)-A.astype(int); print(n,'maxYadd',int(dy.max()),'frac>2',round(float((dy>2).mean()),3))
    Image.fromarray(rgb(D,Dc)).resize((1400,int(1400*hh/ww))).save(os.path.join(WS,f'b364_{n[5:8]}.jpg'),quality=88)
