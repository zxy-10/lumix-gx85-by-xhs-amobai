import ctypes, os, numpy as np
from PIL import Image
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
d=ctypes.CDLL(os.path.join(WS,'libg9g_b365.dll'))
d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
d.host_band.argtypes=[P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]; d.host_band.restype=ctypes.c_int; d.host_set_cfg.argtypes=[ctypes.c_int]*5
base=ctypes.CDLL(os.path.join(WS,'opt','base.dll')); base.host_band.argtypes=d.host_band.argtypes; base.host_band.restype=ctypes.c_int; base.host_set_cfg.argtypes=d.host_set_cfg.argtypes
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
w,h=1920,1080; yy,xx=np.mgrid[0:h,0:w]; C=np.zeros((h//2,w),np.int8)
for name,cy in (('above',470),('below',610),('straddle',540),('above+near',525)):
    A=np.full((h,w),16,np.uint8); A[(xx-960)**2+(yy-cy)**2<=20*20]=255
    Db,_=run(A,C,w,h); Df,_=run(A,C,w,h,bands=False)
    rm=np.array([int((Db[y].astype(int)-A[y].astype(int)).max()) for y in range(h)])
    jumps=sorted([(y,abs(int(rm[y])-int(rm[y-1]))) for y in range(500,620)],key=lambda t:-t[1])[:3]
    print(name,'maxdiff',int(np.abs(Db.astype(int)-Df.astype(int)).max()),'top jumps',jumps,'rows535-545',[int(rm[y]) for y in range(535,546,2)])
# photos
for n in ('P1170090.JPG','P1170091.JPG','P1170092.JPG'):
    ycc=np.asarray(Image.open(os.path.join(WS,'card_jpg_b362_halation_test',n)).convert('YCbCr')); hh,ww=ycc.shape[:2]; A=np.ascontiguousarray(ycc[:,:,0].copy()); C2=np.zeros((hh//2,ww),np.int8); C2[:,0::2]=(ycc[::2,::2,1].astype(np.int16)-128).astype(np.int8); C2[:,1::2]=(ycc[::2,::2,2].astype(np.int16)-128).astype(np.int8)
    D,_=run(A,C2,ww,hh); dy=D.astype(int)-A.astype(int); print(n,'maxYadd',int(dy.max()),'frac>2',round(float((dy>2).mean()),3))
for (w,h) in ((4592,4592),(3448,4310),(3448,3448),(640,480)):
    yy,xx=np.mgrid[0:h,0:w]; A=np.full((h,w),16,np.uint8); A[(xx-w//2)**2+(yy-h//2)**2<=(min(w,h)//40)**2]=255; C=np.zeros((h//2,w),np.int8)
    Db,_=run(A,C,w,h); Df,_=run(A,C,w,h,bands=False); dy=np.abs(Db.astype(int)-Df.astype(int)); print('size',w,h,'maxdiff',int(dy.max()),'brows',int(dy[h//2-1].max()),int(dy[h//2].max()))
