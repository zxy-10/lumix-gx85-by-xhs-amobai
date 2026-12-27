from PIL import Image
import numpy as np, os
src=r'D:\19426\MyDocuments\deepseek-harness\default-workspace\card_jpg_b362_halation_test'
for n in ('P1170091.JPG','P1170090.JPG'):
    y=np.asarray(Image.open(os.path.join(src,n)).convert('YCbCr'))[:,:,0]; h,w=y.shape; GH=(h*128+(w>>1))//w
    print('===',n,'GH',GH)
    for Y0 in (218,220,225,230,236):
        exc=np.zeros(256,np.int32)
        for v in range(256):
            if v>=Y0:
                lin=((v-Y0)*255)//(255-Y0); exc[v]=(lin*lin)>>8
        xlims=[(gx*w)//128 for gx in range(129)]; mx=0; active=0; cells=[]
        for gy in range(GH):
            ya=(gy*h)//GH; yb=((gy+1)*h)//GH
            for gx in range(128):
                samp=y[ya:yb:4,xlims[gx]:xlims[gx+1]:4]; e=exc[samp]
                if e.size:
                    m=int(e.sum()//e.size); pk=int(e.max()); val=(m*2+pk+1)//3
                else: val=0
                if val: active+=1
                if val>mx: mx=val
                if val>=10: cells.append((gy,gx,val))
        print('Y0',Y0,'maxExc',mx,'active',active,'cells>=10',len(cells),'sample',cells[:5])
