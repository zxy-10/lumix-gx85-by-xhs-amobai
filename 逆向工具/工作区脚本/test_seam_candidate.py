import ctypes, numpy as np, os, sys
sys.path.insert(0, r'D:\19426\MyDocuments\deepseek-harness\default-workspace')
from fullframe_800t import load_ycc
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
d=ctypes.CDLL(os.path.join(WS,'libg9g_testseam.dll')); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
A,C=load_ycc(os.path.join(WS,'card_jpg_b362_halation_test','P1170091.JPG')); H,W=A.shape; D=A.copy(); Dc=C.copy(); hb=H//2
for row0 in (0,hb): d.host_halation(A[row0:].ctypes.data,C[row0:].ctypes.data,D[row0:].ctypes.data,Dc[row0:].ctypes.data,W,hb,W,0,2,0,row0,H)
diff=D.astype(int)-A.astype(int); j=np.abs(np.diff(diff,axis=0)).mean(axis=1)
print('boundary row jump',float(j[hb-1]),'max mean abs row jump',float(j.max()),'at row',int(j.argmax()),'near boundary top jumps',np.round(j[hb-5:hb+20],2).tolist())
# vertical tube test for no seam
W,H=1920,1080; A=np.zeros((H,W),np.uint8); A[:,900:1020]=255; C=np.zeros((H,W),np.int8); D=A.copy(); Dc=C.copy(); hb=H//2
for row0 in (0,hb): d.host_halation(A[row0:].ctypes.data,C[row0:].ctypes.data,D[row0:].ctypes.data,Dc[row0:].ctypes.data,W,hb,W,0,2,0,row0,H)
print('tube boundary col jumps',[(x,int(D[hb,x])-int(D[hb-1,x])) for x in (1080,1120,1200,1300)])
