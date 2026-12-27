import ctypes, os, numpy as np
from PIL import Image
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
d=ctypes.CDLL(os.path.join(WS,'opt','adapt.dll')); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
def run(A,C,w,h,fmt=1,bands=True):
    D=A.copy(); Dc=C.copy()
    if bands:
        hb=h//2
        for y in (0,hb):
            bh=hb; cy=(y if fmt==0 else y//2); ch=(bh if fmt==0 else (bh+1)//2)
            d.host_halation(A[y:].ctypes.data,C[cy:cy+ch].ctypes.data,D[y:].ctypes.data,Dc[cy:cy+ch].ctypes.data,w,bh,w,fmt,2,0,y,h)
    else:
        d.host_halation(A.ctypes.data,C.ctypes.data,D.ctypes.data,Dc.ctypes.data,w,h,w,fmt,2,0,0,h)
    return D,Dc
w,h=1920,1080; yy,xx=np.mgrid[0:h,0:w]; C=np.zeros((h//2,w),np.int8)
for name,cy in (('above',470),('below',610),('straddle',540),('above+near',525)):
    A=np.full((h,w),16,np.uint8); A[(xx-960)**2+(yy-cy)**2<=20*20]=255
    Db,_=run(A,C,w,h); Df,_=run(A,C,w,h,bands=False)
    print(name,'rows',[(y,int((Db[y].astype(int)-A[y].astype(int)).max()),int((Df[y].astype(int)-A[y].astype(int)).max())) for y in (530,535,538,539,540,541,545)],'maxdiff',int(np.abs(Db.astype(int)-Df.astype(int)).max()))
# mixed: above light at x=400,y=470 and straddle at x=1400,y=540
A=np.full((h,w),16,np.uint8); A[(xx-400)**2+(yy-470)**2<=20*20]=255; A[(xx-1400)**2+(yy-540)**2<=20*20]=255
Db,_=run(A,C,w,h); Df,_=run(A,C,w,h,bands=False)
print('mixed maxdiff',int(np.abs(Db.astype(int)-Df.astype(int)).max()),'above-region rows530-541 max diff',int(np.abs(Db[530:542,300:500].astype(int)-Df[530:542,300:500].astype(int)).max()),'straddle-region',int(np.abs(Db[530:542,1300:1500].astype(int)-Df[530:542,1300:1500].astype(int)).max()))
# real clean photos
def rgb(y,cbytes):
    hh,ww=y.shape; cb=cbytes[:,0::2].astype(np.float32); cr=cbytes[:,1::2].astype(np.float32); cb=np.repeat(np.repeat(cb,2,0),2,1)[:hh,:ww]; cr=np.repeat(np.repeat(cr,2,0),2,1)[:hh,:ww]; yy=y.astype(np.float32)
    return np.clip(np.stack([yy+1.402*cr,yy-0.344136*cb-0.714136*cr,yy+1.772*cb],-1),0,255).astype(np.uint8)
for n in ('P1170090.JPG','P1170091.JPG','P1170092.JPG'):
    ycc=np.asarray(Image.open(os.path.join(WS,'card_jpg_b362_halation_test',n)).convert('YCbCr')); hh,ww=ycc.shape[:2]; A=np.ascontiguousarray(ycc[:,:,0].copy()); C2=np.zeros((hh//2,ww),np.int8); C2[:,0::2]=(ycc[::2,::2,1].astype(np.int16)-128).astype(np.int8); C2[:,1::2]=(ycc[::2,::2,2].astype(np.int16)-128).astype(np.int8)
    D,Dc=run(A,C2,ww,hh); dy=D.astype(int)-A.astype(int); print(n,'maxYadd',int(dy.max()),'frac>2',round(float((dy>2).mean()),3))
    Image.fromarray(rgb(D,Dc)).resize((1400,int(1400*hh/ww))).save(os.path.join(WS,f'adapt_{n[5:8]}.jpg'),quality=88)
