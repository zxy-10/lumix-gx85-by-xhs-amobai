import sys, os, struct
def boxes_at(d,start,end):
    p=start; out=[]
    while p+8<=end:
        sz,typ=struct.unpack_from('>I4s',d,p); hdr=8
        if sz==1: sz=struct.unpack_from('>Q',d,p+8)[0]; hdr=16
        elif sz==0: sz=end-p
        if sz<hdr or p+sz>end:
            out.append(('BAD',p,end-p,0)); break
        out.append((typ.decode('latin1'),p,sz,hdr)); p+=sz
    if p<end: out.append(('TRAIL',p,end-p,0))
    return out
def get(d,parent,typ):
    t,p,s,h=parent
    for c in boxes_at(d,p+h,p+s):
        if c[0]==typ: return c
    return None
for path in sys.argv[1:]:
    d=open(path,'rb').read(); print('====',os.path.basename(path))
    moov=get(d,('root',0,len(d),0),'moov')
    for c in boxes_at(d,moov[1]+moov[3],moov[1]+moov[2]):
        if c[0]!='trak': continue
        mdia=get(d,c,'mdia'); hdlr=get(d,mdia,'hdlr')
        handler=d[hdlr[1]+hdlr[3]+8:hdlr[1]+hdlr[3]+12]
        minf=get(d,mdia,'minf'); stbl=get(d,minf,'stbl')
        kids=boxes_at(d,stbl[1]+stbl[3],stbl[1]+stbl[2])
        total=sum(k[2] for k in kids if k[0] not in ('BAD','TRAIL'))
        print(' ',handler.decode('latin1'), 'stbl size',stbl[2],'children total',total,'children',[(k[0],k[2]) for k in kids])
        for k in kids:
            if k[0] in ('BAD','TRAIL'): print('   !! stray',k)
