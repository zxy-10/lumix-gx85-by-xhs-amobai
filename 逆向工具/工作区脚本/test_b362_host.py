import ctypes, os, numpy as np
from PIL import Image
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
d=ctypes.CDLL(os.path.join(WS,'libg9g_b362.dll'))
d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint,P,P]
# real photo
ycbcr=np.asarray(Image.open(os.path.join(WS,'card_jpg_b360_halation','P1170082.JPG')).convert('YCbCr')); h,w=ycbcr.shape[:2]; A=np.ascontiguousarray(ycbcr[:,:,0].copy()); hc=(h+1)//2; C=np.zeros((hc,w),np.int8); C[:,0::2]=(ycbcr[::2,::2,1].astype(np.int16)-128).astype(np.int8); C[:,1::2]=(ycbcr[::2,::2,2].astype(np.int16)-128).astype(np.int8)
def rgb(y,cbytes):
    hh,ww=y.shape; cb=cbytes[:,0::2].astype(np.float32); cr=cbytes[:,1::2].astype(np.float32); cb=np.repeat(np.repeat(cb,2,0),2,1)[:hh,:ww]; cr=np.repeat(np.repeat(cr,2,0),2,1)[:hh,:ww]; yy=y.astype(np.float32)
    return np.clip(np.stack([yy+1.402*cr,yy-0.344136*cb-0.714136*cr,yy+1.772*cb],-1),0,255).astype(np.uint8)
for name,fullmode in (('full',1),('fallback',0)):
    D=A.copy(); Dc=C.copy(); hb=h//2
    for y in (0,hb):
        bh=hb; cy=y//2
        fy=A.ctypes.data if fullmode else 0
        d.host_halation(A[y:].ctypes.data,C[cy:cy+(bh+1)//2].ctypes.data,D[y:].ctypes.data,Dc[cy:cy+(bh+1)//2].ctypes.data,w,bh,w,1,1,0,y,h,fy,0 if not fullmode else C.ctypes.data)
    dy=D.astype(int)-A.astype(int); print('real',name,'Yadd mean',round(float(dy.mean()),4),'max',int(dy.max()),'frac>2',round(float((dy>2).mean()),4))
    if name=='full': Image.fromarray(rgb(D,Dc)).resize((1400,int(1400*h/w))).save(os.path.join(WS,'hal_real_b362.jpg'),quality=88)
# synthetic: bright 230 area + clipped 255 lights
ws,hs=1920,1080; As=np.full((hs,ws),16,np.uint8); Cs=np.zeros((hs//2,ws),np.int8); yy,xx=np.mgrid[0:hs,0:ws]
As[((xx-400)**2+(yy-300)**2)<=100*100]=230   # large moderate bright area
As[((xx-960)**2+(yy-540)**2)<=18*18]=255     # clipped light
As[((xx-1400)**2+(yy-700)**2)<=20*20]=255
D=As.copy(); Dc=Cs.copy()
for y in (0,hs//2):
    bh=hs//2; cy=y//2; d.host_halation(As[y:].ctypes.data,Cs[cy:cy+(bh+1)//2].ctypes.data,D[y:].ctypes.data,Dc[cy:cy+(bh+1)//2].ctypes.data,ws,bh,ws,1,2,0,y,hs,As.ctypes.data,Cs.ctypes.data)
dy=D.astype(int)-As.astype(int); print('syn mixed: Yadd>2 at 230 area',int((dy[200:400,300:500]>2).sum()),'near clipped',int((dy[500:600,900:1000]>2).sum()),'max',int(dy.max()))
# mismatch fallback: full_y=garbage that differs
Dg=A.copy(); Dcg=C.copy(); hb=h//2; garbage=np.full_like(A,255)
for y in (0,hb):
    bh=hb; cy=y//2; d.host_halation(A[y:].ctypes.data,C[cy:cy+(bh+1)//2].ctypes.data,Dg[y:].ctypes.data,Dcg[cy:cy+(bh+1)//2].ctypes.data,w,bh,w,1,1,0,y,h,garbage.ctypes.data,C.ctypes.data)
dyg=Dg.astype(int)-A.astype(int); print('mismatch fallback maxYadd',int(dyg.max()),'mean',round(float(dyg.mean()),4))
