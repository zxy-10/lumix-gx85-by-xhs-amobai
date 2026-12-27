import ctypes, os, numpy as np
from PIL import Image
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
d=ctypes.CDLL(os.path.join(WS,'libg9g_b366.dll')); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
def run(A,C,w,h,bands=True,level=2):
    D=A.copy(); Dc=C.copy()
    if bands:
        hb=h//2
        for y in (0,hb):
            bh=hb; d.host_halation(A[y:].ctypes.data,C[y//2:y//2+(bh+1)//2].ctypes.data,D[y:].ctypes.data,Dc[y//2:y//2+(bh+1)//2].ctypes.data,w,bh,w,1,level,0,y,h)
    else: d.host_halation(A.ctypes.data,C.ctypes.data,D.ctypes.data,Dc.ctypes.data,w,h,w,1,level,0,0,h)
    return D,Dc
w,h=1920,1080; yy,xx=np.mgrid[0:h,0:w]; C=np.zeros((h//2,w),np.int8)
for (cx,cy) in ((960,540),(967,547),(960,300),(950,545)):
    A=np.full((h,w),16,np.uint8); A[(xx-cx)**2+(yy-cy)**2<=8*8]=255
    D,_=run(A,C,w,h); dy=D.astype(int)-A.astype(int)
    angs=np.linspace(0,2*np.pi,24,endpoint=False); pks=[]; rs=[]
    for th in angs:
        best=(0,0)
        for r in np.arange(8,50,0.5):
            x=int(round(cx+r*np.cos(th))); y=int(round(cy+r*np.sin(th)))
            if 0<=x<w and 0<=y<h:
                v=dy[y,x]
                if v>best[0]: best=(v,r)
        pks.append(best[0]); rs.append(best[1])
    print('center',cx,cy,'peak int min/mean/max',min(pks),round(float(np.mean(pks)),1),max(pks),'radius min/mean/max',min(rs),round(float(np.mean(rs)),1),max(rs))
    if (cx,cy)==(960,540):
        Image.fromarray(np.clip(dy*6,0,255).astype(np.uint8)).crop((880,460,1040,620)).resize((640,640),Image.Resampling.NEAREST).save(os.path.join(WS,'ring_shape_zoom.png'))
# threshold Y moderate boundary test
for val in (200,220,230,255):
    for name,cy in (('above',470),('straddle',540)):
        A=np.full((h,w),16,np.uint8); A[(xx-960)**2+(yy-cy)**2<=20*20]=val; Db,_=run(A,C,w,h); Df,_=run(A,C,w,h,bands=False); diff=np.abs(Db.astype(int)-Df.astype(int)); rm=diff.max(axis=1); print('val',val,name,'maxdiff',int(diff.max()),'brows',int(rm[539]),int(rm[540]))
