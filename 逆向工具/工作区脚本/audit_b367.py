import ctypes, os, numpy as np
from PIL import Image
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
d=ctypes.CDLL(os.path.join(WS,'libg9g_b367.dll')); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]; d.host_halation.restype=None
base=ctypes.CDLL(os.path.join(WS,'opt','base.dll')); d.host_band.argtypes=[P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]; d.host_band.restype=ctypes.c_int; base.host_band.argtypes=d.host_band.argtypes; base.host_band.restype=ctypes.c_int; d.host_set_cfg.argtypes=[ctypes.c_int]*5; base.host_set_cfg.argtypes=d.host_set_cfg.argtypes
ok=True; n=0
for w,h in ((64,48),(1920,1080),(4592,3448)):
    rng=np.random.default_rng(w+h); A=(rng.random((h,w))*255).astype(np.uint8); D1=np.empty_like(A); D2=np.empty_like(A)
    for lv in (1,2,3):
        for sz in (0,1,2):
            for cl in (0,1):
                for st in (1,2):
                    base.host_set_cfg(0,sz,cl,0,0); d.host_set_cfg(0,sz,cl,0,0); base.host_band(A.ctypes.data,D1.ctypes.data,w,h,w,lv,cl,1234,st); d.host_band(A.ctypes.data,D2.ctypes.data,w,h,w,lv,cl,1234,st); ok &= np.array_equal(D1,D2); n+=1
print('grain bit-exact',ok,n,'work',d.host_work())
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
A=np.full((h,w),16,np.uint8); A[rad<=8]=255; D,Dc=run(A,C,w,h); dy=D.astype(int)-A.astype(int); prof=[]; pk=0;pkr=0
for r in range(0,72,4):
    m=(rad>=r)&(rad<r+4); v=float(dy[m].mean()); prof.append((r,round(v,1)))
    if v>pk: pk=v;pkr=r
print('point peak',pkr,round(pk,1),'prof',prof)
src=dec(A,C); out=dec(D,Dc); delta=out-src; ring=(rad>=20)&(rad<=52); dr=delta[ring]; print('avg delta RGB',[round(float(v),2) for v in dr.mean(axis=0)],'G/R',round(float(dr[:,1].mean()/dr[:,0].mean()),3),'B/R',round(float(dr[:,2].mean()/dr[:,0].mean()),3))
for val in (184,190,210,230,255):
    A=np.full((h,w),16,np.uint8); A[rad<=40]=val; D,_=run(A,C,w,h); dy=D.astype(int)-A.astype(int); peak=max(float(dy[(rad>=r)&(rad<r+4)].mean()) for r in range(40,160,4)); center=float(dy[rad<38].mean()); print('R40',val,'ring',round(peak,2),'center',round(center,2),'ratio',round(peak/center,1) if center>0 else 'inf')
for name,cy in (('above',470),('straddle',540),('above+near',525),('below',610)):
    A=np.full((h,w),16,np.uint8); A[(xx-960)**2+(yy-cy)**2<=20*20]=255; Db,_=run(A,C,w,h); Df,_=run(A,C,w,h,bands=False); rm=np.array([int((Db[y].astype(int)-A[y].astype(int)).max()) for y in range(h)]); jumps=sorted([(y,abs(int(rm[y])-int(rm[y-1]))) for y in range(500,620)],key=lambda t:-t[1])[:3]; print('boundary',name,'maxdiff',int(np.abs(Db.astype(int)-Df.astype(int)).max()),'jumps',jumps)
for cx,cy in ((960,540),(967,547),(960,560)):
    A=np.full((h,w),16,np.uint8); A[(xx-cx)**2+(yy-cy)**2<=8*8]=255; Db,_=run(A,C,w,h); Df,_=run(A,C,w,h,bands=False); print('point',cx,cy,'bandmax',int((Db.astype(int)-A.astype(int)).max()),'fullmax',int((Df.astype(int)-A.astype(int)).max()),'maxdiff',int(np.abs(Db.astype(int)-Df.astype(int)).max()))
# fmt0 above/straddle
C0=np.zeros((h,w),np.int8)
for name,cy in (('above',470),('straddle',540)):
    A=np.full((h,w),16,np.uint8); A[(xx-960)**2+(yy-cy)**2<=20*20]=255; Db,_=run(A,C0,w,h,fmt=0); Df,_=run(A,C0,w,h,fmt=0,bands=False); print('fmt0',name,'maxdiff',int(np.abs(Db.astype(int)-Df.astype(int)).max()))
# photos
for n in ('P1170090.JPG','P1170091.JPG','P1170092.JPG'):
    ycc=np.asarray(Image.open(os.path.join(WS,'card_jpg_b362_halation_test',n)).convert('YCbCr')); hh,ww=ycc.shape[:2]; A=np.ascontiguousarray(ycc[:,:,0].copy()); C2=np.zeros((hh//2,ww),np.int8); C2[:,0::2]=(ycc[::2,::2,1].astype(np.int16)-128).astype(np.int8); C2[:,1::2]=(ycc[::2,::2,2].astype(np.int16)-128).astype(np.int8); D,Dc=run(A,C2,ww,hh); dy=D.astype(int)-A.astype(int); print(n,'max',int(dy.max()),'frac',round(float((dy>2).mean()),3))
