import urllib.request, urllib.parse, json
ROOT=r'D:\19426\MyDocuments\deepseek-harness\default-workspace\preview_b367'
data=open(ROOT+r'\samples\P1170091.JPG','rb').read(); req=urllib.request.Request('http://127.0.0.1:8765/api/upload',data=data,method='POST'); r=urllib.request.urlopen(req); j=json.load(r); print(j)
p={'id':j['id'],'hal':2,'grain':0,'size':0,'chroma':1,'bw':0,'full':0}
url='http://127.0.0.1:8765/api/render?'+urllib.parse.urlencode(p); print(url)
try:
    r=urllib.request.urlopen(url); print(r.status,r.headers.get('X-Render-Ms'),len(r.read()))
except urllib.error.HTTPError as e:
    print('ERR',e.code,e.headers.get('Content-Type'),e.read()[:500])
