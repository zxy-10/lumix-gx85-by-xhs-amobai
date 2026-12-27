import ctypes, os, numpy as np
from PIL import Image
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
d=ctypes.CDLL(os.path.join(WS,'libg9g_b364.dll')); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
def run_bands(A,C,w,h,fmt=1,level=2):
    D=A.copy(); Dc=C.copy(); hb=h//2
    for y in (0,hb):
        bh=hb; cy=(y if fmt==0 else y//2); ch=(bh if fmt==0 else (bh+1)//2)
        d.host_halation(A[y:].ctypes.data,C[cy:cy+ch].ctypes.data,D[y:].ctypes.data,Dc[cy:cy+ch].ctypes.data,w,bh,w,fmt,level,0,y,h)
    return D,Dc
def run_full(A,C,w,h,fmt=1,level=2):
    D=A.copy(); Dc=C.copy(); d.host_halation(A.ctypes.data,C.ctypes.data,D.ctypes.data,Dc.ctypes.data,w,h,w,fmt,level,0,0,h); return D,Dc
# Above/below light continuity: use 1920x1080, light at y=470 or 610
w,h=1920,1080; yy,xx=np.mgrid[0:h,0:w]; C=np.zeros((h//2,w),np.int8)
for name,cy in (('above',470),('below',610),('straddle',540)):
    A=np.full((h,w),16,np.uint8); A[(xx-960)**2+(yy-cy)**2<=20*20]=255
    Db,Cb=run_bands(A,C,w,h); Df,Cf=run_full(A,C,w,h)
    # rows around boundary in band output and full
    print('---',name)
    for y in (530,535,538,539,540,541,545,550,560):
        print(' row',y,'bandYadd max',int((Db[y].astype(int)-A[y].astype(int)).max()),'fullYadd max',int((Df[y].astype(int)-A[y].astype(int)).max()),'bandmean',round(float((Db[y].astype(int)-A[y].astype(int)).mean()),2),'fullmean',round(float((Df[y].astype(int)-A[y].astype(int)).mean()),2))
# Aspect ratios with straddling light: check full-vs-band identity and boundary continuity
for (w,h) in ((4592,4592),(3448,4310),(4592,2584),(3328,2496),(1920,1080),(3448,3448),(6000,4000)):
    yy,xx=np.mgrid[0:h,0:w]; A=np.full((h,w),16,np.uint8); A[(xx-w//2)**2+(yy-h//2)**2<=(min(w,h)//40)**2]=255
    # use C size appropriate fmt1
    C=np.zeros((h//2,w),np.int8)
    Db,Cb=run_bands(A,C,w,h); Df,Cf=run_full(A,C,w,h)
    dy=np.abs(Db.astype(int)-Df.astype(int)); row=np.abs(dy).max(axis=1)
    print('size',w,h,'full-vs-band max',int(dy.max()),'boundary row max',int(row[h//2-1]),int(row[h//2]),'global max',int(dy.max()))
