import numpy as np
rng=np.random.default_rng(1)
def enc(r,g,b):
    y=(77*r+150*g+29*b+128)>>8
    cb=(-43*r-85*g+128*b+128)>>8
    cr=(128*r-107*g-21*b+128)>>8
    return y,cb,cr
def dec(y,cb,cr):
    return (y+((1436*cr+512)>>10), y-((352*cb+731*cr+512)>>10), y+((1815*cb+512)>>10))
for name, vals in [('white',(255,255,255)),('gray',(128,128,128)),('red',(200,20,20)),('random',(180,90,60))]:
    y,cb,cr=enc(*vals); r2,g2,b2=dec(y,cb,cr); print(name,'enc',y,cb,cr,'dec',r2,g2,b2)
# test actual image roundtrip
from PIL import Image
im=np.asarray(Image.open(r'D:\19426\MyDocuments\deepseek-harness\default-workspace\card_jpg_b362_halation_test\P1170091.JPG').convert('YCbCr').resize((200,150)))
Y=im[:,:,0].astype(int); Cb=im[::2,::2,1].astype(int)-128; Cr=im[::2,::2,2].astype(int)-128
# decoder for two pixels same chroma
r=Y[0::2]+ ((1436*Cr+512)>>10); g=Y[0::2]-((352*Cb+731*Cr+512)>>10); b=Y[0::2]+((1815*Cb+512)>>10)
print('r range',r.min(),r.max(),'sample',r[10,10],g[10,10],b[10,10], 'orig rgb', im[10,10])
