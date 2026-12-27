import ctypes, numpy as np, os, sys
sys.path.insert(0, r'D:\19426\MyDocuments\deepseek-harness\default-workspace')
from fullframe_800t import load_ycc
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
d=ctypes.CDLL(os.path.join(WS,'libg9g_b371.dll')); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
A,C=load_ycc(os.path.join(WS,'card_jpg_b362_halation_test','P1170091.JPG')); H,W=A.shape; D=A.copy(); Dc=C.copy(); hb=H//2
for row0 in (0,hb):
    d.host_halation(A[row0:].ctypes.data,C[row0:].ctypes.data,D[row0:].ctypes.data,Dc[row0:].ctypes.data,W,hb,W,0,2,0,row0,H)
# rows near boundary, average halo delta over columns with signal
for col in (1000,1500,2000,2500,3000):
    v=D[:,col].astype(int); src=A[:,col].astype(int); diff=v-src
    print('col',col,'boundary y',hb-2,hb+2,'delta',diff[hb-2:hb+3].tolist(),'jump at boundary',int(diff[hb]-diff[hb-1]),'max row jump in image',int(np.abs(np.diff(diff)).max()))
# Find largest horizontal discontinuity in halo delta near middle rows
diff=D.astype(int)-A.astype(int)
j=np.abs(np.diff(diff,axis=0)).mean(axis=1)
print('max mean abs row jump',float(j.max()),'at row',int(j.argmax()),'boundary row jump',float(j[hb-1]),'median',float(np.median(j)))
