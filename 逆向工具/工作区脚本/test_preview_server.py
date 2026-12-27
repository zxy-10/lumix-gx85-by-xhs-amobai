import urllib.request, json, time, os, io
from PIL import Image
import numpy as np
ROOT=r'D:\19426\MyDocuments\deepseek-harness\default-workspace\preview_b367'
def upload(path):
    data=open(path,'rb').read(); req=urllib.request.Request('http://127.0.0.1:8765/api/upload',data=data,method='POST',headers={'Content-Type':'application/octet-stream'}); t=time.time(); r=urllib.request.urlopen(req); j=json.load(r); print('upload',os.path.basename(path),j,'%.2fs'%(time.time()-t)); return j
def render(sid,**kw):
    p={'id':sid,'hal':2,'grain':0,'size':0,'chroma':1,'bw':0,'full':0}; p.update(kw); url='http://127.0.0.1:8765/api/render?'+urllib.parse.urlencode(p); t=time.time(); r=urllib.request.urlopen(url); d=r.read(); dt=time.time()-t; print('render',kw,'%.2fs'%dt,'ms_hdr',r.headers.get('X-Render-Ms'),'bytes',len(d),'out',r.headers.get('X-Out-Width'),r.headers.get('X-Out-Height')); return d
import urllib.parse
j=upload(os.path.join(ROOT,'samples','P1170091.JPG')); sid=j['id']
for kw in ({'hal':2,'grain':0},{'hal':0,'grain':1},{'hal':2,'grain':1},{'hal':0,'grain':0},{'hal':3,'grain':0,'full':1}):
    d=render(sid,**kw)
    if kw.get('full'):
        open(os.path.join(ROOT,'test_full.jpg'),'wb').write(d)
        im=Image.open(io.BytesIO(d)); print('full size',im.size)
    elif kw=={'hal':2,'grain':0}:
        open(os.path.join(ROOT,'test_preview.jpg'),'wb').write(d)
