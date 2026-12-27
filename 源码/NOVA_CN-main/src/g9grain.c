/* g9grain.c -- Authentic film grain (tonal bell curve + organic clumping + subtle color dye clouds)
 *              plus b254-spec amber JPEG date stamp. */
#include "g9grain.h"
#include "g9grain_q.inc"
#ifndef G9G_HOST
#include "gx80_state.h"   /* st_rtc_t / st_rtc_get for the date stamp */
extern void ovl_progress_pump(void);   /* b527: draw/present the current progress from this worker (NOVA task cannot run during capture) */
#endif

static const u8 SIGMA[6][3] = {
    {  8, 12,  16 }, { 16, 36,  56 }, { 18, 38,  58 },
    { 20, 40,  60 }, { 28, 57,  84 }, { 40, 80, 120 }
};
int g9g_cfg_engine = G9G_ENG_FILM;
int g9g_cfg_glow   = 0;
int g9g_cfg_glow_amt   = 1;
int g9g_cfg_glow_range = 1;
int g9g_cfg_glow_diff  = 1;
int g9g_cfg_glow_warm  = 1;
int g9g_cfg_size   = G9G_SZ_MED;
int g9g_cfg_chroma = 1;
int g9g_cfg_stamp  = G9G_STAMP_OFF;
int g9g_cfg_hal    = G9G_HAL_OFF;   /* b453: on/off, mutually exclusive with Glow */
int g9g_cfg_hal_amt   = 1;
int g9g_cfg_hal_range = 1;
int g9g_cfg_hal_diff  = 1;
int g9g_cfg_hal_col   = 1;
int g9g_cfg_rough  = 0;
int g9g_cfg_bw_hint = 0;
volatile int nova_g9_progress = 0;
volatile u32 nova_g9_progress_seq = 0;
static volatile u32 nova_g9_progress_epoch = 0;
static u32 s_epoch;

static void g9g_publish_progress(int p)
{
    if (s_epoch != nova_g9_progress_epoch) return;   /* a toggled configuration superseded this shot */
    /* b521/b523: ten-percent progress at the single producer.  Round a running stage UP to its decile
     * (1..10 -> 10, 11..20 -> 20, ...), so the bar never trails the work by almost a full step.
     * Cap at 90 until the real value reaches 100; completion is never shown early.  No extra state/RAM. */
    if (p <= 0) p = 0;
    else if (p < 100) { p = ((p + 9) / 10) * 10; if (p > 90) p = 90; }
    else p = 100;
    int prev = nova_g9_progress;
    nova_g9_progress = p;
    nova_g9_progress_seq++;
#ifndef G9G_HOST
    /* b527: machine trace proved the NOVA task does not run at all while this JPEG worker is inside
     * the capture hook (even after get_pri/chg_pri succeeded and a priority handoff).  Waiting or
     * yielding cannot update the HUD.  On a real 10% change, draw/present the progress directly from
     * this worker through the HUD's locked task path.  Only display state changes; no pixel work. */
    if (p != prev && p > 0) ovl_progress_pump();
#endif
}

void nova_g9_reset_progress(void)
{
    nova_g9_progress = 0;
    nova_g9_progress_seq++;
    nova_g9_progress_epoch++;
}

/* progressive HUD feedback: each stage sets a 1..99 range, then advances it. */
static volatile int g9g_p_lo, g9g_p_hi;
static void g9g_p_range(int lo, int hi)
{
    if (lo < 1) lo = 1;
    if (hi > 99) hi = 99;
    if (hi < lo) hi = lo;
    g9g_p_lo = lo; g9g_p_hi = hi; g9g_publish_progress(lo);
}
static void g9g_p_frac(u32 done, u32 total)
{
    if (!total) return;
    u32 p = (u32)g9g_p_lo + ((u32)(g9g_p_hi - g9g_p_lo) * done) / total;
    if (p < (u32)g9g_p_lo) p = (u32)g9g_p_lo;
    if (p > (u32)g9g_p_hi) p = (u32)g9g_p_hi;
    g9g_publish_progress((int)p);
}

int g9g_sigma(int level, int cls)
{
    if (level < G9G_LOW || level > G9G_HIGH || cls < 0 || cls > 5) return 0;
    return SIGMA[cls][level - 1];
}

void g9g_kernel(int cls, int k[3])
{
    (void)cls;                                          /* b352: Classic G9 kernel gone -- Authentic film kernel only */
    if (g9g_cfg_size == G9G_SZ_FINE) { k[0] = 32; k[1] = 6; k[2] = 2; }
    else                             { k[0] = 24; k[1] = 7; k[2] = 3; }
}

/* Shared work BSS: film grain line rings (13,238 B) or 2D soft-halation/glow grids (61,440 B).
 * b368/b453 camera approximation of the LUT + three-scale box blur, now shared by Glow and
 * Halation and parameterised from the 3-level menus:
 *   - 160-wide grid, 96 grid rows per chunk (16-row padding on each side, 64-row payload);
 *   - soft-threshold LUT on source Y (per-effect Highlights/Standard/Midtones threshold, HI as below);
 *   - three box-blur scales, each 3x horizontal + 3x vertical (radii/weights Tight/Standard/Wide);
 *   - per-effect gain (Low/Standard/High) and colour (Glow Cool/Neutral/Warm, Halation
 *     Deep red/Red-orange/Amber; Standard halation = R:G:B 1:0.34:0.18);
 *   - 16-row history from the top band and 8-row boundary guess for the bottom band.
 * The full-resolution algorithm needs ~8 MB (1920x1080), which cannot fit the camera's free
 * RAM; this grid version trades the 5 px/40 px pixel-exact acceptance for a camera-sized
 * approximation.  No full-frame source, no frame buffer. */
#define HAL_GW           160u
#define HAL_GH_TOTAL      96u
#define HAL_PAD           16u
#define HAL_PAYLOAD      (HAL_GH_TOTAL - 2u * HAL_PAD)    /* 64 */
#define HAL_THR            170
#define HAL_HI             247
#define HAL_G_DELTA        87u                           /* G add = p * 87 / 256 */
#define HAL_B_DELTA        46u                           /* B add = p * 46 / 256 */
#define HAL_GAIN_LOW       250
#define HAL_GAIN_STD       400
#define HAL_GAIN_HIGH      600
/* b444/b453: Glow and Halation share one 160-column, three-scale grid engine.
 * Both menus expose three levels: Low/Standard/High (gain), Highlights/Standard/Midtones
 * (threshold), Tight/Standard/Wide (radii/weights) and a three-step colour choice.
 * The Glow tables below keep their original five internal levels; the 3-level UI maps
 * Low/Standard/High onto internal indices {1,2,4} (amount) and {0,2,4} (range/diff/warm),
 * so "Standard" is exactly the old default and "High" the old 90% / widest / amber end. */
#define GLOW_HI            252
#define HAL_R1              2
#define HAL_R2              4
#define HAL_R3              5
#define HAL_RMAX            5       /* 3 blur passes x radius <= HAL_FUT (16 rows) */
#define HAL_RPASS           3
/* YCbCr delta for adding R=p, G=p*87/256, B=p*46/256 (BT.601-ish) */
#define HAL_Y_ADD         133u
#define HAL_CB_ADD         49u
#define HAL_CR_ADD         88u
#define HAL_KEEP           16u                           /* mask-grid rows top band -> bottom */
#define HAL_FUT            16u                           /* b372: match the full blur support across the band seam */

/* Glow tables, internal 5 levels. */
static const u8  g_glow_thr[5]  = { 215, 200, 185, 170, 155 };
static const int g_glow_r[5][3] = { { 1, 2, 2 }, { 2, 3, 3 }, { 2, 4, 5 }, { 3, 4, 5 }, { 3, 5, 5 } };
static const int g_glow_w[5][3] = { { 150, 80, 25 }, { 120, 90, 45 }, { 20, 80, 155 }, { 10, 55, 190 }, { 0, 35, 220 } };
static const int g_glow_gain[5] = { 45, 80, 130, 180, 240 };
/* RGB add (1/256): cool blue -> neutral -> amber */
static const int g_glow_rgb[5][3] = { { 184, 230, 256 }, { 220, 242, 256 }, { 256, 256, 256 }, { 256, 230, 190 }, { 256, 205, 130 } };
/* Equivalent Y/Cb/Cr deltas for the non-fmt0 path (same RGB weights). */
static const int g_glow_yadd[5] = { 219, 236, 256, 233, 211 };
static const int g_glow_cb[5]   = { 20, 10, 0, -25, -47 };
static const int g_glow_cr[5]   = { -26, -13, 0, 16, 31 };

/* Halation: three true levels (0 Low, 1 Standard, 2 High).  Standard is exactly the old
 * b370 defaults: gain 400, threshold 170, radii 2/4/5, weights 115/84/56, red-orange
 * R:G:B = 1 : 0.34 : 0.18.  Colour levels: Deep red / Red-orange / Amber. */
static const u8  g_hal_thr[3]   = { 215, 170, 140 };
static const int g_hal_r[3][3]  = { { 1, 2, 3 }, { 2, 4, 5 }, { 3, 5, 5 } };
static const int g_hal_w[3][3]  = { { 150, 80, 25 }, { 115, 84, 56 }, { 40, 80, 135 } };
static const int g_hal_gain[3]  = { 250, 400, 600 };
static const int g_hal_rgb[3][3] = { { 256, 55, 26 }, { 256, 87, 46 }, { 256, 140, 78 } };
static const int g_hal_yadd[3]  = { 112, 133, 167 };
static const int g_hal_cb[3]    = { 48, 49, 50 };
static const int g_hal_cr[3]    = { 103, 88, 63 };

static union {
    struct {
        u8 g_ring[3][G9G_STRIP + 4];
        u8 c_ring[3][G9G_STRIP / 2 + 6];
        u8 c_row[2][G9G_STRIP / 2 + 4];
    } gr;
    struct {
        u8 mask[HAL_GH_TOTAL][HAL_GW];
        u8 work[HAL_GH_TOTAL][HAL_GW];
        u16 acc[HAL_GH_TOTAL][HAL_GW];
    } hal;
} g_work __attribute__((aligned(8)));
#define g_ring (g_work.gr.g_ring)
#define c_ring (g_work.gr.c_ring)
#define c_row  (g_work.gr.c_row)

static u8  g_gauss[1024] __attribute__((aligned(8)));
static u8  g_amp[256];
static int g_sig_key = -1;

u32 g9g_work_bytes(void)
{
    return sizeof g_work + sizeof g_gauss + sizeof g_amp;
}

static inline u32 fmix(u32 v)
{
    v ^= v >> 16; v *= 0x85ebca6bu; v ^= v >> 13; v *= 0xc2b2ae35u; v ^= v >> 16;
    return v;
}
static inline u32 rowkey(u32 seed, u32 ny) { return fmix(seed ^ (ny * 0x9e3779b9u)); }
#define NOISE_IDX(k, nx) ({ u32 v_ = ((nx) + (k)) * 0x85ebca6bu; v_ ^= v_ >> 13; v_ *= 0xc2b2ae35u; v_ >> 22; })
u32 g9g_noise_index(u32 seed, u32 nx, u32 ny) { u32 k = rowkey(seed, ny); return NOISE_IDX(k, nx); }

void g9g_gauss_table(int sigma, u8 *t)
{
    for (int i = 0; i < 1024; i++) {
        int v = 128 + ((sigma * (int)G9G_Q[i]) >> 10);
        t[i] = (u8)(v < 0 ? 0 : v > 255 ? 255 : v);
    }
}

/* Midtone-bell curve for authentic silver-halide / dye-cloud exposure response */
static void amp_table_film(u8 *amp)
{
    static const u8 KX[7] = { 0, 32, 64, 112, 160, 208, 255 };
    static const u8 KV[7] = { 12, 52, 108, 128, 104, 54, 14 };
    int s = 0;
    for (int i = 0; i < 256; i++) {
        while (s < 5 && i >= (int)KX[s + 1]) s++;
        int x0 = KX[s], x1 = KX[s + 1], v0 = KV[s], v1 = KV[s + 1];
        amp[i] = (u8)(v0 + ((v1 - v0) * (i - x0)) / (x1 - x0));
    }
}

static void ensure_tables(int level, int cls, int sz)
{
    int sig = g9g_sigma(level, cls);
    if (!sig) return;
    int eff;
    if (sz == G9G_SZ_FINE)        eff = (sig * 95) / 100;
    else if (sz == G9G_SZ_MED)    eff = (sig * 135) / 100;
    else                          eff = (sig * 155) / 100;
    int key = (eff << 6) | (sz & 3);
    if (key != g_sig_key) {
        g9g_gauss_table(eff, g_gauss);
        amp_table_film(g_amp);
        g_sig_key = key;
    }
}

static void noise_row(u8 *restrict n, u32 cnt, u32 seed, u32 nx0, u32 ny)
{
    const u8 *restrict g = g_gauss;
    u32 k = rowkey(seed, ny) + nx0;
    for (u32 i = 0; i < cnt; i++) n[i] = g[NOISE_IDX(k, i)];
}

/* Half-res clump row: cw+1 samples aligned to even pixels x = x0 + 2*j */
static void compute_clump_row(const u8 *restrict U, const u8 *restrict C, const u8 *restrict D, u8 *restrict out, u32 cw)
{
    int sm = U[0] + D[0], mm = C[0], s0 = U[1] + D[1], m0 = C[1];
    for (u32 j = 0; j <= cw; j++) {
        int sp = U[j + 2] + D[j + 2], mp = C[j + 2];
        int f = (24 * m0 + 7 * (mm + mp + s0) + 3 * (sm + sp) + 32) >> 6;
        out[j] = (u8)f;
        sm = s0; s0 = sp; mm = m0; m0 = mp;
    }
}

static inline __attribute__((always_inline)) void apply_row(const u8 *restrict U, const u8 *restrict C, const u8 *restrict D,
                      const u8 *restrict Y, u8 *restrict O, u32 sw, int kc, int ka, int kd, u32 step)
{
    const u8 *restrict amp = g_amp;
    int sm = U[0] + D[0], mm = C[0], s0 = U[1] + D[1], m0 = C[1];
    for (u32 i = 0, o = 0; i < sw; i += step, o += step) {
        int sp = U[i + 2] + D[i + 2], mp = C[i + 2];
        int f = (kc * m0 + ka * (mm + mp + s0) + kd * (sm + sp) + 32) >> 6;
        int y = Y[i];
        int t = amp[y] * (f - 128);
        int q = (t + ((t >> 31) & 127)) >> 7;
        int v = y + q;
        u8 gv = (u8)(v < 0 ? 0 : v > 255 ? 255 : v);
        u32 run = o + step <= sw ? step : sw - o;
        for (u32 j = 0; j < run; j++) O[o + j] = gv;
        for (u32 j = 0; j < step; j++) {
            int spj = U[i + 2 + j] + D[i + 2 + j], mpj = C[i + 2 + j];
            sm = s0; s0 = spj; mm = m0; m0 = mpj;
        }
    }
}

static inline __attribute__((always_inline)) void apply_row_1(const u8 *restrict U, const u8 *restrict C, const u8 *restrict D,
                      const u8 *restrict Y, u8 *restrict O, u32 sw, int kc, int ka, int kd)
{
    const u8 *restrict amp = g_amp;
    int sm = U[0] + D[0], mm = C[0], s0 = U[1] + D[1], m0 = C[1];
    (void)kc;                                               /* b361: algebraic form uses only ka/kd (kc == 64-4ka-4kd) */
    for (u32 i = 0; i < sw; i++) {
        int sp = U[i + 2] + D[i + 2], mp = C[i + 2];
        int sa = mm + mp + s0, sb = sm + sp;
        /* b361: both kernel sets satisfy kc + 4*ka + 4*kd == 64, so the m0 term can be pulled out:
         * f = m0 + ((ka*(sa-4*m0) + kd*(sb-4*m0) + 32) >> 6).  Exact, removes one multiply per pixel. */
        int f = m0 + ((ka * (sa - 4 * m0) + kd * (sb - 4 * m0) + 32) >> 6);
        int y = Y[i];
        int t = amp[y] * (f - 128);
        int q = (t + ((t >> 31) & 127)) >> 7;
        int v = y + q;
        O[i] = (u8)(v < 0 ? 0 : v > 255 ? 255 : v);
        sm = s0; s0 = sp; mm = m0; m0 = mp;
    }
}

/* Coarse organic clump row: 75% smooth half-res bilinear clumps + 25% axial micro detail */
static inline __attribute__((always_inline)) void apply_row_coarse(
    const u8 *restrict U, const u8 *restrict C, const u8 *restrict D,
    const u8 *restrict Cc0, const u8 *restrict Cc1, int odd_y,
    const u8 *restrict Y, u8 *restrict O, u32 sw)
{
    const u8 *restrict amp = g_amp;
    u32 pairs = sw >> 1;
    for (u32 j = 0; j < pairs; j++) {
        u32 i = j << 1;
        int c00 = Cc0[j], c10 = Cc0[j + 1];
        int cl0, cl1;
        if (!odd_y) {
            cl0 = c00;
            cl1 = (c00 + c10 + 1) >> 1;
        } else {
            int c01 = Cc1[j], c11 = Cc1[j + 1];
            cl0 = (c00 + c01 + 1) >> 1;
            cl1 = (c00 + c10 + c01 + c11 + 2) >> 2;
        }
        int f0 = (36 * C[i + 1] + 7 * (C[i] + C[i + 2] + U[i + 1] + D[i + 1]) + 32) >> 6;
        int m0 = (cl0 + f0 + 1) >> 1;
        int y0 = Y[i];
        int t0 = amp[y0] * (m0 - 128);
        int v0 = y0 + ((t0 + ((t0 >> 31) & 127)) >> 7);
        O[i] = (u8)(v0 < 0 ? 0 : v0 > 255 ? 255 : v0);

        int f1 = (36 * C[i + 2] + 7 * (C[i + 1] + C[i + 3] + U[i + 2] + D[i + 2]) + 32) >> 6;
        int m1 = (cl1 + f1 + 1) >> 1;
        int y1 = Y[i + 1];
        int t1 = amp[y1] * (m1 - 128);
        int v1 = y1 + ((t1 + ((t1 >> 31) & 127)) >> 7);
        O[i + 1] = (u8)(v1 < 0 ? 0 : v1 > 255 ? 255 : v1);
    }
    if (sw & 1u) {
        u32 i = sw - 1u;
        int c00 = Cc0[pairs];
        int cl0 = odd_y ? ((c00 + Cc1[pairs] + 1) >> 1) : c00;
        int f0 = (36 * C[i + 1] + 7 * (C[i] + C[i + 2] + U[i + 1] + D[i + 1]) + 32) >> 6;
        int m0 = (cl0 + f0 + 1) >> 1;
        int y0 = Y[i];
        int t0 = amp[y0] * (m0 - 128);
        int v0 = y0 + ((t0 + ((t0 >> 31) & 127)) >> 7);
        O[i] = (u8)(v0 < 0 ? 0 : v0 > 255 ? 255 : v0);
    }
}

int g9g_band(const u8 *src, u8 *dst, u32 w, u32 h, u32 stride, int level, int cls, u32 seed)
{
    return g9g_band_step(src, dst, w, h, stride, level, cls, seed, 1);
}

int g9g_band_step(const u8 *src, u8 *dst, u32 w, u32 h, u32 stride, int level, int cls, u32 seed, u32 step)
{
    int sz = g9g_cfg_size, k[3];
    int sig = g9g_sigma(level, cls);
    if (!sig || !w || !h || w > G9G_MAXW || stride < w) return -1;
    if (step < 1 || step > 8) step = 1;
    ensure_tables(level, cls, sz);
    g9g_kernel(cls, k);
    u32 prog_total = ((w + G9G_STRIP - 1u) / G9G_STRIP) * h;

    if (sz == G9G_SZ_COARSE && step == 1) {
        u32 cseed = seed ^ 0xa5a55a5au;
        for (u32 x0 = 0; x0 < w; x0 += G9G_STRIP) {
            u32 sw = w - x0 < G9G_STRIP ? w - x0 : G9G_STRIP, n = sw + 2;
            u32 cx0 = x0 >> 1, cw = (sw + 1u) >> 1, cn = cw + 3u;
            noise_row(g_ring[0], n, seed, x0, 0);
            noise_row(g_ring[1], n, seed, x0, 1);
            noise_row(c_ring[0], cn, cseed, cx0, 0);
            noise_row(c_ring[1], cn, cseed, cx0, 1);
            noise_row(c_ring[2], cn, cseed, cx0, 2);
            compute_clump_row(c_ring[0], c_ring[1], c_ring[2], c_row[0], cw);
            noise_row(c_ring[0], cn, cseed, cx0, 3);
            compute_clump_row(c_ring[1], c_ring[2], c_ring[0], c_row[1], cw);
            for (u32 y = 0; y < h; y++) {
                u8 *U = g_ring[y % 3u], *C = g_ring[(y + 1u) % 3u], *D = g_ring[(y + 2u) % 3u];
                noise_row(D, n, seed, x0, y + 2u);
                u32 cy = y >> 1;
                if (y > 0 && (y & 1u) == 0u) {
                    noise_row(c_ring[cy % 3u], cn, cseed, cx0, cy + 3u);
                    compute_clump_row(c_ring[(cy + 1u) % 3u], c_ring[(cy + 2u) % 3u], c_ring[cy % 3u],
                                      c_row[(cy + 1u) & 1u], cw);
                }
                apply_row_coarse(U, C, D, c_row[cy & 1u], c_row[(cy + 1u) & 1u], (int)(y & 1u),
                                 src + y * stride + x0, dst + y * stride + x0, sw);
                u32 pdone = (x0 / G9G_STRIP) * h + y + 1u;
                if ((pdone & 63u) == 0u || y + 1u == h) g9g_p_frac(pdone, prog_total);
            }
        }
        return 0;
    }

    for (u32 x0 = 0; x0 < w; x0 += G9G_STRIP) {
        u32 sw = w - x0 < G9G_STRIP ? w - x0 : G9G_STRIP, n = sw + 2;
        noise_row(g_ring[0], n, seed, x0, 0);
        noise_row(g_ring[1], n, seed, x0, 1);
        u32 ri = 0;
        while (ri < h) {
            u8 *U = g_ring[ri % 3], *C = g_ring[(ri + 1) % 3], *D = g_ring[(ri + 2) % 3];
            noise_row(D, n, seed, x0, ri + 2);
            if (step == 1) {
                /* b361: compile-time kernel constants (Fine 32/6/2, Medium/Coarse 24/7/3) let the
                 * compiler strength-reduce the convolutions; output is bit-identical. */
                if (sz == G9G_SZ_FINE)
                    apply_row_1(U, C, D, src + ri * stride + x0, dst + ri * stride + x0, sw, 32, 6, 2);
                else
                    apply_row_1(U, C, D, src + ri * stride + x0, dst + ri * stride + x0, sw, 24, 7, 3);
            } else {
                apply_row(U, C, D, src + ri * stride + x0, dst + ri * stride + x0, sw, k[0], k[1], k[2], step);
                u32 run = ri + step <= h ? step : h - ri;
                for (u32 dy = 1; dy < run; dy++) {
                    const u8 *srow = dst + ri * stride + x0;
                    u8 *drow = dst + (ri + dy) * stride + x0;
                    for (u32 i = 0; i < sw; i++) drow[i] = srow[i];
                }
            }
            ri += step;
            u32 pdone = (x0 / G9G_STRIP) * h + ri;
            if (pdone > prog_total) pdone = prog_total;
            if ((pdone & 63u) == 0u || ri >= h) g9g_p_frac(pdone, prog_total);
        }
    }
    return 0;
}

/* Fused chroma copy + subtle soft dye-cloud grain (signed 8-bit Cb/Cr interleaved). */
void g9g_chroma_band(const u8 *src_y, const u8 *src_c, u8 *dst_c, u32 w, u32 h, u32 stride, int fmt, int level, int cls, u32 seed)
{
    u32 hc = (fmt == 0) ? h : ((h + 1u) >> 1);
    u32 pairs = w >> 1;
    int sig = g9g_sigma(level, cls);
    int csig = sig / 7;
    if (csig < 2) csig = 2;
    if (csig > 9) csig = 9;
    ensure_tables(level, cls, g9g_cfg_size);
    const u8 *restrict amp = g_amp;

    for (u32 cy = 0; cy < hc; cy++) {
        u32 ly = (fmt == 0) ? cy : (cy << 1);
        if (ly >= h) ly = h - 1u;
        const u8 *restrict yr = src_y + ly * stride;
        const i8 *restrict sc = (const i8 *)(src_c + cy * stride);
        i8 *restrict dc = (i8 *)(dst_c + cy * stride);
        u32 kb = rowkey(seed ^ 0x3c6ef372u, cy);
        u32 kr = rowkey(seed ^ 0xbb67ae85u, cy);

        int b0 = (int)(NOISE_IDX(kb, 0) & 255u) - 128;
        int b1 = (int)(NOISE_IDX(kb, 1) & 255u) - 128;
        int r0 = (int)(NOISE_IDX(kr, 0) & 255u) - 128;
        int r1 = (int)(NOISE_IDX(kr, 1) & 255u) - 128;
        for (u32 p = 0; p < pairs; p++) {
            int b2 = (int)(NOISE_IDX(kb, p + 2u) & 255u) - 128;
            int r2 = (int)(NOISE_IDX(kr, p + 2u) & 255u) - 128;
            int sb = (b0 + 2 * b1 + b2) >> 2;
            int sr = (r0 + 2 * r1 + r2) >> 2;
            b0 = b1; b1 = b2;
            r0 = r1; r1 = r2;

            int a = amp[yr[p << 1]];
            int db = (a * sb * csig) >> 14;
            int dr = (a * sr * csig) >> 14;
            int vb = (int)sc[2u * p] + db;
            int vr = (int)sc[2u * p + 1u] + dr;
            dc[2u * p]      = (i8)(vb < -128 ? -128 : vb > 127 ? 127 : vb);
            dc[2u * p + 1u] = (i8)(vr < -128 ? -128 : vr > 127 ? 127 : vr);
        }
        if (((cy & 15u) == 0u) || (cy + 1u == hc)) g9g_p_frac(cy + 1u, hc);
    }
}

/* ==================== True 2D Cinema Film Halation (b368 soft multi-scale) ====================
 * The grain worker splits a still into two bands and hands us the current band's A/Ac/D/Dc.
 * We never read full[5] (b364's debug overlay proved it is not the decoded image).
 *
 * Camera approximation of the specified LUT + three-scale box blur:
 *  - Build a 160-wide grid of the soft-threshold mask LUT[Y] (THR=170, HI=247).
 *  - Blur the SAME raw mask with three box scales (radii 2/4/5 grid cells, 3 H+V passes
 *    each), accumulate weights 115/84/56, apply fixed GAIN=950.
 *  - Add the resulting p to Y and chroma using fixed R:G:B = 1:0.34:0.18 coefficients.
 *  - Rows outside the band use adaptive mirror/edge padding; the top band carries 16 mask
 *    rows and an 8-row boundary guess into the bottom band.  Lights wholly in the lower
 *    half still cannot bleed above the boundary.
 *
 * Memory: two reused 8-bit grids + one 16-bit accumulator = 61,440 B in g_work, plus
 * (16+8+1)*160 B of cross-band state.  The pixel-exact full-frame specification would need
 * ~8 MB at 1920x1080 and cannot fit the camera's free RAM, so this is deliberately a
 * down-sampled approximation (5 px/40 px acceptance is not pixel-exact on camera). */
static u8  s_hal_lut[256];
static int s_hal_lut_ready;
static u8  s_hal_hist[HAL_KEEP][HAL_GW];
static u32 s_hal_hist_gy0, s_hal_hist_n;
static u8  s_hal_mirror_col[HAL_GW];
static u8  s_hal_fut[HAL_FUT][HAL_GW];

static inline int g9g_lvl3(int v) { return v < 0 ? 0 : (v > 2 ? 2 : v); }
static inline int g9g_glow_amt_i(void) { int v = g9g_lvl3(g9g_cfg_glow_amt); return v == 0 ? 1 : (v == 1 ? 2 : 4); }
static inline int g9g_glow_i3(int v) { v = g9g_lvl3(v); return v == 0 ? 0 : (v == 1 ? 2 : 4); }
static inline int g9g_hal_i3(int v) { return g9g_lvl3(v); }

static void hal_lut_init(int mode)
{
    int rng = mode ? g9g_glow_i3(g9g_cfg_glow_range) : g9g_hal_i3(g9g_cfg_hal_range);
    int want = mode ? (4 + rng) : (1 + rng);
    if (s_hal_lut_ready == want) return;
    int thr = mode ? g_glow_thr[rng] : g_hal_thr[rng];
    int hi  = mode ? GLOW_HI : HAL_HI;
    for (int i = 0; i < 256; i++) {
        if (i <= thr) s_hal_lut[i] = 0u;
        else if (i >= hi) s_hal_lut[i] = 255u;
        else s_hal_lut[i] = (u8)(((i - thr) * 255) / (hi - thr));
    }
    s_hal_lut_ready = want;
}

static void hal_blur_grid(u8 *buf, u32 bw, u32 bh, int r)
{
    u32 win = (u32)(2 * r + 1);
    u32 inv = (65536u + win / 2u) / win;
    u8 ring[2 * HAL_RMAX + 1];
    int head;
    u32 pass, x, y, sum;
    int k;
    for (pass = 0; pass < HAL_RPASS; pass++) {
        /* horizontal, in place: the ring keeps the old source values that the in-place
         * moving-sum overwrite would otherwise destroy. */
        for (y = 0; y < bh; y++) {
            u8 *row = buf + y * bw;
            sum = 0u; head = 0;
            for (k = -r; k <= r; k++) {
                int xx = k < 0 ? 0 : (k >= (int)bw ? (int)bw - 1 : k);
                u8 v = row[xx];
                ring[k + r] = v;
                sum += v;
            }
            for (x = 0; x < bw; x++) {
                u32 out = (sum * inv + 32768u) >> 16;
                int xin = (int)x + r + 1;
                u8 incoming, outgoing;
                if (xin >= (int)bw) xin = (int)bw - 1;
                incoming = row[xin];                       /* read before the in-place write */
                outgoing = ring[head];
                if (out > 255u) out = 255u;
                sum -= outgoing;
                sum += incoming;
                ring[head] = incoming;
                head++;
                if (head >= (int)win) head = 0;
                row[x] = (u8)out;
            }
        }
        /* vertical, in place, one column at a time. */
        for (x = 0; x < bw; x++) {
            sum = 0u; head = 0;
            for (k = -r; k <= r; k++) {
                int yy = k < 0 ? 0 : (k >= (int)bh ? (int)bh - 1 : k);
                u8 v = buf[(u32)yy * bw + x];
                ring[k + r] = v;
                sum += v;
            }
            for (y = 0; y < bh; y++) {
                u32 out = (sum * inv + 32768u) >> 16;
                int yin = (int)y + r + 1;
                u8 incoming, outgoing;
                if (yin >= (int)bh) yin = (int)bh - 1;
                incoming = buf[(u32)yin * bw + x];
                outgoing = ring[head];
                if (out > 255u) out = 255u;
                sum -= outgoing;
                sum += incoming;
                ring[head] = incoming;
                head++;
                if (head >= (int)win) head = 0;
                buf[y * bw + x] = (u8)out;
            }
        }
    }
}

static inline int hal_vy_at(u32 y, u32 H, u32 GH)
{
    int vy = (int)(((2u * y + 1u) * GH * 128u) / H) - 128;
    int mx = (int)(GH - 1u) * 256;
    return vy < 0 ? 0 : (vy > mx ? mx : vy);
}

static inline int hal_clamp_i8(int v)
{
    return v < -128 ? -128 : (v > 127 ? 127 : v);
}

static inline int hal_clamp_255(int v)
{
    return v < 0 ? 0 : (v > 255 ? 255 : v);
}

/* fmt=0 pair: chroma is full-height but still shared by each horizontal pixel pair.
 * Decode both pixels, do the literal saturating RGB add, then re-encode Y and the pair's
 * average chroma.  This is what keeps a clipped white highlight white (the YCbCr-only
 * approximation would leave Cr/Cb behind and turn the core pink). */
static inline void hal_add_pair_fmt0(u8 *dy, i8 *dc, int p0, int p1, int mode)
{
    int y0 = dy[0], y1 = dy[1], cb = dc[0], cr = dc[1];
    int r0 = hal_clamp_255(y0 + ((1436 * cr + 512) >> 10));
    int g0 = hal_clamp_255(y0 - ((352 * cb + 731 * cr + 512) >> 10));
    int b0 = hal_clamp_255(y0 + ((1815 * cb + 512) >> 10));
    int r1 = hal_clamp_255(y1 + ((1436 * cr + 512) >> 10));
    int g1 = hal_clamp_255(y1 - ((352 * cb + 731 * cr + 512) >> 10));
    int b1 = hal_clamp_255(y1 + ((1815 * cb + 512) >> 10));
    int nr0, ng0, nb0, nr1, ng1, nb1;
    int ncb0, ncr0, ncb1, ncr1;
    if (!p0 && !p1) return;
    {
        int wi = mode ? g9g_glow_i3(g9g_cfg_glow_warm) : g9g_hal_i3(g9g_cfg_hal_col);
        const int *w = mode ? g_glow_rgb[wi] : g_hal_rgb[wi];
        nr0 = hal_clamp_255(r0 + ((p0 * w[0] + 128) >> 8));
        ng0 = hal_clamp_255(g0 + ((p0 * w[1] + 128) >> 8));
        nb0 = hal_clamp_255(b0 + ((p0 * w[2] + 128) >> 8));
        nr1 = hal_clamp_255(r1 + ((p1 * w[0] + 128) >> 8));
        ng1 = hal_clamp_255(g1 + ((p1 * w[1] + 128) >> 8));
        nb1 = hal_clamp_255(b1 + ((p1 * w[2] + 128) >> 8));
    }
    dy[0] = (u8)((77 * nr0 + 150 * ng0 + 29 * nb0 + 128) >> 8);
    dy[1] = (u8)((77 * nr1 + 150 * ng1 + 29 * nb1 + 128) >> 8);
    ncb0 = (-43 * nr0 - 85 * ng0 + 128 * nb0 + 128) >> 8;
    ncr0 = (128 * nr0 - 107 * ng0 - 21 * nb0 + 128) >> 8;
    ncb1 = (-43 * nr1 - 85 * ng1 + 128 * nb1 + 128) >> 8;
    ncr1 = (128 * nr1 - 107 * ng1 - 21 * nb1 + 128) >> 8;
    dc[0] = (i8)hal_clamp_i8((ncb0 + ncb1) / 2);
    dc[1] = (i8)hal_clamp_i8((ncr0 + ncr1) / 2);
}

static void cpy(u8 *d, const u8 *s, u32 n);
#ifdef G9G_HOST
static void cpy(u8 *d, const u8 *s, u32 n) { while (n--) *d++ = *s++; }   /* host regression harness only */
#endif
/* One horizontal chunk of output: rows [y0, y1) of the full frame. */
static void hal_chunk(const u8 *src_y, u8 *dst_y, u8 *dst_c,
                      u32 w, u32 stride, int fmt, int is_bw, int h_gain,
                      u32 band_row0, u32 y0, u32 y1, u32 H, u32 GH, int mode,
                    u32 gy_start, u32 gy_end, u32 band_h, const u8 *fill_c, int fill_src)
{
    u32 gh_tot = gy_end - gy_start + 1u;
    u32 step = (w >= 3200u) ? 4u : ((w >= 1600u) ? 2u : 1u);

    u32 x_lims[HAL_GW + 1u], x_spans[HAL_GW + 1u];
    for (u32 gx = 0; gx <= HAL_GW; gx++) x_lims[gx] = (gx * w) / HAL_GW;
    x_spans[0] = 0u;
    for (u32 gx = 1u; gx < HAL_GW; gx++) x_spans[gx] = x_lims[gx] & ~1u;
    x_spans[HAL_GW] = w;

    const u32 step_num = 2u * HAL_GW * 128u;
    const u32 sq = step_num / w;
    const u32 sr = step_num - sq * w;
    const int max_ui = (int)(HAL_GW - 1u) * 256;

    u32 q0[HAL_GW], rem0[HAL_GW];
    u8 xi0[HAL_GW], xi1[HAL_GW], xi2[HAL_GW];
    for (u32 gx = 0; gx < HAL_GW; gx++) {
        u32 x0 = x_spans[gx], x1 = x_spans[gx + 1u];
        q0[gx] = 0; rem0[gx] = 0;
        xi0[gx] = xi1[gx] = xi2[gx] = 0;
        if (x0 >= x1) continue;
        int ui_s = (int)(((2u * x0 + 1u) * HAL_GW * 128u) / w) - 128;
        int ui_e = (int)(((2u * (x1 - 1u) + 1u) * HAL_GW * 128u) / w) - 128;
        if (ui_s < 0) ui_s = 0; else if (ui_s > max_ui) ui_s = max_ui;
        if (ui_e < 0) ui_e = 0; else if (ui_e > max_ui) ui_e = max_ui;
        int ximin = ui_s >> 8;
        int ximax = (ui_e >> 8) + 1;
        if (ximax >= (int)HAL_GW) ximax = (int)HAL_GW - 1;
        xi0[gx] = (u8)ximin; xi1[gx] = (u8)((ximin + ximax) >> 1); xi2[gx] = (u8)ximax;
        u32 num = (2u * x0 + 1u) * HAL_GW * 128u;
        q0[gx] = num / w;
        rem0[gx] = num - q0[gx] * w;
    }

    /* 1. Build the soft-threshold mask grid for this chunk. */
    for (u32 gy = 0; gy < gh_tot; gy++) {
        u32 gg = gy_start + gy;
        u32 ya = (gg * H) / GH;
        u32 yb = ((gg + 1u) * H) / GH;
        if (yb <= ya) yb = ya + 1u;
        if (yb > H) yb = H;
        u8 *out = g_work.hal.mask[gy];
        if (band_row0 > 0u && s_hal_hist_n && gg >= s_hal_hist_gy0
            && gg < s_hal_hist_gy0 + s_hal_hist_n && ((gg + 1u) * H) / GH <= band_row0) {
            const u8 *hist = s_hal_hist[gg - s_hal_hist_gy0];
            for (u32 gx = 0; gx < HAL_GW; gx++) out[gx] = hist[gx];
            continue;
        }
        for (u32 gx = 0; gx < HAL_GW; gx++) {
            u32 x0 = x_lims[gx], x1 = x_lims[gx + 1u];
            if (x1 <= x0) x1 = x0 + 1u;
            u32 sum = 0u, cnt = 0u;
            for (u32 y = ya; y < yb; y += step) {
                u32 inb = (y >= band_row0 && y < band_row0 + band_h);
                const u8 *yr_in = inb ? (src_y + (y - band_row0) * stride) : 0;
                u32 l_m = 0u, l_e = (y < band_row0) ? 0u : (band_h - 1u);
                if (!inb) {
                    if (y < band_row0) {
                        u32 k = (band_row0 - 1u - y) % (2u * band_h);
                        l_m = (k < band_h) ? k : (2u * band_h - 1u - k);
                    } else {
                        u32 k = (y - band_row0 - band_h) % (2u * band_h);
                        l_m = (k < band_h) ? (band_h - 1u - k) : (k - band_h);
                    }
                }
                for (u32 x = x0; x < x1; x += step) {
                    const u8 *yr;
                    if (inb) yr = yr_in;
                    else if (s_hal_mirror_col[gx]) yr = src_y + l_m * stride;
                    else yr = src_y + l_e * stride;
                    sum += (u32)s_hal_lut[yr[x]];
                    cnt++;
                }
            }
            out[gx] = (u8)(cnt ? (sum / cnt) : 0u);
        }
        if (s_hal_hist_n) {
            u32 b = s_hal_hist_gy0 + s_hal_hist_n;
            if (band_row0 == 0u && gg >= s_hal_hist_gy0 && gg < b) {
                u8 *hist = s_hal_hist[gg - s_hal_hist_gy0];
                for (u32 gx = 0; gx < HAL_GW; gx++) hist[gx] = out[gx];
            }
            if (band_row0 == 0u && gg >= b && gg < b + HAL_FUT) {
                u8 *g = s_hal_fut[gg - b];
                for (u32 gx = 0; gx < HAL_GW; gx++) g[gx] = out[gx];
            }
            if (band_row0 > 0u && gg >= b && gg < b + HAL_FUT) {
                /* b372: the top band's rows near the seam were blurred with the future
                 * guess too. Use that same grid value below the seam, otherwise the two
                 * bands produce different h8 rows and show a horizontal line. */
                const u8 *g = s_hal_fut[gg - b];
                for (u32 gx = 0; gx < HAL_GW; gx++) out[gx] = g[gx];
            }
        }
    }

    /* 2. Three scales, each from the same original mask; accumulate in a 16-bit grid. */
    {
        int di = mode ? g9g_glow_i3(g9g_cfg_glow_diff) : g9g_hal_i3(g9g_cfg_hal_diff);
        const int *r = mode ? g_glow_r[di] : g_hal_r[di];
        const int *wt = mode ? g_glow_w[di] : g_hal_w[di];
        for (u32 gy = 0; gy < gh_tot; gy++) {
            const u8 *m = g_work.hal.mask[gy];
            u8 *a = g_work.hal.work[gy];
            u16 *acc = g_work.hal.acc[gy];
            for (u32 gx = 0; gx < HAL_GW; gx++) { a[gx] = m[gx]; acc[gx] = 0; }
        }
        for (int layer = 0; layer < 3; layer++) {
            for (u32 gy = 0; gy < gh_tot; gy++) {
                const u8 *m = g_work.hal.mask[gy];
                u8 *a = g_work.hal.work[gy];
                for (u32 gx = 0; gx < HAL_GW; gx++) a[gx] = m[gx];
            }
            hal_blur_grid(&g_work.hal.work[0][0], HAL_GW, gh_tot, r[layer]);
            for (u32 gy = 0; gy < gh_tot; gy++) {
                u8 *a = g_work.hal.work[gy];
                u16 *acc = g_work.hal.acc[gy];
                for (u32 gx = 0; gx < HAL_GW; gx++)
                    acc[gx] = (u16)(acc[gx] + (u32)a[gx] * (u32)wt[layer]);
            }
        }
        /* 3. p grid = min((h*GAIN)>>8, 255) in the work plane. */
        for (u32 gy = 0; gy < gh_tot; gy++) {
            u16 *acc = g_work.hal.acc[gy];
            u8 *a = g_work.hal.work[gy];
            for (u32 gx = 0; gx < HAL_GW; gx++) {
                u32 hv = (u32)acc[gx] >> 8;
                u32 p = (hv * (u32)h_gain) >> 8;
                a[gx] = (u8)(p > 255u ? 255u : p);
            }
        }
    }

    /* 4. Compose p back into the band: bilinear upsample, add Y/chroma. */
    int wi = mode ? g9g_glow_i3(g9g_cfg_glow_warm) : g9g_hal_i3(g9g_cfg_hal_col);
    int gy_add = mode ? g_glow_yadd[wi] : g_hal_yadd[wi];
    int gcb = mode ? g_glow_cb[wi] : -g_hal_cb[wi];
    int gcr = mode ? g_glow_cr[wi] : g_hal_cr[wi];
    u8 row_p[HAL_GW];
    for (u32 yy = y0; yy < y1; yy++) {
        if (((yy - band_row0) & 15u) == 0u) g9g_p_frac(yy - band_row0, band_h);
        int vy = hal_vy_at(yy, H, GH);
        int vyl = vy - (int)(gy_start * 256u);
        int max_vyl = (int)(gh_tot - 1u) * 256;
        if (vyl < 0) vyl = 0; else if (vyl > max_vyl) vyl = max_vyl;
        int yi0 = vyl >> 8, fyi = vyl & 255;
        int yi1 = (yi0 + 1 < (int)gh_tot) ? (yi0 + 1) : yi0;
        int iy0 = 256 - fyi;
        const u8 *pr0 = g_work.hal.work[yi0];
        const u8 *pr1 = g_work.hal.work[yi1];
        u32 any = 0u;
        for (u32 gx = 0; gx < HAL_GW; gx++) {
            row_p[gx] = (u8)((pr0[gx] * iy0 + pr1[gx] * fyi + 128) >> 8);
            any |= row_p[gx];
        }
        u32 ly = yy - band_row0;
        u8 *dy = dst_y + ly * stride;
        /* b517 exact equivalent: instead of a separate whole-plane copy before this call, initialise
         * each output row here from the same read-only source bytes (even when this row has no halo). */
        if (fill_src) {
            cpy(dy, src_y + ly * stride, stride);
            int copy_c = dst_c && (fmt == 0 || (((band_row0 + ly) & 1u) == 0u));
            if (copy_c) {
                u32 cy = (fmt == 0) ? ly : (ly >> 1);
                cpy((u8 *)dst_c + cy * stride, fill_c + cy * stride, stride);
            }
        }
        if (!any) continue;

        int write_c = (!is_bw && dst_c && (fmt == 0 || (((band_row0 + ly) & 1u) == 0u)));
        i8 *dc = write_c ? (i8 *)(dst_c + (fmt == 0 ? ly : (ly >> 1)) * stride) : 0;

        for (u32 gx = 0; gx < HAL_GW; gx++) {
            u32 x0 = x_spans[gx], x1 = x_spans[gx + 1u];
            if (x0 >= x1) continue;
            if (!(row_p[xi0[gx]] | row_p[xi1[gx]] | row_p[xi2[gx]])) continue;

            u32 q = q0[gx], rem = rem0[gx];
            u32 x = x0;
            while (x + 1u < x1) {
                int up = (int)q - 128;
                int u0 = up < 0 ? 0 : (up > max_ui ? max_ui : up);
                int x0i = u0 >> 8, f0i = u0 & 255;
                int x1i = (x0i + 1 < (int)HAL_GW) ? (x0i + 1) : x0i;
                int p0 = (row_p[x0i] * (256 - f0i) + row_p[x1i] * f0i + 128) >> 8;
                q += sq; rem += sr; if (rem >= w) { q++; rem -= w; }
                up = (int)q - 128;
                int u1 = up < 0 ? 0 : (up > max_ui ? max_ui : up);
                x0i = u1 >> 8; f0i = u1 & 255;
                x1i = (x0i + 1 < (int)HAL_GW) ? (x0i + 1) : x0i;
                int p1 = (row_p[x0i] * (256 - f0i) + row_p[x1i] * f0i + 128) >> 8;
                q += sq; rem += sr; if (rem >= w) { q++; rem -= w; }

                if (fmt == 0 && !is_bw && dc) {
                    if (p0 | p1) hal_add_pair_fmt0(dy + x, dc + x, p0, p1, mode);
                } else {
                    int yadd0 = is_bw ? p0 : (p0 * gy_add + 128) >> 8;
                    int yadd1 = is_bw ? p1 : (p1 * gy_add + 128) >> 8;
                    int nv0 = (int)dy[x] + yadd0;
                    int nv1 = (int)dy[x + 1u] + yadd1;
                    dy[x] = (u8)(nv0 > 255 ? 255 : nv0);
                    dy[x + 1u] = (u8)(nv1 > 255 ? 255 : nv1);

                    if (dc && !is_bw) {
                        int pb = (p0 + p1 + 1) >> 1;
                        int ncb = (int)dc[x] + ((pb * gcb + 128) >> 8);
                        int ncr = (int)dc[x + 1u] + ((pb * gcr + 128) >> 8);
                        dc[x] = (i8)hal_clamp_i8(ncb);
                        dc[x + 1u] = (i8)hal_clamp_i8(ncr);
                    }
                }
                x += 2u;
            }
            if (x < x1) {
                int up = (int)q - 128;
                int u0 = up < 0 ? 0 : (up > max_ui ? max_ui : up);
                int x0i = u0 >> 8, f0i = u0 & 255;
                int x1i = (x0i + 1 < (int)HAL_GW) ? (x0i + 1) : x0i;
                int p0 = (row_p[x0i] * (256 - f0i) + row_p[x1i] * f0i + 128) >> 8;
                int yadd0 = is_bw ? p0 : (p0 * gy_add + 128) >> 8;
                int nv0 = (int)dy[x] + yadd0;
                dy[x] = (u8)(nv0 > 255 ? 255 : nv0);
                if (dc && !is_bw) {
                    int ncb = (int)dc[x] + ((p0 * gcb + 128) >> 8);
                    int ncr = (int)dc[x + 1u] + ((p0 * gcr + 128) >> 8);
                    dc[x] = (i8)hal_clamp_i8(ncb);
                    dc[x + 1u] = (i8)hal_clamp_i8(ncr);
                }
            }
        }
    }
}

static void hl_band(const u8 *src_y, const u8 *src_c, u8 *dst_y, u8 *dst_c,
                    u32 w, u32 h, u32 stride, int fmt, int level, int is_bw,
                    u32 row0, u32 H, int mode, int h_gain, int fill_src)
{
    if (level <= 0 || level > 3 || !src_y || !dst_y || !w || !h || stride < w) return;
    if (!fill_src) (void)src_c;
    if (!H || H < row0 + h || H > 0x4000u) { H = h; row0 = 0; }
    /* For a half-height chroma plane whose band starts and ends on odd global rows, the last
     * chroma row has no even-row partner to carry the fused copy.  Materialise that whole small
     * plane first.  It is read-only-source -> destination bytes only, so the result is unchanged. */
    if (fill_src && src_c && dst_c && fmt != 0 && (row0 & 1u) && (h & 1u))
        cpy(dst_c, src_c, stride * ((h + 1u) >> 1));
    hal_lut_init(mode);

    u32 GH = (H * HAL_GW + (w >> 1)) / w;
    if (GH < 8u) GH = 8u;
    if (GH > 512u) GH = 512u;
    for (u32 gx = 0; gx < HAL_GW; gx++) s_hal_mirror_col[gx] = 0u;
    if (row0 == 0u) {
        u32 b = (h * GH) / H;
        if (b > GH) b = GH;
        s_hal_hist_n = (b > HAL_KEEP) ? HAL_KEEP : b;
        s_hal_hist_gy0 = b - s_hal_hist_n;
        u32 ny = H / GH;
        if (ny < 1u) ny = 1u;
        if (ny > 8u) ny = 8u;
        u32 y0s = (h > ny) ? (h - ny) : 0u;
        for (u32 gx = 0; gx < HAL_GW; gx++) {
            u32 x0 = (gx * w) / HAL_GW, x1 = ((gx + 1u) * w) / HAL_GW;
            if (x1 <= x0) x1 = x0 + 1u;
            int m = 0;
            for (u32 y = y0s; y < h && !m; y++) {
                const u8 *row = src_y + y * stride;
                for (u32 x = x0; x < x1; x += 2u) {
                    if (row[x] > (mode ? g_glow_thr[g9g_glow_i3(g9g_cfg_glow_range)] : g_hal_thr[g9g_hal_i3(g9g_cfg_hal_range)])) { m = 1; break; }
                }
            }
            s_hal_mirror_col[gx] = (u8)m;
        }
    }

    u32 max_step = (HAL_PAYLOAD * H * 9u) / (GH * 10u);
    if (max_step < 2u) max_step = 2u;
    max_step &= ~1u;
    if (max_step < 2u) max_step = 2u;

    for (u32 y = row0; y < row0 + h; ) {
        u32 y1 = y + max_step;
        if (y1 > row0 + h) y1 = row0 + h;
        u32 gy_start = 0u, gy_end = 0u;
        for (;;) {
            int vy_lo = hal_vy_at(y, H, GH);
            int vy_hi = hal_vy_at(y1 - 1u, H, GH);
            u32 gy_lo = (u32)vy_lo >> 8;
            u32 gy_hi = (u32)vy_hi >> 8;
            gy_start = (gy_lo > HAL_PAD) ? (gy_lo - HAL_PAD) : 0u;
            gy_start &= ~1u;
            gy_end = gy_hi + 1u + HAL_PAD;
            if (gy_end >= GH) gy_end = GH - 1u;
            if (gy_end - gy_start + 1u <= HAL_GH_TOTAL) break;
            if (y1 - y <= 2u) return;
            y1 = y + ((y1 - y) >> 1);
            if (y1 <= y) y1 = y + 1u;
        }
        hal_chunk(src_y, dst_y, dst_c, w, stride, fmt, is_bw, h_gain,
                  row0, y, y1, H, GH, mode, gy_start, gy_end, h, src_c, fill_src);
        y = y1;
    }
}

void g9g_halation_band(const u8 *src_y, const u8 *src_c, u8 *dst_y, u8 *dst_c,
                       u32 w, u32 h, u32 stride, int fmt, int level, int is_bw,
                       u32 row0, u32 H)
{
    int g = g_hal_gain[g9g_hal_i3(g9g_cfg_hal_amt)];
    hl_band(src_y, src_c, dst_y, dst_c, w, h, stride, fmt, level, is_bw, row0, H, 0, g, 0);
}

void g9g_softglow_band(const u8 *src_y, const u8 *src_c, u8 *dst_y, u8 *dst_c,
                       u32 w, u32 h, u32 stride, int fmt, int level, int is_bw,
                       u32 row0, u32 H)
{
    int g = g_glow_gain[g9g_glow_amt_i()];
    hl_band(src_y, src_c, dst_y, dst_c, w, h, stride, fmt, level, is_bw, row0, H, 1, g, 0);
}
/* Internal variants for the "replace camera Rough result" path: fill D/Dc from read-only A/Ac per row. */
static void halation_fill(const u8 *src_y, const u8 *src_c, u8 *dst_y, u8 *dst_c,
                          u32 w, u32 h, u32 stride, int fmt, int level, int is_bw, u32 row0, u32 H)
{
    int g = g_hal_gain[g9g_hal_i3(g9g_cfg_hal_amt)];
    hl_band(src_y, src_c, dst_y, dst_c, w, h, stride, fmt, level, is_bw, row0, H, 0, g, 1);
}
static void softglow_fill(const u8 *src_y, const u8 *src_c, u8 *dst_y, u8 *dst_c,
                          u32 w, u32 h, u32 stride, int fmt, int level, int is_bw, u32 row0, u32 H)
{
    int g = g_glow_gain[g9g_glow_amt_i()];
    hl_band(src_y, src_c, dst_y, dst_c, w, h, stride, fmt, level, is_bw, row0, H, 1, g, 1);
}

/* ==================== b254 Film date-back optical burn ('YY MM DD) ==================== */
/* b332 core/edge/halation; b333 drops the background-dependent exposure falloff. */
#define STAMP_CORE_Y       238
#define STAMP_CORE_CB      (-100)
#define STAMP_CORE_CR      58
#define STAMP_CORE_ALPHA   246
#define STAMP_EDGE_Y       228
#define STAMP_EDGE_CB      (-82)
#define STAMP_EDGE_CR      62
#define STAMP_EDGE_ALPHA   198
#define STAMP_GLOW_NEAR    110
#define STAMP_GLOW_MID     55
#define STAMP_GLOW_FAR     24

/* 7-segment masks: bits 0..6 = A(top), B(tr), C(br), D(bot), E(bl), F(tl), G(mid); bit 7 = apostrophe */
static u8 seg7_mask(char ch)
{
    static const u8 DIG[10] = { 0x3f, 0x06, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 0x07, 0x7f, 0x6f };
    if (ch >= '0' && ch <= '9') return DIG[ch - '0'];
    if (ch == '\'') return 0x80u;
    return 0u;
}

/* 5x7 single-stroke dot matrix, matching the square-dot reference font. */
static void dot5x7_rows(char ch, u8 rows[7])
{
    /* b347: apostrophe = 2x2 dots at the LEFT edge of the cell (cols 0+1), lower-left dot dropped
     * one row, so the tail points down-left like a quote mark. Kept two cells clear of the first
     * digit (cols 2+3 touched it). Bits: 0x10 = col 0, 0x08 = col 1. */
    static const u8 APOS[7] = { 0x18, 0x08, 0x10, 0x00, 0x00, 0x00, 0x00 };
    static const u8 DIGS[10][7] = {
        { 0x0e, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0e }, /* 0 */
        { 0x04, 0x0c, 0x04, 0x04, 0x04, 0x04, 0x0e }, /* 1 */
        { 0x0e, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1f }, /* 2 */
        { 0x1f, 0x01, 0x01, 0x0e, 0x01, 0x01, 0x1f }, /* 3 */
        { 0x02, 0x06, 0x0a, 0x12, 0x1f, 0x02, 0x02 }, /* 4 */
        { 0x1f, 0x10, 0x10, 0x1e, 0x01, 0x01, 0x1e }, /* 5 */
        { 0x06, 0x08, 0x10, 0x1e, 0x11, 0x11, 0x0e }, /* 6 */
        { 0x1f, 0x01, 0x02, 0x04, 0x04, 0x08, 0x08 }, /* 7 */
        { 0x0e, 0x11, 0x11, 0x0e, 0x11, 0x11, 0x0e }, /* 8 */
        { 0x0e, 0x11, 0x11, 0x0f, 0x01, 0x02, 0x0c }, /* 9 */
    };
    if (ch >= '0' && ch <= '9') {
        for (int r = 0; r < 7; r++) rows[r] = DIGS[ch - '0'][r];
    } else if (ch == '\'') {
        for (int r = 0; r < 7; r++) rows[r] = APOS[r];
    } else {
        for (int r = 0; r < 7; r++) rows[r] = 0u;
    }
}

static inline int iabs(int v) { return v < 0 ? -v : v; }

static inline int seg_dist_h(int x, int y, int x0, int x1, int yc, int t)
{
    int dy = iabs(y - yc);
    int a = x0 + dy - x;              /* left chamfer */
    int b = x - (x1 - dy);            /* right chamfer */
    int dx = a > b ? a : b;
    int e = dy - t;
    return dx > e ? dx : e;
}

static inline int seg_dist_v(int x, int y, int xc, int y0, int y1, int t)
{
    int dx = iabs(x - xc);
    int a = y0 + dx - y;              /* top chamfer */
    int b = y - (y1 - dx);            /* bottom chamfer */
    int dy = a > b ? a : b;
    int e = dx - t;
    return dy > e ? dy : e;
}

/* b346 local apostrophe shape (curved tapered quote) as a signed distance. */
static int glyph_sd_apost(int lx, int ly, int dw, int dh, int t)
{
    int xt = (dw * 64) / 100;
    int yh = (dh * 27) / 100;
    if (yh < 1) yh = 1;
    int yy = ly < 0 ? 0 : (ly > yh ? yh : ly);
    int half = t / 2 - (t * yy) / (4 * yh);
    if (half < 1) half = 1;
    int shift = (t * 3) / 4;
    int cx = xt - (shift * yy * yy) / (yh * yh);
    int dx = iabs(lx - cx) - half;
    int dy = ly < 0 ? -ly : (ly > yh ? ly - yh : 0);
    return dx > dy ? dx : dy;
}

/* b334: signed distance (pixels, negative inside) to a 7-segment glyph. One call per glyph
 * replaces the old hit/edge/glow probes (up to 28 glyph_hit_7seg calls per pixel). Keeps the
 * b344 geometry (gap = t; H/24 height) and the local b346 apostrophe shape. */
static int glyph_sd_7seg(int lx, int ly, int dw, int dh, char ch)
{
    u8 m = seg7_mask(ch);
    if (!m) return 1 << 20;
    int t = (dh * 109 + 1000) / 2000;
    if (t < 1) t = 1;
    int gap = t;      /* b344: gap = one stroke width -> ~8 px at 16 MP (b343 had t/3 ~= 2 px, b331 t+2 ~= 10 px) */
    if (gap < 1) gap = 1;
    int xl = t, xr = dw - 1 - t;
    int yt = t, ym = dh / 2, yb = dh - 1 - t;
    int best = 1 << 20;
    if (m & 0x80u) return glyph_sd_apost(lx, ly, dw, dh, t);
    if (m & 0x01u) { int d = seg_dist_h(lx, ly, xl + gap, xr - gap, yt, t); if (d < best) best = d; }
    if (m & 0x02u) { int d = seg_dist_v(lx, ly, xr, yt + gap, ym - gap, t); if (d < best) best = d; }
    if (m & 0x04u) { int d = seg_dist_v(lx, ly, xr, ym + gap, yb - gap, t); if (d < best) best = d; }
    if (m & 0x08u) { int d = seg_dist_h(lx, ly, xl + gap, xr - gap, yb, t); if (d < best) best = d; }
    if (m & 0x10u) { int d = seg_dist_v(lx, ly, xl, ym + gap, yb - gap, t); if (d < best) best = d; }
    if (m & 0x20u) { int d = seg_dist_v(lx, ly, xl, yt + gap, ym - gap, t); if (d < best) best = d; }
    if (m & 0x40u) { int d = seg_dist_h(lx, ly, xl + gap, xr - gap, ym, t); if (d < best) best = d; }
    return best;
}

/* b334: distance to the nearest lit 5x7 dot. Neighbouring cells are searched too, so the
 * halo no longer stops at the cell border (was a square cut-out around every dot). */
static int dot_sd(const u8 *rows, int lx, int ly, int step_x, int step_y, int ox, int oy, int r_dot)
{
    int rx = (lx - ox + (step_x >> 1)) / step_x;
    int ry = (ly - oy + (step_y >> 1)) / step_y;
    int best = 1 << 20;
    for (int rr = ry - 1; rr <= ry + 1; rr++) {
        if (rr < 0 || rr >= 7) continue;
        u8 bits = rows[rr];
        if (!bits) continue;
        for (int cc = rx - 1; cc <= rx + 1; cc++) {
            if (cc < 0 || cc >= 5 || !(bits & (1u << (4 - cc)))) continue;
            int ax = iabs(lx - (ox + cc * step_x));
            int ay = iabs(ly - (oy + rr * step_y));
            int e = (ax > ay ? ax : ay) - r_dot;
            if (e < best) best = e;
        }
    }
    return best;
}

static inline u32 stamp_hash(u32 x, u32 y)
{
    u32 n = x * 0x9e3779b1u + y * 0x85ebca6bu;
    n ^= n >> 16;
    return n;
}

/* b334: write one 4:2:2 / 4:2:0 chroma pair with the strongest alpha that landed on it,
 * so an odd pixel on the bright core can no longer be skipped in favour of its even neighbour. */
static void stamp_chroma_put(i8 *row, int p2, int ca, int cb, int crv, u32 w)
{
    if (p2 < 0 || p2 + 1 >= (int)w) return;
    int inv = 256 - ca;
    int ncb = (inv * (int)row[p2]     + ca * cb) >> 8;
    int ncr = (inv * (int)row[p2 + 1] + ca * crv) >> 8;
    row[p2]     = (i8)(ncb < -128 ? -128 : ncb > 127 ? 127 : ncb);
    row[p2 + 1] = (i8)(ncr < -128 ? -128 : ncr > 127 ? 127 : ncr);
}

void g9g_stamp_band(u8 *dst_y, u8 *dst_c, u32 w, u32 h, u32 stride, int fmt,
                    u32 W, u32 H, u32 row0, int style, int yr, int mon, int day)
{
    if (style != G9G_STAMP_7SEG && style != G9G_STAMP_DOT) return;
    if (!W || !H || row0 >= H) return;

    int dh = (int)(H / 24u);  /* b342: back to the 19:21 size (b332 had enlarged it to H/20) */
    if (dh < 16) dh = 16;
    int y_bot = (int)((H * 955u) / 1000u);
    int y_top = y_bot - dh;
    if (y_top < 0) y_top = 0;
    int glow_r = dh / 24 + 1;  /* b331: visible orange-red halation, still only a few pixels */
    if (glow_r < 2) glow_r = 2;

    int b_y0 = (int)row0;
    int b_y1 = (int)(row0 + h);
    if (b_y1 <= y_top - glow_r || b_y0 >= y_bot + glow_r) return;

    if (yr < 0) yr = 0;
    /* b345: date is now 'YY MM DD -- two-digit year behind an apostrophe, the way a film date-back
     * is usually set. Nine cells instead of ten, so the width walk below must follow n_ch. */
    char txt[11];
    txt[0] = '\'';
    txt[1] = (char)('0' + ((yr / 10) % 10));
    txt[2] = (char)('0' + (yr % 10));
    txt[3] = ' ';
    txt[4] = (mon >= 10) ? (char)('0' + (mon / 10)) : ' ';
    txt[5] = (char)('0' + (mon % 10));
    txt[6] = ' ';
    txt[7] = (day >= 10) ? (char)('0' + (day / 10)) : ' ';
    txt[8] = (char)('0' + (day % 10));
    txt[9] = ' ';
    txt[10] = 0;
    int n_ch = 9;

    /* Exact character cell width & spacing so 7-seg and dot-matrix occupy identical footprint */
    int dw = (dh * 570 + 500) / 1000;
    int pitch = (dw * 61 + 32) / 64 + (dh * 14) / 100; /* char advance = chamfered digit + inter-digit gap */
    if (pitch <= dw) pitch = dw + 4;
    int skew = (dh * 5 + 50) / 100;                    /* 5% italic slant */
    int apost_adv = (pitch * 55) / 100;
    int space_adv = (pitch * 45) / 100;

    int total_w = 0;
    int x_off[10], c_w[10];
    for (int i = 0; i < n_ch; i++) {
        x_off[i] = total_w;
        if (txt[i] == '\'') { c_w[i] = dw; total_w += apost_adv; }
        else if (txt[i] == ' ') { c_w[i] = dw; total_w += space_adv; }
        else { c_w[i] = dw; total_w += (i == n_ch - 1) ? dw : pitch; }
    }
    total_w += skew;

    int x_left = (int)((W * 965u) / 1000u) - total_w;  /* b401: right edge = 96.5% W */
    if (x_left < 0) x_left = 0;
    int x_start = x_left - glow_r;
    if (x_start < 0) x_start = 0;
    int x_end = x_left + total_w + glow_r;
    if (x_end > (int)w) x_end = (int)w;

    int ys = b_y0 > y_top - glow_r ? b_y0 : y_top - glow_r;
    int ye = b_y1 < y_bot + glow_r ? b_y1 : y_bot + glow_r;
    int hc = (fmt == 0) ? (int)h : (int)((h + 1u) >> 1);

    /* 5x7 square dots: 72% of the pitch, leaving a clear gap between dots. */
    u8 d_bm[10][7];
    int step_x = (dw * 100) / 480;
    int step_y = (dh * 100) / 680;
    int r_dot = ((step_x < step_y ? step_x : step_y) * 72) / 200;
    if (r_dot < 1) r_dot = 1;
    int ox_dot = (dw - 4 * step_x) / 2;
    int oy_dot = (dh - 6 * step_y) / 2;
    if (style == G9G_STAMP_DOT) {
        for (int i = 0; i < 10; i++) dot5x7_rows(txt[i], d_bm[i]);
    }

    for (int gy = ys; gy < ye; gy++) {
        int y_loc = gy - y_top;
        int ly = gy - b_y0;
        int sh = ((dh - 1 - y_loc) * skew) / dh;
        u8 *yr = dst_y + (u32)ly * stride;
        i8 *crow = 0;
        if (dst_c) {
            int cy0 = (fmt == 0) ? ly : (ly >> 1);
            if (cy0 >= 0 && cy0 < hc && (fmt == 0 || (gy & 1) == 0))
                crow = (i8 *)(dst_c + (u32)cy0 * stride);
        }
        int pend_p2 = -1, pend_ca = 0, pend_cb = 0, pend_cr = 0;

        for (int gx = x_start; gx < x_end; gx++) {
            int gx_unskew = gx - x_left - sh;
            if (gx_unskew < -glow_r) continue;

            int hit = 0, soft_edge = 0, glow = 0, side = 0;
            for (int ci = 0; ci < n_ch; ci++) {
                if (txt[ci] == ' ') continue;
                int lx = gx_unskew - x_off[ci];
                if (lx < -glow_r) break;
                if (lx >= c_w[ci] + glow_r) continue;

                int d = (style == G9G_STAMP_7SEG)
                      ? glyph_sd_7seg(lx, y_loc, dw, dh, txt[ci])
                      : dot_sd(d_bm[ci], lx, y_loc, step_x, step_y, ox_dot, oy_dot, r_dot);
                if (d <= 0) {
                    hit = 1;
                    soft_edge = dh >= 32 && d > -(dh >= 64 ? 2 : 1);
                    side = lx * 2 >= dw ? 1 : -1;
                    break;
                }
                if (d <= glow_r) {
                    int gl = d <= 1 ? 3 : d <= ((glow_r + 1) >> 1) ? 2 : 1;
                    if (gl > glow) { glow = gl; side = lx * 2 >= dw ? 1 : -1; }
                }
            }
            if (!hit && !glow) continue;

            int alpha, ty, tcb, tcr;
            if (hit && !soft_edge) {
                alpha = STAMP_CORE_ALPHA; ty = STAMP_CORE_Y;
                tcb = STAMP_CORE_CB; tcr = STAMP_CORE_CR;
            } else if (hit) {
                alpha = STAMP_EDGE_ALPHA; ty = STAMP_EDGE_Y;
                tcb = STAMP_EDGE_CB; tcr = STAMP_EDGE_CR;
            } else if (glow == 3) {
                alpha = STAMP_GLOW_NEAR; ty = 185; tcb = -90; tcr = 96;
            } else if (glow == 2) {
                alpha = STAMP_GLOW_MID; ty = 140; tcb = -70; tcr = 90;
            } else {
                alpha = STAMP_GLOW_FAR; ty = 100; tcb = -48; tcr = 80;
            }

            /* b333: no bright-area swallow. The core and soft edge keep full strength
               on any background, so the date stays legible over sky and white walls.
               The halo is pure added light: on a background already brighter than the
               halo it is skipped instead of drawing a dark ring around the digits. */
            int bg = yr[gx];
            if (!hit && ty <= bg) continue;
            u32 nh = stamp_hash((u32)gx, (u32)gy);
            alpha += (int)(nh & 15u) - 7;      /* fine emulsion-like exposure variation */
            if (alpha < 0) alpha = 0;
            if (alpha > 255) alpha = 255;
            ty += (int)((nh >> 4) & 15u) - 7;
            if (ty > 255) ty = 255;
            if (!hit) { tcb -= side * 4; tcr += side * 5; } /* mild warm chromatic dispersion */
            int inv_a = 256 - alpha;
            yr[gx] = (u8)((inv_a * bg + alpha * ty) >> 8);

            if (crow) {
                int ca = hit ? alpha : alpha + (alpha >> 2); /* chroma bleeds a little farther */
                if (ca > 255) ca = 255;
                int p2 = (gx & ~1);
                if (p2 != pend_p2) {
                    if (pend_p2 >= 0) stamp_chroma_put(crow, pend_p2, pend_ca, pend_cb, pend_cr, w);
                    pend_p2 = p2; pend_ca = ca; pend_cb = tcb; pend_cr = tcr;
                } else if (ca > pend_ca) {
                    pend_ca = ca; pend_cb = tcb; pend_cr = tcr;
                }
            }
        }
        if (crow && pend_p2 >= 0) stamp_chroma_put(crow, pend_p2, pend_ca, pend_cb, pend_cr, w);
    }
}

#ifndef G9G_HOST
#include "grain.h"
typedef int  (*fw_blend_t)(u32 *rq);
typedef void (*fw_flush_t)(void *a, u32 len);
typedef int  (*fw_chgpri_t)(int tid, int pri);
typedef int  (*fw_gettid_t)(int *tid);
typedef u32  (*fw_ticks_t)(void);
#define FW_BLEND   ((fw_blend_t)0x000e31d3)
#define FW_FLUSH   ((fw_flush_t)0x00020bb3)
#define FW_CHGPRI  ((fw_chgpri_t)0x0002ce19)
#define FW_GETTID  ((fw_gettid_t)0x0002e6f1)
#define FW_TICKS   ((fw_ticks_t)0x000325e9)
#define SITE       0x000e3b52u
#define IDLE_MS    1500u
static const u8 ORIG[4] = { 0xff, 0xf7, 0x3e, 0xfb };

volatile u32 nova_g9_cfg;
volatile u32 nova_g9_stats[9];
volatile u32 nova_g9_step = 1u;
extern volatile u32 grain_req;
static u32 s_rows, s_W, s_H, s_src, s_mode, s_cls, s_started, s_tend, s_hold, s_seed, s_band;
static int s_is_bw, s_yr, s_mon, s_day;

static u8 *cpu_ptr(u32 a)
{
    if (a - 0x20000000u < 0x10000000u) return (u8 *)a;
    if (a < 0x50000000u) return (u8 *)(a & 0x0fffffffu);
    return (u8 *)((a & 0x0fffffffu) - 0x40000000u);
}

static void cpy(u8 *d, const u8 *s, u32 n)
{
    if ((((u32)d | (u32)s | n) & 3u) == 0) {
        u32 *dw = (u32 *)d; const u32 *sw = (const u32 *)s; n >>= 2;
        while (n--) *dw++ = *sw++;
    } else {
        while (n--) *d++ = *s++;
    }
}

static int probe_bw_chroma(const u8 *ac, u32 w, u32 hc, u32 st)
{
    if (g9g_cfg_bw_hint) return 1;
    const i8 *p0 = (const i8 *)ac;
    i8 b0 = p0[0], r0 = p0[1];
    u32 ny = hc < 8u ? hc : 8u;
    u32 np = (w >> 1) < 8u ? (w >> 1) : 8u;
    for (u32 iy = 0; iy < ny; iy++) {
        u32 y = (iy * hc) / ny;
        const i8 *row = (const i8 *)(ac + y * st);
        for (u32 ix = 0; ix < np; ix++) {
            u32 p = (ix * (w >> 1)) / np;
            int db = (int)row[2u * p] - (int)b0;
            int dr = (int)row[2u * p + 1u] - (int)r0;
            if (db < -2 || db > 2 || dr < -2 || dr > 2) return 0;
        }
    }
    return 1;
}

int nova_g9_blend(u32 *rq)
{
    int r = FW_BLEND(rq);
    u32 cfg = nova_g9_cfg, w, h, st, hc, W, H, src, now, t0, row0;
    const u32 *full;
    int lvl, sp, hl, soft, glow;
    nova_g9_stats[0]++;
    if (!(cfg & G9G_CFG_ON) || rq[19] != 0) return r;
    lvl = (int)(cfg & 3u);
    sp = (int)((cfg >> G9G_CFG_STAMP_SHIFT) & 3u);
    hl = (int)((cfg >> G9G_CFG_HAL_SHIFT) & 3u);
    glow = (int)((cfg >> G9G_CFG_GLOW_SHIFT) & 3u);
    soft = glow > 0;
    w = rq[1]; h = rq[2]; st = rq[10];
    if ((lvl < G9G_LOW && sp == G9G_STAMP_OFF && hl == G9G_HAL_OFF && !soft) || !w || !h || w > G9G_MAXW || st < w || (rq[0] != 0 && rq[0] != 1)) {
        nova_g9_stats[4]++;
        return r;
    }
    hc = rq[0] == 0 ? h : (h + 1u) >> 1;
    full = rq - (0x13c / 4); W = full[1]; H = full[2]; src = full[5];
    /* b368: full[5] is NOT the decoded image on this firmware (debug thumbnails show foreign
     * binary data); halation never reads it. */
    if (W != w || H < h || H > 0x4000u) H = h;
    t0 = now = FW_TICKS();
    if (!s_rows || W != s_W || H != s_H || src != s_src) {
        u32 q = grain_req, n = q >> 1;
        s_rows = 0; s_W = W; s_H = H; s_src = src; s_band = 0; nova_g9_stats[6]++;
        s_hal_hist_n = 0;                                    /* b368: new shot, drop the top-band grid history */
        if (now - s_tend >= IDLE_MS) { s_started = n - 1; s_hold = 0; }
        s_started++;
        if ((int)(n - s_started) > 0) s_hold = 1;
        /* Soft glow: replace the camera Rough result with NOVA's highlight-only diffusion.
         * When the camera applied a native effect (q bit 0 = 0) keep that pixels and add the
         * glow on top in the s_mode=0 path instead of replacing it. */
        if (soft) s_mode = (q & 1u) ? 1 : 0;
        else if (!(q & 1u)) s_mode = 0, nova_g9_stats[3]++;
        else if (s_hold && (lvl > 0 || hl > 0)) s_mode = 0, nova_g9_stats[2]++;
        else s_mode = 1;
        s_epoch = nova_g9_progress_epoch;
        g9g_publish_progress((soft || (s_mode ? (lvl > 0 || hl > 0 || sp != 0)
                                              : (hl > 0 || sp != 0))) ? 1 : 0);
        s_cls = W * H >= 12000000u ? 3 : W * H >= 6000000u ? 2 : 1;
        s_seed = fmix(now ^ (n * 0x9e3779b9u) ^ 0x6a09e667u);
        s_is_bw = probe_bw_chroma(cpu_ptr(rq[6]), w, hc, st);
        if (sp) {
            st_rtc_t t;
            st_rtc_get(&t);
            s_yr  = (int)t.year;
            s_mon = (t.mon >= 1 && t.mon <= 12) ? (int)t.mon : 1;
            s_day = (t.day >= 1 && t.day <= 31) ? (int)t.day : 1;
        }
    }
    row0 = s_rows;
    s_rows += h; if (s_rows >= H) s_rows = 0;
    int fmt = (int)rq[0];
    int p_lo = (int)((row0 * 100u) / H); if (p_lo < 1) p_lo = 1;
    int p_hi = (int)(((row0 + h) * 100u) / H); if (p_hi > 99) p_hi = 99;

    u8 *A = cpu_ptr(rq[5]), *Ac = cpu_ptr(rq[6]), *D = cpu_ptr(rq[12]), *Dc = cpu_ptr(rq[13]);
    if (s_mode) {
        /* b526 diagnostics established the real worker id is 58, old priority 44, and all three
         * get_pri/chg_pri calls succeed.  b527 restores the original rendering-speed priority boost:
         * the capture hook runs with NOVA suspended regardless of worker priority, so progress is
         * presented from inside the worker by ovl_progress_pump() instead of relying on NOVA's task. */
        int tid = 0;
        FW_GETTID(&tid);
        if (tid == 58) FW_CHGPRI(tid, 154);
        /* b519: weights are relative measured cost per worker call, not arbitrary shares.
         * USB timing (b518 scalar): glow-only ~386ms; low/fine grain+chroma ~1206ms,
         * chroma:luma ~0.42:0.58; date adds ~65ms when combined.  Coarse luma is heavier.
         * This changes only how the reported percentage advances, never rendering work. */
        int wh = (soft || hl > 0) ? 400 : 0;
        int wc = (lvl > 0 && g9g_cfg_chroma && !s_is_bw) ? 500 : 0;
        int wg = (lvl > 0) ? (g9g_cfg_size == G9G_SZ_COARSE ? 1200 : 700) : 0;
        int ws = sp ? 65 : 0;
        int wt = wh + wc + wg + ws;
        int h0 = p_lo, h1 = p_lo, c0 = p_lo, c1 = p_lo, g0 = p_lo, g1 = p_lo, s0 = p_lo, s1 = p_lo;
        if (wt) {
            h1 = p_lo + (p_hi - p_lo) * wh / wt;
            c0 = h1; c1 = c0 + (p_hi - p_lo) * wc / wt;
            g0 = c1; g1 = g0 + (p_hi - p_lo) * wg / wt;
            s0 = g1; s1 = s0 + (p_hi - p_lo) * ws / wt;
        }
        if (soft) {
            /* Soft glow = highlight-only milky-white bloom (no red halation, no grain).
             * b517: the renderer fills D/Dc directly from A/Ac with the same byte copy while rendering;
             * no separate whole-plane copy pass. Film halation is not mixed into this engine. */
            g9g_p_range(h0, h1);
            softglow_fill(A, Ac, D, Dc, w, h, st, fmt, glow, s_is_bw, row0, H);
            if (lvl > 0) {
                u32 seed = s_seed ^ (++s_band * 0x51ed270bu); nova_g9_stats[8] = seed;
                if (g9g_cfg_chroma && !s_is_bw) {
                    g9g_p_range(c0, c1);
                    g9g_chroma_band(D, Dc, Dc, w, h, st, fmt, lvl, (int)s_cls, seed);
                }
                g9g_p_range(g0, g1);
                g9g_band_step(D, D, w, h, st, lvl, (int)s_cls, seed, nova_g9_step);
            }
        } else if (lvl > 0) {
            u32 seed = s_seed ^ (++s_band * 0x51ed270bu); nova_g9_stats[8] = seed;
            if (hl > 0) {
                /* b370: halation (exposure) first, then grain (development) on top.
                 * b373: keep A/Ac untouched (the camera passes them in as inputs); D/Dc
                 * already hold the haloed source, so chroma and luma grain run in place.
                 * Chroma uses the haloed luma before luma grain, matching the old
                 * D->A chroma pass exactly. */
                g9g_p_range(h0, h1);
                halation_fill(A, Ac, D, Dc, w, h, st, fmt, hl, s_is_bw, row0, H);
                if (g9g_cfg_chroma && !s_is_bw) {
                    g9g_p_range(c0, c1);
                    g9g_chroma_band(D, Dc, Dc, w, h, st, (int)rq[0], lvl, (int)s_cls, seed);
                }
                g9g_p_range(g0, g1);
                g9g_band_step(D, D, w, h, st, lvl, (int)s_cls, seed, nova_g9_step);
            } else {
                if (g9g_cfg_chroma && !s_is_bw) {
                    g9g_p_range(c0, c1);
                    g9g_chroma_band(A, Ac, Dc, w, h, st, (int)rq[0], lvl, (int)s_cls, seed);
                } else {
                    cpy(Dc, Ac, st * hc);
                }
                g9g_p_range(g0, g1);
                g9g_band_step(A, D, w, h, st, lvl, (int)s_cls, seed, nova_g9_step);
            }
        } else if (hl > 0) {
            g9g_p_range(h0, h1);
            halation_fill(A, Ac, D, Dc, w, h, st, fmt, hl, s_is_bw, row0, H);
        } else {
            cpy(D, A, st * h);
            cpy(Dc, Ac, st * hc);
        }
        if (sp) { g9g_p_range(s0, s1); g9g_stamp_band(D, Dc, w, h, st, (int)rq[0], W, H, row0, sp, s_yr, s_mon, s_day); }
        if (wt) g9g_publish_progress((row0 + h >= H) ? 100 : p_hi);
        FW_FLUSH(D, st * h); FW_FLUSH(Dc, st * hc);
        FW_FLUSH(A, st * h); FW_FLUSH(Ac, st * hc);
        if (tid == 58) FW_CHGPRI(tid, 44);
        nova_g9_stats[1]++;
        s_tend = FW_TICKS(); nova_g9_stats[5] = s_tend - t0; nova_g9_stats[7] = s_cls | (u32)lvl << 8;
    } else {
        int work = (soft || hl > 0 || sp != 0);
        if (work) g9g_p_range(p_lo, p_hi);
        if (soft) {
            g9g_softglow_band(A, Ac, D, Dc, w, h, st, fmt, glow, s_is_bw, row0, H);
            if (lvl > 0) {
                u32 seed = s_seed ^ (++s_band * 0x51ed270bu); nova_g9_stats[8] = seed;
                if (g9g_cfg_chroma && !s_is_bw) g9g_chroma_band(D, Dc, Dc, w, h, st, fmt, lvl, (int)s_cls, seed);
                g9g_band_step(D, D, w, h, st, lvl, (int)s_cls, seed, nova_g9_step);
            }
        }
        else if (hl > 0) g9g_halation_band(A, Ac, D, Dc, w, h, st, fmt, hl, s_is_bw, row0, H);
        if (sp) g9g_stamp_band(D, Dc, w, h, st, (int)rq[0], W, H, row0, sp, s_yr, s_mon, s_day);
        if (work) {
            FW_FLUSH(D, st * h); FW_FLUSH(Dc, st * hc);
            g9g_publish_progress((row0 + h >= H) ? 100 : p_hi);
        }
        s_tend = FW_TICKS();
    }
    return r;
}

static int bl_ok(u32 from, u32 to) { i32 off = (i32)((to & ~1u) - (from + 4)); return off >= -0x1000000 && off < 0x1000000; }
static void bl_enc(u32 from, u32 to, u8 *o)
{
    i32 off = (i32)((to & ~1u) - (from + 4));
    u32 s = ((u32)off >> 24) & 1, i1 = ((u32)off >> 23) & 1, i2 = ((u32)off >> 22) & 1;
    u32 j1 = (~(i1 ^ s)) & 1, j2 = (~(i2 ^ s)) & 1;
    u32 hi = 0xf000 | (s << 10) | (((u32)off >> 12) & 0x3ff), lo = 0xd000 | (j1 << 13) | (j2 << 11) | (((u32)off >> 1) & 0x7ff);
    o[0] = (u8)hi; o[1] = (u8)(hi >> 8); o[2] = (u8)lo; o[3] = (u8)(lo >> 8);
}
static int is4(u32 a, const u8 *b) { return p_peek8(a) == b[0] && p_peek8(a + 1) == b[1] && p_peek8(a + 2) == b[2] && p_peek8(a + 3) == b[3]; }

int g9g_hook_set3(int level, int stamp, int hal)
{
    u8 b[4];
    int glow = g9g_cfg_glow ? 1 : 0;
    int rg = glow > 0;
    nova_g9_reset_progress();                               /* a new configuration cancels any old bar */
    if (level < G9G_OFF) level = G9G_OFF;
    if (level > G9G_HIGH) level = G9G_HIGH;
    if (stamp < G9G_STAMP_OFF || stamp > G9G_STAMP_DOT) stamp = G9G_STAMP_OFF;
    if (hal < G9G_HAL_OFF || hal > G9G_HAL_ON) hal = G9G_HAL_OFF;
    if (level == G9G_OFF && stamp == G9G_STAMP_OFF && hal == G9G_HAL_OFF && !rg) { g9g_hook_off(); return 0; }
    if (!bl_ok(SITE, (u32)nova_g9_blend)) return -3;
    bl_enc(SITE, (u32)nova_g9_blend, b);
    if (!is4(SITE, ORIG) && !is4(SITE, b)) return -1;
    nova_g9_cfg = G9G_CFG_ON
                | (stamp ? G9G_CFG_STAMP : 0u)
                | (hal ? G9G_CFG_HAL : 0u)
                | (rg ? G9G_CFG_ROUGH : 0u)
                | ((u32)hal << G9G_CFG_HAL_SHIFT)
                | ((u32)stamp << G9G_CFG_STAMP_SHIFT)
                | ((u32)glow << G9G_CFG_GLOW_SHIFT)
                | (u32)level;
    if (!is4(SITE, b)) p_code_patch(SITE, b, 4);
    return 0;
}

int g9g_hook_set2(int level, int stamp) { return g9g_hook_set3(level, stamp, g9g_cfg_hal); }
int g9g_hook_set(int level) { return g9g_hook_set3(level, g9g_cfg_stamp, g9g_cfg_hal); }

void g9g_hook_off(void)
{
    u8 b[4];
    nova_g9_reset_progress();
    nova_g9_cfg = 0;
    bl_enc(SITE, (u32)nova_g9_blend, b);
    if (is4(SITE, b)) p_code_patch(SITE, ORIG, 4);
}
int g9g_hook_on(void) { u8 b[4]; bl_enc(SITE, (u32)nova_g9_blend, b); return is4(SITE, b); }
#endif
