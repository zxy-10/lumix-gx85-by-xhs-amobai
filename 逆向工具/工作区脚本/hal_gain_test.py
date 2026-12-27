import ctypes, os, numpy as np
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
for name,dll in (('new','libg9g_new.dll'),('gain','opt/gain.dll')):
    d=ctypes.CDLL(os.path.join(WS,dll)); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint,P,P]; d.host_halation.restype=None
    w,h=1920,1080; A=np.full((h,w),16,np.uint8); hc=h//2; C=np.zeros((hc,w),np.int8); yy,xx=np.mgrid[0:h,0:w]; m=((xx-960)**2+(yy-540)**2)<=18*18; A[m]=255
    for lvl in (1,2,3):
        D=A.copy(); Dc=C.copy(); d.host_halation(A.ctypes.data,C.ctypes.data,D.ctypes.data,Dc.ctypes.data,w,h,w,1,lvl,0,0,h,A.ctypes.data,C.ctypes.data)
        print(name,'lvl',lvl,'maxY',int((D.astype(int)-A.astype(int)).max()),'dx20 RGB',end=' ')
        y=int(D[540,980]); cb=int(Dc[270,980]); cr=int(Dc[270,981]); r=y+1.402*cr; g=y-0.344136*cb-0.714136*cr; b=y+1.772*cb; print([round(max(0,min(255,v))) for v in (r,g,b)])
