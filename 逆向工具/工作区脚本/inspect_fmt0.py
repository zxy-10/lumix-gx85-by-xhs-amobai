import ctypes, numpy as np
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
d=ctypes.CDLL(WS+r'\libg9g_b368.dll'); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
w,h=1920,1080; A=np.full((h,w),16,np.uint8); A[440:640,860:1060]=235; C=np.zeros((h,w),np.int8); D=A.copy(); Dc=C.copy()
for y in (0,h//2): d.host_halation(A[y:].ctypes.data,C[y:].ctypes.data,D[y:].ctypes.data,Dc[y:].ctypes.data,w,h//2,w,0,1,0,y,h)
for dist in (5,20,40):
    x=1060+dist; print('d',dist,'in',int(A[540,x]),int(C[540,x]),int(C[540,x+1]),'out',int(D[540,x]),int(Dc[540,x]),int(Dc[540,x+1]))
C1=np.zeros((h//2,w),np.int8); D1=A.copy(); Dc1=C1.copy()
for y in (0,h//2): d.host_halation(A[y:].ctypes.data,C1[y//2:y//2+((h//2)+1)//2].ctypes.data,D1[y:].ctypes.data,Dc1[y//2:y//2+((h//2)+1)//2].ctypes.data,w,h//2,w,1,1,0,y,h)
for dist in (5,20,40):
    x=1060+dist; print('fmt1 d',dist,'outY',int(D1[540,x]),'c',int(Dc1[270,x]),int(Dc1[270,x+1]))
