import ctypes, os, numpy as np
from PIL import Image
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
d=ctypes.CDLL(os.path.join(WS,'libg9g_b366.dll')); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
base=ctypes.CDLL(os.path.join(WS,'opt','base.dll')); d.host_band.argtypes=[P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]; d.host_band.restype=ctypes.c_int; base.host_band.argtypes=d.host_band.argtypes; base.host_band.restype=ctypes.c_int; d.host_set_cfg.argtypes=[ctypes.c_int]*5; base.host_set_cfg.argtypes=d.host_set_cfg.argtypes
ok=True; n=0
for w,h in ((64,48),(1920,1080),(4592,3448)):
    rng=np.random.default_rng(w+h); A=(rng.random((h,w))*255).astype(np.uint8); D1=np.empty_like(A); D2=np.empty_like(A)
    for lv in (1,2,3):
        for sz in (0,1,2):
            for cl in (0,1):
                for st in (1,2):
                    base.host_set_cfg(0,sz,cl,0,0); d.host_set_cfg(0,sz,cl,0,0); base.host_band(A.ctypes.data,D1.ctypes.data,w,h,w,lv,cl,1234,st); d.host_band(A.ctypes.data,D2.ctypes.data,w,h,w,lv,cl,1234,st); ok &= np.array_equal(D1,D2); n+=1
print('grain bit-exact',ok,n,'work',d.host_work())
def run(A,C,w,h,fmt=1,level=2,bands=True):
    D=A.copy(); Dc=C.copy()
    if bands:
        hb=h//2
        for y in (0,hb):
            bh=hb; cy=(y if fmt==0 else y//2); ch=(bh if fmt==0 else (bh+1)//2)
            d.host_halation(A[y:].ctypes.data,C[cy:cy+ch].ctypes.data,D[y:].ctypes.data,Dc[cy:cy+ch].ctypes.data,w,bh,w,fmt,level,0,y,h)
    else: d.host_halation(A.ctypes.data,C.ctypes.data,D.ctypes.data,Dc.ctypes.data,w,h,w,fmt,level,0,0,h)
    return D,Dc
w,h=1920,1080; yy,xx=np.mgrid[0:h,0:w]; C=np.zeros((h//2,w),np.int8); rad=np.sqrt((xx-960)**2+(yy-540)**2).astype(int)
# threshold R40
print('--- R40 threshold')
for val in (175,184,190,195,210,230,255):
    A=np.full((h,w),16,np.uint8); A[rad<=40]=val; D,_=run(A,C,w,h); dy=D.astype(int)-A.astype(int); peak=max(float(dy[(rad>=r)&(rad<r+4)].mean()) for r in range(40,160,4)); center=float(dy[rad<38].mean()); print('val',val,'ring',round(peak,2),'center',round(center,2))
# point profile & RGB ratio
A=np.full((h,w),16,np.uint8); A[rad<=12]=255; D,Dc=run(A,C,w,h); dy=D.astype(int)-A.astype(int); prof=[]
for r in range(0,68,4):
    m=(rad>=r)&(rad<r+4); prof.append((r,round(float(dy[m].mean()),2)))
print('point profile',prof)
best=max(prof,key=lambda t:t[1]); r=best[0]+2; x=960+r; y0=540; p=x//2; hy=int(dy[y0,x]); cb=int(Dc[y0//2,2*p]); cr=int(Dc[y0//2,2*p+1]); Y=16+hy; R=Y+1.402*cr; G=Y-0.344136*cb-0.714136*cr; B=Y+1.772*cb; print('ring pixel hy',hy,'dRGB',round(R-16,1),round(G-16,1),round(B-16,1),'ratio',round((G-16)/(R-16),2),round((B-16)/(R-16),2))
# blue source independence: source Y=220 with blue chroma; ring added RGB at radius
A=np.full((h,w),16,np.uint8); A[rad<=12]=220
Cb=(yy-ww//2)*0
Cblue=np.zeros((h//2,w),np.int8); Cblue[:,0::2]=60; Cblue[:,1::2]=-40
D,Dc=run(A,Cblue,w,h); dy=D.astype(int)-A.astype(int)
# at ring point compare added rgb relative to source blue (convert both)
y0=540; x=960+24; p=x//2
def to_rgb(Y,cb,cr): return (Y+1.402*cr, Y-0.344136*cb-0.714136*cr, Y+1.772*cb)
src=to_rgb(220,60,-40); out=to_rgb(16+dy[y0,x], int(Dc[y0//2,2*p]), int(Dc[y0//2,2*p+1])); print('blue source: added RGB',[round(out[k]-src[k],1) for k in range(3)],'ratio',round((out[1]-src[1])/(out[0]-src[0]),2),round((out[2]-src[2])/(out[0]-src[0]),2))
# boundary continuity with ring
print('--- boundary (above/straddle/below/mixed)')
for name,cy in (('above',470),('below',610),('straddle',540),('above+near',525)):
    A=np.full((h,w),16,np.uint8); A[(xx-960)**2+(yy-cy)**2<=20*20]=255; Db,_=run(A,C,w,h); Df,_=run(A,C,w,h,bands=False); rm=np.array([int((Db[y].astype(int)-A[y].astype(int)).max()) for y in range(h)]); jumps=sorted([(y,abs(int(rm[y])-int(rm[y-1]))) for y in range(500,620)],key=lambda t:-t[1])[:3]; print(name,'maxdiff',int(np.abs(Db.astype(int)-Df.astype(int)).max()),'jumps',jumps)
