import ctypes, os, numpy as np
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
def dec(Y,Cc):
    hh,ww=Y.shape; cb=Cc[:,0::2].astype(np.float32); cr=Cc[:,1::2].astype(np.float32); cb=np.repeat(np.repeat(cb,2,0),2,1)[:hh,:ww]; cr=np.repeat(np.repeat(cr,2,0),2,1)[:hh,:ww]; Yf=Y.astype(np.float32); return np.stack([Yf+1.402*cr,Yf-0.344136*cb-0.714136*cr,Yf+1.772*cb],-1)
w,h=1920,1080; yy,xx=np.mgrid[0:h,0:w]; C=np.zeros((h//2,w),np.int8); rad=np.sqrt((xx-960)**2+(yy-540)**2).astype(int); A=np.full((h,w),16,np.uint8); A[rad<=12]=255
for cb in (115,118,120,122,125):
    d=ctypes.CDLL(os.path.join(WS,f'opt/ring4_cb{cb}.dll')); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
    D=A.copy(); Dc=C.copy(); hb=h//2
    for y in (0,hb):
        bh=hb; d.host_halation(A[y:].ctypes.data,C[y//2:y//2+(bh+1)//2].ctypes.data,D[y:].ctypes.data,Dc[y//2:y//2+(bh+1)//2].ctypes.data,w,bh,w,1,2,0,y,h)
    src=dec(A,C); out=dec(D,Dc); delta=out-src; ring=(rad>=18)&(rad<=42); dr=delta[ring]
    print('CB',cb,'avg delta RGB',[round(float(v),2) for v in dr.mean(axis=0)],'ratio G/R',round(float(dr[:,1].mean()/dr[:,0].mean()),3),'B/R',round(float(dr[:,2].mean()/dr[:,0].mean()),3))
