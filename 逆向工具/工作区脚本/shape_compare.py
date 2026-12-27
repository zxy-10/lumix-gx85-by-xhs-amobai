import ctypes, os, numpy as np
from PIL import Image
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
w,h=1920,1080; yy,xx=np.mgrid[0:h,0:w]; C=np.zeros((h//2,w),np.int8); A=np.full((h,w),16,np.uint8); A[(xx-960)**2+(yy-540)**2<=8*8]=255
for name,dll,r0 in (('ring3_B','opt/ring3_B.dll',80),('ring2_o2i1','opt/ring2_o2i1_noscr.dll',80),('ring2_o1i1','opt/ring2_o1i1_noscr.dll',80),('b367','libg9g_b367.dll',80)):
    d=ctypes.CDLL(os.path.join(WS,dll)); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
    D=A.copy(); Dc=C.copy(); hb=h//2
    for y in (0,hb):
        bh=hb; d.host_halation(A[y:].ctypes.data,C[y//2:y//2+(bh+1)//2].ctypes.data,D[y:].ctypes.data,Dc[y//2:y//2+(bh+1)//2].ctypes.data,w,bh,w,1,2,0,y,h)
    dy=D.astype(int)-A.astype(int)
    crop=dy[540-r0:540+r0,960-r0:960+r0]; crop=np.clip(crop*8,0,255).astype(np.uint8)
    Image.fromarray(crop).resize((480,480),Image.Resampling.NEAREST).save(os.path.join(WS,f'shape_{name}.png'))
    print(name,'max',int(dy.max()))
