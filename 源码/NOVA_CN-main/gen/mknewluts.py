#!/usr/bin/env python3
"""mknewluts.py - replace the NOVALUTS.BIN film pack with the seven supplied .cube looks.

The camera (GX85) applies 9x9x9 YCbCr 6-bit tables through the image-engine hook (flags 0x07).
Each cube is fitted to that hardware lattice with cube2gx3.fit_table(), so interpolation between
nodes follows the camera's YCbCr lattice instead of plain point sampling.

Colour management:
  * All cubes are display-referred RGB -> RGB (0..1). The camera RGB path is BT.601 full-range
    sRGB-encoded, which is the profile the LUT menu / film shelf assumes.
  * Headers that declare AdobeRGB1998 as the LUT's input profile (Kodak 400, FUJI Pro100F) are
    fed an sRGB -> AdobeRGB input transform; the cube output is treated as display sRGB.
  * sRGB / untagged / LUMIX PhotoStyle NAT cubes are used directly.

Pack contents: exactly the seven new records. No old Film-Luts / recipe / boost records are kept.
"""
import os, sys, struct
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.join(HERE, '..', 'tools'))
import cube2gx3 as C

NEW_DIR = os.path.join(HERE, 'films_src', 'new_luts')
# (record name <=19 chars, LUT group, cube file, declared input profile)
NEW_LUTS = [
    ('Portra 400',            2, 'Portra 400.cube',  'srgb'),
    ('Vision3 250D (5207)',   2, 'Kodak 5207.cube',  'srgb'),
    ('Vision3 500T (5219)',   2, 'Kodak 5219.cube',  'srgb'),
    ('Kodak 400',             2, 'Kodak 400.cube',   'adobergb'),
    ('N CU400',               2, 'N CU400.cube',     'srgb'),
    ('Provia 100F',           5, 'FUJI Pro100F.cube', 'adobergb'),
]

# sRGB (D65) linear -> XYZ, and AdobeRGB1998 (D65) linear -> XYZ.
_M_SRGB = np.array([[0.4124564, 0.3575761, 0.1804375],
                    [0.2126729, 0.7151522, 0.0721750],
                    [0.0193339, 0.1191920, 0.9503041]])
_M_ADOBE = np.array([[0.5767309, 0.1855540, 0.1881852],
                     [0.2973769, 0.6273491, 0.0752741],
                     [0.0270343, 0.0706872, 0.9911085]])
_M_S2A = np.linalg.inv(_M_ADOBE) @ _M_SRGB

def srgb_to_adobe(rgb):
    """encoded sRGB -> encoded AdobeRGB1998 (both D65), 0..1 arrays."""
    c = np.clip(np.asarray(rgb, np.float64), 0.0, 1.0)
    lin = np.where(c <= 0.04045, c / 12.92, ((c + 0.055) / 1.055) ** 2.4)
    a = np.clip(lin @ _M_S2A.T, 0.0, 1.0)
    return a ** (1.0 / 2.2)

def make_fn(cube, dmin, dmax, profile):
    if profile == 'adobergb':
        return lambda rgb: C.apply_cube(cube, dmin, dmax, srgb_to_adobe(rgb))
    return lambda rgb: C.apply_cube(cube, dmin, dmax, rgb)

def build_records():
    recs = []
    for name, group, fname, profile in NEW_LUTS:
        assert len(name) <= 19, name
        cube, dmin, dmax = C.read_cube(os.path.join(NEW_DIR, fname))
        fn = make_fn(cube, dmin, dmax, profile)
        t = C.fit_table(fn, extra=None)          # 25^3 RGB fit onto the 9^3 YCbCr lattice
        recs.append((name, group, 0, t.reshape(-1).tobytes()))
    return recs

def write_pack(recs, path):
    RS = 2212
    out = b'NLUT' + struct.pack('<HH', len(recs), RS)
    for name, group, flags, data in recs:
        out += (name.encode('ascii').ljust(20, b'\0') + bytes([group, flags, 0, 0]) + data).ljust(RS, b'\0')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    open(path, 'wb').write(out)
    return len(out)

def write_idx(recs, path):
    """side index used by NOVA's LUT scan: 'NLI1', u16 count, u16 record size, n x (19 name + group)."""
    out = b'NLI1' + struct.pack('<HH', len(recs), 2212)
    for name, group, flags, data in recs:
        out += name.encode('ascii').ljust(19, b'\0') + bytes([group])
    open(path, 'wb').write(out)
    return len(out)

def verify(recs):
    """report hardware-lattice error of each fitted table against its cube on a dense RGB grid."""
    g = np.linspace(0.02, 0.98, 9)
    rgb = np.stack(np.meshgrid(g, g, g, indexing='ij'), -1).reshape(-1, 3)
    for (name, group, flags, data), (_, _, fname, profile) in zip(recs, NEW_LUTS):
        cube, dmin, dmax = C.read_cube(os.path.join(NEW_DIR, fname))
        fn = make_fn(cube, dmin, dmax, profile)
        t = np.frombuffer(data, np.uint8).reshape(9, 9, 9, 3)
        ref = fn(rgb) * 255.0
        got = C.apply_table_rgb(t, rgb * 255.0)
        e = np.abs(got - ref)
        print('%-20s grid=%2d err mean %.2f p95 %.2f max %.2f' % (name, cube.shape[0], e.mean(), np.percentile(e, 95), e.max()))

if __name__ == '__main__':
    recs = build_records()
    out = os.path.join(HERE, '..', 'out', 'NOVALUTS.BIN')
    n = write_pack(recs, out)
    nidx = write_idx(recs, os.path.join(HERE, '..', 'out', 'NOVALUTS.IDX'))
    print('NOVALUTS.BIN: %d LUTs, %d bytes' % (len(recs), n))
    print('NOVALUTS.IDX: %d bytes' % nidx)
    verify(recs)
