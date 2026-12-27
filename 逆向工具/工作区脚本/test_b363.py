import ctypes, os, numpy as np
from PIL import Image
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
d=ctypes.CDLL(os.path.join(WS,'libg9g_b363.dll')); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint,P,P]
srcdir=os.path.join(WS,'card_jpg_b362_halation_test')
def rgb(y,cbytes):
    hh,ww=y.shape; cb=cbytes[:,0::2].astype(np.float32); cr=cbytes[:,1::2].astype(np.float32); cb=np.repeat(np.repeat(cb,2,0),2,1)[:hh,:ww]; cr=np.repeat(np.repeat(cr,2,0),2,1)[:hh,:ww]; yy=y.astype(np.float32)
    return np.clip(np.stack([yy+1.402*cr,yy-0.344136*cb-0.714136*cr,yy+1.772*cb],-1),0,255).astype(np.uint8)
for n in ('P1170090.JPG','P1170091.JPG','P1170092.JPG'):
    ycc=np.asarray(Image.open(os.path.join(srcdir,n)).convert('YCbCr')); h,w=ycc.shape[:2]; A=np.ascontiguousarray(ycc[:,:,0].copy()); C=np.zeros((h//2,w),np.int8); C[:,0::2]=(ycc[::2,::2,1].astype(np.int16)-128).astype(np.int8); C[:,1::2]=(ycc[::2,::2,2].astype(np.int16)-128).astype(np.int8)
    D=A.copy(); Dc=C.copy(); hb=h//2
    for y in (0,hb):
        bh=hb; cy=y//2; d.host_halation(A[y:].ctypes.data,C[cy:cy+(bh+1)//2].ctypes.data,D[y:].ctypes.data,Dc[cy:cy+(bh+1)//2].ctypes.data,w,bh,w,1,2,0,y,h,A.ctypes.data,C.ctypes.data)
    dy=D.astype(int)-A.astype(int); print(n,'maxYadd',int(dy.max()),'frac>2',round(float((dy>2).mean()),3))
    Image.fromarray(rgb(D,Dc)).resize((1400,int(1400*h/w))).save(os.path.join(WS,f'b363_{n[5:8]}.jpg'),quality=88)
# Full vs 2-band identity with lights crossing center
w,h=4592,3448; A=np.full((h,w),16,np.uint8); C=np.zeros((h//2,w),np.int8); yy,xx=np.mgrid[0:h,0:w]
for cx,cy,r in ((w//2,h//2-20,25),(w//3,h//3,20),(w//2,h//2+60,30),(w*3//4,h*3//4,25)): A[((xx-cx)**2+(yy-cy)**2)<=r*r]=255
Df=A.copy(); Cf=C.copy(); d.host_halation(A.ctypes.data,C.ctypes.data,Df.ctypes.data,Cf.ctypes.data,w,h,w,1,2,0,0,h,A.ctypes.data,C.ctypes.data)
Db=A.copy(); Cb=C.copy(); hb=h//2
for y in (0,hb):
    bh=hb; cy=y//2; d.host_halation(A[y:].ctypes.data,C[cy:cy+(bh+1)//2].ctypes.data,Db[y:].ctypes.data,Cb[cy:cy+(bh+1)//2].ctypes.data,w,bh,w,1,2,0,y,h,A.ctypes.data,C.ctypes.data)
print('full-vs-band Y',int(np.abs(Df.astype(int)-Db.astype(int)).max()),'C',int(np.abs(Cf.astype(int)-Cb.astype(int)).max()),'maxY',int((Df.astype(int)-A.astype(int)).max()))
# Hybrid: A differs from full source in-band, but bottom light exists only in full source; top band should still get its upward halo
w2,h2=1920,1080; full=np.full((h2,w2),16,np.uint8); yy,xx=np.mgrid[0:h2,0:w2]; full[((xx-960)**2+(yy-620)**2)<=20*20]=255  # light below center
full[((xx-400)**2+(yy-250)**2)<=15*15]=255  # light top
Atop=full[0:540].copy(); Atop=(np.clip(Atop.astype(np.int16)+1,0,255)).astype(np.uint8)  # A differs slightly
C2=np.zeros((h2//2,w2),np.int8); D2=Atop.copy(); Dc2=C2[:270].copy()
d.host_halation(Atop.ctypes.data,C2[:270].ctypes.data,D2.ctypes.data,Dc2.ctypes.data,w2,540,w2,1,2,0,0,h2,full.ctypes.data,C2.ctypes.data)
dy2=D2.astype(int)-Atop.astype(int); print('hybrid top band: Yadd near bottom light',int(dy2[480:540,920:1000].max()),'global max',int(dy2.max()))
# Fallback full_y null both bands
D3=A.copy(); C3=C.copy()
for y in (0,hb):
    bh=hb; cy=y//2; d.host_halation(A[y:].ctypes.data,C[cy:cy+(bh+1)//2].ctypes.data,D3[y:].ctypes.data,C3[cy:cy+(bh+1)//2].ctypes.data,w,bh,w,1,2,0,y,h,0,0)
print('fallback maxY',int((D3.astype(int)-A.astype(int)).max()))
