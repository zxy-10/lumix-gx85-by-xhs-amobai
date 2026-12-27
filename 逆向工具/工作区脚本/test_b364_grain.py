import ctypes, os, numpy as np
WS=r'D:\19426\MyDocuments\deepseek-harness\default-workspace'; P=ctypes.c_void_p
base=ctypes.CDLL(os.path.join(WS,'opt','base.dll')); new=ctypes.CDLL(os.path.join(WS,'libg9g_b364.dll'))
for d in (base,new): d.host_band.argtypes=[P,P,ctypes.c_uint,ctypes.c_uint,ctypes.c_uint,ctypes.c_int,ctypes.c_int,ctypes.c_uint,ctypes.c_uint]; d.host_set_cfg.argtypes=[ctypes.c_int]*5
ok=True; n=0
for w,h in ((64,48),(1920,1080),(4592,3448)):
    rng=np.random.default_rng(w+h); A=(rng.random((h,w))*255).astype(np.uint8); D1=np.empty_like(A); D2=np.empty_like(A)
    for lv in (1,2,3):
        for sz in (0,1,2):
            for cl in (0,1):
                for st in (1,2):
                    base.host_set_cfg(0,sz,cl,0,0); new.host_set_cfg(0,sz,cl,0,0); base.host_band(A.ctypes.data,D1.ctypes.data,w,h,w,lv,cl,1234,st); new.host_band(A.ctypes.data,D2.ctypes.data,w,h,w,lv,cl,1234,st); ok &= np.array_equal(D1,D2); n+=1
print('grain bit-exact',ok,n,'work',new.host_work())
