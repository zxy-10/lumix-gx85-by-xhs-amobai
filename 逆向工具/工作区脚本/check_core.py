import ctypes, numpy as np
P=ctypes.c_void_p; d=ctypes.CDLL(r'D:\19426\MyDocuments\deepseek-harness\default-workspace\libg9g_b368.dll'); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
w,h=1920,1080; A=np.full((h,w),16,np.uint8); A[440:640,860:1060]=235; C=np.zeros((h//2,w),np.int8); D=A.copy(); Dc=C.copy()
for y in (0,h//2): d.host_halation(A[y:].ctypes.data,C[y//2:y//2+((h//2)+1)//2].ctypes.data,D[y:].ctypes.data,Dc[y//2:y//2+((h//2)+1)//2].ctypes.data,w,h//2,w,1,1,0,y,h)
def dec(y,c):
    cb=np.repeat(np.repeat(c[:,0::2].astype(np.float32),2,0),2,1)[:h,:w]; cr=np.repeat(np.repeat(c[:,1::2].astype(np.float32),2,0),2,1)[:h,:w]; yy=y.astype(np.float32); return np.stack([yy+1.402*cr,yy-0.344136*cb-0.714136*cr,yy+1.772*cb],-1)
print('core y,cb,cr',int(D[540,960]),int(Dc[270,960]),int(Dc[270,961]))
print('core rgb',np.round(dec(D,Dc)[540,960],1))
