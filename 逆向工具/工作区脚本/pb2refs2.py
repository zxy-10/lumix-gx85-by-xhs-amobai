import struct
base=0xd20000
pb=open(r'D:\19426\桌面\gx85\decrypted_v13\postboot2.plaintext.bin','rb').read()
for target in (0x1037168,0x1037190,0x10376c0,0x10376c4,0x1037dd4,0x1071c98):
    pat=struct.pack('<I',target)
    locs=[m for m in range(len(pb)) if pb.startswith(pat,m)]
    print(hex(target),'refs',[hex(base+l) for l in locs[:20]])
    for l in locs[:5]:
        s=max(0,l-16); e=min(len(pb),l+16)
        print('  ',hex(base+l),pb[s:e].hex(' '))
