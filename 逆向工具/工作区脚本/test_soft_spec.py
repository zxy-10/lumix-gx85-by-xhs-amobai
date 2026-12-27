import ctypes, numpy as np, time
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
d=ctypes.CDLL(WS+r'\libg9g_preview2.dll')
d.host_soft_halation.argtypes=[P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,P]
d.host_soft_halation_mask.argtypes=[P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,P]
d.host_soft_add_halo.argtypes=[P,P,ctypes.c_uint,ctypes.c_uint]
def hal(src, gain=950):
    h,w=src.shape[:2]; n=w*h; work=np.zeros(4*n+16+w*4,dtype=np.uint8); out=np.empty_like(src)
    d.host_soft_halation(src.ctypes.data,out.ctypes.data,w,h,gain,work.ctypes.data); return out
def mask(src,gain=950):
    h,w=src.shape[:2]; n=w*h; work=np.zeros(4*n+16+w*4,dtype=np.uint8); p=np.empty((h,w),np.uint8)
    d.host_soft_halation_mask(src.ctypes.data,p.ctypes.data,w,h,gain,work.ctypes.data); return p
# acceptance 1: 1920x1080, 200x200 white block
W,H=1920,1080; img=np.zeros((H,W,3),np.uint8); img[440:640,860:1060]=255
t=time.time(); out=hal(img); print('hal time 1920',round(time.time()-t,3))
print('center block',out[540,960].tolist())
for dist in (5,20,40,60,100):
    x=1060+dist; pix=out[540,x].astype(int); delta=pix  # background black
    print('d',dist,'RGB',pix.tolist(),'ratio',round(delta[1]/delta[0],3) if delta[0] else None, round(delta[2]/delta[0],3) if delta[0] else None)
# acceptance 2: flat low luma
low=np.full((H,W,3),100,np.uint8); low[:,:,2]=120  # y low
y=(77*low[:,:,0].astype(int)+150*low[:,:,1].astype(int)+29*low[:,:,2].astype(int))>>8
print('low y max',y.max(),'bit-exact',np.array_equal(hal(low),low))
# acceptance 3: gain 0 off
print('off bit-exact',np.array_equal(hal(img,gain=0),img))
# near dark pixels next to block? check y<=170 neighbor changes (expected halo)
# acceptance 4 use smaller frame W=600 block 200? test p profile
W2=400; H2=400; img2=np.zeros((H2,W2,3),np.uint8); img2[100:300,100:300]=255
out2=hal(img2); print('W400 d5/20/40',[(d,out2[200,300+d].tolist()) for d in (5,20,40)])
# performance full 4592x3448
Wf,Hf=4592,3448; big=np.zeros((Hf,Wf,3),np.uint8); big[1000:1400,1000:1400]=255; t=time.time(); _=hal(big); print('full halation s',round(time.time()-t,2))
