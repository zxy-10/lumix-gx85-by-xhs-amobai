import ctypes, numpy as np
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
d=ctypes.CDLL(WS+r'\libg9g_b368.dll'); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
w,h=1920,1080; A=np.full((h,w),16,np.uint8); A[440:640,860:1060]=235; C=np.zeros((h,w),np.int8); D=A.copy(); Dc=C.copy()
for y in (0,h//2): d.host_halation(A[y:].ctypes.data,C[y:].ctypes.data,D[y:].ctypes.data,Dc[y:].ctypes.data,w,h//2,w,0,1,0,y,h)
for dist in (5,20,40):
    x=1060+dist; x=x-(x%2); print('d',dist,'pair',x,'outY',int(D[540,x]),int(D[540,x+1]),'CbCr',int(Dc[540,x]),int(Dc[540,x+1]))
def dec(y,cb,cr): return (y+1.402*cr, y-0.344136*cb-0.714136*cr, y+1.772*cb)
for dist in (5,20,40):
    x=1060+dist; x=x-(x%2); print('d',dist,'RGB first',np.round(dec(int(D[540,x]),int(Dc[540,x]),int(Dc[540,x+1])),1),'RGB second',np.round(dec(int(D[540,x+1]),int(Dc[540,x]),int(Dc[540,x+1])),1))
