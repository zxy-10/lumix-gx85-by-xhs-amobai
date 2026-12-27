from PIL import Image
import numpy as np, os
src=r'D:\19426\MyDocuments\deepseek-harness\default-workspace\card_jpg_b363_halation_test'
for n in ('P1170093.JPG','P1170094.JPG'):
    a=np.asarray(Image.open(os.path.join(src,n)).convert('YCbCr')).astype(np.float32); h,w=a.shape[:2]
    y=a[:,:,0]; cb=a[:,:,1]; cr=a[:,:,2]
    # red excess over green/blue approximated via Cr and Y; use redness = Cr - 128 (or R - (G+B)/2)
    red=cr-128
    prof=red.mean(axis=1)
    idx=np.argsort(prof)[-15:][::-1]
    print('===',n,'top red rows',[(int(i),round(float(prof[i]),1)) for i in idx])
    for yy in (1600,1650,1700,1710,1720,1723,1724,1725,1730,1740,1750,1800):
        row=red[yy]; print(' row',yy,'mean',round(float(row.mean()),1),'left',round(float(row[:800].mean()),1),'mid',round(float(row[1800:2800].mean()),1),'right',round(float(row[-800:].mean()),1))
    # width profile at peak row
    yy=int(idx[0]); row=red[yy]; print(' peak row',yy,'x quartiles',[round(float(row[i*w//8:(i+1)*w//8].mean()),1) for i in range(8)])
