import ctypes, os, numpy as np
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'
lib=ctypes.CDLL(os.path.join(WS,'libg9g_host.dll')); P=ctypes.c_void_p
lib.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_int]; lib.host_halation.restype=None
w,h=1920,1080; A=np.full((h,w),16,np.uint8); hc=(h+1)//2; C=np.zeros((hc,w,2),np.int8)
yy,xx=np.mgrid[0:h,0:w]; m=((xx-960)**2+(yy-540)**2)<=18*18; A[m]=255; C[((xx[::2][:hc]-960)**2+(yy[::2][:hc]-540)**2)<=18*18,1]=30
D=A.copy(); Dc=C.copy()
lib.host_halation(A.ctypes.data,C.ctypes.data,D.ctypes.data,Dc.ctypes.data,w,h,w,1,2,0,0)
dY=D.astype(int)-A.astype(int); dC=Dc.astype(int)-C.astype(int)
print('Y halo nonzero rows', np.where(dY.max(axis=1)>0)[0][[0,-1]] if (dY>0).any() else None)
ys,xs=np.where(np.abs(dC).max(axis=2)>0)
print('C changed rows min/max',ys.min(),ys.max(),'cols',xs.min(),xs.max(),'n',len(ys))
# pick max delta
i=np.argmax(np.abs(dC).max(axis=2)); r,c=np.unravel_index(i,dC.shape[:2]); print('max chroma delta at chroma row',r,'col',c,'delta',dC[r,c],'Y row(s)',2*r,2*r+1,'Yadd',dY[2*r,c] if 2*r<h else None, 'Dc',Dc[r,c], 'C',C[r,c])
for dx in (20,40,80,160):
    # find chroma row with max delta near col 960+dx
    col=960+dx; rr=int(np.argmax(np.abs(dC[:,col,1]))); print('col',col,'best chroma row',rr,'deltaCr',dC[rr,col,1],'Yadd at row',2*rr,dY[2*rr,col])
# Y halo at row 540 col 980 and chroma around
print('Y row540 col980',dY[540,980],'chroma row270 col980',dC[270,980], 'chroma rows 260..280 col980 max',dC[260:281,980].max(axis=0))
