import ctypes, os, numpy as np
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
lib=ctypes.CDLL(os.path.join(WS,'libg9g_new.dll')); lib.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint,P,P]
w,h=4592,3448; A=np.full((h,w),16,np.uint8); hc=h//2; C=np.zeros((hc,w),np.int8); yy,xx=np.mgrid[0:h,0:w]
for cx,cy in ((w//3,h//4),(w//2,h//2+40),(w*3//4,h*3//4)):
    m=((xx-cx)**2+(yy-cy)**2)<=25*25; A[m]=255
for lvl in (1,2,3):
    Df=A.copy(); Cf=C.copy(); Db=A.copy(); Cb=C.copy()
    lib.host_halation(A.ctypes.data,C.ctypes.data,Df.ctypes.data,Cf.ctypes.data,w,h,w,1,lvl,0,0,h,A.ctypes.data,C.ctypes.data)
    # two worker bands (H/2 = 1724, even)
    y=0
    while y<h:
        bh=min(h//2,h-y); cy=y//2; ch=(bh+1)//2
        lib.host_halation(A[y:].ctypes.data,C[cy:cy+ch].ctypes.data,Db[y:].ctypes.data,Cb[cy:cy+ch].ctypes.data,w,bh,w,1,lvl,0,y,h,A.ctypes.data,C.ctypes.data)
        y+=bh
    print('lvl',lvl,'full-vs-band Y',int(np.abs(Df.astype(int)-Db.astype(int)).max()),'C',int(np.abs(Cf.astype(int)-Cb.astype(int)).max()),'maxY',int((Df.astype(int)-A.astype(int)).max()))
