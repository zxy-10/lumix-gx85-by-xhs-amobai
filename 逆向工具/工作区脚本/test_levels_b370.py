import ctypes, numpy as np
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
d=ctypes.CDLL(WS+r'\libg9g_b370.dll'); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
w,h=1920,1080; A=np.zeros((h,w),np.uint8); A[440:640,860:1060]=255; C=np.zeros((h,w),np.int8)
for lv in (0,1,2,3):
    D=A.copy(); Dc=C.copy()
    if lv>0:
        for y in (0,h//2): d.host_halation(A[y:].ctypes.data,C[y:].ctypes.data,D[y:].ctypes.data,Dc[y:].ctypes.data,w,h//2,w,0,lv,0,y,h)
    print('level',lv,'maxYdelta',int((D.astype(int)-A.astype(int)).max()),'coreY',int(D[540,960]),'d10Y',int(D[540,1070])-int(A[540,1070]))
