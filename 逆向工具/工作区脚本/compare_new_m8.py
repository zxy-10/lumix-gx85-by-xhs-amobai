# Compare current b369 (grain -> 160-grid halo, gain 400) against the new
# halo-before-grain 8x8-mask algorithm. Pure integer halo; host grain engine.
import ctypes, os, time
import numpy as np
from PIL import Image, ImageDraw, ImageFont

WS = r'D:\19426\MyDocuments\deepseek-harness\default-workspace'
P = ctypes.c_void_p
lib = ctypes.CDLL(os.path.join(WS, 'libg9g_b369.dll'))
lib.host_set_cfg.argtypes = [ctypes.c_int] * 5
lib.host_band.argtypes = [P, P, ctypes.c_uint, ctypes.c_uint, ctypes.c_uint, ctypes.c_int, ctypes.c_int, ctypes.c_uint, ctypes.c_uint]
lib.host_band.restype = ctypes.c_int
lib.host_chroma.argtypes = [P, P, P, ctypes.c_uint, ctypes.c_uint, ctypes.c_uint, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.c_uint]
lib.host_halation.argtypes = [P, P, P, P, ctypes.c_uint, ctypes.c_uint, ctypes.c_uint, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.c_uint, ctypes.c_uint]

LUT = np.array([0 if i <= 170 else (255 if i >= 247 else (i - 170) * 255 // 77) for i in range(256)], np.uint32)

def ycc_from_jpeg(path):
    ycc = np.asarray(Image.open(path).convert('YCbCr'))
    h, w = ycc.shape[:2]
    y = np.ascontiguousarray(ycc[:, :, 0].copy())
    c = np.empty((h, w), np.int8)
    c[:, 0::2] = (ycc[:, ::2, 1].astype(np.int16) - 128).astype(np.int8)
    c[:, 1::2] = (ycc[:, ::2, 2].astype(np.int16) - 128).astype(np.int8)
    return y, c

def rgb_from_fmt0(y, c):
    h, w = y.shape
    cb = np.repeat(c[:, 0::2].astype(np.float32), 2, axis=1)[:h, :w]
    cr = np.repeat(c[:, 1::2].astype(np.float32), 2, axis=1)[:h, :w]
    yy = y.astype(np.float32)
    return np.clip(np.stack([yy + 1.402 * cr, yy - 0.344136 * cb - 0.714136 * cr, yy + 1.772 * cb], -1), 0, 255).astype(np.uint8)

def build_m8(y):
    h, w = y.shape
    ph, pw = (-h) % 8, (-w) % 8
    if ph or pw:
        y = np.pad(y, ((0, ph), (0, pw)), mode='edge')
    H8, W8 = y.shape[0] // 8, y.shape[1] // 8
    m = (LUT[y].reshape(H8, 8, W8, 8).sum(axis=(1, 3)) >> 6).astype(np.uint32)
    return m

def box_axis(a, r, axis):
    win = 2 * r + 1
    pad = [(0, 0), (0, 0)]
    pad[axis] = (r, r)
    ap = np.pad(a, pad, mode='edge')
    cs = np.cumsum(ap, axis=axis, dtype=np.uint32)
    zshape = list(cs.shape); zshape[axis] = 1
    cs = np.concatenate([np.zeros(zshape, np.uint32), cs], axis=axis)
    if axis == 1:
        out = (cs[:, win:] - cs[:, :-win]) // win
    else:
        out = (cs[win:] - cs[:-win]) // win
    return out

def h8_from_m8(m8):
    W8 = m8.shape[1]
    radii = [max(1, (W8 + d // 2) // d) for d in (48, 20, 9)]
    h = np.zeros_like(m8, np.uint32)
    for r, wt in zip(radii, (115, 84, 56)):
        t = m8.copy()
        for _ in range(3):
            t = box_axis(t, r, 1)
            t = box_axis(t, r, 0)
        h += (wt * t) >> 8
    return np.minimum(h, 255).astype(np.uint8), radii

def upsample_p(h8, H, W, gain):
    H8, W8 = h8.shape
    x = np.arange(W, dtype=np.int64)
    qx = np.clip(((2 * x + 1) * W8 * 128) // W - 128, 0, (W8 - 1) * 256)
    ix = qx >> 8; fx = qx & 255; ix1 = np.minimum(ix + 1, W8 - 1)
    y = np.arange(H, dtype=np.int64)
    qy = np.clip(((2 * y + 1) * H8 * 128) // H - 128, 0, (H8 - 1) * 256)
    iy = qy >> 8; fy = qy & 255; iy1 = np.minimum(iy + 1, H8 - 1)
    p = np.empty((H, W), np.uint8)
    for yy in range(H):
        r0 = h8[iy[yy]]; r1 = h8[iy1[yy]]
        v0 = (r0[ix] * (256 - fx) + r0[ix1] * fx + 128) >> 8
        v1 = (r1[ix] * (256 - fx) + r1[ix1] * fx + 128) >> 8
        hv = (v0 * (256 - fy[yy]) + v1 * fy[yy] + 128) >> 8
        p[yy] = np.minimum((hv * gain) >> 8, 255)
    return p

def apply_halo_new(y, c, gain=1300):
    h, w = y.shape
    p = upsample_p(h8_from_m8(build_m8(y))[0], h, w, gain)
    yout = y.copy(); cout = c.copy()
    if not p.any():
        return yout, cout, p
    for r0 in range(0, h, 64):
        r1 = min(h, r0 + 64)
        ys = y[r0:r1].astype(np.int32)
        pc = p[r0:r1].astype(np.int32)
        cb = c[r0:r1, 0::2].astype(np.int32)
        cr = c[r0:r1, 1::2].astype(np.int32)
        cb2 = np.repeat(cb, 2, axis=1)[:, :w]
        cr2 = np.repeat(cr, 2, axis=1)[:, :w]
        rr = ys + ((1436 * cr2 + 512) >> 10)
        gg = ys - ((352 * cb2 + 731 * cr2 + 512) >> 10)
        bb = ys + ((1815 * cb2 + 512) >> 10)
        rr = np.clip(rr, 0, 255); gg = np.clip(gg, 0, 255); bb = np.clip(bb, 0, 255)
        rr = np.clip(rr + pc, 0, 255)
        gg = np.clip(gg + ((pc * 87) >> 8), 0, 255)
        bb = np.clip(bb + ((pc * 46) >> 8), 0, 255)
        ny = ((77 * rr + 150 * gg + 29 * bb + 128) >> 8)
        ncb = (-43 * rr - 85 * gg + 128 * bb + 128) >> 8
        ncr = (128 * rr - 107 * gg - 21 * bb + 128) >> 8
        # horizontal pair average, truncation toward zero like C integer division
        s = ncb[:, 0::2] + ncb[:, 1::2]
        cba = np.where(s >= 0, s // 2, -((-s) // 2))
        s = ncr[:, 0::2] + ncr[:, 1::2]
        cra = np.where(s >= 0, s // 2, -((-s) // 2))
        # only active pairs (any p>0) touch chroma; only p>0 pixels touch Y
        pair_active = (pc[:, 0::2] | pc[:, 1::2]) > 0
        yrow = np.where(pc > 0, ny, ys).astype(np.uint8)
        yout[r0:r1] = yrow
        c0 = c[r0:r1, 0::2].copy(); c1 = c[r0:r1, 1::2].copy()
        c0 = np.where(pair_active, cba, c0.astype(np.int32)).astype(np.int8)
        c1 = np.where(pair_active, cra, c1.astype(np.int32)).astype(np.int8)
        cout[r0:r1, 0::2] = c0
        cout[r0:r1, 1::2] = c1
    return yout, cout, p

def apply_grain(y, c, level, size, chroma=1, bw=0, seed=1234):
    h, w = y.shape
    A = np.ascontiguousarray(y); C = np.ascontiguousarray(c)
    D = A.copy(); Dc = C.copy()
    cls = 3 if w * h >= 12_000_000 else 2 if w * h >= 6_000_000 else 1
    lib.host_set_cfg(0, int(size), 1 if chroma else 0, 0, 0)
    lib.host_band(A.ctypes.data, D.ctypes.data, w, h, w, int(level), int(cls), int(seed), 1)
    if chroma and not bw:
        lib.host_chroma(A.ctypes.data, C.ctypes.data, Dc.ctypes.data, w, h, w, 0, int(level), int(cls), int(seed))
    return D, Dc

def old_b369(y, c, level, size, chroma=1, seed=1234):
    D, Dc = apply_grain(y, c, level, size, chroma, 0, seed)
    h, w = y.shape
    A = np.ascontiguousarray(y); C = np.ascontiguousarray(c)
    hb = h // 2
    for row0 in (0, hb):
        lib.host_halation(A[row0:].ctypes.data, C[row0:].ctypes.data, D[row0:].ctypes.data, Dc[row0:].ctypes.data,
                          w, hb, w, 0, 1, 0, row0, h)
    return D, Dc

def label(img, text, font):
    img = img.convert('RGB')
    d = ImageDraw.Draw(img)
    d.rectangle([0, 0, img.width, 34], fill=(0, 0, 0))
    d.text((10, 6), text, fill=(255, 255, 255), font=font)
    return img

def montage(imgs, labels, out, panel_w=900):
    font = ImageFont.truetype(r'C:\Windows\Fonts\msyh.ttc', 18)
    panels = []
    for im, lb in zip(imgs, labels):
        im = im.resize((panel_w, round(im.height * panel_w / im.width)), Image.Resampling.LANCZOS)
        panels.append(label(im, lb, font))
    H = max(p.height for p in panels); W = sum(p.width for p in panels) + 8 * (len(panels) + 1)
    canvas = Image.new('RGB', (W, H + 16), (24, 24, 24)); x = 8
    for p in panels:
        canvas.paste(p, (x, 8)); x += p.width + 8
    canvas.save(out, quality=90)
    print('saved', out, canvas.size)

if __name__ == '__main__':
    path = os.path.join(WS, 'card_jpg_b362_halation_test', 'P1170091.JPG')
    y, c = ycc_from_jpeg(path)
    h, w = y.shape
    # Compare with standard/mid grain (typical)
    lvl, sz = 2, 1
    base = rgb_from_fmt0(y, c)
    D_old, Dc_old = old_b369(y, c, lvl, sz)
    old = rgb_from_fmt0(D_old, Dc_old)
    t = time.time(); ynew, cnew, p = apply_halo_new(y, c, 1300); print('new halo part', round(time.time() - t, 2), 's', 'radii?')
    Dn, Dcn = apply_grain(ynew, cnew, lvl, sz)
    new = rgb_from_fmt0(Dn, Dcn)
    Image.fromarray(base).save(os.path.join(WS, 'cmp_base.png'))
    Image.fromarray(old).save(os.path.join(WS, 'cmp_old.png'))
    Image.fromarray(new).save(os.path.join(WS, 'cmp_new.png'))
    montage([Image.fromarray(base), Image.fromarray(old), Image.fromarray(new)],
            ['base (no grain, no halo)', 'b369: grain -> 160-grid halo (gain400)', 'new: m8 halo -> grain (gain1300)'],
            os.path.join(WS, 'compare_old_new_full.jpg'), panel_w=900)
    # LED crop for detail (1000x1000 at full res)
    box = (1750, 950, 2750, 1950)
    montage([Image.fromarray(base).crop(box), Image.fromarray(old).crop(box), Image.fromarray(new).crop(box)],
            ['base crop', 'b369 grain->halo', 'new halo->grain'],
            os.path.join(WS, 'compare_old_new_crop.jpg'), panel_w=700)
    # High/coarse grain crop (grain visibility)
    lvl2, sz2 = 3, 2
    D_old2, Dc_old2 = old_b369(y, c, lvl2, sz2)
    old2 = rgb_from_fmt0(D_old2, Dc_old2)
    ynew2, cnew2, p2 = apply_halo_new(y, c, 1300)
    Dn2, Dcn2 = apply_grain(ynew2, cnew2, lvl2, sz2)
    new2 = rgb_from_fmt0(Dn2, Dcn2)
    # zoom 400x400 at 2x around LED tube edge/pink halo
    zbox = (2050, 1150, 2450, 1550)
    montage([Image.fromarray(old2).crop(zbox).resize((800, 800), Image.Resampling.NEAREST),
             Image.fromarray(new2).crop(zbox).resize((800, 800), Image.Resampling.NEAREST)],
            ['b369 high/coarse crop 2x', 'new high/coarse crop 2x'],
            os.path.join(WS, 'compare_grain_crop.jpg'), panel_w=800)
    # save new algorithm p and acceptance synthetic
    Image.fromarray(p).save(os.path.join(WS, 'new_halo_p.png'))
    print('radii test', h8_from_m8(build_m8(y))[1])
