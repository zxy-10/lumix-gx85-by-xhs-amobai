import ctypes, os, numpy as np
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
lib=ctypes.CDLL(os.path.join(WS,'libg9g_new.dll'))
lib.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint,P,P]; lib.host_halation.restype=None
def make(w,h):
    A=np.full((h,w),16,np.uint8); hc=(h+1)//2; C=np.zeros((hc,w),np.int8)
    yy,xx=np.mgrid[0:h,0:w]
    for cx,cy in ((w//3,h//4),(w//2,h//2+30),(w*3//4,h*3//4)):
        m=((xx-cx)**2+(yy-cy)**2)<=(max(w,h)//100)**2; A[m]=255; m2=((xx[::2][:hc]-cx)**2+(yy[::2][:hc]-cy)**2)<=(max(w,h)//100)**2; C[:,1::2][m2[:,0::2]]=30
    return A,C
def run(A,C,level,bands,row0=0,use_full=True,bw=0):
    h,w=A.shape; hc=C.shape[0]; D=A.copy(); Dc=C.copy()
    A=np.ascontiguousarray(A); C=np.ascontiguousarray(C); D=np.ascontiguousarray(D); Dc=np.ascontiguousarray(Dc)
    if not bands:
        lib.host_halation(A.ctypes.data,C.ctypes.data,D.ctypes.data,Dc.ctypes.data,w,h,w,1,level,bw,0,h,A.ctypes.data if use_full else 0,C.ctypes.data if use_full else 0)
    else:
        y=0
        while y<h:
            bh=min(bands,h-y); cy=y//2; ch=(bh+1)//2
            lib.host_halation(A[y:].ctypes.data,C[cy:cy+ch].ctypes.data,D[y:].ctypes.data,Dc[cy:cy+ch].ctypes.data,w,bh,w,1,level,bw,y,h,A.ctypes.data if use_full else 0,(0 if bw else C.ctypes.data) if use_full else 0)
            y+=bh
    return D,Dc
for w,h in ((1920,1080),(4592,3448),(4592,4592),(3448,4310),(3328,2496),(320,240)):
    A,C=make(w,h)
    Df,Cf=run(A,C,2,None); Db,Cb=run(A,C,2,h//2)
    print(w,h,'full-vs-band Ymax',int(np.abs(Df.astype(int)-Db.astype(int)).max()),'Cmax',int(np.abs(Cf.astype(int)-Cb.astype(int)).max()),'halo maxY',int((Df.astype(int)-A.astype(int)).max()))
    # fallback full image
    Dfb,Cfb=run(A,C,2,None,use_full=False)
    # BW test: full_c null
    Dbw,Cbw=run(A,C,2,h//2,use_full=True,bw=1)
    print('  fallback okay', Dfb.shape, 'bw chroma unchanged',np.array_equal(Cbw,C))
