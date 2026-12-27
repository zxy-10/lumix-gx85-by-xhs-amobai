import struct, sys, os
def be32(b,o=0): return struct.unpack_from('>I',b,o)[0]
def boxes_at(d,start,end):
    p=start; out=[]
    while p+8<=end:
        sz,typ=struct.unpack_from('>I4s',d,p)
        hdr=8
        if sz==1: sz=struct.unpack_from('>Q',d,p+8)[0]; hdr=16
        elif sz==0: sz=end-p
        if sz<hdr or p+sz>end: break
        out.append((typ.decode('latin1'),p,sz,hdr))
        p+=sz
    return out
def child(d,parent,type_):
    t,p,s,h=parent
    for c in boxes_at(d,p+h,p+s):
        if c[0]==type_: return c
    return None
def children(d,parent):
    t,p,s,h=parent
    return boxes_at(d,p+h,p+s)
def find_all(d,start,end,path=''):
    res=[]
    for t,p,s,h in boxes_at(d,start,end):
        res.append((path+'/'+t,p,s,h))
        if t in ('moov','trak','mdia','minf','stbl','udta','edts','dinf'):
            res+=find_all(d,p+h,p+s,path+'/'+t)
    return res
def parse_track(d, trak):
    t,p,s,h=trak
    tkhd=child(d,trak,'tkhd'); mdia=child(d,trak,'mdia')
    mdhd=child(d,mdia,'mdhd'); hdlr=child(d,mdia,'hdlr'); minf=child(d,mdia,'minf'); stbl=child(d,minf,'stbl')
    # handler
    hp,hs=hdlr[1]+hdlr[3],hdlr[2]
    handler=d[hp+8:hp+12].decode('latin1')
    # tkhd width/height: box total size, last 8 bytes
    tk=d[tkhd[1]:tkhd[1]+tkhd[2]]
    w,hgt = struct.unpack_from('>II', tk, len(tk)-8)
    # mdhd timescale duration version0
    md=d[mdhd[1]:mdhd[1]+mdhd[2]]; ver=md[8]
    if ver==0:
        ts,dur=struct.unpack_from('>II',md,20)
    else:
        ts,dur=struct.unpack_from('>IQ',md,28)
    stts=child(d,stbl,'stts'); stsz=child(d,stbl,'stsz')
    fps=None; nsamp=0; samples_total=0
    if stts:
        b=d[stts[1]+8:stts[1]+stts[2]]
        n=struct.unpack_from('>I',b,4)[0]
        delta=0; cnt=0
        for i in range(min(n,3)):
            c,dl=struct.unpack_from('>II',b,8+i*8)
            cnt+=c; delta+=c*dl
        if delta: fps=ts/delta
    if stsz:
        b=d[stsz[1]+8:stsz[1]+stsz[2]]
        const,count=struct.unpack_from('>II',b,4)
        nsamp=count
        if const: samples_total=const*count
        else:
            samples_total=sum(struct.unpack_from('>I',b,12+4*i)[0] for i in range(min(count, (len(b)-12)//4)))
    return handler, w>>16, hgt>>16, ts, dur, fps, nsamp, samples_total
def pana_info(d):
    i=d.find(b'PANA')
    if i<0: return None
    box=i-4; sz=struct.unpack_from('>I',d,box)[0]
    data=d[i+4:i+4+min(sz-8,128)]
    return box,sz,data
def audio_stbl_children(d, trak):
    t,p,s,h=trak
    mdia=child(d,trak,'mdia'); hdlr=child(d,mdia,'hdlr'); hp=hdlr[1]+hdlr[3]
    if d[hp+8:hp+12]!=b'soun': return []
    minf=child(d,mdia,'minf'); stbl=child(d,minf,'stbl')
    return [(c[0],c[2]) for c in children(d,stbl)]
for path in sys.argv[1:]:
    d=open(path,'rb').read()
    print('====',os.path.basename(path),len(d))
    moov=None
    for t,p,s,h in boxes_at(d,0,len(d)):
        if t=='moov': moov=(t,p,s,h)
    for c in children(d,moov):
        if c[0]=='trak':
            info=parse_track(d,c)
            print(' track',info)
            if info[0]=='soun': print('   audio stbl children',audio_stbl_children(d,c))
    pi=pana_info(d)
    if pi: print(' PANA@%d sz=%d'% (pi[0],pi[1]), pi[2][:80].hex(' '))
