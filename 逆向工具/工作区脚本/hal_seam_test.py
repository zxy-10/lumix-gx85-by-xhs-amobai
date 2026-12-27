import ctypes, os, numpy as np
from PIL import Image
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'
lib=ctypes.CDLL(os.path.join(WS,'libg9g_host.dll')); P=ctypes.c_void_p
lib.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_int]; lib.host_halation.restype=None

def make(w,h,lights):
    A=np.full((h,w),16,np.uint8); hc=(h+1)//2; C=np.zeros((hc,w),np.int8)
    yy,xx=np.mgrid[0:h,0:w]
    for (cx,cy,r,val,cr,cb) in lights:
        m=((xx-cx)**2+(yy-cy)**2)<=r*r; A[m]=val
        m2=((xx[::2][:hc]-cx)**2+(yy[::2][:hc]-cy)**2)<=r*r
        mcs=m2[:,0::2]; C[:,0::2][mcs]=cb; C[:,1::2][mcs]=cr
    return A,C
def run(A,C,level,bands):
    h,w=A.shape; hc=C.shape[0]; D=A.copy(); Dc=C.copy()
    A=np.ascontiguousarray(A); C=np.ascontiguousarray(C); D=np.ascontiguousarray(D); Dc=np.ascontiguousarray(Dc)
    if not bands:
        lib.host_halation(A.ctypes.data,C.ctypes.data,D.ctypes.data,Dc.ctypes.data,w,h,w,1,level,0,0)
    else:
        y=0; first=True
        while y<h:
            bh=min(bands,h-y); cy=y//2; ch=(bh+1)//2
            lib.host_halation(A[y:].ctypes.data,C[cy:cy+ch].ctypes.data,D[y:].ctypes.data,Dc[cy:cy+ch].ctypes.data,w,bh,w,1,level,0,0 if first else 1)
            first=False; y+=bh
    return D,Dc
for w,h,boundary,light in ((1920,1080,540,(960,560)),(4592,3448,1724,(2296,1780))):
    A,C=make(w,h,[(light[0],light[1],int(w*0.009),255,20,0)])
    Df,Dcf=run(A,C,2,None); Db,Dcb=run(A,C,2,h//2)
    print('===',w,h,'boundary',boundary,'light',light)
    x=light[0]
    for y in range(boundary-30,boundary+31,5):
        y2=y if y>=boundary else y
        print(y, 'full',int(Df[y,x]-16),'band',int(Db[y,x]-16),'diff',int(Df[y,x].astype(int)-Db[y,x].astype(int)))
    # max abs diff overall and count rows
    dd=np.abs(Df.astype(int)-Db.astype(int)); print('max diff',int(dd.max()),'rows with diff>2',int((dd.max(axis=1)>2).sum()))
