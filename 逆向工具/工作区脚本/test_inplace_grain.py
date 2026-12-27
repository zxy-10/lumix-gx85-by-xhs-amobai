import ctypes, numpy as np, os, sys
sys.path.insert(0, r'D:\19426\MyDocuments\deepseek-harness\default-workspace')
from fullframe_800t import load_ycc
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
lib=ctypes.CDLL(os.path.join(WS,'libg9g_b372.dll'))
lib.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
lib.host_set_cfg.argtypes=[ctypes.c_int]*5
lib.host_band.argtypes=[P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
lib.host_chroma.argtypes=[P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint]
A,C=load_ycc(os.path.join(WS,'card_jpg_b362_halation_test','P1170091.JPG')); H,W=A.shape; hb=H//2
# haloed D
D=A.copy(); Dc=C.copy()
for row0 in (0,hb): lib.host_halation(A[row0:].ctypes.data,C[row0:].ctypes.data,D[row0:].ctypes.data,Dc[row0:].ctypes.data,W,hb,W,0,2,0,row0,H)
lib.host_set_cfg(0,1,1,0,0)
# current path: grain D->A, chroma D,Dc->Ac, copy back
A1=A.copy(); Ac1=C.copy(); D1=D.copy(); Dc1=Dc.copy()
lib.host_band(D1.ctypes.data,A1.ctypes.data,W,H,W,2,3,1234,1)
lib.host_chroma(D1.ctypes.data,Dc1.ctypes.data,Ac1.ctypes.data,W,H,W,0,2,3,1234)
# in-place
D2=D.copy(); Dc2=Dc.copy()
lib.host_band(D2.ctypes.data,D2.ctypes.data,W,H,W,2,3,1234,1)
lib.host_chroma(D2.ctypes.data,Dc2.ctypes.data,Dc2.ctypes.data,W,H,W,0,2,3,1234)
print('Y equal',np.array_equal(A1,D2),'C equal',np.array_equal(Ac1,Dc2))
if not np.array_equal(A1,D2): print('Y diff',np.abs(A1.astype(int)-D2.astype(int)).max())
if not np.array_equal(Ac1,Dc2): print('C diff',np.abs(Ac1.astype(int)-Dc2.astype(int)).max())
