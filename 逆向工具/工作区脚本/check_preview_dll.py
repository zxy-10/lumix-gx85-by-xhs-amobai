import ctypes, os, numpy as np
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
d=ctypes.CDLL(os.path.join(WS,'libg9g_preview.dll')); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
w,h=1920,1080; yy,xx=np.mgrid[0:h,0:w]; C=np.zeros((h//2,w),np.int8); rad=np.sqrt((xx-960)**2+(yy-540)**2).astype(int); A=np.full((h,w),16,np.uint8); A[rad<=8]=255
D=A.copy(); Dc=C.copy(); hb=h//2
for y0 in (0,hb): d.host_halation(A[y0:].ctypes.data,C[y0//2:y0//2+(hb+1)//2].ctypes.data,D[y0:].ctypes.data,Dc[y0//2:y0//2+(hb+1)//2].ctypes.data,w,hb,w,1,2,0,y0,h)
print('point max',int((D.astype(int)-A.astype(int)).max()))
