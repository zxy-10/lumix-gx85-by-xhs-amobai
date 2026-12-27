import ctypes, numpy as np
from PIL import Image
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
d=ctypes.CDLL(WS+r'\opt\libg9g_smallr.dll'); d.host_soft_halation.argtypes=[P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,P]
W,H=1920,1080; src=np.zeros((H,W,3),np.uint8); src[440:640,860:1060]=255; n=W*H; out=np.empty_like(src); work=np.zeros(4*n+16+W*4,dtype=np.uint8)
d.host_soft_halation(src.ctypes.data,out.ctypes.data,W,H,950,work.ctypes.data)
# visualize delta p as grayscale crop around block, scale
p=out[:,:,0].astype(np.int16); crop=np.clip(out[300:780,700:1220,0].astype(np.int16)*3,0,255).astype(np.uint8)
Image.fromarray(crop).save(WS+r'\smallr_crop.png')
print('max',int(out.max()),'corner sample',out[430,850].tolist(),'edge sample',out[540,1060+5].tolist())
