import urllib.request, urllib.parse, json, os, time
ROOT=r'D:\19426\桌面\NOVA-实时预览-b367'
data=open(ROOT+r'\samples\P1170091.JPG','rb').read(); r=urllib.request.urlopen(urllib.request.Request('http://127.0.0.1:8765/api/upload',data=data,method='POST')); j=json.load(r); print('upload',j)
for g,s,fn in ((950,0,'soft_hal_only.jpg'),(0,0,'soft_off.jpg'),(950,1,'soft_grain_low.jpg'),(950,1,'soft_full.jpg')):
    p={'id':j['id'],'gain':g,'grain':s,'size':1,'chroma':1,'bw':0,'full':1 if fn=='soft_full.jpg' else 0}; url='http://127.0.0.1:8765/api/render?'+urllib.parse.urlencode(p); t=time.time(); r=urllib.request.urlopen(url); d=r.read(); print(fn,'%.2fs'%(time.time()-t),'ms',r.headers.get('X-Render-Ms'),'out',r.headers.get('X-Out-Width'),r.headers.get('X-Out-Height'),'bytes',len(d)); open(os.path.join(r'D:\19426\MyDocuments\deepseek-harness\default-workspace',fn),'wb').write(d)
