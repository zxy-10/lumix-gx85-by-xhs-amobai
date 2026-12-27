import ctypes, os, numpy as np
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
d=ctypes.CDLL(os.path.join(WS,'libg9g_b362.dll')); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint,P,P]
w,h=1920,1080; yy,xx=np.mgrid[0:h,0:w]
for val in (230,236,240,245,251,255):
    A=np.full((h,w),16,np.uint8); C=np.zeros((h//2,w),np.int8)
    A[((xx-960)**2+(yy-540)**2)<=120*120]=val
    D=A.copy(); Dc=C.copy(); hb=h//2
    for y in (0,hb):
        bh=hb; cy=y//2
        d.host_halation(A[y:].ctypes.data,C[cy:cy+(bh+1)//2].ctypes.data,D[y:].ctypes.data,Dc[cy:cy+(bh+1)//2].ctypes.data,w,bh,w,1,2,0,y,h,A.ctypes.data,C.ctypes.data)
    dy=D.astype(int)-A.astype(int); print('val',val,'maxYadd',int(dy.max()),'frac>2',round(float((dy>2).mean()),4),'maxCr',int(Dc[:,1::2].max()))
