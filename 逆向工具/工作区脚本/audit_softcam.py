import ctypes, os, numpy as np
from PIL import Image
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
d=ctypes.CDLL(os.path.join(WS,'libg9g_softcam.dll')); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]; d.host_halation.restype=None; d.host_work.restype=ctypes.c_uint
base=ctypes.CDLL(os.path.join(WS,'opt','base.dll')); d.host_band.argtypes=[P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]; d.host_band.restype=ctypes.c_int; base.host_band.argtypes=d.host_band.argtypes; base.host_band.restype=ctypes.c_int; d.host_set_cfg.argtypes=[ctypes.c_int]*5; base.host_set_cfg.argtypes=d.host_set_cfg.argtypes
def run(A,C,w,h,fmt=1,level=1,bands=True,is_bw=0):
    D=A.copy(); Dc=C.copy()
    if bands:
        hb=h//2
        for y in (0,hb):
            bh=hb; cy=(y if fmt==0 else y//2); ch=(bh if fmt==0 else (bh+1)//2)
            d.host_halation(A[y:].ctypes.data,C[cy:cy+ch].ctypes.data,D[y:].ctypes.data,Dc[cy:cy+ch].ctypes.data,w,bh,w,fmt,level,is_bw,y,h)
    else: d.host_halation(A.ctypes.data,C.ctypes.data,D.ctypes.data,Dc.ctypes.data,w,h,w,fmt,level,is_bw,0,h)
    return D,Dc
def dec(Y,Cc):
    hh,ww=Y.shape; cb=Cc[:,0::2].astype(np.float32); cr=Cc[:,1::2].astype(np.float32); cb=np.repeat(np.repeat(cb,2,0),2,1)[:hh,:ww]; cr=np.repeat(np.repeat(cr,2,0),2,1)[:hh,:ww]; Yf=Y.astype(np.float32); return np.stack([Yf+1.402*cr,Yf-0.344136*cb-0.714136*cr,Yf+1.772*cb],-1)
w,h=1920,1080; yy,xx=np.mgrid[0:h,0:w]; C=np.zeros((h//2,w),np.int8); rad=np.sqrt((xx-960)**2+(yy-540)**2).astype(int)
# black + 200 block: write YCbCr block white
A=np.full((h,w),16,np.uint8); A[440:640,860:1060]=235; Cc=np.zeros((h//2,w),np.int8); Cc[:,0::2]=0; Cc[:,1::2]=0
# use full-frame Y 235/CbCr0 -> RGB ~? decoder; ratio measure from YCbCr converted RGB delta
D,Dc=run(A,Cc,w,h); src=dec(A,Cc); out=dec(D,Dc); delta=out-src
for dist in (5,20,40,60,100):
    x=1060+dist; pix=out[540,x]; basep=src[540,x]; dlt=pix-basep
    print('d',dist,'out',np.round(pix,1).tolist(),'delta',np.round(dlt,1).tolist(),'ratio',round(float(dlt[1]/dlt[0]),3) if dlt[0]>0 else None,round(float(dlt[2]/dlt[0]),3) if dlt[0]>0 else None)
print('point max Ydelta',int((D.astype(int)-A.astype(int)).max()))
# photo
ycc=np.asarray(Image.open(os.path.join(WS,'card_jpg_b362_halation_test','P1170091.JPG')).convert('YCbCr')); hh,ww=ycc.shape[:2]; A2=np.ascontiguousarray(ycc[:,:,0].copy()); C2=np.zeros((hh//2,ww),np.int8); C2[:,0::2]=(ycc[::2,::2,1].astype(np.int16)-128).astype(np.int8); C2[:,1::2]=(ycc[::2,::2,2].astype(np.int16)-128).astype(np.int8); D2,Dc2=run(A2,C2,ww,hh); dy=D2.astype(int)-A2.astype(int); print('photo maxYdelta',int(dy.max()),'frac>2',round(float((dy>2).mean()),3)); img=Image.fromarray(np.clip(dec(D2,Dc2),0,255).astype(np.uint8)); img.resize((1400,int(1400*hh/ww))).save(os.path.join(WS,'softcam_photo.jpg'),quality=86)
# boundary and band compare
for name,cy in (('above',470),('straddle',540),('below',610)):
    A=np.full((h,w),16,np.uint8); A[(xx-960)**2+(yy-cy)**2<=20*20]=235; Db,_=run(A,Cc,w,h); Df,_=run(A,Cc,w,h,bands=False); print('boundary',name,'maxdiff',int(np.abs(Db.astype(int)-Df.astype(int)).max()))
# grain bit exact
for ww2,hh2 in ((64,48),(1920,1080)):
    rng=np.random.default_rng(ww2+hh2); A=(rng.random((hh2,ww2))*255).astype(np.uint8); D1=np.empty_like(A); D2=np.empty_like(A)
    for lv in (1,2,3):
        for sz in (0,1,2):
            for cl in (0,1):
                base.host_set_cfg(0,sz,cl,0,0); d.host_set_cfg(0,sz,cl,0,0); base.host_band(A.ctypes.data,D1.ctypes.data,ww2,hh2,ww2,lv,cl,1234,1); d.host_band(A.ctypes.data,D2.ctypes.data,ww2,hh2,ww2,lv,cl,1234,1); assert np.array_equal(D1,D2)
print('grain bit-exact ok')
print('work',d.host_work())
