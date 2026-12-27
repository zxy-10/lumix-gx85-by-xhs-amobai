import ctypes, os, numpy as np
from PIL import Image
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
base=ctypes.CDLL(os.path.join(WS,'opt','base.dll')); new=ctypes.CDLL(os.path.join(WS,'libg9g_b363.dll'))
for d in (base,new):
    d.host_band.argtypes=[P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]; d.host_band.restype=ctypes.c_int; d.host_set_cfg.argtypes=[ctypes.c_int]*5
res=[]
for w,h in ((64,48),(1920,1080),(4592,3448)):
    rng=np.random.default_rng(w+h); A=(rng.random((h,w))*255).astype(np.uint8); D1=np.empty_like(A); D2=np.empty_like(A)
    for lv in (1,2,3):
        for sz in (0,1,2):
            for cl in (0,1):
                for st in (1,2):
                    base.host_set_cfg(0,sz,cl,0,0); new.host_set_cfg(0,sz,cl,0,0)
                    base.host_band(A.ctypes.data,D1.ctypes.data,w,h,w,lv,cl,1234,st); new.host_band(A.ctypes.data,D2.ctypes.data,w,h,w,lv,cl,1234,st)
                    res.append(np.array_equal(D1,D2))
print('grain bit-exact all:',all(res),len(res))
# small clipped point and human-sized highlights in b363
d=new; d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint,P,P]
def sim(A,C,lvl=2):
    h,w=A.shape; D=A.copy(); Dc=C.copy(); hb=h//2
    for y in (0,hb):
        bh=hb; cy=y//2; d.host_halation(A[y:].ctypes.data,C[cy:cy+(bh+1)//2].ctypes.data,D[y:].ctypes.data,Dc[cy:cy+(bh+1)//2].ctypes.data,w,bh,w,1,lvl,0,y,h,A.ctypes.data,C.ctypes.data)
    dy=D.astype(int)-A.astype(int); return int(dy.max()),float((dy>2).mean())
w,h=1920,1080; yy,xx=np.mgrid[0:h,0:w]; C=np.zeros((h//2,w),np.int8)
for name,mask in (('small255',(xx-960)**2+(yy-540)**2<=6*6),('small251',(xx-960)**2+(yy-540)**2<=6*6),('area230',(xx-960)**2+(yy-540)**2<=100*100),('area200',(xx-960)**2+(yy-540)**2<=100*100)):
    A=np.full((h,w),16,np.uint8); A[mask]=255 if name=='small255' else 251 if name=='small251' else 230 if name=='area230' else 200
    print(name,sim(A,C))
# P1170082 screen
ycc=np.asarray(Image.open(os.path.join(WS,'card_jpg_b360_halation','P1170082.JPG')).convert('YCbCr')); hh,ww=ycc.shape[:2]; A=np.ascontiguousarray(ycc[:,:,0].copy()); C2=np.zeros((hh//2,ww),np.int8); C2[:,0::2]=(ycc[::2,::2,1].astype(np.int16)-128).astype(np.int8); C2[:,1::2]=(ycc[::2,::2,2].astype(np.int16)-128).astype(np.int8)
print('P1170082',sim(A,C2))
