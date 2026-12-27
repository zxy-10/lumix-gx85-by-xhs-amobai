import os, struct, glob, datetime, collections
def boxes(d,start,end):
    p=start; out=[]
    while p+8<=end:
        sz,typ=struct.unpack_from('>I4s',d,p); hdr=8
        if sz==1: sz=struct.unpack_from('>Q',d,p+8)[0]; hdr=16
        elif sz==0: sz=end-p
        if sz<hdr or p+sz>end: break
        out.append((typ.decode('latin1'),p,sz,hdr)); p+=sz
    return out
def child(d,par,typ):
    for c in boxes(d,par[1]+par[3],par[1]+par[2]):
        if c[0]==typ: return c
def find_info(path):
    d=open(path,'rb').read()
    # pana record inside PANA box
    tag=hdr=None; rate=None
    i=d.find(b'PANA')
    while i>=0:
        box=i-4
        if box>=0:
            sz=struct.unpack_from('>I',d,box)[0]
            if 8<=sz<=len(d)-box:
                data=d[i+4:i+4+min(sz-8,200)]
                hdr=data[0]
                for k in range(0,max(0,len(data)-10)):
                    L=data[k]
                    if 1<=L<=3 and all(33<=c<=57 or 65<=c<=90 for c in data[k+1:k+1+L]) and data[k+4:k+8]==b'\x1e\x00\x00\x00':
                        tag=data[k+1:k+1+L].decode(); rate=data[k+9]; break
                break
        i=d.find(b'PANA',i+1)
    # audio fourcc heuristics near audio trak
    audio='mp4a' if b'mp4a' in d[:20000] else ('twos' if b'twos' in d[:20000] else '?')
    res=fps=None
    moov=None
    for t,p,s,h in boxes(d,0,len(d)):
        if t=='moov': moov=(t,p,s,h); break
    if moov:
        for c in boxes(d,moov[1]+moov[3],moov[1]+moov[2]):
            if c[0]!='trak': continue
            mdia=child(d,c,'mdia'); hdlr=child(d,mdia,'hdlr')
            if not hdlr: continue
            handler=d[hdlr[1]+hdlr[3]+8:hdlr[1]+hdlr[3]+12]
            tkhd=child(d,c,'tkhd')
            if tkhd and handler==b'vide':
                tk=d[tkhd[1]:tkhd[1]+tkhd[2]]
                w,hgt=struct.unpack_from('>II',tk,len(tk)-8)
                res=f'{w>>16}x{hgt>>16}'
            if handler==b'vide':
                mdhd=child(d,mdia,'mdhd'); md=d[mdhd[1]:mdhd[1]+mdhd[2]]
                ts=struct.unpack_from('>I',md,20)[0]
                minf=child(d,mdia,'minf'); stbl=child(d,minf,'stbl'); stts=child(d,stbl,'stts')
                b=d[stts[1]+8:stts[1]+stts[2]]
                n=struct.unpack_from('>I',b,4)[0]
                if n:
                    cnt,delta=struct.unpack_from('>II',b,8)
                    if delta: fps=round(ts/delta,2)
    return hdr,tag,rate,audio,res,fps
rows=[]
for path in glob.glob(r'G:\DCIM\**\*.MP4',recursive=True):
    try:
        hdr,tag,rate,audio,res,fps=find_info(path)
        st=os.stat(path)
        rows.append((st.st_mtime,os.path.basename(path),st.st_size,hdr,tag,rate,audio,res,fps))
    except Exception as e:
        rows.append((0,os.path.basename(path),0,'ERR',str(e),None,'','',None))
rows.sort()
for r in rows:
    t=datetime.datetime.fromtimestamp(r[0]).strftime('%m-%d %H:%M')
    print(f'{t} {r[1]} {r[2]:>10} hdr={r[3]!r} tag={r[4]} rate={r[5] if r[5] is None else hex(r[5])} audio={r[6]} {r[7]} fps={r[8]}')
