import ctypes, os, numpy as np
from PIL import Image
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
d=ctypes.CDLL(os.path.join(WS,'opt','soft_fixed180.dll')); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
def run(A,C,w,h,fmt=1,bands=True):
    D=A.copy(); Dc=C.copy()
    if bands:
        hb=h//2
        for y in (0,hb):
            bh=hb; cy=(y if fmt==0 else y//2); ch=(bh if fmt==0 else (bh+1)//2)
            d.host_halation(A[y:].ctypes.data,C[cy:cy+ch].ctypes.data,D[y:].ctypes.data,Dc[cy:cy+ch].ctypes.data,w,bh,w,fmt,2,0,y,h)
    else: d.host_halation(A.ctypes.data,C.ctypes.data,D.ctypes.data,Dc.ctypes.data,w,h,w,fmt,2,0,0,h)
    return D,Dc
def dec(Y,Cc):
    hh,ww=Y.shape; cb=Cc[:,0::2].astype(np.float32); cr=Cc[:,1::2].astype(np.float32); cb=np.repeat(np.repeat(cb,2,0),2,1)[:hh,:ww]; cr=np.repeat(np.repeat(cr,2,0),2,1)[:hh,:ww]; Yf=Y.astype(np.float32); return np.stack([Yf+1.402*cr,Yf-0.344136*cb-0.714136*cr,Yf+1.772*cb],-1)
w,h=1920,1080; yy,xx=np.mgrid[0:h,0:w]; C=np.zeros((h//2,w),np.int8); rad=np.sqrt((xx-960)**2+(yy-540)**2).astype(int)
# RGB ratio
A=np.full((h,w),16,np.uint8); A[rad<=8]=255; D,Dc=run(A,C,w,h); delta=dec(D,Dc)-dec(A,C); ring=(rad>=20)&(rad<=70); dr=delta[ring]; print('RGB ratio',round(float(dr[:,1].mean()/dr[:,0].mean()),3),round(float(dr[:,2].mean()/dr[:,0].mean()),3))
# threshold and R40
for val in (175,184,190,210,230,255):
    A=np.full((h,w),16,np.uint8); A[rad<=40]=val; D,_=run(A,C,w,h); dy=D.astype(int)-A.astype(int); peak=max(float(dy[(rad>=r)&(rad<r+4)].mean()) for r in range(40,180,4)); center=float(dy[rad<38].mean()); print('R40',val,'ring',round(peak,2),'center',round(center,2),'ratio',round(peak/center,1) if center>0 else 'inf')
# boundary tests
for val in (190,200,230,255):
    for name,cy in (('above',470),('straddle',540),('below',610)):
        A=np.full((h,w),16,np.uint8); A[(xx-960)**2+(yy-cy)**2<=20*20]=val; Db,_=run(A,C,w,h); Df,_=run(A,C,w,h,bands=False); print('boundary',val,name,'maxdiff',int(np.abs(Db.astype(int)-Df.astype(int)).max()))
# near-boundary points
for cx,cy in ((960,540),(967,547),(960,560)):
    A=np.full((h,w),16,np.uint8); A[(xx-cx)**2+(yy-cy)**2<=8*8]=255; Db,_=run(A,C,w,h); Df,_=run(A,C,w,h,bands=False); print('point',cx,cy,'bandmax',int((Db.astype(int)-A.astype(int)).max()),'fullmax',int((Df.astype(int)-A.astype(int)).max()),'maxdiff',int(np.abs(Db.astype(int)-Df.astype(int)).max()))
# fmt0
C0=np.zeros((h,w),np.int8)
for name,cy in (('above',470),('straddle',540)):
    A=np.full((h,w),16,np.uint8); A[(xx-960)**2+(yy-cy)**2<=20*20]=255; Db,_=run(A,C0,w,h,fmt=0); Df,_=run(A,C0,w,h,fmt=0,bands=False); print('fmt0',name,'maxdiff',int(np.abs(Db.astype(int)-Df.astype(int)).max()))
# photos
for n in ('P1170090.JPG','P1170091.JPG'):
    ycc=np.asarray(Image.open(os.path.join(WS,'card_jpg_b362_halation_test',n)).convert('YCbCr')); hh,ww=ycc.shape[:2]; A=np.ascontiguousarray(ycc[:,:,0].copy()); C2=np.zeros((hh//2,ww),np.int8); C2[:,0::2]=(ycc[::2,::2,1].astype(np.int16)-128).astype(np.int8); C2[:,1::2]=(ycc[::2,::2,2].astype(np.int16)-128).astype(np.int8); D,Dc=run(A,C2,ww,hh); dy=D.astype(int)-A.astype(int); print(n,'max',int(dy.max()),'frac',round(float((dy>2).mean()),3))
