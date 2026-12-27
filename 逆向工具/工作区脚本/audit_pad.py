import ctypes, os, numpy as np
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
libs={n:ctypes.CDLL(os.path.join(WS,p)) for n,p in (('mirror','libg9g_b364.dll'),('edge','opt/edge.dll'))}
for d in libs.values(): d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
def run(d,A,C,w,h,fmt=1,bands=True):
    D=A.copy(); Dc=C.copy()
    if bands:
        hb=h//2
        for y in (0,hb):
            bh=hb; cy=(y if fmt==0 else y//2); ch=(bh if fmt==0 else (bh+1)//2)
            d.host_halation(A[y:].ctypes.data,C[cy:cy+ch].ctypes.data,D[y:].ctypes.data,Dc[cy:cy+ch].ctypes.data,w,bh,w,fmt,2,0,y,h)
    else:
        d.host_halation(A.ctypes.data,C.ctypes.data,D.ctypes.data,Dc.ctypes.data,w,h,w,fmt,2,0,0,h)
    return D,Dc
w,h=1920,1080; yy,xx=np.mgrid[0:h,0:w]; C=np.zeros((h//2,w),np.int8)
for name,cy in (('above',470),('below',610),('straddle',540)):
    A=np.full((h,w),16,np.uint8); A[(xx-960)**2+(yy-cy)**2<=20*20]=255
    print('===',name)
    for n,d in libs.items():
        Db,_=run(d,A,C,w,h,bands=True); Df,_=run(d,A,C,w,h,bands=False)
        print(n,'rows',[(y,int((Db[y].astype(int)-A[y].astype(int)).max()),int((Df[y].astype(int)-A[y].astype(int)).max())) for y in (530,538,539,540,541,545)],'maxdiff',int(np.abs(Db.astype(int)-Df.astype(int)).max()))
