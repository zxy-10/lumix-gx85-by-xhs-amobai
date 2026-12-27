from PIL import Image
import numpy as np
p=r'D:\19426\MyDocuments\deepseek-harness\default-workspace\card_jpg_b360_halation\P1170082.JPG'
y=np.asarray(Image.open(p).convert('YCbCr'))[:,:,0]
for t in (188,200,210,220,225,230,232,235,240,245,250,254):
    print(t, int((y>=t).sum()), round(float((y>=t).mean()),4))
print('max',y.max(),'p99',np.percentile(y,99),'p99.9',np.percentile(y,99.9),'p99.99',np.percentile(y,99.99))
