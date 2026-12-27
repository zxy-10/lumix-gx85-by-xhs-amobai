import ctypes, os, numpy as np
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'
lib=ctypes.CDLL(os.path.join(WS,'libg9g_host.dll')); P=ctypes.c_void_p
lib.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_int]; lib.host_halation.restype=None
w,h=320,240; A=np.full((h,w),16,np.uint8); C=np.zeros((h,w,2),np.int8)
yy,xx=np.mgrid[0:h,0:w]; m=((xx-160)**2+(yy-120)**2)<=8*8; A[m]=255; C[m,1]=40; C[m,0]=-10
D=A.copy(); Dc=C.copy(); Dst=D.copy()
lib.host_halation(A.ctypes.data,C.ctypes.data,D.ctypes.data,Dc.ctypes.data,w,h,w,0,3,0,0)
print('Dmax',D.max(),'Ddiff',int(np.abs(D.astype(int)-A).max()),'Dc max/min',Dc.max(),Dc.min(),'changed',int((Dc!=C).sum()))
print('at (120,180):',D[120,180],Dc[120,180], 'src',A[120,180],C[120,180])
