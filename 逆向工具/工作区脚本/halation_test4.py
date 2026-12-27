import ctypes, os, time, numpy as np
from PIL import Image
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
lib=ctypes.CDLL(os.path.join(WS,'libg9g_new.dll'))
lib.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint,P,P]; lib.host_halation.restype=None

def ycc_to_rgb(y, cbytes):
    h,w=y.shape; cb=cbytes[:,0::2].astype(np.float32); cr=cbytes[:,1::2].astype(np.float32)
    cb=np.repeat(np.repeat(cb,2,axis=0),2,axis=1)[:h,:w]; cr=np.repeat(np.repeat(cr,2,axis=0),2,axis=1)[:h,:w]
    yy=y.astype(np.float32)
    return np.clip(np.stack([yy+1.402*cr, yy-0.344136*cb-0.714136*cr, yy+1.772*cb],-1),0,255).astype(np.uint8)

def make(w,h,lights):
    A=np.full((h,w),16,np.uint8); hc=(h+1)//2; C=np.zeros((hc,w),np.int8)
    yy,xx=np.mgrid[0:h,0:w]
    for (cx,cy,r,val,cr,cb) in lights:
        m=((xx-cx)**2+(yy-cy)**2)<=r*r; A[m]=val
        m2=((xx[::2][:hc]-cx)**2+(yy[::2][:hc]-cy)**2)<=r*r
        mcs=m2[:,0::2]; C[:,0::2][mcs]=cb; C[:,1::2][mcs]=cr
    return A,C

def call_band(A,C,D,Dc,level,bands):
    h,w=A.shape; hc=C.shape[0]
    if not bands:
        lib.host_halation(A.ctypes.data,C.ctypes.data,D.ctypes.data,Dc.ctypes.data,w,h,w,1,level,0,0,h,A.ctypes.data,C.ctypes.data)
    else:
        y=0
        while y<h:
            bh=min(bands,h-y); cy=y//2; ch=(bh+1)//2
            lib.host_halation(A[y:].ctypes.data,C[cy:cy+ch].ctypes.data,D[y:].ctypes.data,Dc[cy:cy+ch].ctypes.data,w,bh,w,1,level,0,y,h,A.ctypes.data,C.ctypes.data)
            y+=bh
for w,h,light in ((1920,1080,(960,560)),(4592,3448,(2296,1780))):
    A,C=make(w,h,[(light[0],light[1],int(w*0.008),255,20,0)])
    for level in (1,2,3):
        Df=A.copy(); Dcf=C.copy(); call_band(A,C,Df,Dcf,level,None)
        Db=A.copy(); Dcb=C.copy(); call_band(A,C,Db,Dcb,level,h//2)
        dd=np.abs(Df.astype(int)-Db.astype(int)); ddc=np.abs(Dcf.astype(int)-Dcb.astype(int))
        print(w,h,'lvl',level,'Y maxdiff',int(dd.max()),'rows>0',int((dd.max(axis=1)>0).sum()),'C maxdiff',int(ddc.max()))
        if w==1920 and level==2:
            x=light[0]; b=h//2
            print(' rows around boundary (full/band Y-16):')
            for y in range(b-8,b+9,2): print('  ',y,int(Df[y,x]-16),int(Db[y,x]-16))
            # save previews
            Image.fromarray(ycc_to_rgb(Df,Dcf)).save(os.path.join(WS,'hal4_full.png'))
            Image.fromarray(ycc_to_rgb(Db,Dcb)).save(os.path.join(WS,'hal4_band.png'))
