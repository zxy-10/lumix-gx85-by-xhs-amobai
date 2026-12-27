import ctypes, os, numpy as np
from PIL import Image
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
d=ctypes.CDLL(os.path.join(WS,'libg9g_b363.dll')); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint,P,P]
ycc=np.asarray(Image.open(os.path.join(WS,'card_jpg_b363_halation_test','P1170094.JPG')).convert('YCbCr')); h,w=ycc.shape[:2]; A=np.ascontiguousarray(ycc[:,:,0].copy()); C=np.zeros((h//2,w),np.int8); C[:,0::2]=(ycc[::2,::2,1].astype(np.int16)-128).astype(np.int8); C[:,1::2]=(ycc[::2,::2,2].astype(np.int16)-128).astype(np.int8)
hb=h//2
def run(full,label):
    D=A.copy(); Dc=C.copy()
    for y in (0,hb):
        bh=hb; cy=y//2
        d.host_halation(A[y:].ctypes.data,C[cy:cy+(bh+1)//2].ctypes.data,D[y:].ctypes.data,Dc[cy:cy+(bh+1)//2].ctypes.data,w,bh,w,1,2,0,y,h,full.ctypes.data,C.ctypes.data)
    dy=D.astype(int)-A.astype(int); prof=dy.mean(axis=1)
    print(label,'maxY',int(dy.max()),'rows 1700-1730',round(float(prof[1700]),1),round(float(prof[1710]),1),round(float(prof[1720]),1),round(float(prof[1723]),1),'| 1724-1760',round(float(prof[1724]),1),round(float(prof[1730]),1),round(float(prof[1740]),1),round(float(prof[1760]),1),'1800',round(float(prof[1800]),1))
run(A,'full=A')
for k in (1.2,1.5,2.0,3.0):
    run(np.clip(A.astype(np.float32)*k,0,255).astype(np.uint8),f'full=A*{k}')
run(np.clip(A.astype(np.int16)+40,0,255).astype(np.uint8),'full=A+40')
run(np.full_like(A,255),'full=255')
# full = current image shifted down/up by 1724 rows (i.e., wrong half)
f=np.empty_like(A); f[:hb]=A[hb:]; f[hb:]=A[:hb]; run(f,'full=swap halves')
