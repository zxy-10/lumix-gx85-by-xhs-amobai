import urllib.request, urllib.parse, json, os
ROOT=r'D:\19426\桌面\NOVA-实时预览-b367'
data=open(ROOT+r'\samples\P1170091.JPG','rb').read(); r=urllib.request.urlopen(urllib.request.Request('http://127.0.0.1:8765/api/upload',data=data,method='POST')); j=json.load(r); print('upload',j)
for grain,size,fn in ((0,0,'new_hal_only.jpg'),(1,0,'new_grain_low.jpg'),(2,1,'new_grain_mid.jpg'),(2,1,'new_full.jpg')):
    p={'id':j['id'],'grain':grain,'size':size,'chroma':1,'bw':0,'full':1 if fn=='new_full.jpg' else 0}; p['hal']=0  # server should ignore and fix halo
    url='http://127.0.0.1:8765/api/render?'+urllib.parse.urlencode(p); r=urllib.request.urlopen(url); d=r.read(); print(fn,'ms',r.headers.get('X-Render-Ms'),'out',r.headers.get('X-Out-Width'),r.headers.get('X-Out-Height'),'bytes',len(d)); open(os.path.join(r'D:\19426\MyDocuments\deepseek-harness\default-workspace',fn),'wb').write(d)
