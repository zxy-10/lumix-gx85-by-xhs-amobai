import ctypes, numpy as np, os
from PIL import Image
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
d=ctypes.CDLL(os.path.join(WS,'libg9g_b371.dll')); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
W,H=1920,1080; A=np.zeros((H,W),np.uint8); A[:,900:1020]=255; C=np.zeros((H,W),np.int8)
D=A.copy(); Dc=C.copy(); hb=H//2
for row0 in (0,hb):
    d.host_halation(A[row0:].ctypes.data,C[row0:].ctypes.data,D[row0:].ctypes.data,Dc[row0:].ctypes.data,W,hb,W,0,2,0,row0,H)
# inspect output Y in halo columns; find row jumps near boundary
for col in (1080,1120,1200,1300,1400,1500):
    v=D[:,col].astype(int)
    dif=np.diff(v)
    # boundary and max jump
    jump=v[hb]-v[hb-1]
    print('col',col,'y hb-2..hb+2',v[hb-2:hb+3].tolist(),'boundary jump',int(jump),'max abs row jump',int(np.abs(dif).max()))
Image.fromarray(D).save(os.path.join(WS,'b371_banded_vertical_tube.png'))
