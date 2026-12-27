import ctypes, numpy as np, os, sys, glob
sys.path.insert(0, r'D:\19426\MyDocuments\deepseek-harness\default-workspace')
from fullframe_800t import load_ycc
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
files=glob.glob(os.path.join(WS,'card_jpg_b362_halation_test','P1170090.JPG'))+glob.glob(os.path.join(WS,'card_jpg_b362_halation_test','P1170091.JPG'))
for path in files:
    A,C=load_ycc(path); H,W=A.shape; hb=H//2
    for libname in ('libg9g_b371.dll','libg9g_testseam.dll'):
        d=ctypes.CDLL(os.path.join(WS,libname)); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
        for lv in (1,2,3):
            D=A.copy(); Dc=C.copy()
            for row0 in (0,hb): d.host_halation(A[row0:].ctypes.data,C[row0:].ctypes.data,D[row0:].ctypes.data,Dc[row0:].ctypes.data,W,hb,W,0,lv,0,row0,H)
            diff=D.astype(int)-A.astype(int); j=np.abs(np.diff(diff,axis=0)).mean(axis=1)
            print(os.path.basename(path),libname,'lv',lv,'boundary',round(float(j[hb-1]),3),'max',round(float(j.max()),3),'at',int(j.argmax()))
