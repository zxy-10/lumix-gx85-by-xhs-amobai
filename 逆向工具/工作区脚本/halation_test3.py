import ctypes, os, numpy as np
from PIL import Image
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'
lib=ctypes.CDLL(os.path.join(WS,'libg9g_host.dll')); P=ctypes.c_void_p
lib.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_int]; lib.host_halation.restype=None

def ycc_to_rgb(y, cbytes):
    h,w=y.shape; hc=(h+1)//2
    cb=cbytes[:,0::2].astype(np.float32)  # hc x w/2
    cr=cbytes[:,1::2].astype(np.float32)
    cb=np.repeat(np.repeat(cb,2,axis=0),2,axis=1)[:h,:w]
    cr=np.repeat(np.repeat(cr,2,axis=0),2,axis=1)[:h,:w]
    yy=y.astype(np.float32)
    r=yy+1.402*cr; g=yy-0.344136*cb-0.714136*cr; b=yy+1.772*cb
    return np.clip(np.stack([r,g,b],-1),0,255).astype(np.uint8)

def make_scene(w,h,lights):
    A=np.full((h,w),16,np.uint8); hc=(h+1)//2; C=np.zeros((hc,w),np.int8)
    yy,xx=np.mgrid[0:h,0:w]; yy2,xx2=np.mgrid[0:hc,0:(w//2)*2:2]
    for (cx,cy,r,val,cr,cb) in lights:
        m=((xx-cx)**2+(yy-cy)**2)<=r*r; A[m]=val
        m2=((xx[::2][:hc]-cx)**2+(yy[::2][:hc]-cy)**2)<=r*r
        mcs=m2[:,0::2]
        C[:,0::2][mcs]=cb; C[:,1::2][mcs]=cr
    return A,C

def run_hal(A,C,level,bands,fmt=1,is_bw=0):
    h,w=A.shape; hc=C.shape[0]
    D=A.copy(); Dc=C.copy()
    A=np.ascontiguousarray(A); C=np.ascontiguousarray(C); D=np.ascontiguousarray(D); Dc=np.ascontiguousarray(Dc)
    if not bands:
        lib.host_halation(A.ctypes.data,C.ctypes.data,D.ctypes.data,Dc.ctypes.data,w,h,w,fmt,level,is_bw,0)
    else:
        y=0; first=True
        while y<h:
            bh=min(bands,h-y)
            cy=y//2
            # require bands even for exact chroma; if odd, chrome ordering approximate
            ch=(bh+1)//2
            sy=A[y:]; sc=C[cy:cy+ch]; dy=D[y:]; dc=Dc[cy:cy+ch]
            lib.host_halation(sy.ctypes.data,sc.ctypes.data,dy.ctypes.data,dc.ctypes.data,w,bh,w,fmt,level,is_bw,0 if first else 1)
            first=False; y+=bh
    return D,Dc

def save(path,A,C,D,Dc):
    Image.fromarray(ycc_to_rgb(A,C)).save(path+'_in.png'); Image.fromarray(ycc_to_rgb(D,Dc)).save(path+'_out.png')

w,h=1920,1080
lights=[(480,270,12,255,10,0),(960,540,18,255,30,0),(1440,660,20,240,20,0),(960,720,25,255,20,0)]
A,C=make_scene(w,h,lights)
for bands in (None,540,720,256):
    D,Dc=run_hal(A,C,2,bands)
    diff=np.abs(D.astype(int)-A.astype(int)); print('bands',bands,'Ydiff mean',round(float(diff.mean()),2),'max',int(diff.max()),'Dc changed',int((Dc!=C).sum()),'Dc max',int(Dc.max()))
    if bands in (None,540): save(os.path.join(WS,f'hal3_{bands}'),A,C,D,Dc)
D,Dc=run_hal(A,C,2,None)
def rgb(y,cb,cr):
    r=y+1.402*cr; g=y-0.344136*cb-0.714136*cr; b=y+1.772*cb; return [round(max(0,min(255,v))) for v in (r,g,b)]
print('profile dx: Yadd Cb Cr RGB')
for dx in (0,5,10,15,20,25,30,40,60,80,120,160,200):
    y=int(D[540,960+dx]); cb=int(Dc[270,960+dx-(dx&1)]); cr=int(Dc[270,960+dx-(dx&1)+1]);
    print(f'{dx:4d} {y-16:5d} {cb:5d} {cr:5d}  {rgb(y,cb,cr)}')
# Seam test with light near band boundary at 540 for bands=540
D2,Dc2=run_hal(A,C,2,540)
print('seam y=536..544 Y at x=960 full/540')
for y in range(534,547): print(y, int(D[y,960]-16), int(D2[y,960]-16))
