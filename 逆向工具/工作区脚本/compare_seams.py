import ctypes, numpy as np, os, sys
sys.path.insert(0, r'D:\19426\MyDocuments\deepseek-harness\default-workspace')
from fullframe_800t import load_ycc
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
A,C=load_ycc(os.path.join(WS,'card_jpg_b362_halation_test','P1170091.JPG')); H,W=A.shape; hb=H//2
for libname in ('libg9g_b371.dll','libg9g_testseam.dll'):
    d=ctypes.CDLL(os.path.join(WS,libname)); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
    D=A.copy(); Dc=C.copy()
    for row0 in (0,hb): d.host_halation(A[row0:].ctypes.data,C[row0:].ctypes.data,D[row0:].ctypes.data,Dc[row0:].ctypes.data,W,hb,W,0,2,0,row0,H)
    diff=D.astype(int)-A.astype(int)
    print(libname)
    for col in (2000,2500,2200,1800):
        v=diff[:,col]; print(' col',col,'around boundary',v[hb-2:hb+3].tolist(),'jump',int(v[hb]-v[hb-1]))
    j=np.abs(np.diff(diff,axis=0)).mean(axis=1); print(' mean boundary',float(j[hb-1]),'max',float(j.max()),'at',int(j.argmax()))
