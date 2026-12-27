import ctypes, os, numpy as np
from PIL import Image
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'
lib=ctypes.CDLL(os.path.join(WS,'libg9g_host.dll')); P=ctypes.c_void_p
lib.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_int]; lib.host_halation.restype=None

def ycc_to_rgb(y, cb, cr):
    # cb/cr are int8 centered at 0; y full, chroma half height
    h,w=y.shape; hc=cb.shape[0]
    cbf=np.repeat(cb.astype(np.float32),2,axis=0); crf=np.repeat(cr.astype(np.float32),2,axis=0)
    cbf=cbf[:h]; crf=crf[:h]
    yy=y.astype(np.float32)
    r=yy+1.402*crf; g=yy-0.344136*cbf-0.714136*crf; b=yy+1.772*cbf
    return np.clip(np.stack([r,g,b],-1),0,255).astype(np.uint8)

def make_scene(w,h,lights):
    A=np.full((h,w),16,np.uint8); hc=(h+1)//2; C=np.zeros((hc,w,2),np.int8)
    yy,xx=np.mgrid[0:h,0:w]
    for (cx,cy,r,val,cr,cb) in lights:
        m=((xx-cx)**2+(yy-cy)**2)<=r*r
        A[m]=val
        mc=m[::2][:hc]  # sample chroma rows (approx)
        mc=((xx[::2][:hc]-cx)**2+(yy[::2][:hc]-cy)**2)<=r*r
        C[mc,0]=cb; C[mc,1]=cr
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
            bh=min(bands,h-y); cy=y//2; ch=min(bands,(h-y+1)//2) if (y%2==0) else (bh+1)//2
            # For fmt=1, caller passes chroma rows starting at band_row0/2; emulate with aligned bands
            ch=(bh+1)//2
            sy=A[y:]; sc=C[cy:cy+ch]; dy=D[y:]; dc=Dc[cy:cy+ch]
            lib.host_halation(sy.ctypes.data,sc.ctypes.data,dy.ctypes.data,dc.ctypes.data,w,bh,w,fmt,level,is_bw,0 if first else 1)
            first=False; y+=bh
    return D,Dc

def save(path,A,C,D,Dc):
    rgb0=ycc_to_rgb(A,C[...,0],C[...,1]); rgb1=ycc_to_rgb(D,Dc[...,0],Dc[...,1])
    Image.fromarray(rgb0).save(path+'_in.png'); Image.fromarray(rgb1).save(path+'_out.png')

w,h=1920,1080
lights=[(480,270,12,255,10,0),(960,540,18,255,30,0),(1440,660,20,240,20,0),(960,720,25,255,20,0)]
A,C=make_scene(w,h,lights)
for bands in (None,540,720,256):
    D,Dc=run_hal(A,C,2,bands)
    diff=np.abs(D.astype(int)-A.astype(int)); print('bands',bands,'Ddiff mean',round(float(diff.mean()),2),'max',int(diff.max()),'Dc max',int(Dc.max()), 'changed',int((Dc!=C).sum()))
    if bands in (None,540): save(os.path.join(WS,f'hal2_{bands}'),A,C,D,Dc)
# profile around center light at 960,540 (fmt=1)
D,Dc=run_hal(A,C,2,None)
print('profile dy dx Yadd Cbadd Cradd RGB')
def rgb(y,cb,cr):
    r=y+1.402*cr; g=y-0.344136*cb-0.714136*cr; b=y+1.772*cb; return [round(max(0,min(255,v))) for v in (r,g,b)]
for dx in (0,5,10,15,20,25,30,40,60,80,120,160,200,260,320):
    y=int(D[540,960+dx]); cb=int(Dc[540//2,960+dx,0]); cr=int(Dc[540//2,960+dx,1]);
    print(f'{0:4d} {dx:4d} {y-16:5d} {cb:5d} {cr:5d}  {rgb(y,cb,cr)}')
