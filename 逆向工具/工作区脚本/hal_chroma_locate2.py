import ctypes, os, numpy as np
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'
lib=ctypes.CDLL(os.path.join(WS,'libg9g_host.dll')); P=ctypes.c_void_p
lib.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_int]; lib.host_halation.restype=None
w,h=1920,1080; A=np.full((h,w),16,np.uint8); hc=(h+1)//2; C=np.zeros((hc,w,2),np.int8)
yy,xx=np.mgrid[0:h,0:w]; m=((xx-960)**2+(yy-540)**2)<=18*18; A[m]=255
mc=((xx[::2][:hc]-960)**2+(yy[::2][:hc]-540)**2)<=18*18
print('mc shape',mc.shape,'rows nonzero',np.where(mc.any(axis=1))[0][[0,-1]], 'count',mc.sum())
C[mc,1]=30
print('C rows nonzero',np.where(np.abs(C).max(axis=(1,2))>0)[0][[0,-1]])
D=A.copy(); Dc=C.copy()
lib.host_halation(A.ctypes.data,C.ctypes.data,D.ctypes.data,Dc.ctypes.data,w,h,w,1,2,0,0)
dY=D.astype(int)-A.astype(int); dC=Dc.astype(int)-C.astype(int)
print('Y halo rows',np.where(dY.max(axis=1)>0)[0][[0,-1]])
print('C delta rows',np.where(np.abs(dC).max(axis=(1,2))>0)[0][[0,-1]])
# print C at row 270, col 960 and Dc
print('C[270,960]',C[270,960],'Dc[270,960]',Dc[270,960],'C[135,960]',C[135,960],'Dc[135,960]',Dc[135,960])
