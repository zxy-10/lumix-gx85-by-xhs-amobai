from PIL import Image
import numpy as np, os
src=r'D:\19426\MyDocuments\deepseek-harness\default-workspace\card_jpg_b362_halation_test'
for n in ('P1170091.JPG','P1170090.JPG'):
    y=np.asarray(Image.open(os.path.join(src,n)).convert('YCbCr'))[:,:,0]; h,w=y.shape; GH=(h*128+(w>>1))//w
    xlims=[(gx*w)//128 for gx in range(129)]
    means=[]; peaks=[]; fr225=[]; fr236=[]
    for gy in range(GH):
        ya=(gy*h)//GH; yb=((gy+1)*h)//GH
        for gx in range(128):
            s=y[ya:yb:4,xlims[gx]:xlims[gx+1]:4]
            if s.size==0: continue
            means.append(s.mean()); peaks.append(s.max()); fr225.append((s>=225).mean()); fr236.append((s>=236).mean())
    means=np.array(means); peaks=np.array(peaks); fr225=np.array(fr225); fr236=np.array(fr236)
    print('===',n)
    for cond,name in ((fr225>0,'fr225>0'),(fr225>0.3,'fr225>0.3'),(fr225>0.5,'fr225>0.5'),(fr236>0,'fr236>0'),(fr236>0.3,'fr236>0.3'),(means>180,'mean>180'),(means>200,'mean>200')):
        idx=cond
        if idx.sum(): print(f'{name:10s} cells {int(idx.sum()):4d} meanY avg {means[idx].mean():.0f} max {means[idx].max():.0f} | peak avg {peaks[idx].mean():.0f} | fr225 avg {fr225[idx].mean():.2f} | fr236 avg {fr236[idx].mean():.2f}')
    # top cells by meanY
    idx=np.argsort(means)[-10:][::-1]
    print('top meanY',[(int(i//128),int(i%128),round(float(means[i]),0),int(peaks[i]),round(float(fr225[i]),2)) for i in idx])
