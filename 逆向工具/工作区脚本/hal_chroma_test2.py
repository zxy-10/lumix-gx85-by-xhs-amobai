import ctypes, os, numpy as np
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'
lib=ctypes.CDLL(os.path.join(WS,'libg9g_host.dll')); P=ctypes.c_void_p
lib.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_int]; lib.host_halation.restype=None
for w,h in ((320,240),(1920,1080),(4592,3448)):
    A=np.full((h,w),16,np.uint8); C=np.zeros((h,w,2),np.int8)
    yy,xx=np.mgrid[0:h,0:w]; m=((xx-w//2)**2+(yy-h//2)**2)<=18*18; A[m]=255
    D=A.copy(); Dc=C.copy()
    lib.host_halation(A.ctypes.data,C.ctypes.data,D.ctypes.data,Dc.ctypes.data,w,h,w,0,2,0,0)
    print(w,h,'Ddiff',int(np.abs(D.astype(int)-A).max()),'Dc max/min',int(Dc.max()),int(Dc.min()),'changed',int((Dc!=C).sum()), 'Y at +20', int(D[h//2,w//2+20]))
    # find max chroma location
    idx=np.unravel_index(np.argmax(Dc[:,:,1]), Dc[:,:,1].shape); print(' maxCr at',idx,'val',Dc[idx[0],idx[1]])
