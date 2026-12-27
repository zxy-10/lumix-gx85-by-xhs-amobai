import sys, numpy as np
sys.path.insert(0, r'D:\19426\MyDocuments\deepseek-harness\default-workspace')
from fullframe_800t import *
H,W=1080,1920; y=np.zeros((H,W),np.uint8); y[:,900:1020]=255; c=np.zeros((H,W),np.int8)
yo,co,p,info=apply_halo_full(y,c,1300)
for col in (1040,1080,1120,1200,1300,1400,1500):
    vals=p[100:980,col]
    print('x',col,'p min/max',int(vals.min()),int(vals.max()),'unique_count',len(np.unique(vals)))
# choose col with non-saturated range and compare rows
col=1400; vals=p[100:980,col]; print('col',col,'unique',np.unique(vals)[:10], 'rows uniform', bool(np.all(vals==vals[0])))
