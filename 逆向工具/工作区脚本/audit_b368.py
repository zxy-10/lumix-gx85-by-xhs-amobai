import ctypes, os, numpy as np, time
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
d=ctypes.CDLL(os.path.join(WS,'libg9g_b368.dll')); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]; d.host_halation.restype=None
def run(A,C,w,h,fmt=1,level=1,bands=True,is_bw=0):
    D=A.copy(); Dc=C.copy()
    if bands:
        hb=h//2
        for y in (0,hb):
            bh=hb; cy=(y if fmt==0 else y//2); ch=(bh if fmt==0 else (bh+1)//2)
            d.host_halation(A[y:].ctypes.data,C[cy:cy+ch].ctypes.data,D[y:].ctypes.data,Dc[cy:cy+ch].ctypes.data,w,bh,w,fmt,level,is_bw,y,h)
    else: d.host_halation(A.ctypes.data,C.ctypes.data,D.ctypes.data,Dc.ctypes.data,w,h,w,fmt,level,is_bw,0,h)
    return D,Dc
print('--- sizes all-white/central block (fmt1)')
for w,h in ((640,480),(1280,720),(1920,1080),(4592,2584),(4592,3448),(3448,3448),(3448,4592),(2584,4592)):
    A=np.full((h,w),16,np.uint8); A[h//2-20:h//2+20,w//2-20:w//2+20]=235; C=np.zeros((h//2,w),np.int8)
    t=time.time(); D,Dc=run(A,C,w,h); dt=time.time()-t; print(w,h,'maxYdelta',int((D.astype(int)-A.astype(int)).max()),'ms',round(dt*1000,1))
print('--- fmt0 tests 1920')
w,h=1920,1080; yy,xx=np.mgrid[0:h,0:w]; C0=np.zeros((h,w),np.int8)
A=np.full((h,w),16,np.uint8); A[440:640,860:1060]=235; D,Dc=run(A,C0,w,h,fmt=0); print('fmt0 maxYdelta',int((D.astype(int)-A.astype(int)).max()))
for name,cy in (('above',470),('straddle',540),('below',610)):
    A=np.full((h,w),16,np.uint8); A[(xx-960)**2+(yy-cy)**2<=20*20]=235; Db,_=run(A,C0,w,h,fmt=0); Df,_=run(A,C0,w,h,fmt=0,bands=False); print('fmt0 boundary',name,'maxdiff',int(np.abs(Db.astype(int)-Df.astype(int)).max()))
# fmt0 near-boundary points
for name,cy in (('above',470),('straddle',540),('below',610)):
    A=np.full((h,w),16,np.uint8); A[(xx-960)**2+(yy-cy)**2<=20*20]=235; Db,_=run(A,C0,w,h,fmt=1); Df,_=run(A,C0,w,h,fmt=1,bands=False); print('fmt1 boundary',name,'maxdiff',int(np.abs(Db.astype(int)-Df.astype(int)).max()))
# BW
wb,hp=1920,1080; A=np.full((hp,wb),16,np.uint8); A[440:640,860:1060]=235; C=np.zeros((hp//2,wb),np.int8); D,Dc=run(A,C,wb,hp,is_bw=1); print('bw maxY',int((D.astype(int)-A.astype(int)).max()),'chroma changed',int(np.abs(Dc.astype(int)-C.astype(int)).max()) if C.size else 0)
