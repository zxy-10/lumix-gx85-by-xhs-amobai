from PIL import Image
import numpy as np, os
src=r'D:\19426\MyDocuments\deepseek-harness\default-workspace\card_jpg_b363_halation_test'
for n,row in (('P1170093.JPG',1736),('P1170094.JPG',1741)):
    a=np.asarray(Image.open(os.path.join(src,n)).convert('RGB')).astype(np.float32); h,w=a.shape[:2]
    print('===',n,'row',row)
    for i in range(8):
        seg=a[row,i*w//8:(i+1)*w//8]; print(' x',i,'RGB',[round(float(seg[:,k].mean()),1) for k in range(3)])
    # compare row above (1700)
    print(' row1700')
    for i in range(8):
        seg=a[1700,i*w//8:(i+1)*w//8]; print(' x',i,'RGB',[round(float(seg[:,k].mean()),1) for k in range(3)])
    # scene mean brightness above boundary rows1500-1720 across x (Y approx mean RGB)
    yb=a[1500:1720].mean(axis=(0,2)); print(' scene above Y profile',[round(float(yb[i*w//8:(i+1)*w//8].mean()),1) for i in range(8)])
