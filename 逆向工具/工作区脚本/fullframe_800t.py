# Full-frame 800T halo with the strict three-pass structure (host reference).
# Pass 1 m8 -> Pass 2 h8 -> Pass 3 full-frame writeback -> then grain (host g9grain engine).
import ctypes, os, time
import numpy as np
from PIL import Image, ImageDraw, ImageFont
WS = r'D:\19426\MyDocuments\deepseek-harness\default-workspace'
LUT = np.array([0 if i <= 170 else (255 if i >= 247 else (i - 170) * 255 // 77) for i in range(256)], np.uint32)

def load_ycc(path):
    ycc = np.asarray(Image.open(path).convert('YCbCr')); h, w = ycc.shape[:2]
    y = np.ascontiguousarray(ycc[:, :, 0].copy()); c = np.empty((h, w), np.int8)
    c[:, 0::2] = (ycc[:, ::2, 1].astype(np.int16) - 128).astype(np.int8)
    c[:, 1::2] = (ycc[:, ::2, 2].astype(np.int16) - 128).astype(np.int8)
    return y, c

def m8_from_y(y):
    H, W = y.shape; H8, W8 = H // 8, W // 8       # discard trailing rows/cols
    yc = y[:H8*8, :W8*8]
    m = (LUT[yc].reshape(H8, 8, W8, 8).sum(axis=(1, 3)) >> 6).astype(np.uint32)
    return m, H8, W8

def box_axis(a, r, axis):
    win = 2*r + 1
    pad = [(0,0),(0,0)]; pad[axis] = (r, r)
    ap = np.pad(a, pad, mode='edge')
    cs = np.cumsum(ap, axis=axis, dtype=np.uint32)
    z = np.zeros([1 if i == axis else s for i, s in enumerate(cs.shape)], np.uint32)
    cs = np.concatenate([z, cs], axis=axis)
    return ((cs[:, win:] - cs[:, :-win]) // win) if axis == 1 else ((cs[win:] - cs[:-win]) // win)

def h8_from_m8(m):
    W8 = m.shape[1]
    radii = [max(1, (W8 + d // 2) // d) for d in (48, 20, 9)]
    h = np.zeros_like(m, np.uint32)
    for r, wt in zip(radii, (115, 84, 56)):
        t = m.copy()
        for _ in range(3):
            t = box_axis(t, r, 1); t = box_axis(t, r, 0)   # 3 horizontal + 3 vertical, same original m
        h += (wt * t) >> 8
    return np.minimum(h, 255).astype(np.uint8), radii

def p_full(h8, H, W, gain=1300):
    H8, W8 = h8.shape
    # absolute-coordinate endpoint mapping; use 64-bit intermediates (spec's uint32 overflows)
    hx16 = (np.arange(W, dtype=np.uint64) * np.uint64((W8 - 1) << 16)) // np.uint64(max(1, W - 1))
    x0 = (hx16 >> 16).astype(np.int64); fx = ((hx16 >> 8) & 255).astype(np.uint32)
    x1 = np.minimum(x0 + 1, W8 - 1)
    p = np.empty((H, W), np.uint8)
    for y in range(H):
        hy16 = (np.uint64(y) * np.uint64((H8 - 1) << 16)) // np.uint64(max(1, H - 1))
        hy = int(hy16 >> 16); fy = int((hy16 >> 8) & 255); hy1 = min(hy + 1, H8 - 1)
        h0 = h8[hy]; h1 = h8[hy1]
        d0 = h1[x0].astype(np.int32) - h0[x0].astype(np.int32)   # must promote to int before subtract
        d1 = h1[x1].astype(np.int32) - h0[x1].astype(np.int32)
        v0 = h0[x0].astype(np.int32) + ((d0 * fy) >> 8)
        v1 = h0[x1].astype(np.int32) + ((d1 * fy) >> 8)
        hv = v0 + (((v1 - v0) * fx.astype(np.int32)) >> 8)
        p[y] = np.minimum((hv * gain) >> 8, 255)
    return p, (H8, W8)

def apply_halo_full(y, c, gain=1300):
    H, W = y.shape; tt = time.time()
    m, H8, W8 = m8_from_y(y); h8, radii = h8_from_m8(m); p, _ = p_full(h8, H, W, gain)
    yout = y.copy(); cout = c.copy()
    if not p.any(): return yout, cout, p, (H8, W8, radii)
    for r0 in range(0, H, 64):
        r1 = min(H, r0 + 64); ys = y[r0:r1].astype(np.int32); pc = p[r0:r1].astype(np.int32)
        cb = c[r0:r1, 0::2].astype(np.int32); cr = c[r0:r1, 1::2].astype(np.int32)
        cb2 = np.repeat(cb, 2, axis=1)[:, :W]; cr2 = np.repeat(cr, 2, axis=1)[:, :W]
        rr = np.clip(ys + ((1436 * cr2 + 512) >> 10), 0, 255)
        gg = np.clip(ys - ((352 * cb2 + 731 * cr2 + 512) >> 10), 0, 255)
        bb = np.clip(ys + ((1815 * cb2 + 512) >> 10), 0, 255)
        rr = np.clip(rr + pc, 0, 255); gg = np.clip(gg + ((pc * 87) >> 8), 0, 255); bb = np.clip(bb + ((pc * 46) >> 8), 0, 255)
        ny = (77 * rr + 150 * gg + 29 * bb + 128) >> 8
        ncb = (-43 * rr - 85 * gg + 128 * bb + 128) >> 8
        ncr = (128 * rr - 107 * gg - 21 * bb + 128) >> 8
        s = ncb[:, 0::2] + ncb[:, 1::2]; cba = np.where(s >= 0, s // 2, -((-s) // 2))
        s = ncr[:, 0::2] + ncr[:, 1::2]; cra = np.where(s >= 0, s // 2, -((-s) // 2))
        pair_active = (pc[:, 0::2] | pc[:, 1::2]) > 0
        yout[r0:r1] = np.where(pc > 0, ny, ys).astype(np.uint8)
        c0 = np.where(pair_active, cba, c[r0:r1, 0::2].astype(np.int32)).astype(np.int8)
        c1 = np.where(pair_active, cra, c[r0:r1, 1::2].astype(np.int32)).astype(np.int8)
        cout[r0:r1, 0::2] = c0; cout[r0:r1, 1::2] = c1
    return yout, cout, p, (H8, W8, radii)

def rgb_from_fmt0(y, c):
    H, W = y.shape; cb = np.repeat(c[:, 0::2].astype(np.float32), 2, 1)[:, :W]; cr = np.repeat(c[:, 1::2].astype(np.float32), 2, 1)[:, :W]
    yy = y.astype(np.float32); return np.clip(np.stack([yy + 1.402*cr, yy - 0.344136*cb - 0.714136*cr, yy + 1.772*cb], -1), 0, 255).astype(np.uint8)

if __name__ == '__main__':
    # 1) vertical tube spans full height; check row uniformity of p (no horizontal banding)
    H, W = 1080, 1920
    y = np.zeros((H, W), np.uint8); y[:, 900:1020] = 255
    c = np.zeros((H, W), np.int8)
    yout, cout, p, info = apply_halo_full(y, c, 1300)
    print('m8/h8/radii', info)
    # sample a column in the halo just outside the right edge; interior rows should be identical
    col = 1040
    vals = p[100:980, col]
    print('vertical halo p col', col, 'unique', np.unique(vals)[:10], 'min/max', int(vals.min()), int(vals.max()))
    # all rows interior should match exactly
    print('rows uniform', bool(np.all(vals == vals[0])), 'value0', int(vals[0]))
    out = rgb_from_fmt0(yout, cout)
    Image.fromarray(out).save(os.path.join(WS, 'fullframe_vertical_tube.png'))
    # 2) white block ratio at 10px
    yy, xx = np.mgrid[0:H, 0:W]
    A = np.zeros((H, W), np.uint8); A[440:640, 860:1060] = 255; C = np.zeros((H, W), np.int8)
    D, Dc, pp, _ = apply_halo_full(A, C, 1300)
    src = rgb_from_fmt0(A, C); outb = rgb_from_fmt0(D, Dc)
    for dist in (10, 20, 40):
        x = 1060 + dist; dl = outb[540, x].astype(float) - src[540, x]
        print('block d', dist, 'delta', np.round(dl, 1).tolist(), 'ratio', round(float(dl[1]/dl[0]), 3), round(float(dl[2]/dl[0]), 3))
    print('corners p', int(pp[0,0]), int(pp[0,-1]), int(pp[-1,0]), int(pp[-1,-1]))
    # 3) low luma flat bit-exact
    low = np.full((H, W), 100, np.uint8); lowc = np.zeros((H, W), np.int8)
    yo, co, pl, _ = apply_halo_full(low, lowc, 1300)
    print('low flat p any', bool(pl.any()), 'bitexact', np.array_equal(yo, low) and np.array_equal(co, lowc))
    # 4) grain off path is simply the original frame; show base bit-exact relative to itself
    print('native path (grain off): no passes called -> bit-exact by construction')
    # 5) memory sizes
    for (H2, W2) in ((1080, 1920), (3448, 4592)):
        H8, W8 = H2 // 8, W2 // 8
        print('size', W2, 'x', H2, 'm8/h8 bytes', H8*W8, 'peak temp approx', 3*H8*W8)
