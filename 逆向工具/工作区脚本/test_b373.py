import ctypes, numpy as np, os, sys
sys.path.insert(0, r'D:\19426\MyDocuments\deepseek-harness\default-workspace')
from fullframe_800t import load_ycc
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
A,C=load_ycc(os.path.join(WS,'card_jpg_b362_halation_test','P1170091.JPG')); H,W=A.shape; hb=H//2
d=ctypes.CDLL(os.path.join(WS,'libg9g_b373.dll')); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
D=A.copy(); Dc=C.copy()
for row0 in (0,hb): d.host_halation(A[row0:].ctypes.data,C[row0:].ctypes.data,D[row0:].ctypes.data,Dc[row0:].ctypes.data,W,hb,W,0,2,0,row0,H)
diff=D.astype(int)-A.astype(int); j=np.abs(np.diff(diff,axis=0)).mean(axis=1)
print('seam boundary',round(float(j[hb-1]),4),'max',round(float(j.max()),4))
# vertical tube
W,H=1920,1080; A2=np.zeros((H,W),np.uint8); A2[:,900:1020]=255; C2=np.zeros((H,W),np.int8); D2=A2.copy(); Dc2=C2.copy()
for row0 in (0,H//2): d.host_halation(A2[row0:].ctypes.data,C2[row0:].ctypes.data,D2[row0:].ctypes.data,Dc2[row0:].ctypes.data,W,H//2,W,0,2,0,row0,H)
print('tube rows equal at col 1120',bool(np.all(D2[100:980,1120]==D2[100,1120])))
