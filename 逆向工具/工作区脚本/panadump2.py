import struct,sys
def walk(d,start,end,depth=0,path=''):
    q=start
    while q+8<=end:
        sz,typ=struct.unpack_from('>I4s',d,q)
        if sz<8 or q+sz>end: break
        t=typ.decode('latin1')
        if t=='PANA':
            data=d[q+8:q+8+96]
            print('PANA', 'box@',hex(q),'size',sz,'firstbyte=0x%02x'%data[0],'data:',data.hex(' '))
        if t in ('moov','udta'):
            walk(d,q+8,q+sz,depth+1,path+'/'+t)
        q+=sz
for p in sys.argv[1:]:
    d=open(p,'rb').read(); print('====',p,len(d))
    walk(d,0,len(d))
