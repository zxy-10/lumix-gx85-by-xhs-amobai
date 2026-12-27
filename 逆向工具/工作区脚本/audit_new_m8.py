import sys, os, numpy as np
sys.path.insert(0, r'D:\19426\MyDocuments\deepseek-harness\default-workspace')
from compare_new_m8 import build_m8,h8_from_m8,upsample_p,apply_halo_new,rgb_from_fmt0
W,H=1920,1080
y=np.zeros((H,W),np.uint8); y[440:640,860:1060]=255; c=np.zeros((H,W),np.int8)
m8=build_m8(y); h8,radii=h8_from_m8(m8); print('m8 shape',m8.shape,'radii',radii)
p=upsample_p(h8,H,W,1300)
print('corner p',int(p[0,0]),int(p[0,-1]),int(p[-1,0]),int(p[-1,-1]))
# 10 px outside right edge (center row)
for d in (10,20,40):
    x=1060+d; print('d',d,'p',int(p[540,x]))
# ratio using pure black bg / white block, halo-only YCbCr decode
yn,cn,_=apply_halo_new(y,c,1300)
out=rgb_from_fmt0(yn,cn); src=rgb_from_fmt0(y,c)
for d in (10,20,40):
    x=1060+d; dl=out[540,x].astype(float)-src[540,x]; print('rgb d',d,'delta',dl.tolist(),'ratio',round(float(dl[1]/dl[0]),3),round(float(dl[2]/dl[0]),3))
# monotonic p to right
row=p[540,1060:1300]; diff=np.diff(row.astype(int)); print('monotonic nonincreasing',bool((diff<=0).all()),'min/max diff',diff.min(),diff.max())
# low luma flat bit-exact
low=np.full((H,W),100,np.uint8); c0=np.zeros((H,W),np.int8); yl,cl,p0=apply_halo_new(low,c0,1300); print('low flat p any',bool(p0.any()),'bitexact',np.array_equal(yl,low) and np.array_equal(cl,c0))
# white block core
D,Dc=apply_halo_new(y,c,1300); print('core YCbCr',int(D[540,960]),int(Dc[540,960]),int(Dc[540,961]),'core RGB',rgb_from_fmt0(D,Dc)[540,960].tolist())
