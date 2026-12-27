import urllib.request, urllib.parse, json, os, time
ROOT=r'D:\19426\MyDocuments\deepseek-harness\default-workspace\preview_b367'
data=open(ROOT+r'\samples\P1170091.JPG','rb').read(); r=urllib.request.urlopen(urllib.request.Request('http://127.0.0.1:8765/api/upload',data=data,method='POST')); j=json.load(r); sid=j['id']
for full,fn in ((0,'test_grain_preview.jpg'),(1,'test_grain_full.jpg')):
    p={'id':sid,'hal':2,'grain':2,'size':0,'chroma':1,'bw':0,'full':full}; url='http://127.0.0.1:8765/api/render?'+urllib.parse.urlencode(p); t=time.time(); r=urllib.request.urlopen(url); d=r.read(); print(fn,'%.2fs'%(time.time()-t),'hdr_ms',r.headers.get('X-Render-Ms'),'size',r.headers.get('X-Out-Width'),r.headers.get('X-Out-Height'),'bytes',len(d)); open(os.path.join(ROOT,fn),'wb').write(d)
