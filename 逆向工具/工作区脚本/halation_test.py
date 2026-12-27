import ctypes, os, numpy as np
from PIL import Image
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'
lib=ctypes.CDLL(os.path.join(WS,'libg9g_host.dll'))
P=ctypes.c_void_p
lib.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_int]
lib.host_halation.restype=None
lib.host_band.argtypes=[P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
lib.host_band.restype=ctypes.c_int
lib.host_set_cfg.argtypes=[ctypes.c_int]*5
lib.host_set_cfg.restype=None

def ycc_to_rgb(y, cb, cr):
    y=y.astype(np.float32); cb=cb.astype(np.float32); cr=cr.astype(np.float32)
    r=y+1.402*cr; g=y-0.344136*cb-0.714136*cr; b=y+1.772*cb
    return np.clip(np.stack([r,g,b],-1),0,255).astype(np.uint8)

def make_scene(w,h,lights):
    A=np.full((h,w),16,np.uint8); C=np.zeros((h,w,2),np.int8)
    yy,xx=np.mgrid[0:h,0:w]
    for (cx,cy,r,val,cr,cb) in lights:
        m=((xx-cx)**2+(yy-cy)**2)<=r*r
        A[m]=val; C[m,0]=cb; C[m,1]=cr
    return A,C

def run_hal(A,C,level,bands,fmt=0,is_bw=0):
    h,w=A.shape
    D=A.copy(); Dc=C.copy()
    # ensure contiguous
    A=np.ascontiguousarray(A); C=np.ascontiguousarray(C); D=np.ascontiguousarray(D); Dc=np.ascontiguousarray(Dc)
    if bands is None or bands<=0:
        lib.host_halation(A.ctypes.data,C.ctypes.data,D.ctypes.data,Dc.ctypes.data,w,h,w,fmt,level,is_bw,0)
    else:
        y=0; first=True
        while y<h:
            bh=min(bands,h-y)
            sy=A[y:]; sc=C[y:]; dy=D[y:]; dc=Dc[y:]
            lib.host_halation(sy.ctypes.data,sc.ctypes.data,dy.ctypes.data,dc.ctypes.data,w,bh,w,fmt,level,is_bw,0 if first else 1)
            first=False; y+=bh
    return D,Dc

def save_preview(path,A,C,D,Dc):
    rgb0=ycc_to_rgb(A,C[...,0],C[...,1]); rgb1=ycc_to_rgb(D,Dc[...,0],Dc[...,1])
    Image.fromarray(rgb0).save(path+'_in.png'); Image.fromarray(rgb1).save(path+'_out.png')

for w,h,name in ((1920,1080,'hd'),(4592,3448,'16mp')):
    lights=[(w//4,h//4,12,255,10,0),(w//2,h//2,18,255,30,0),(int(w*0.75),h//2+120,20,240,20,0),(w//2,720,25,255,20,0)]
    A,C=make_scene(w,h,lights)
    print('===',name,w,h)
    prev=None
    for level in (2,3):
        for bands in (None, 1722 if name=='16mp' else 720, 512, 256, 128):
            D,Dc=run_hal(A,C,level,bands)
            diff=np.abs(D.astype(np.int16)-A.astype(np.int16))
            print(' level',level,'bands',bands,'meanY',round(float(diff.mean()),2),'maxY',int(diff.max()),'rows>1',int((diff.max(axis=1)>1).sum()))
            if level==2 and bands in (None, 720 if name=='hd' else 1722):
                save_preview(os.path.join(WS,f'hal_{name}_{bands}'),A,C,D,Dc)
        # compare seam profile for level 2
        if level==2:
            print('  seam row diffs (max luma) for band=256 vs full:')
            Dfull,_=run_hal(A,C,level,None)
            Dband,_=run_hal(A,C,level,256)
            for y in range(240,280):
                print(y, int(np.abs(Dfull[y].astype(np.int16)-A[y]).max()), int(np.abs(Dband[y].astype(np.int16)-A[y]).max()), int(np.abs(Dfull[y].astype(np.int16)-Dband[y]).max()))
            break

