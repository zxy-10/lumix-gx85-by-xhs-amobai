from PIL import Image
import numpy as np, os
src=r'D:\19426\MyDocuments\deepseek-harness\default-workspace\card_jpg_b362_halation_test'
y=np.asarray(Image.open(os.path.join(src,'P1170091.JPG')).convert('YCbCr'))[:,:,0]
h,w=y.shape; GH=(h*128+(w>>1))//w; print('GH',GH)
exc=np.zeros(256,np.int32)
for v in range(256):
    if v<236: exc[v]=0
    else:
        lin=((v-236)*255)//19; exc[v]=(lin*lin)>>8
print('exc 240,245,250,251,255',exc[240],exc[245],exc[250],exc[251],exc[255], 'pixels>=236',int((y>=236).sum()))
xlims=[(gx*w)//128 for gx in range(129)]
active=0; mx=0; tot=0; vals=[]
for gy in range(GH):
    ya=(gy*h)//GH; yb=((gy+1)*h)//GH
    for gx in range(128):
        x0=xlims[gx]; x1=xlims[gx+1]
        samp=y[ya:yb:4, x0:x1:4]
        e=exc[samp]
        if e.size:
            m=int(e.sum()//e.size); pk=int(e.max()); val=(m*2+pk+1)//3
        else: val=0
        vals.append(val); tot+=val
        if val: active+=1; mx=max(mx,val)
print('grid active cells',active,'of',GH*128,'max excitation',mx,'sum',tot,'mean',tot/(GH*128))
# top active cells coords
arr=np.array(vals).reshape(GH,128); idx=np.dstack(np.unravel_index(np.argsort(arr.ravel())[-10:],arr.shape))[0]
print('top cells',[(int(a),int(b),int(arr[a,b])) for a,b in idx])
