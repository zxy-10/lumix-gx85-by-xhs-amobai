from PIL import Image
import numpy as np, os
src=r'D:\19426\MyDocuments\deepseek-harness\default-workspace\card_jpg_b362_halation_test'
for n in ('P1170091.JPG','P1170092.JPG','P1170090.JPG'):
    y=np.asarray(Image.open(os.path.join(src,n)).convert('YCbCr'))[:,:,0]
    h,w=y.shape
    ys,xs=np.where(y>=236)
    print('===',n,'count>=236',len(ys))
    if len(ys):
        print(' bbox x',xs.min(),xs.max(),'y',ys.min(),ys.max(),'quadrants',int((xs<w/2).sum()),int((xs>=w/2).sum()),int((ys<h/2).sum()),int((ys>=h/2).sum()))
        # cluster rough: top 5 rows by count
        uy,cy=np.unique(ys,return_counts=True); idx=np.argsort(cy)[-10:][::-1]; print(' top rows',[(int(uy[i]),int(cy[i])) for i in idx])
        ux,cx=np.unique(xs,return_counts=True); idx=np.argsort(cx)[-10:][::-1]; print(' top cols',[(int(ux[i]),int(cx[i])) for i in idx])
    for t in (220,225,230,232,234,236,240):
        print(' >=',t,int((y>=t).sum()),end=';')
    print()
    # LED area central strip stats; approximate x 1800-3000, y 500-2400
    sub=y[500:2400,1800:3000]; print(' central max',int(sub.max()),'p99.9',int(np.percentile(sub,99.9)),'>=230',int((sub>=230).sum()),'>=236',int((sub>=236).sum()))
