import ctypes, os, numpy as np
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
d=ctypes.CDLL(os.path.join(WS,'libg9g_b368.dll')); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
base=ctypes.CDLL(os.path.join(WS,'opt','base.dll')); d.host_band.argtypes=[P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]; d.host_band.restype=ctypes.c_int; d.host_set_cfg.argtypes=[ctypes.c_int]*5
def run(A,C,w,h,fmt=0,bands=True,level=1,is_bw=0):
    D=A.copy(); Dc=C.copy()
    if bands:
        hb=h//2
        for y in (0,hb):
            bh=hb; cy=(y if fmt==0 else y//2); ch=(bh if fmt==0 else (bh+1)//2)
            d.host_halation(A[y:].ctypes.data,C[cy:cy+ch].ctypes.data,D[y:].ctypes.data,Dc[cy:cy+ch].ctypes.data,w,bh,w,fmt,level,is_bw,y,h)
    else: d.host_halation(A.ctypes.data,C.ctypes.data,D.ctypes.data,Dc.ctypes.data,w,h,w,fmt,level,is_bw,0,h)
    return D,Dc
def dec_fmt0(y,c):
    hh,ww=y.shape; cb=np.repeat(c[:,0::2].astype(np.float32),2,1)[:hh,:ww]; cr=np.repeat(c[:,1::2].astype(np.float32),2,1)[:hh,:ww]; yy=y.astype(np.float32); return np.stack([yy+1.402*cr,yy-0.344136*cb-0.714136*cr,yy+1.772*cb],-1)
w,h=1920,1080; A=np.zeros((h,w),np.uint8); A[440:640,860:1060]=255; C=np.zeros((h,w),np.int8); D,Dc=run(A,C,w,h)
src=dec_fmt0(A,C); out=dec_fmt0(D,Dc)
for dist in (5,20,40):
    dlt=out[540,1060+dist]-src[540,1060+dist]; print('fmt0 d',dist,'delta',np.round(dlt,1).tolist(),'ratio',round(float(dlt[1]/dlt[0]),3),round(float(dlt[2]/dlt[0]),3))
print('core',np.round(out[540,960],1).tolist())
# boundary
yy,xx=np.mgrid[0:h,0:w]
for name,cy in (('above',470),('straddle',540),('below',610)):
    A=np.zeros((h,w),np.uint8); A[(xx-960)**2+(yy-cy)**2<=20*20]=255; Db,_=run(A,C,w,h); Df,_=run(A,C,w,h,bands=False); print('boundary fmt0',name,'maxdiff',int(np.abs(Db.astype(int)-Df.astype(int)).max()))
# grain bit exact 64x48 quick
rng=np.random.default_rng(7); A=np.random.randint(0,256,(48,64),dtype=np.uint8); D1=np.empty_like(A); D2=np.empty_like(A); base.host_set_cfg(0,0,1,0,0); d.host_set_cfg(0,0,1,0,0); base.host_band(A.ctypes.data,D1.ctypes.data,64,48,64,2,1,1234,1); d.host_band(A.ctypes.data,D2.ctypes.data,64,48,64,2,1,1234,1); print('grain bit-exact',np.array_equal(D1,D2))
