import ctypes, numpy as np, os, sys
sys.path.insert(0, r'D:\19426\MyDocuments\deepseek-harness\default-workspace')
from fullframe_800t import load_ycc
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
A,C=load_ycc(os.path.join(WS,'card_jpg_b362_halation_test','P1170091.JPG')); H,W=A.shape; hb=H//2
d=ctypes.CDLL(os.path.join(WS,'libg9g_b372.dll')); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
D=A.copy(); Dc=C.copy()
for row0 in (0,hb): d.host_halation(A[row0:].ctypes.data,C[row0:].ctypes.data,D[row0:].ctypes.data,Dc[row0:].ctypes.data,W,hb,W,0,2,0,row0,H)
diff=D.astype(int)-A.astype(int); j=np.abs(np.diff(diff,axis=0)).mean(axis=1)
print('boundary mean jump',round(float(j[hb-1]),3),'max',round(float(j.max()),3),'at',int(j.argmax()))
print('col2000 boundary delta',(diff[hb-2:hb+3,2000]).tolist())
