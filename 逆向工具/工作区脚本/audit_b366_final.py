import ctypes, os, numpy as np
from PIL import Image
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
d=ctypes.CDLL(os.path.join(WS,'libg9g_b366.dll')); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]; d.host_work.restype=ctypes.c_uint
def run(A,C,w,h,fmt=1,bands=True,level=2):
    D=A.copy(); Dc=C.copy()
    if bands:
        hb=h//2
        for y in (0,hb):
            bh=hb; cy=(y if fmt==0 else y//2); ch=(bh if fmt==0 else (bh+1)//2)
            d.host_halation(A[y:].ctypes.data,C[cy:cy+ch].ctypes.data,D[y:].ctypes.data,Dc[cy:cy+ch].ctypes.data,w,bh,w,fmt,level,0,y,h)
    else: d.host_halation(A.ctypes.data,C.ctypes.data,D.ctypes.data,Dc.ctypes.data,w,h,w,fmt,level,0,0,h)
    return D,Dc
def dec(Y,Cc):
    hh,ww=Y.shape; cb=Cc[:,0::2].astype(np.float32); cr=Cc[:,1::2].astype(np.float32); cb=np.repeat(np.repeat(cb,2,0),2,1)[:hh,:ww]; cr=np.repeat(np.repeat(cr,2,0),2,1)[:hh,:ww]; Yf=Y.astype(np.float32); return np.stack([Yf+1.402*cr,Yf-0.344136*cb-0.714136*cr,Yf+1.772*cb],-1)
w,h=1920,1080; yy,xx=np.mgrid[0:h,0:w]; C=np.zeros((h//2,w),np.int8); rad=np.sqrt((xx-960)**2+(yy-540)**2).astype(int)
# ring ratio, point profile
A=np.full((h,w),16,np.uint8); A[rad<=12]=255; D,Dc=run(A,C,w,h); dy=D.astype(int)-A.astype(int); prof=[]
for r in range(0,60,4):
    m=(rad>=r)&(rad<r+4); prof.append((r,round(float(dy[m].mean()),2)))
src=dec(A,C); out=dec(D,Dc); delta=out-src; ring=(rad>=18)&(rad<=42); dr=delta[ring]
print('point profile',prof); print('avg delta RGB',[round(float(v),2) for v in dr.mean(axis=0)],'G/R',round(float(dr[:,1].mean()/dr[:,0].mean()),3),'B/R',round(float(dr[:,2].mean()/dr[:,0].mean()),3))
# blue source
Cb=np.zeros((h//2,w),np.int8); Cb[:,0::2]=30; Cb[:,1::2]=-20; A=np.full((h,w),16,np.uint8); A[rad<=12]=220; D,Dc=run(A,Cb,w,h); delta=dec(D,Dc)-dec(A,Cb); dr=delta[ring]; print('blue src avg delta RGB',[round(float(v),2) for v in dr.mean(axis=0)],'G/R',round(float(dr[:,1].mean()/dr[:,0].mean()),3),'B/R',round(float(dr[:,2].mean()/dr[:,0].mean()),3))
# threshold R40
print('--- R40 threshold'); print([(val, round(max(float((run((A:=np.full((h,w),16,np.uint8))[rad<=40].astype(np.int32)*0+ (A:=np.full((h,w),16,np.uint8)))[0] if False else 0),0)),2)) for val in ()])
for val in (175,184,190,195,210,230,255):
    A=np.full((h,w),16,np.uint8); A[rad<=40]=val; D,_=run(A,C,w,h); dy=D.astype(int)-A.astype(int); peak=max(float(dy[(rad>=r)&(rad<r+4)].mean()) for r in range(40,160,4)); center=float(dy[rad<38].mean()); print(' val',val,'ring',round(peak,2),'center',round(center,2))
# boundary
for name,cy in (('above',470),('below',610),('straddle',540),('above+near',525)):
    A=np.full((h,w),16,np.uint8); A[(xx-960)**2+(yy-cy)**2<=20*20]=255; Db,_=run(A,C,w,h); Df,_=run(A,C,w,h,bands=False); rm=np.array([int((Db[y].astype(int)-A[y].astype(int)).max()) for y in range(h)]); jumps=sorted([(y,abs(int(rm[y])-int(rm[y-1]))) for y in range(500,620)],key=lambda t:-t[1])[:3]; print(name,'maxdiff',int(np.abs(Db.astype(int)-Df.astype(int)).max()),'jumps',jumps,'rows535-545',[int(rm[y]) for y in range(535,546,2)])
# photos
for n in ('P1170090.JPG','P1170091.JPG','P1170092.JPG'):
    ycc=np.asarray(Image.open(os.path.join(WS,'card_jpg_b362_halation_test',n)).convert('YCbCr')); hh,ww=ycc.shape[:2]; A=np.ascontiguousarray(ycc[:,:,0].copy()); C2=np.zeros((hh//2,ww),np.int8); C2[:,0::2]=(ycc[::2,::2,1].astype(np.int16)-128).astype(np.int8); C2[:,1::2]=(ycc[::2,::2,2].astype(np.int16)-128).astype(np.int8); D,Dc=run(A,C2,ww,hh); dy=D.astype(int)-A.astype(int); print(n,'maxYadd',int(dy.max()),'frac>2',round(float((dy>2).mean()),3))
print('work',d.host_work())
