from PIL import Image
import numpy as np, os
src=r'D:\19426\MyDocuments\deepseek-harness\default-workspace\card_jpg_dbg_overlay'
BS=12; GAP=3; N=20; span=N*BS+(N-1)*GAP
for n in ('P1170095.JPG','P1170096.JPG'):
    a=np.asarray(Image.open(os.path.join(src,n)).convert('YCbCr')); h,w=a.shape[:2]; y=a[:,:,0]
    print('===',n)
    for label,row0 in (('top',0),('bottom',h//2)):
        y0=24 if label=='top' else (h-24-span-16-BS); my=(y0+span+16) if label=='top' else (y0+span+4)
        vals=[]
        for i in range(20):
            bx=24+i*(BS+GAP); by=my
            v=float(y[by+4:by+8,bx+4:bx+8].mean()); vals.append(round(v))
        print(label,'meta Y',vals)
        # decode candidates
        meta=[int(round(v)) for v in vals]
        print('  full[0],W,H,[3],[4],stride,row0,H,pfmt,ptrlo:',meta[1],meta[2]+(meta[3]<<8),meta[4]+(meta[5]<<8),meta[6]+(meta[7]<<8),meta[8]+(meta[9]<<8),meta[10]+(meta[11]<<8),meta[12]+(meta[13]<<8),meta[14]+(meta[15]<<8),meta[16],meta[18]+(meta[19]<<8))
