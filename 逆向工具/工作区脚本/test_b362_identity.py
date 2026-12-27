import ctypes, os, numpy as np
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
d=ctypes.CDLL(os.path.join(WS,'libg9g_b362.dll')); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint,P,P]
w,h=4592,3448; A=np.full((h,w),16,np.uint8); C=np.zeros((h//2,w),np.int8); yy,xx=np.mgrid[0:h,0:w]
for cx,cy,r in ((w//3,h//4,25),(w//2,h//2+30,30),(w*3//4,h*3//4,25)): A[((xx-cx)**2+(yy-cy)**2)<=r*r]=255
for lvl in (1,2,3):
    Df=A.copy(); Cf=C.copy(); Db=A.copy(); Cb=C.copy()
    d.host_halation(A.ctypes.data,C.ctypes.data,Df.ctypes.data,Cf.ctypes.data,w,h,w,1,lvl,0,0,h,A.ctypes.data,C.ctypes.data)
    hb=h//2
    for y in (0,hb):
        bh=hb; cy=y//2
        d.host_halation(A[y:].ctypes.data,C[cy:cy+(bh+1)//2].ctypes.data,Db[y:].ctypes.data,Cb[cy:cy+(bh+1)//2].ctypes.data,w,bh,w,1,lvl,0,y,h,A.ctypes.data,C.ctypes.data)
    print('lvl',lvl,'full-vs-band Y',int(np.abs(Df.astype(int)-Db.astype(int)).max()),'C',int(np.abs(Cf.astype(int)-Cb.astype(int)).max()),'maxY',int((Df.astype(int)-A.astype(int)).max()))
# mismatch fallback vs band-local explicit
garbage=(A^0x5a).copy(); Dm=A.copy(); Cm=C.copy()
for y in (0,hb):
    bh=hb; cy=y//2; d.host_halation(A[y:].ctypes.data,C[cy:cy+(bh+1)//2].ctypes.data,Dm[y:].ctypes.data,Cm[cy:cy+(bh+1)//2].ctypes.data,w,bh,w,1,2,0,y,h,garbage.ctypes.data,C.ctypes.data)
# band-local with full_y=0
Dl=A.copy(); Cl=C.copy()
for y in (0,hb):
    bh=hb; cy=y//2; d.host_halation(A[y:].ctypes.data,C[cy:cy+(bh+1)//2].ctypes.data,Dl[y:].ctypes.data,Cl[cy:cy+(bh+1)//2].ctypes.data,w,bh,w,1,2,0,y,h,0,0)
print('mismatch==bandlocal Y',int(np.abs(Dm.astype(int)-Dl.astype(int)).max()),'C',int(np.abs(Cm.astype(int)-Cl.astype(int)).max()),'fallback maxY',int((Dl.astype(int)-A.astype(int)).max()))
