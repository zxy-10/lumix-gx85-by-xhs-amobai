import struct
p=r'G:\DCIM\117_PANA\P1170053.MP4'
d=open(p,'rb').read()
i=d.find(b'avcC')
print('avcC at',hex(i),'data',d[i+4:i+40].hex(' '))
# find video sample entry avc1 in stsd and print
j=d.find(b'avc1'); print('avc1 at',hex(j))
