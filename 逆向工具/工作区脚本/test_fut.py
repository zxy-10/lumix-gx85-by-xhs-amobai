import ctypes, os, numpy as np
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
libs={n:ctypes.CDLL(os.path.join(WS,p)) for n,p in (('b364','libg9g_b364.dll'),('fut','opt/fut.dll'))}
for d in libs.values(): d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
def run(d,A,C,w,h,bands=True):
    D=A.copy(); Dc=C.copy()
    if bands:
        hb=h//2
        for y in (0,hb):
            bh=hb; cy=y//2; ch=(bh+1)//2
            d.host_halation(A[y:].ctypes.data,C[cy:cy+ch].ctypes.data,D[y:].ctypes.data,Dc[cy:cy+ch].ctypes.data,w,bh,w,1,2,0,y,h)
    else: d.host_halation(A.ctypes.data,C.ctypes.data,D.ctypes.data,Dc.ctypes.data,w,h,w,1,2,0,0,h)
    return D,Dc
w,h=1920,1080; yy,xx=np.mgrid[0:h,0:w]; C=np.zeros((h//2,w),np.int8)
for name,cy in (('above',470),('below',610),('straddle',540),('above+near',525)):
    A=np.full((h,w),16,np.uint8); A[(xx-960)**2+(yy-cy)**2<=20*20]=255
    print('===',name)
    for n,d in libs.items():
        Db,_=run(d,A,C,w,h); Df,_=run(d,A,C,w,h,bands=False)
        roww=[(y,int((Db[y].astype(int)-A[y].astype(int)).max())) for y in (536,537,538,539,540,541,542,543,544,545)]
        print(n,'Yaddmax rows',roww,'maxdiff vs full',int(np.abs(Db.astype(int)-Df.astype(int)).max()))
# mixed
A=np.full((h,w),16,np.uint8); A[(xx-400)**2+(yy-470)**2<=20*20]=255; A[(xx-1400)**2+(yy-540)**2<=20*20]=255
for n,d in libs.items():
    Db,_=run(d,A,C,w,h); Df,_=run(d,A,C,w,h,bands=False); print('mixed',n,'maxdiff',int(np.abs(Db.astype(int)-Df.astype(int)).max()),'above region',int(np.abs(Db[530:542,300:500].astype(int)-Df[530:542,300:500].astype(int)).max()),'straddle',int(np.abs(Db[530:542,1300:1500].astype(int)-Df[530:542,1300:1500].astype(int)).max()))
