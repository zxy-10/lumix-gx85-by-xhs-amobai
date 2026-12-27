import ctypes, os, numpy as np
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
w,h=1920,1080; yy,xx=np.mgrid[0:h,0:w]; C=np.zeros((h//2,w),np.int8); rad=np.sqrt((xx-960)**2+(yy-540)**2).astype(int)
for ki in (180,190,200,210,220,230):
    d=ctypes.CDLL(os.path.join(WS,f'opt/gw160_ki{ki}.dll')); d.host_halation.argtypes=[P,P,P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]
    def run(A):
        D=A.copy(); Dc=C.copy(); hb=h//2
        for y in (0,hb):
            bh=hb; d.host_halation(A[y:].ctypes.data,C[y//2:y//2+(bh+1)//2].ctypes.data,D[y:].ctypes.data,Dc[y//2:y//2+(bh+1)//2].ctypes.data,w,bh,w,1,2,0,y,h)
        return D
    res=[]
    for val in (190,230):
        A=np.full((h,w),16,np.uint8); A[rad<=40]=val; D=run(A); dy=D.astype(int)-A.astype(int); peak=max(float(dy[(rad>=r)&(rad<r+4)].mean()) for r in range(40,160,4)); center=float(dy[rad<38].mean()); res.append((val,round(peak,2),round(center,2),round(peak/center,1) if center>0 else 'inf'))
    A=np.full((h,w),16,np.uint8); A[rad<=8]=255; D=run(A); dy=D.astype(int)-A.astype(int); pk=max(float(dy[(rad>=r)&(rad<r+4)].mean()) for r in range(8,60,4)); res.append(('pt',round(pk,1)))
    print('KI',ki,res)
