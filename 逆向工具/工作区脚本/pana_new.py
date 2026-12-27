import struct
p=r'G:\DCIM\117_PANA\P1170055.MP4'
d=open(p,'rb').read()
# walk top boxes to find moov/udta/PANA properly
def boxes(d,start,end,depth=0):
    q=start
    while q+8<=end:
        sz,typ=struct.unpack_from('>I4s',d,q)
        if sz<8 or q+sz>end: break
        t=typ.decode('latin1')
        if depth<=4: print('  '*depth,t,hex(q),sz)
        if t in ('moov','udta','trak','mdia','minf','stbl'):
            boxes(d,q+8,q+sz,depth+1)
        if t=='PANA':
            print('  '*depth+'PANA data:',d[q+8:q+8+80].hex(' '))
        q+=sz
boxes(d,0,len(d))
