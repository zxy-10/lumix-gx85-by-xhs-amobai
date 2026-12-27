from PIL import Image
import numpy as np, os
src=r'D:\19426\MyDocuments\deepseek-harness\default-workspace\card_jpg_b362_halation_test'
for n in ('P1170090.JPG','P1170091.JPG','P1170092.JPG'):
    im=Image.open(os.path.join(src,n)).convert('YCbCr'); a=np.asarray(im).astype(np.float32); y=a[:,:,0]; cb=a[:,:,1]; cr=a[:,:,2]
    # horizontal gradient per row in central 2/3 width
    sub=a[:,800:4000,:]
    d=np.mean(np.abs(sub[1:]-sub[:-1]),axis=(1,2))
    top=np.argsort(d)[-10:][::-1]
    print(n,'top row diffs',[(int(i),round(float(d[i]),2)) for i in top],'mid diff 1724',round(float(d[1723]),2),'median',round(float(np.median(d)),2))
    # chroma difference specifically
    for ch,name in ((1,'Cb'),(2,'Cr')):
        dc=np.mean(np.abs(a[1:,800:4000,ch]-a[:-1,800:4000,ch]),axis=1); t=np.argsort(dc)[-5:][::-1]
        print('  ',name,[(int(i),round(float(dc[i]),2)) for i in t],'1724',round(float(dc[1723]),2),'median',round(float(np.median(dc)),2))
