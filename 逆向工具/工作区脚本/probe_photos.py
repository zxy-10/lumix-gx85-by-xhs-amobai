from PIL import Image
import numpy as np, os
src=r'D:\19426\MyDocuments\deepseek-harness\default-workspace\card_jpg_b362_halation_test'
def probe(im):
    # mimic probe_bw_chroma on full CbCr sampled 8x8, signed around 128
    a=np.asarray(im.convert('YCbCr')); h,w=a.shape[:2]; hc=(h+1)//2; Cb=a[::2,::2,1].astype(np.int16)-128; Cr=a[::2,::2,2].astype(np.int16)-128
    b0=Cb[0,0]; r0=Cr[0,0]; bad=0; rows=[]
    for iy in range(8):
        y=(iy*hc)//8; row_cb=Cb[y]; row_cr=Cr[y]; m=0
        for ix in range(8):
            x=(ix*(w//2))//8
            db=int(row_cb[x])-int(b0); dr=int(row_cr[x])-int(r0)
            if abs(db)>2 or abs(dr)>2: m+=1
        rows.append(m); bad+=m
    return bad, rows, (int(Cb.min()),int(Cb.max()),int(Cr.min()),int(Cr.max()))
for n in ('P1170090.JPG','P1170091.JPG','P1170092.JPG'):
    im=Image.open(os.path.join(src,n)); print(n, probe(im))
