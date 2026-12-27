import ctypes, numpy as np
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
d=ctypes.CDLL(WS+r'\libg9g_b368.dll'); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
w,h=1920,1080; A=np.full((h,w),16,np.uint8); A[440:640,860:1060]=235; C=np.zeros((h,w),np.int8); D=A.copy(); Dc=C.copy()
for y in (0,h//2): d.host_halation(A[y:].ctypes.data,C[y:].ctypes.data,D[y:].ctypes.data,Dc[y:].ctypes.data,w,h//2,w,0,1,0,y,h)
def dec(y,c):
    cb=np.repeat(np.repeat(c[:,0::2].astype(np.float32),2,0),2,1)[:h,:w]; cr=np.repeat(np.repeat(c[:,1::2].astype(np.float32),2,0),2,1)[:h,:w]; yy=y.astype(np.float32); return np.stack([yy+1.402*cr,yy-0.344136*cb-0.714136*cr,yy+1.772*cb],-1)
print('fmt0 core YCbCr',int(D[540,960]),int(Dc[540,960]),int(Dc[540,961]))
print('fmt0 core RGB',np.round(dec(D,Dc)[540,960],1))
print('fmt0 d5 RGBdelta',np.round(dec(D,Dc)[540,1065]-dec(A,C)[540,1065],1).tolist())
print('fmt0 maxYdelta',int((D.astype(int)-A.astype(int)).max()))
