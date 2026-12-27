import ctypes, os, numpy as np
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
d=ctypes.CDLL(os.path.join(WS,'libg9g_b366.dll')); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
def run(A,C,w,h,fmt=1,bands=True,level=2):
    D=A.copy(); Dc=C.copy()
    if bands:
        hb=h//2
        for y in (0,hb):
            bh=hb; cy=(y if fmt==0 else y//2); ch=(bh if fmt==0 else (bh+1)//2)
            d.host_halation(A[y:].ctypes.data,C[cy:cy+ch].ctypes.data,D[y:].ctypes.data,Dc[cy:cy+ch].ctypes.data,w,bh,w,fmt,level,0,y,h)
    else: d.host_halation(A.ctypes.data,C.ctypes.data,D.ctypes.data,Dc.ctypes.data,w,h,w,fmt,level,0,0,h)
    return D,Dc
w,h=1920,1080; yy,xx=np.mgrid[0:h,0:w]; C=np.zeros((h//2,w),np.int8); rad=np.sqrt((xx-960)**2+(yy-540)**2).astype(int)
# average RGB ratio over ring for point source
A=np.full((h,w),16,np.uint8); A[rad<=12]=255; D,Dc=run(A,C,w,h)
# decode RGB arrays from YCbCr (fmt1 Cb/Cr pairs)
def dec(Y,Cc):
    hh,ww=Y.shape; cb=Cc[:,0::2].astype(np.float32); cr=Cc[:,1::2].astype(np.float32); cb=np.repeat(np.repeat(cb,2,0),2,1)[:hh,:ww]; cr=np.repeat(np.repeat(cr,2,0),2,1)[:hh,:ww]; Yf=Y.astype(np.float32); return np.stack([Yf+1.402*cr,Yf-0.344136*cb-0.714136*cr,Yf+1.772*cb],-1)
src=dec(A,C); out=dec(D,Dc); delta=out-src
ring=(rad>=18)&(rad<=42); dr=delta[ring]
print('ring avg delta RGB',dr.mean(axis=0),'ratio G/R B/R',dr[:,1].mean()/dr[:,0].mean(),dr[:,2].mean()/dr[:,0].mean())
# blue source independence: source Y=220 with blue chroma
Cblue=np.zeros((h//2,w),np.int8); Cblue[:,0::2]=30; Cblue[:,1::2]=-20  # blue-ish
A=np.full((h,w),16,np.uint8); A[rad<=12]=220
D,Dc=run(A,Cblue,w,h); src=dec(A,Cblue); out=dec(D,Dc); delta=out-src; ring=(rad>=18)&(rad<=42); dr=delta[ring]; print('blue src avg delta RGB',dr.mean(axis=0),'ratio',dr[:,1].mean()/dr[:,0].mean(),dr[:,2].mean()/dr[:,0].mean())
# boundary continuity
for name,cy in (('above',470),('below',610),('straddle',540),('above+near',525)):
    A=np.full((h,w),16,np.uint8); A[(xx-960)**2+(yy-cy)**2<=20*20]=255; Db,_=run(A,C,w,h); Df,_=run(A,C,w,h,bands=False); rm=np.array([int((Db[y].astype(int)-A[y].astype(int)).max()) for y in range(h)]); jumps=sorted([(y,abs(int(rm[y])-int(rm[y-1]))) for y in range(500,620)],key=lambda t:-t[1])[:3]; print(name,'maxdiff',int(np.abs(Db.astype(int)-Df.astype(int)).max()),'jumps',jumps,'rows535-545',[int(rm[y]) for y in range(535,546,2)])
# mixed
A=np.full((h,w),16,np.uint8); A[(xx-400)**2+(yy-470)**2<=20*20]=255; A[(xx-1400)**2+(yy-540)**2<=20*20]=255; Db,_=run(A,C,w,h); Df,_=run(A,C,w,h,bands=False); print('mixed maxdiff',int(np.abs(Db.astype(int)-Df.astype(int)).max()))
