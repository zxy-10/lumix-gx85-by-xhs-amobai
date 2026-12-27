import ctypes, os, numpy as np
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
d=ctypes.CDLL(os.path.join(WS,'libg9g_b366.dll')); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
def run(A,C,w,h,bands=True):
    D=A.copy(); Dc=C.copy()
    if bands:
        hb=h//2
        for y in (0,hb):
            bh=hb; d.host_halation(A[y:].ctypes.data,C[y//2:y//2+(bh+1)//2].ctypes.data,D[y:].ctypes.data,Dc[y//2:y//2+(bh+1)//2].ctypes.data,w,bh,w,1,2,0,y,h)
    else: d.host_halation(A.ctypes.data,C.ctypes.data,D.ctypes.data,Dc.ctypes.data,w,h,w,1,2,0,0,h)
    return D,Dc
w,h=1920,1080; yy,xx=np.mgrid[0:h,0:w]; C=np.zeros((h//2,w),np.int8)
for cx,cy in ((967,547),(960,540),(950,545),(960,560),(960,520),(960,500)):
    A=np.full((h,w),16,np.uint8); A[(xx-cx)**2+(yy-cy)**2<=8*8]=255
    D,_=run(A,C,w,h); dy=D.astype(int)-A.astype(int)
    print('center',cx,cy,'max',int(dy.max()),'maxloc',np.unravel_index(np.argmax(dy),dy.shape),'rows 535-550 max',[(y,int(dy[y].max())) for y in range(535,551,3)])
    # radial profile mean
    rad=np.sqrt((xx-cx)**2+(yy-cy)**2); prof=[]
    for r in range(0,48,4):
        m=(rad>=r)&(rad<r+4); prof.append((r,round(float(dy[m].mean()),1)))
    print(' prof',prof)
