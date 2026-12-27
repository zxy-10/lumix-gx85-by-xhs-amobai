import struct,os
p=r'G:\DCIM\117_PANA\P1170053.MP4'
d=open(p,'rb').read()
# parse PANA, print first 120 bytes annotated
i=d.find(b'PANA'); box=i-4; sz=struct.unpack_from('>I',d,box)[0]
data=d[i+4:i+4+200]
print('PANA size',sz,'data first 80:',data[:80].hex(' '))
# print moov times, ftyp brand, free sizes, audio stsd entries
# locate sample entries by scanning trak/mdia for stsd
def boxes(buf,start,end):
    p=start
    while p+8<=end:
        s,t=struct.unpack_from('>I4s',buf,p); hdr=8
        if s==1: s=struct.unpack_from('>Q',buf,p+8)[0]; hdr=16
        elif s==0: s=end-p
        if s<hdr or p+s>end: break
        yield t.decode('latin1'),p,s,hdr
        p+=s
def child(buf,start,end,typ):
    for t,p,s,h in boxes(buf,start,end):
        if t==typ: return p,s,h
for t,p,s,h in boxes(d,0,len(d)):
    if t=='ftyp':
        print('ftyp:',d[p+8:p+s])
    if t=='moov':
        for t2,p2,s2,h2 in boxes(d,p+h,p+s):
            if t2=='trak':
                mdia=child(d,p2+h2,p2+s2,'mdia'); hdlr=child(d,mdia[0]+mdia[2],mdia[0]+mdia[1],'hdlr') if mdia else None
                # simpler
        break
# find stsd fourcc and bytes around
for off in (0x1a5,0x9e9):
    pass
# dump bytes of stsd boxes via recursive walker
def walk(start,end,depth=0):
    for t,p,s,h in boxes(d,start,end):
        if t in ('stsd',):
            print('stsd@',p,'size',s,'data:',d[p+8:p+8+min(s-8,80)].hex(' '))
        if t in ('moov','trak','mdia','minf','stbl'):
            walk(p+h,p+s,depth+1)
walk(0,len(d))
