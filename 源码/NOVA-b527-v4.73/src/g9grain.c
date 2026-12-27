/* g9grain.c -- Authentic film grain (tonal bell curve + organic clumping + subtle color dye clouds)
 *              plus b254-spec amber JPEG date stamp. */
#include "g9grain.h"
#include "g9grain_q.inc"
#ifdef __arm__
__asm__(
#include "g9grain_arm_asm.h"   /* v4.70: Thumb-2 luma row loop (bit-exact, kc=40/ka=5/kd=1) */
);
void g9g_apply_row_fast_arm(const u8 *U, const u8 *C, const u8 *D, const u8 *Y, u8 *O, u32 sw);
void g9g_noise_row_arm(u8 *n, u32 cnt, u32 seed, u32 nx0, u32 ny);
#endif
#ifndef G9G_HOST
#include "gx80_state.h"   /* st_rtc_t / st_rtc_get for the date stamp */
extern void ovl_progress_pump(void);   /* b527: draw/present the current progress from this worker (NOVA task cannot run during capture) */
#endif

static const u8 SIGMA[6][3] = {
    {  8, 12,  16 }, { 16, 36,  56 }, { 18, 38,  58 },
    { 20, 40,  60 }, { 28, 57,  84 }, { 40, 80, 120 }
};
int g9g_cfg_hdf    = 0;   /* GX9 HDF: 0 Off, 1 Low, 2 Standard, 3 High (mapped internally to 0/3/6/9) */
int g9g_cfg_size   = G9G_SZ_MED;
int g9g_cfg_chroma = 0;   /* v4.17: 0 Off, 1 On — Cyan/Magenta/Yellow dye-cloud grain.
                           * On keeps the former High strength (4x base); Off skips the colour pass. */
int g9g_cfg_amp_neg = 0;  /* v4.14: 0 Positive, 1 Negative.  v4.62: on-camera test showed the two effects were swapped;
                            * now Positive uses the highlight curve (KV_I) and Negative the shadow/midtone curve (KV_N). */
int g9g_cfg_stamp  = G9G_STAMP_OFF;
int g9g_cfg_stamp_col = 0;   /* v4.34: 0 = Amber (default), 1 = Orange-red, v4.54: 2 = White */
int g9g_cfg_stamp_fmt = 0;   /* v4.58: date format 0 = Short ('YY MM DD), 1 = Full year (YYYY年MM月DD日) */
int g9g_cfg_hal    = G9G_HAL_OFF;   /* 0 off, 1 on */
int g9g_cfg_hal_amt   = 1;
int g9g_cfg_hal_range = 1;
int g9g_cfg_hal_diff  = 1;
int g9g_cfg_hal_col   = 1;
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
    else if (p < 100) { p = ((p + 19) / 20) * 20; if (p > 80) p = 80; }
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
    /* v4.9: original GitHub NOVA 1.0.0 3x3 G9 kernel (KERN[cls]); the custom clump/Fine/Medium
     * kernels stay only in the unused legacy path below. cls comes from the image size class. */
    static const u8 KERN[6][3] = { { 40, 5, 1 }, { 40, 5, 1 }, { 40, 5, 1 },
                                  { 40, 5, 1 }, { 36, 6, 1 }, { 32, 6, 2 } };
    if (cls < 0 || cls > 5) cls = 3;
    k[0] = KERN[cls][0]; k[1] = KERN[cls][1]; k[2] = KERN[cls][2];
}

/* Shared work BSS: film grain line rings (13,238 B) or the 2D soft-halation grid (61,440 B).
 * b368/b453 camera approximation of the LUT + three-scale box blur, parameterised from the
 * 3-level menus:
 *   - 160-wide grid, 96 grid rows per chunk (16-row padding on each side, 64-row payload);
 *   - soft-threshold LUT on source Y (Highlights/Standard/Midtones threshold, HI as below);
 *   - three box-blur scales, each 3x horizontal + 3x vertical (radii/weights Tight/Standard/Wide);
 *   - per-effect gain (Low/Standard/High) and colour (Halation Deep red/Red-orange/Amber;
 *     Standard halation = R:G:B 1:0.34:0.18);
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
/* Halation: one 160-column, three-scale grid engine with three levels each for
 * amount (gain), range (threshold), diffusion (radii/weights) and colour. */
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

/* 12-bit noise field: 4096 quantile entries kept in the NOLOAD FAR tail. */
#ifdef __arm__
static u8  g_gauss[4096] __attribute__((section(".far"), aligned(8)));
#else
static u8  g_gauss[4096] __attribute__((aligned(8)));
#endif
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
#define NOISE_IDX(k, nx) ({ u32 v_ = ((nx) + (k)) * 0x85ebca6bu; v_ ^= v_ >> 13; v_ *= 0xc2b2ae35u; v_ >> 20; })  /* 12-bit 0..4095 */
u32 g9g_noise_index(u32 seed, u32 nx, u32 ny) { u32 k = rowkey(seed, ny); return NOISE_IDX(k, nx); }

void g9g_gauss_table(int sigma, u8 *t)
{
    for (int i = 0; i < 4096; i++) {
        int v = 128 + ((sigma * (int)G9G_Q[i]) >> 10);
        t[i] = (u8)(v < 0 ? 0 : v > 255 ? 255 : v);
    }
}

/* Exposure response for silver-halide / dye-cloud grain.
 * v4.15: two selectable curves shaped from the supplied chart (x = brightness 0..100%, y = relative
 * grain intensity 0..100; both curves fall to 0 at pure black and pure white):
 *   Note (v4.62): the raw table names were misleading and the two effects were found swapped on the camera.
 *   Positive ("正片", grain_neg=0) now selects KV_I -> grain in the highlights, weaker midtones;
 *   Negative ("负片", grain_neg=1) selects KV_N -> grain in the shadows/midtones, cleaner highlights.
 *   This matches the help text (which already described Positive=highlights, Negative=shadows).
 * LUT is sampled at every 5% brightness (21 knots); peak gain normalised to 128/128. */
static void amp_table_film(u8 *amp)
{
    static const u8 KX[21] = { 0, 13, 26, 38, 51, 64, 77, 89, 102, 115, 128,
                              140, 153, 166, 179, 191, 204, 217, 230, 242, 255 };
    static const u8 KV_N[21] = { 0, 22, 48, 72, 94, 110, 123, 128, 124, 115, 103,
                                 90, 77, 64, 53, 42, 33, 25, 14, 7, 0 };
    static const u8 KV_I[21] = { 0, 8, 15, 25, 38, 53, 69, 85, 98, 108, 116,
                                 121, 124, 127, 128, 125, 118, 102, 74, 34, 0 };
    const u8 *KV = g9g_cfg_amp_neg ? KV_N : KV_I;   /* v4.62: swapped: Positive(0)=highlights KV_I, Negative(1)=shadows/midtones KV_N */
    int s = 0;
    const int n = (int)(sizeof(KX) / sizeof(KX[0]));
    for (int i = 0; i < 256; i++) {
        while (s < n - 2 && i >= (int)KX[s + 1]) s++;
        int x0 = KX[s], x1 = KX[s + 1], v0 = KV[s], v1 = KV[s + 1];
        amp[i] = (u8)(v0 + ((v1 - v0) * (i - x0)) / (x1 - x0));
    }
}

static void ensure_tables(int level, int cls, int sz)
{
    int sig = g9g_sigma(level, cls);
    if (!sig) return;
    /* v4.9 hybrid: original GitHub strength (eff = sig, no 96/135/157 calibration, no density
     * modulation), current amplitude table amp_table_film(), current colour-dye pass. */
    int eff = sig;
    int key = (eff << 6) | (sz & 3) | (g9g_cfg_amp_neg << 4);
    if (key != g_sig_key) {
        g9g_gauss_table(eff, g_gauss);
#ifdef __arm__
        /* The Thumb-2 noise_row reads g_gauss only through top-level asm, which the compiler does not
         * see; escape the address so this fill and the table itself are never dead-store eliminated. */
        __asm__ volatile("" :: "r"(g_gauss) : "memory");
#endif
        amp_table_film(g_amp);
        g_sig_key = key;
    }
}

static void noise_row(u8 *restrict n, u32 cnt, u32 seed, u32 nx0, u32 ny)
{
    const u8 *restrict g = g_gauss;
    u32 k = rowkey(seed, ny) + nx0;
#pragma clang loop unroll_count(4)
    for (u32 i = 0; i < cnt; i++) n[i] = g[NOISE_IDX(k, i)];
}
#ifdef __arm__
#define noise_row(n, cnt, seed, nx0, ny) g9g_noise_row_arm((n), (cnt), (seed), (nx0), (ny))
#endif

/* 16px development-density grid: local emulsion density modulation of the noise only. */
#define DENS_SHIFT 4u
#define DENS_CELL  (1u << DENS_SHIFT)
#define DENS_MAX   (G9G_STRIP + 4u)   /* one strip at a time (density_row is called per strip) */
static u8 s_dens[DENS_MAX];

static void density_row(u32 cnt, u32 seed, u32 nx0, u32 ny)
{
    u32 dk = rowkey(seed ^ 0x51f3a2b7u, ny >> DENS_SHIFT);
    for (u32 i = 0; i < cnt;) {
        u32 gv = 90u + ((NOISE_IDX(dk, (nx0 + i) >> DENS_SHIFT) * 76u) >> 12);
        u32 run = DENS_CELL - ((nx0 + i) & (DENS_CELL - 1u));
        u32 left = cnt - i;
        if (run > left) run = left;
        while (run--) s_dens[i++] = (u8)gv;
    }
}

static void noise_row_d(u8 *restrict n, u32 cnt, u32 seed, u32 nx0, u32 ny)
{
    const u8 *restrict g = g_gauss;
    u32 k = rowkey(seed, ny) + nx0;
#pragma clang loop unroll_count(4)
    for (u32 i = 0; i < cnt; i++) {
        int v = 128 + (((int)g[NOISE_IDX(k, i)] - 128) * (int)s_dens[i] >> 7);
        n[i] = (u8)(v < 0 ? 0 : v > 255 ? 255 : v);
    }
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
#pragma clang loop unroll_count(4)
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
#pragma clang loop unroll_count(2)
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

/* v4.8 custom silver-clump engine, kept intact for reference only.  v4.9 no longer calls it. */
static int __attribute__((unused)) g9g_band_legacy(const u8 *src, u8 *dst, u32 w, u32 h, u32 stride, int level, int cls, u32 seed, u32 step)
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
            density_row(n, seed, x0, 0);
            noise_row_d(g_ring[0], n, seed, x0, 0);
            density_row(n, seed, x0, 1);
            noise_row_d(g_ring[1], n, seed, x0, 1);
            noise_row(c_ring[0], cn, cseed, cx0, 0);
            noise_row(c_ring[1], cn, cseed, cx0, 1);
            noise_row(c_ring[2], cn, cseed, cx0, 2);
            compute_clump_row(c_ring[0], c_ring[1], c_ring[2], c_row[0], cw);
            noise_row(c_ring[0], cn, cseed, cx0, 3);
            compute_clump_row(c_ring[1], c_ring[2], c_ring[0], c_row[1], cw);
            for (u32 y = 0; y < h; y++) {
                u8 *U = g_ring[y % 3u], *C = g_ring[(y + 1u) % 3u], *D = g_ring[(y + 2u) % 3u];
                density_row(n, seed, x0, y + 2u);
                noise_row_d(D, n, seed, x0, y + 2u);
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
        density_row(n, seed, x0, 0);
        noise_row_d(g_ring[0], n, seed, x0, 0);
        density_row(n, seed, x0, 1);
        noise_row_d(g_ring[1], n, seed, x0, 1);
        u32 ri = 0;
        while (ri < h) {
            u8 *U = g_ring[ri % 3], *C = g_ring[(ri + 1) % 3], *D = g_ring[(ri + 2) % 3];
            density_row(n, seed, x0, ri + 2);
            noise_row_d(D, n, seed, x0, ri + 2);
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

/* v4.9 hybrid luma pass: the original GitHub NOVA 1.0.0 G9 3x3 algorithm (uniform noise rows,
 * KERN[cls], one fast pass), but with the current custom amp_table_film() midtone bell.  No
 * density modulation, no clump/coarse half-res pass.  Colour dye clouds are added separately by
 * g9g_chroma_band() as before. */
static inline __attribute__((always_inline)) void apply_row_fast(const u8 *restrict U, const u8 *restrict C,
        const u8 *restrict D, const u8 *restrict Y, u8 *restrict O, u32 sw, int kc, int ka, int kd)
{
    const u8 *restrict amp = g_amp;
    int sm = U[0] + D[0], mm = C[0], s0 = U[1] + D[1], m0 = C[1];
#pragma clang loop unroll_count(2)
    for (u32 i = 0; i < sw; i++) {
        int sp = U[i + 2] + D[i + 2], mp = C[i + 2];
        int f = (kc * m0 + ka * (mm + mp + s0) + kd * (sm + sp) + 32) >> 6;
        int y = Y[i];
        int t = amp[y] * (f - 128);
        int q = (t + ((t >> 31) & 127)) >> 7;
        int v = y + q;
        O[i] = (u8)(v < 0 ? 0 : v > 255 ? 255 : v);
        sm = s0; s0 = sp; mm = m0; m0 = mp;
    }
}

int g9g_band_step(const u8 *src, u8 *dst, u32 w, u32 h, u32 stride, int level, int cls, u32 seed, u32 step)
{
    (void)step;
    int sig = g9g_sigma(level, cls), k[3];
    if (!sig || !w || !h || w > G9G_MAXW || stride < w) return -1;
    ensure_tables(level, cls, 0);
    g9g_kernel(cls, k);
    u32 prog_total = ((w + G9G_STRIP - 1u) / G9G_STRIP) * h;
    for (u32 x0 = 0; x0 < w; x0 += G9G_STRIP) {
        u32 sw = w - x0 < G9G_STRIP ? w - x0 : G9G_STRIP, n = sw + 2;
        noise_row(g_ring[0], n, seed, x0, 0);
        noise_row(g_ring[1], n, seed, x0, 1);
        for (u32 y = 0; y < h; y++) {
            u8 *U = g_ring[y % 3], *C = g_ring[(y + 1) % 3], *D = g_ring[(y + 2) % 3];
            noise_row(D, n, seed, x0, y + 2);
#ifdef __arm__
            /* v4.70: hand-written Thumb-2 for the 40/5/1 kernel (all still-size classes the camera uses). */
            if (k[0] == 40 && k[1] == 5 && k[2] == 1)
                g9g_apply_row_fast_arm(U, C, D, src + y * stride + x0, dst + y * stride + x0, sw);
            else
#endif
                apply_row_fast(U, C, D, src + y * stride + x0, dst + y * stride + x0, sw, k[0], k[1], k[2]);
            u32 pdone = (x0 / G9G_STRIP) * h + y + 1u;
            if ((pdone & 63u) == 0u || y + 1u == h) g9g_p_frac(pdone, prog_total);
        }
    }
    return 0;
}

/* Fused chroma copy + subtle soft dye-cloud grain (signed 8-bit Cb/Cr interleaved). */
static u16 s_chroma_ac[256];                 /* v4.10/v4.11: amp[y]*csig, one multiply per dye channel */

/* v4.70: prepare the per-row chroma gain table once (same arithmetic as the old inline block). */
static void chroma_prepare(int level, int cls)
{
    int sig = g9g_sigma(level, cls);
    int csig = sig / 7;
    if (csig < 2) csig = 2;
    if (csig > 9) csig = 9;
    csig = csig * 4;                           /* v4.17: On = former High strength (4x base) */
    if (csig < 1) csig = 1;
    if (csig > 32) csig = 32;
    ensure_tables(level, cls, g9g_cfg_size);
    const u8 *restrict amp = g_amp;
    for (u32 i = 0; i < 256u; i++) s_chroma_ac[i] = (u16)((u32)amp[i] * (u32)csig);
}

/* v4.70: one row (or one strip of a row) of dye-cloud chroma grain.  kc/km/ky are the row keys
 * already offset by the starting pair (x0 >> 1); plain row keys reproduce the old full-row loop.
 * sc and dc may alias (halation path), so they are deliberately not restrict-qualified. */
static void chroma_row(const u8 *yr, const i8 *sc, i8 *dc, u32 pairs, u32 kc, u32 km, u32 ky)
{
    int c0 = (int)(NOISE_IDX(kc, 0) & 255u) - 128;
    int c1 = (int)(NOISE_IDX(kc, 1) & 255u) - 128;
    int m0 = (int)(NOISE_IDX(km, 0) & 255u) - 128;
    int m1 = (int)(NOISE_IDX(km, 1) & 255u) - 128;
    int y0 = (int)(NOISE_IDX(ky, 0) & 255u) - 128;
    int y1 = (int)(NOISE_IDX(ky, 1) & 255u) - 128;
#pragma clang loop unroll_count(8)
    for (u32 p = 0; p < pairs; p++) {
        int c2 = (int)(NOISE_IDX(kc, p + 2u) & 255u) - 128;
        int m2 = (int)(NOISE_IDX(km, p + 2u) & 255u) - 128;
        int y2 = (int)(NOISE_IDX(ky, p + 2u) & 255u) - 128;
        int scv = (c0 + 2 * c1 + c2) >> 2;
        int smv = (m0 + 2 * m1 + m2) >> 2;
        int syv = (y0 + 2 * y1 + y2) >> 2;
        c0 = c1; c1 = c2;
        m0 = m1; m1 = m2;
        y0 = y1; y1 = y2;

        /* Positive dye density absorbs its primary: C->-R, M->-G, Y->-B. */
        int ac = s_chroma_ac[yr[p << 1]];
        int dr0 = -((ac * scv) >> 14);
        int dg0 = -((ac * smv) >> 14);
        int db0 = -((ac * syv) >> 14);
        /* BT.601 RGB -> Cb/Cr (same integer matrix as the firmware's YCbCr convention).
         * v4.70: the intermediate luma removal is an exact no-op for both chroma deltas:
         * its weights sum to zero in each row of the BT.601 matrix
         * (Cb: -43-85+128=0, Cr: 128-107-21=0), so the integer term dyv cancels before the
         * final >>8.  Removing the dyv/rr/gg/bb steps is bit-identical (verified against the
         * v4.69 golden output) and removes one multiply-accumulate pass per pair. */
        int dcb = (-43 * dr0 - 85 * dg0 + 128 * db0 + 128) >> 8;
        int dcr = (128 * dr0 - 107 * dg0 - 21 * db0 + 128) >> 8;
        int vb = (int)sc[2u * p] + dcb;
        int vr = (int)sc[2u * p + 1u] + dcr;
        dc[2u * p]      = (i8)(vb < -128 ? -128 : vb > 127 ? 127 : vb);
        dc[2u * p + 1u] = (i8)(vr < -128 ? -128 : vr > 127 ? 127 : vr);
    }}

/* v4.11: Cyan / Magenta / Yellow three-colour dye-cloud grain.
 * Three independent low-passed dye-density fields (C absorbs red, M green, Y blue) are turned into
 * zero-luma RGB deltas and then into Cb/Cr deltas with the BT.601 matrix, so brightness/Y is kept
 * unchanged.  v4.17: two user levels only: 0 Off, 1 On (former High strength, 4x base). */
void g9g_chroma_band(const u8 *src_y, const u8 *src_c, u8 *dst_c, u32 w, u32 h, u32 stride, int fmt, int level, int cls, u32 seed)
{
    u32 hc = (fmt == 0) ? h : ((h + 1u) >> 1);
    u32 pairs = w >> 1;
    if (g9g_cfg_chroma <= 0) return;
    chroma_prepare(level, cls);
    for (u32 cy = 0; cy < hc; cy++) {
        u32 ly = (fmt == 0) ? cy : (cy << 1);
        if (ly >= h) ly = h - 1u;
        const u8 *yr = src_y + ly * stride;
        const i8 *sc = (const i8 *)(src_c + cy * stride);
        i8 *dc = (i8 *)(dst_c + cy * stride);
        u32 kc = rowkey(seed ^ 0x3c6ef372u, cy);        /* Cyan dye density */
        u32 km = rowkey(seed ^ 0xbb67ae85u, cy);        /* Magenta dye density */
        u32 ky = rowkey(seed ^ 0xa54ff53au, cy);        /* Yellow dye density */
        chroma_row(yr, sc, dc, pairs, kc, km, ky);
        if (((cy & 15u) == 0u) || (cy + 1u == hc)) g9g_p_frac(cy + 1u, hc);
    }
}

/* v4.70: fused chroma + luma pass.  v4.69 ran g9g_chroma_band over every row and then
 * g9g_band_step over every row again.  This function processes both effects for the same strip row
 * in one traversal, so the Y row is consumed once from the full plane, chroma and luma outputs
 * (D and Dc) are produced in the same pass, and the second pass's loop/progress overhead is gone.
 * The arithmetic is exactly the two original functions (same seed, same strips, same 3-tap/3x3
 * rules, same rounding); it is not an approximation.  The caller may pass in-place buffers
 * (src_y == dst_y, src_c == dst_c, the halation path); chroma for a row is computed before luma
 * overwrites that row's Y, matching the original chroma-then-luma order. */
int g9g_band_fused(const u8 *src_y, const u8 *src_c, u8 *dst_y, u8 *dst_c,
                   u32 w, u32 h, u32 stride, int fmt, int level, int cls, u32 seed)
{
    int sig = g9g_sigma(level, cls), k[3];
    if (!sig || !w || !h || w > G9G_MAXW || stride < w) return -1;
    if (fmt != 0 && fmt != 1) return -1;
    if (g9g_cfg_chroma <= 0) return -1;
    chroma_prepare(level, cls);
    ensure_tables(level, cls, 0);
    g9g_kernel(cls, k);
    int k40 = (k[0] == 40 && k[1] == 5 && k[2] == 1);
    u32 hc = (fmt == 0) ? h : ((h + 1u) >> 1);
    u32 strips = (w + G9G_STRIP - 1u) / G9G_STRIP;
    u32 total = strips * h, pdone = 0;
    for (u32 x0 = 0; x0 < w; x0 += G9G_STRIP) {
        u32 sw = w - x0 < G9G_STRIP ? w - x0 : G9G_STRIP, n = sw + 2, pairs_s = sw >> 1;
        u32 p0 = x0 >> 1;
        noise_row(g_ring[0], n, seed, x0, 0);
        noise_row(g_ring[1], n, seed, x0, 1);
        for (u32 y = 0; y < h; y++) {
            u32 cy = 0; int do_chroma = 0;
            if (fmt == 0) { cy = y; do_chroma = (pairs_s > 0); }
            else if ((y & 1u) == 0u) { cy = y >> 1; do_chroma = (cy < hc) && (pairs_s > 0); }
            if (do_chroma) {
                u32 ly = (fmt == 0) ? cy : (cy << 1);
                if (ly >= h) ly = h - 1u;
                const u8 *yr = src_y + ly * stride + x0;
                const i8 *sc = (const i8 *)(src_c + cy * stride) + x0;   /* CbCr: 2 bytes per pair = x0 bytes per strip start */
                i8 *dc = (i8 *)(dst_c + cy * stride) + x0;
                u32 kc = rowkey(seed ^ 0x3c6ef372u, cy) + p0;
                u32 km = rowkey(seed ^ 0xbb67ae85u, cy) + p0;
                u32 ky = rowkey(seed ^ 0xa54ff53au, cy) + p0;
                chroma_row(yr, sc, dc, pairs_s, kc, km, ky);
            }
            u8 *U = g_ring[y % 3u], *C = g_ring[(y + 1u) % 3u], *D = g_ring[(y + 2u) % 3u];
            noise_row(D, n, seed, x0, y + 2u);
            const u8 *yp = src_y + y * stride + x0;
            u8 *op = dst_y + y * stride + x0;
#ifdef __arm__
            if (k40) g9g_apply_row_fast_arm(U, C, D, yp, op, sw);
            else
#endif
                apply_row_fast(U, C, D, yp, op, sw, k[0], k[1], k[2]);
            pdone++;
            if ((pdone & 63u) == 0u || y + 1u == h) g9g_p_frac(pdone, total);
        }
    }
    return 0;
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
/* Per-mode multiply tables (values identical to the original integer expressions). */
static u8 s_hal_yadd_t[256];
static i8 s_hal_cbt[256];
static u8 s_hal_crt[256];
static u8 s_hal_gadd[256];
static u8 s_hal_badd[256];
static u8  s_hal_hist[HAL_KEEP][HAL_GW];
static u32 s_hal_hist_gy0, s_hal_hist_n;
static u8  s_hal_mirror_col[HAL_GW];
static u8  s_hal_fut[HAL_FUT][HAL_GW];

static inline int g9g_lvl3(int v) { return v < 0 ? 0 : (v > 2 ? 2 : v); }
static inline int g9g_hal_i3(int v) { return g9g_lvl3(v); }

static void hal_lut_init(void)
{
    int rng = g9g_hal_i3(g9g_cfg_hal_range);
    int want = 1 + rng;
    if (s_hal_lut_ready == want) return;
    int thr = g_hal_thr[rng];
    int hi  = HAL_HI;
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
static inline void hal_add_pair_fmt0(u8 *dy, i8 *dc, int p0, int p1)
{
    if (!p0 && !p1) return;
    int y0 = dy[0], y1 = dy[1], cb = dc[0], cr = dc[1];
    int r0 = hal_clamp_255(y0 + ((1436 * cr + 512) >> 10));
    int g0 = hal_clamp_255(y0 - ((352 * cb + 731 * cr + 512) >> 10));
    int b0 = hal_clamp_255(y0 + ((1815 * cb + 512) >> 10));
    int r1 = hal_clamp_255(y1 + ((1436 * cr + 512) >> 10));
    int g1 = hal_clamp_255(y1 - ((352 * cb + 731 * cr + 512) >> 10));
    int b1 = hal_clamp_255(y1 + ((1815 * cb + 512) >> 10));
    int nr0 = hal_clamp_255(r0 + p0);          /* w[0] is always 256: ((p*256+128)>>8) == p */
    int ng0 = hal_clamp_255(g0 + s_hal_gadd[p0]);
    int nb0 = hal_clamp_255(b0 + s_hal_badd[p0]);
    int nr1 = hal_clamp_255(r1 + p1);
    int ng1 = hal_clamp_255(g1 + s_hal_gadd[p1]);
    int nb1 = hal_clamp_255(b1 + s_hal_badd[p1]);
    int ncb0, ncr0, ncb1, ncr1;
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
                      u32 band_row0, u32 y0, u32 y1, u32 H, u32 GH,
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
        int di = g9g_hal_i3(g9g_cfg_hal_diff);
        const int *r = g_hal_r[di];
        const int *wt = g_hal_w[di];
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
                int p0 = (int)row_p[x0i] + ((((int)row_p[x1i] - (int)row_p[x0i]) * f0i + 128) >> 8);
                q += sq; rem += sr; if (rem >= w) { q++; rem -= w; }
                up = (int)q - 128;
                int u1 = up < 0 ? 0 : (up > max_ui ? max_ui : up);
                x0i = u1 >> 8; f0i = u1 & 255;
                x1i = (x0i + 1 < (int)HAL_GW) ? (x0i + 1) : x0i;
                int p1 = (int)row_p[x0i] + ((((int)row_p[x1i] - (int)row_p[x0i]) * f0i + 128) >> 8);
                q += sq; rem += sr; if (rem >= w) { q++; rem -= w; }

                if (fmt == 0 && !is_bw && dc) {
                    if (p0 | p1) hal_add_pair_fmt0(dy + x, dc + x, p0, p1);
                } else {
                    int yadd0 = is_bw ? p0 : (int)s_hal_yadd_t[p0];
                    int yadd1 = is_bw ? p1 : (int)s_hal_yadd_t[p1];
                    int nv0 = (int)dy[x] + yadd0;
                    int nv1 = (int)dy[x + 1u] + yadd1;
                    dy[x] = (u8)(nv0 > 255 ? 255 : nv0);
                    dy[x + 1u] = (u8)(nv1 > 255 ? 255 : nv1);

                    if (dc && !is_bw) {
                        int pb = (p0 + p1 + 1) >> 1;
                        int ncb = (int)dc[x] + (int)s_hal_cbt[pb];
                        int ncr = (int)dc[x + 1u] + (int)s_hal_crt[pb];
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
                int p0 = (int)row_p[x0i] + ((((int)row_p[x1i] - (int)row_p[x0i]) * f0i + 128) >> 8);
                int yadd0 = is_bw ? p0 : (int)s_hal_yadd_t[p0];
                int nv0 = (int)dy[x] + yadd0;
                dy[x] = (u8)(nv0 > 255 ? 255 : nv0);
                if (dc && !is_bw) {
                    int ncb = (int)dc[x] + (int)s_hal_cbt[p0];
                    int ncr = (int)dc[x + 1u] + (int)s_hal_crt[p0];
                    dc[x] = (i8)hal_clamp_i8(ncb);
                    dc[x + 1u] = (i8)hal_clamp_i8(ncr);
                }
            }
        }
    }
}

static void hl_band(const u8 *src_y, const u8 *src_c, u8 *dst_y, u8 *dst_c,
                    u32 w, u32 h, u32 stride, int fmt, int level, int is_bw,
                    u32 row0, u32 H, int h_gain, int fill_src)
{
    if (level <= 0 || level > 3 || !src_y || !dst_y || !w || !h || stride < w) return;
    if (!fill_src) (void)src_c;
    if (!H || H < row0 + h || H > 0x4000u) { H = h; row0 = 0; }
    /* For a half-height chroma plane whose band starts and ends on odd global rows, the last
     * chroma row has no even-row partner to carry the fused copy.  Materialise that whole small
     * plane first.  It is read-only-source -> destination bytes only, so the result is unchanged. */
    if (fill_src && src_c && dst_c && fmt != 0 && (row0 & 1u) && (h & 1u))
        cpy(dst_c, src_c, stride * ((h + 1u) >> 1));
    hal_lut_init();
    {
        int wi = g9g_hal_i3(g9g_cfg_hal_col);
        int gy_add = g_hal_yadd[wi];
        int gcb = -g_hal_cb[wi];
        int gcr = g_hal_cr[wi];
        int wg = g_hal_rgb[wi][1], wb = g_hal_rgb[wi][2];
        for (int q = 0; q < 256; q++) {
            s_hal_yadd_t[q] = (u8)((q * gy_add + 128) >> 8);
            s_hal_cbt[q]   = (i8)((q * gcb + 128) >> 8);
            s_hal_crt[q]   = (u8)((q * gcr + 128) >> 8);
            s_hal_gadd[q]  = (u8)((q * wg + 128) >> 8);
            s_hal_badd[q]  = (u8)((q * wb + 128) >> 8);
        }
    }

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
                    if (row[x] > g_hal_thr[g9g_hal_i3(g9g_cfg_hal_range)]) { m = 1; break; }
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
                  row0, y, y1, H, GH, gy_start, gy_end, h, src_c, fill_src);
        y = y1;
    }
}

void g9g_halation_band(const u8 *src_y, const u8 *src_c, u8 *dst_y, u8 *dst_c,
                       u32 w, u32 h, u32 stride, int fmt, int level, int is_bw,
                       u32 row0, u32 H)
{
    int g = g_hal_gain[g9g_hal_i3(g9g_cfg_hal_amt)];
    hl_band(src_y, src_c, dst_y, dst_c, w, h, stride, fmt, level, is_bw, row0, H, g, 0);
}
/* Internal variants for the "replace camera Rough result" path: fill D/Dc from read-only A/Ac per row. */
static void halation_fill(const u8 *src_y, const u8 *src_c, u8 *dst_y, u8 *dst_c,
                          u32 w, u32 h, u32 stride, int fmt, int level, int is_bw, u32 row0, u32 H)
{
    int g = g_hal_gain[g9g_hal_i3(g9g_cfg_hal_amt)];
    hl_band(src_y, src_c, dst_y, dst_c, w, h, stride, fmt, level, is_bw, row0, H, g, 1);
}

/* ---- GX9-style HDF: optical highlight diffusion, luminance (Y) plane only ----
 * 4x4 strided highlight extraction -> soft knee -> two separable [1,2,1]/4 blur
 * passes -> bilinear upsample -> screen blend.  The bottom field row of each band
 * is carried to the next band so the two grain bands have no horizontal seam.
 * Internal strength: 0 Off, 3 Low, 6 Standard, 9 High.  Work RAM: 481 B. */
#define HDF_GW 32u
#define HDF_GH 14u
static u8 s_hdf_grid[HDF_GW * HDF_GH];
static u8 s_hdf_edge[HDF_GW];
static u8 s_hdf_edge_gw;
static u16 s_hdf_hv[256];                    /* v4.10: precomputed highlight response for the current knee */

static inline int g9g_hdf_lvl(void)
{
    int v = g9g_cfg_hdf;
    return v <= 0 ? 0 : (v == 1 ? 3 : (v == 2 ? 6 : 9));
}

/* v4.10: horizontal bilinear resample of one grid row.  The grid has only HDF_GH rows, so
 * sampling it once per output row pair (instead of twice per output pixel) cuts the HDF
 * upsample work dramatically while producing the exact same integer values. */
static void hdf_hrow(const u8 *r, u8 *dst, u32 w, u32 gw, u32 sx_q16)
{
    if (gw <= 1u) { for (u32 x = 0u; x < w; x++) dst[x] = r[0]; return; }
    u32 gx_q16 = 0u;
    for (u32 xx = 0u; xx + 1u < w; xx++) {
        u32 x0 = gx_q16 >> 16;
        u32 fx = (gx_q16 >> 8) & 255u;
        dst[xx] = (u8)((int)r[x0] + ((((int)r[x0 + 1u] - (int)r[x0]) * (int)fx) >> 8));
        gx_q16 += sx_q16;
    }
    if (w) {
        u32 xx = w - 1u;
        u32 x0 = gx_q16 >> 16;
        u32 fx = (gx_q16 >> 8) & 255u;
        if (x0 + 1u >= gw) { x0 = gw - 2u; fx = 255u; }
        dst[xx] = (u8)((int)r[x0] + ((((int)r[x0 + 1u] - (int)r[x0]) * (int)fx) >> 8));
    }
}

static void hdf_band(u8 *y, u32 w, u32 h, u32 stride, int level, int continuation)
{
    if (!continuation) s_hdf_edge_gw = 0u;
    if (!y || w == 0u || h == 0u || stride < w || level <= 0) return;
    if (level > 9) level = 9;
    u32 gw = (w < HDF_GW) ? w : HDF_GW;
    u32 gh = (h < HDF_GH) ? h : HDF_GH;
    u32 knee = 168u - (u32)level * 4u;      /* 164..132 */
    int has_prev = (continuation && s_hdf_edge_gw == (u8)gw) ? 1 : 0;
    /* v4.10: precompute the (v-knee)^2 response once per band instead of per sample. */
    for (u32 i = 0u; i < 256u; i++) {
        int e = (int)i - (int)knee;
        u32 hv = e > 0 ? (u32)((e * e) >> 5) : 0u;
        if (hv > 255u) hv = 255u;
        s_hdf_hv[i] = (u16)hv;
    }

    for (u32 gy = 0u; gy < gh; gy++) {
        u32 y0 = (gy * h) / gh;
        u32 y1 = ((gy + 1u) * h) / gh;
        if (y1 <= y0) y1 = y0 + 1u;
        for (u32 gx = 0u; gx < gw; gx++) {
            u32 x0 = (gx * w) / gw;
            u32 x1 = ((gx + 1u) * w) / gw;
            if (x1 <= x0) x1 = x0 + 1u;
            u32 sum = 0u, pk = 0u;
            for (u32 sy = 0u; sy < 4u; sy++) {
                u32 yy = y0 + ((y1 - y0) * (sy * 2u + 1u)) / 8u;
                if (yy >= h) yy = h - 1u;
                const u8 *row = y + yy * stride;
                for (u32 sx = 0u; sx < 4u; sx++) {
                    u32 xx = x0 + ((x1 - x0) * (sx * 2u + 1u)) / 8u;
                    if (xx >= w) xx = w - 1u;
                    u32 v = row[xx];
                    if (v > knee) {
                        u32 hv = s_hdf_hv[v];
                        sum += hv;
                        if (hv > pk) pk = hv;
                    }
                }
            }
            s_hdf_grid[gy * gw + gx] = (u8)(((sum >> 4) * 3u + pk) >> 2);
        }
    }

    for (int pass = 0; pass < 2; pass++) {
        for (u32 gy = 0u; gy < gh; gy++) {
            u8 *row = &s_hdf_grid[gy * gw];
            u8 tmp[HDF_GW];
            for (u32 gx = 0u; gx < gw; gx++) {
                u32 l = row[gx > 0u ? gx - 1u : 0u];
                u32 r = row[gx + 1u < gw ? gx + 1u : gw - 1u];
                tmp[gx] = (u8)((l + ((u32)row[gx] << 1) + r + 2u) >> 2);
            }
            for (u32 gx = 0u; gx < gw; gx++) row[gx] = tmp[gx];
        }
        for (u32 gx = 0u; gx < gw; gx++) {
            u8 tmp[HDF_GH];
            for (u32 gy = 0u; gy < gh; gy++) {
                u32 u = (gy > 0u) ? s_hdf_grid[(gy - 1u) * gw + gx]
                                  : (has_prev ? s_hdf_edge[gx] : s_hdf_grid[gx]);
                u32 d = (gy + 1u < gh) ? s_hdf_grid[(gy + 1u) * gw + gx]
                                       : s_hdf_grid[(gh - 1u) * gw + gx];
                tmp[gy] = (u8)((u + ((u32)s_hdf_grid[gy * gw + gx] << 1) + d + 2u) >> 2);
            }
            for (u32 gy = 0u; gy < gh; gy++) s_hdf_grid[gy * gw + gx] = tmp[gy];
        }
    }

    if (has_prev) for (u32 gx = 0u; gx < gw; gx++) s_hdf_grid[gx] = s_hdf_edge[gx];
    for (u32 gx = 0u; gx < gw; gx++) s_hdf_edge[gx] = s_hdf_grid[(gh - 1u) * gw + gx];
    s_hdf_edge_gw = (u8)gw;

    u32 gain = (u32)level * 22u + 16u;                       /* 38..214 */
    u32 sx_q16 = (w > 1u && gw > 1u) ? (((gw - 1u) << 16) / (w - 1u)) : 0u;
    u32 sy_q16 = (h > 1u && gh > 1u) ? (((gh - 1u) << 16) / (h - 1u)) : 0u;
    u32 gy_q16 = 0u;
    /* g_work is free here (grain / halation already finished): reuse it as two horizontal
     * grid-row caches of w bytes each. */
    u8 *hrow0 = (u8 *)&g_work;
    u8 *hrow1 = hrow0 + w;
    u32 cache0 = ~0u, cache1 = ~0u;
    if (2u * w > (u32)sizeof g_work) { hrow0 = 0; }          /* defensive; G9G_MAXW is far below this */
    for (u32 yy = 0u; yy < h; yy++) {
        u32 y0 = gy_q16 >> 16;
        u32 fy = (gy_q16 >> 8) & 255u;
        if (y0 + 1u >= gh) { y0 = (gh > 1u) ? (gh - 2u) : 0u; fy = (gh > 1u) ? 255u : 0u; }
        if (yy + 1u == h && gh > 1u) { y0 = gh - 2u; fy = 256u; }
        u32 y1 = (y0 + 1u < gh) ? (y0 + 1u) : y0;
        const u8 *r0 = &s_hdf_grid[y0 * gw];
        const u8 *r1 = &s_hdf_grid[y1 * gw];
        u8 *dst = y + yy * stride;
        if (hrow0) {
            if (cache0 != y0) { hdf_hrow(r0, hrow0, w, gw, sx_q16); cache0 = y0; }
            if (cache1 != y1) { hdf_hrow(r1, hrow1, w, gw, sx_q16); cache1 = y1; }
            for (u32 xx = 0u; xx < w; xx++) {
                int h0 = hrow0[xx], h1 = hrow1[xx];
                u32 bl = (u32)(h0 + (((h1 - h0) * (int)fy) >> 8));
                u32 v = dst[xx];
                u32 add = (((bl * gain) >> 8) * (255u - v)) >> 8;
                u32 nv = v + add;
                dst[xx] = (u8)(nv > 255u ? 255u : nv);
            }
            gy_q16 += sy_q16;
            continue;
        }
        u32 gx_q16 = 0u;
        u32 cur = ~0u;
        int r0a = 0, r0b = 0, r1a = 0, r1b = 0;
        for (u32 xx = 0u; xx + 1u < w; xx++) {
            u32 x0 = gx_q16 >> 16;
            u32 fx = (gx_q16 >> 8) & 255u;
            if (x0 != cur) {                  /* grid column changes only ~gw times per row */
                cur = x0;
                r0a = r0[x0]; r0b = r0[x0 + 1u];
                r1a = r1[x0]; r1b = r1[x0 + 1u];
            }
            int h0 = r0a + (((r0b - r0a) * (int)fx) >> 8);
            int h1 = r1a + (((r1b - r1a) * (int)fx) >> 8);
            u32 bl = (u32)(h0 + (((h1 - h0) * (int)fy) >> 8));
            u32 v = dst[xx];
            u32 add = (((bl * gain) >> 8) * (255u - v)) >> 8;
            u32 nv = v + add;
            dst[xx] = (u8)(nv > 255u ? 255u : nv);
            gx_q16 += sx_q16;
        }
        if (w) {                              /* last pixel keeps the original boundary rule */
            u32 xx = w - 1u;
            u32 x0 = gx_q16 >> 16;
            u32 fx = (gx_q16 >> 8) & 255u;
            if (x0 + 1u >= gw) { x0 = (gw > 1u) ? (gw - 2u) : 0u; fx = (gw > 1u) ? 255u : 0u; }
            u32 x1 = (x0 + 1u < gw) ? (x0 + 1u) : x0;
            int h0 = (int)r0[x0] + ((((int)r0[x1] - (int)r0[x0]) * (int)fx) >> 8);
            int h1 = (int)r1[x0] + ((((int)r1[x1] - (int)r1[x0]) * (int)fx) >> 8);
            u32 bl = (u32)(h0 + (((h1 - h0) * (int)fy) >> 8));
            u32 v = dst[xx];
            u32 add = (((bl * gain) >> 8) * (255u - v)) >> 8;
            u32 nv = v + add;
            dst[xx] = (u8)(nv > 255u ? 255u : nv);
        }
        gy_q16 += sy_q16;
    }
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
    } else if (ch == 1) {                 /* v4.60: 年 — decoded from the user's reference LED photo (5x7, thin dots) */
        static const u8 NIAN[7] = { 0x08, 0x0f, 0x14, 0x1f, 0x04, 0x1f, 0x04 };
        for (int r = 0; r < 7; r++) rows[r] = NIAN[r];
    } else if (ch == 2) {                 /* v4.60: 月 */
        static const u8 YUE[7] = { 0x0f, 0x09, 0x0f, 0x09, 0x0f, 0x09, 0x13 };
        for (int r = 0; r < 7; r++) rows[r] = YUE[r];
    } else if (ch == 3) {                 /* v4.60: 日 */
        static const u8 RI[7] = { 0x1f, 0x11, 0x11, 0x1f, 0x11, 0x11, 0x1f };
        for (int r = 0; r < 7; r++) rows[r] = RI[r];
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

static int stamp_isqrt(int v);              /* defined below with the glow tables */

/* v4.59: pixel signed distance to a 5x7 dot glyph (年月日) for the 7-segment style, so full-year dates can show
 * the Chinese date separators even when the digits are 7-seg. Same dot geometry as the dot-matrix style. */
static int glyph_sd_cjk_dot(int lx, int ly, int dw, int dh, char ch)
{
    u8 rows[7]; dot5x7_rows(ch, rows);
    int step = (dh * 100 + 350) / 700; if (step < 4) step = 4;
    if (4 * step > dw && dw >= 8) step = dw / 4;
    int r2 = (step * 70 + 50) / 100; if (r2 < 2) r2 = 2;
    int cr2 = (r2 * 35 + 50) / 100; if (cr2 < 1) cr2 = 1;
    int r2c = r2;                 /* v4.60: same block size as digits; the finer look comes from the reference patterns */
    int cr2c = (r2c * 35 + 50) / 100; if (cr2c < 1) cr2c = 1;
    int ox = (dw - 4 * step) / 2 + (r2 - r2c) / 2, oy = (dh - 6 * step) / 2;
    int bestsq = 1 << 30, bdx2 = 0, bdy2 = 0, any = 0;
    for (int rr = 0; rr < 7; rr++) for (int cc = 0; cc < 5; cc++) {
        if (!(rows[rr] & (1u << (4 - cc)))) continue;
        int dx = 2 * (lx - (ox + cc * step)) - 1, dy = 2 * (ly - (oy + rr * step)) - 1;
        int sq = dx * dx + dy * dy;
        if (sq < bestsq) { bestsq = sq; bdx2 = dx; bdy2 = dy; any = 1; }
    }
    if (!any) return 1 << 20;
    int dx = iabs(bdx2), dy = iabs(bdy2);
    int qx = dx - (r2c - cr2c), qy = dy - (r2c - cr2c);
    int ex = qx > 0 ? qx : 0, ey = qy > 0 ? qy : 0;
    int e = (ex || ey) ? stamp_isqrt(ex * ex + ey * ey) : 0;
    int m = qx > qy ? qx : qy; if (m < 0) e += m;
    int d2 = e - cr2c;
    if (d2 <= 0) return (d2 - 1) / 2;          /* inside: keep negative */
    return d2 / 2;
}

/* b334: signed distance (pixels, negative inside) to a 7-segment glyph. One call per glyph
 * replaces the old hit/edge/glow probes (up to 28 glyph_hit_7seg calls per pixel). Keeps the
 * b344 geometry (gap = t; H/24 height) and the local b346 apostrophe shape. */
static int glyph_sd_7seg(int lx, int ly, int dw, int dh, char ch)
{
    if (ch >= 1 && ch <= 3) return glyph_sd_cjk_dot(lx, ly, dw, dh, ch);   /* v4.60: 年/月/日 thin-dot separators */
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

/* v4.36: true when the pixel lies inside two or more lit segments (a 7-seg junction / crossing).
 * Used only by the orange-red date-back style to add the small over-exposed hot spot at segment nodes. */
static int glyph_junc_7seg(int lx, int ly, int dw, int dh, char ch)
{
    u8 m = seg7_mask(ch);
    if (!m || (m & 0x80u)) return 0;
    int t = (dh * 109 + 1000) / 2000;
    if (t < 1) t = 1;
    int gap = t;
    int xl = t, xr = dw - 1 - t;
    int yt = t, ym = dh / 2, yb = dh - 1 - t;
    int cnt = 0;
    if ((m & 0x01u) && seg_dist_h(lx, ly, xl + gap, xr - gap, yt, t) <= 0) cnt++;
    if ((m & 0x02u) && seg_dist_v(lx, ly, xr, yt + gap, ym - gap, t) <= 0) cnt++;
    if ((m & 0x04u) && seg_dist_v(lx, ly, xr, ym + gap, yb - gap, t) <= 0) cnt++;
    if ((m & 0x08u) && seg_dist_h(lx, ly, xl + gap, xr - gap, yb, t) <= 0) cnt++;
    if ((m & 0x10u) && seg_dist_v(lx, ly, xl, ym + gap, yb - gap, t) <= 0) cnt++;
    if ((m & 0x20u) && seg_dist_v(lx, ly, xl, yt + gap, ym - gap, t) <= 0) cnt++;
    if ((m & 0x40u) && seg_dist_h(lx, ly, xl + gap, xr - gap, ym, t) <= 0) cnt++;
    return cnt >= 2;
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

/* ===== v4.51 (2026-12-24): amber LED/VFD glow for the date stamp =====
 * Reference-photo LED look: square-pitch 5x7 dot matrix with big bold blocks + a wide smooth radial glow field.
 * The glow alpha table was measured from the reference photo's luma-vs-distance profile.  Amber core is redder
 * (center ~ RGB 255,184,50) with a warm orange-amber halo; the orange-red choice (date_col=1) keeps its own palette.
 * The reference photo is a 5x7 square-dot LED display: block 12.5 px at 17.3 px pitch (72% fill, square grid) and a
 * wide smooth glow field (measured mean luma vs distance from the bright core: 173 @0, 158 @2, 123 @4, 97 @6, 84 @8,
 * 78 @9, 71 @11, 65 @13, 61 @15, 57 @17, 49 @19, 41 @21, 37 @23, 34 @24, 31 @26, 28 @28, 26 @30, 18 @36, 15 @42).
 * The alpha-vs-distance table below is derived from that profile (target glow RGB ~233,220,64) and scaled by glyph
 * height for other resolutions.  Dot-matrix geometry is made square-pitch/bold like the reference (7 px blocks on a
 * 9 px pitch at dh=64); the 7-segment style keeps its old geometry and gets the same glow field. */
static int stamp_isqrt(int v)
{
    if (v <= 0) return 0;
    int x = v, y = (x + 1) >> 1;
    while (y < x) { x = y; y = (x + v / x) >> 1; }
    return x;
}
/* glow alpha (0..255) at distance d=0..27 from the bright core edge, for glyph height 64 px (scaled by dh/64 below).
 * Reference-calibrated table originally: 212,193,130,100,86,80,72,64,58,52,40,31,26,22,18,15,13,10,8,6,5,4,3,2,2,1,1,0
 * v4.53 (user: "荧光太强了，改成50%的效果"): every entry halved (rounded up) -> 50 % glow strength; core/dots unchanged. */
static const u8 STAMP_GLOW_A[28] = {
    106, 97, 65, 50, 43, 40, 36, 32, 29, 26, 20, 16, 13, 11,
    9, 8, 7, 5, 4, 3, 3, 2, 2, 1, 1, 1, 1, 0
};
void g9g_stamp_band(u8 *dst_y, u8 *dst_c, u32 w, u32 h, u32 stride, int fmt,
                    u32 W, u32 H, u32 row0, int style, int yr, int mon, int day)
{
    if (style != G9G_STAMP_7SEG && style != G9G_STAMP_DOT) return;
    if (!W || !H || row0 >= H) return;
    int col = g9g_cfg_stamp_col;
    if (col < 0) col = 0; else if (col > 2) col = 2;
    int col2 = col == 1;                 /* Orange-red */
    int colw = col == 2;                 /* v4.54: White */
    int dot = style == G9G_STAMP_DOT;

    int dh = (int)(H / 24u);
    if (dh < 16) dh = 16;
    dh += 2;
    int full_year = g9g_cfg_stamp_fmt ? 1 : 0;
    int core_t = (dh * 109 + 1000) / 2000;
    if (core_t < 2) core_t = 2;
    int y_bot = (int)((H * 955u) / 1000u);
    int y_top = y_bot - dh;
    if (y_top < 0) y_top = 0;
    int GR = (dh * 44 + 50) / 100;           /* 28 px at dh=64 (reference glow radius ~50 px at glyph 116) */
    if (GR < 8) GR = 8;

    int b_y0 = (int)row0;
    int b_y1 = (int)(row0 + h);
    if (b_y1 <= y_top - GR || b_y0 >= y_bot + GR) return;

    if (yr < 0) yr = 0;
    char txt[12];
    int n_ch;
    if (full_year) {
        int y4 = 2000 + (yr % 100);
        txt[0] = (char)('0' + ((y4 / 1000) % 10));
        txt[1] = (char)('0' + ((y4 / 100) % 10));
        txt[2] = (char)('0' + ((y4 / 10) % 10));
        txt[3] = (char)('0' + (y4 % 10));
        txt[4] = 1;                                                  /* 年 (sentinel byte; 5x7 dot glyph) */
        txt[5] = (mon >= 10) ? (char)('0' + (mon / 10)) : ' ';
        txt[6] = (char)('0' + (mon % 10));
        txt[7] = 2;                                                  /* 月 */
        txt[8] = (day >= 10) ? (char)('0' + (day / 10)) : ' ';
        txt[9] = (char)('0' + (day % 10));
        txt[10] = 3;                                                 /* 日 */
        txt[11] = 0;
        n_ch = 11;
    } else {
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
        n_ch = 9;
    }

    int dw, pitch, skew = (dh * 5 + 50) / 100, apost_adv, space_adv;
    int step = 0, r2 = 0, cr2 = 0, ox_dot = 0, oy_dot = 0;
    if (dot) {
        /* square pitch, bold blocks (reference: 12.5 px block at 17.3 px pitch, glyph 84x120 = 5x7 grid) */
        dw = (dh * 690 + 500) / 1000;
        step = (dh * 100 + 350) / 700;
        if (step < 4) step = 4;
        /* v4.51b: blocks 6x6 at 9 px pitch (67% fill; reference 72%) -> the gaps stay visible; half-pixel centred so the
         * block has an even width.  r2/cr2 are in half-pixel units (2.5 px half block, 1 px corner radius at step 9). */
        r2 = (step * 70 + 50) / 100; if (r2 < 2) r2 = 2;
        cr2 = (r2 * 35 + 50) / 100; if (cr2 < 1) cr2 = 1;
        ox_dot = (dw - 4 * step) / 2;
        oy_dot = (dh - 6 * step) / 2;
        pitch = dw + (dh * 8 + 50) / 100;
    } else {
        dw = (dh * 570 + 500) / 1000;
        pitch = (dw * 61 + 32) / 64 + (dh * 14) / 100;
    }
    if (pitch <= dw) pitch = dw + 4;
    apost_adv = (pitch * 55) / 100;
    space_adv = (pitch * 45) / 100;

    int total_w = 0;
    int x_off[12], c_w[12];
    for (int i = 0; i < n_ch; i++) {
        x_off[i] = total_w;
        if (txt[i] == '\'') { c_w[i] = dw; total_w += apost_adv; }
        else if (txt[i] == ' ') { c_w[i] = dw; total_w += space_adv; }
        else { c_w[i] = dw; total_w += (i == n_ch - 1) ? dw : pitch; }
    }
    total_w += skew;

    int x_left = (int)((W * 965u) / 1000u) - total_w;
    if (x_left < 0) x_left = 0;
    int x_start = x_left - GR;
    if (x_start < 0) x_start = 0;
    int x_end = x_left + total_w + GR;
    if (x_end > (int)w) x_end = (int)w;

    int ys = b_y0 > y_top - GR ? b_y0 : y_top - GR;
    int ye = b_y1 < y_bot + GR ? b_y1 : y_bot + GR;
    int hc = (fmt == 0) ? (int)h : (int)((h + 1u) >> 1);

    /* v4.60: 年/月/日 use finer, thinner dots (about 3/4 of a digit block) — same 5x7 pitch, smaller squares. */
    int r2c = r2;                 /* v4.60: same block size as digits; the finer look comes from the reference patterns */
    int cr2c = (r2c * 35 + 50) / 100; if (cr2c < 1) cr2c = 1;
    u8 d_bm[12][7];
    short dotx[12][35], doty[12][35]; int ndot[12];
    for (int i = 0; i < 12; i++) ndot[i] = 0;
    if (dot) {
        for (int i = 0; i < 12; i++) {
            dot5x7_rows(txt[i], d_bm[i]);
            int n = 0;
            int ox_c = ox_dot + ((txt[i] >= 1 && txt[i] <= 3) ? (r2 - r2c) / 2 : 0);
            for (int rr = 0; rr < 7 && n < 35; rr++) for (int cc = 0; cc < 5 && n < 35; cc++)
                if (d_bm[i][rr] & (1u << (4 - cc))) { dotx[i][n] = (short)(ox_c + cc * step); doty[i][n] = (short)(oy_dot + rr * step); n++; }
            ndot[i] = n;
        }
    }

    /* target glow colours: 0 = Amber (warm orange-amber halo), 1 = Orange-red (red-orange halo), 2 = White (neutral glow) */
    int glowY = 205, glowCb = 0, glowCr = 0;                                    /* v4.54 White: neutral white glow */
    if (col2) { glowY = 200; glowCb = -60; glowCr = 70; }
    else if (!colw) { glowY = 200; glowCb = -62; glowCr = 48; }                 /* amber: warm orange-amber halo */

    for (int gy = ys; gy < ye; gy++) {
        int y_loc = gy - y_top;
        int ly = gy - b_y0;
        int sh = ((dh - 1 - y_loc) * skew) / dh;
        u8 *yrp = dst_y + (u32)ly * stride;
        i8 *crow = 0;
        if (dst_c) {
            int cy0 = (fmt == 0) ? ly : (ly >> 1);
            if (cy0 >= 0 && cy0 < hc && (fmt == 0 || (gy & 1) == 0))
                crow = (i8 *)(dst_c + (u32)cy0 * stride);
        }
        int pend_p2 = -1, pend_ca = 0, pend_cb = 0, pend_cr = 0;

        for (int gx = x_start; gx < x_end; gx++) {
            int gx_unskew = gx - x_left - sh;
            if (gx_unskew < -GR) continue;
            int d = 1 << 20, hit = 0, hit_ci = -1, d2 = 0, gk = -1;
            if (!dot) {
                for (int ci = 0; ci < n_ch; ci++) {
                    if (txt[ci] == ' ') continue;
                    int lx = gx_unskew - x_off[ci];
                    if (lx < -GR) break;
                    if (lx >= c_w[ci] + GR) continue;
                    int dd = glyph_sd_7seg(lx, y_loc, dw, dh, txt[ci]);
                    if (dd < d) { d = dd; if (dd <= 0) { hit = 1; hit_ci = ci; break; } }
                }
            } else {
                /* v4.51b: blocks 6 px wide at 9 px pitch (half-pixel centred); nearest lit dot found by doubled-centre
                 * squared distance, then the exact rounded-square SDF is evaluated in half-pixel units for that dot. */
                int bestsq = 1 << 30, bdx2 = 0, bdy2 = 0;
                for (int ci = 0; ci < n_ch; ci++) {
                    if (txt[ci] == ' ') continue;
                    int lx = gx_unskew - x_off[ci];
                    if (lx < -GR - 4) break;
                    if (lx >= c_w[ci] + GR + 4) continue;
                    for (int k = 0; k < ndot[ci]; k++) {
                        int dx = 2 * (lx - dotx[ci][k]) - 1, dy = 2 * (y_loc - doty[ci][k]) - 1;
                        int sq = dx * dx + dy * dy;
                        if (sq < bestsq) { bestsq = sq; bdx2 = dx; bdy2 = dy; hit_ci = ci; }
                    }
                }
                if (bestsq >= (1 << 30)) {
                    /* v4.51c FIX: no lit dot in this pixel's char range (at 16MP the last char's range check ends before
                     * the glow box's right edge) -> must NOT fall through with bdx2=bdy2=0, which looked like a hit at
                     * the pixel itself and drew a stray core-coloured vertical bar at the right edge of the date. */
                    d2 = 1 << 20;
                } else {
                    /* v4.58 perf: nearest dot far outside the glow radius -> no SDF/isqrt needed.  limit is in
                     * half-pixel units: 2*GR (glow radius in px) + block half-size + 2 spare. */
                    int is_cjk = (hit_ci >= 0 && txt[hit_ci] >= 1 && txt[hit_ci] <= 3);
                    int br2 = is_cjk ? r2c : r2, bcr2 = is_cjk ? cr2c : cr2;
                    int lim = 2 * GR + br2 + 2;
                    if (bestsq > lim * lim) {
                        d2 = 1 << 20;
                    } else {
                        int dx = iabs(bdx2), dy = iabs(bdy2);
                        int qx = dx - (br2 - bcr2), qy = dy - (br2 - bcr2);
                        int ex = qx > 0 ? qx : 0, ey = qy > 0 ? qy : 0;
                        int e = (ex || ey) ? stamp_isqrt(ex * ex + ey * ey) : 0;
                        int m = qx > qy ? qx : qy; if (m < 0) e += m;
                        d2 = e - bcr2;
                        if (d2 <= 0) hit = 1;
                    }
                }
            }
            if (!hit) {
                if (dot) { gk = (d2 * 32 + dh / 2) / dh; if (gk >= 28) continue; }
                else { if (d > GR) continue; gk = (d * 64 + dh / 2) / dh; if (gk >= 28) continue; }
            }

            int alpha, ty, tcb, tcr;
            if (hit) {
                int depth = dot ? -d2 : -d; if (depth < 0) depth = 0;
                int u = dot ? (depth * 256 / (2 * core_t)) : (depth * 256 / core_t); if (u > 256) u = 256;
                if (col2) {
                    ty  = 150 + (252 - 150) * u / 256;
                    tcb = -55 + (-36 + 55) * u / 256;
                    tcr = 100 + (38 - 100) * u / 256;
                    alpha = 208 + (246 - 208) * u / 256;
                    if (style == G9G_STAMP_7SEG && hit_ci >= 0 && glyph_junc_7seg(gx_unskew, y_loc, dw, dh, txt[hit_ci])) {
                        int nb = 164;
                        ty  += (255 - ty)  * nb / 256;
                        tcb += (-18 - tcb) * nb / 256;
                        tcr += (22 - tcr)  * nb / 256;
                    }
                } else if (colw) {
                    /* v4.54 White option: centre ~ RGB(244,244,244), edge ~ RGB(226,226,226), neutral chroma; 7-seg
                     * junctions get the same small over-exposed hot spot as Orange-red. Glow: neutral white, 50% table. */
                    ty  = 226 + (244 - 226) * u / 256;
                    tcb = 0; tcr = 0;
                    alpha = 240 + (254 - 240) * u / 256;
                    if (style == G9G_STAMP_7SEG && hit_ci >= 0 && glyph_junc_7seg(gx_unskew, y_loc, dw, dh, txt[hit_ci])) {
                        int nb = 164;
                        ty += (255 - ty) * nb / 256;
                    }
                } else {
                    /* amber, redder: centre ~ RGB(255,184,50), edge ~ RGB(250,170,45) */
                    ty  = 180 + (190 - 180) * u / 256;
                    tcb = -76 + (-79 + 76) * u / 256;
                    tcr = 50 + (47 - 50) * u / 256;
                    alpha = 236 + (252 - 236) * u / 256;
                }
            } else {
                int k = gk;                              /* distance scaled to the dh=64 reference table */
                if (k < 0) continue;
                alpha = STAMP_GLOW_A[k];
                ty = glowY; tcb = glowCb; tcr = glowCr;
                if (alpha < 2) continue;
            }

            int bg = yrp[gx];
            if (!hit && ty <= bg) continue;
            u32 nh = stamp_hash((u32)gx, (u32)gy);
            if (!hit) { alpha += (int)(nh & 7u) - 3; ty += (int)((nh >> 5) & 7u) - 3; }   /* v4.53: glow noise also halved (±7 -> ±3) */
            else if (col2) { alpha += (int)(nh & 31u) - 15; ty += (int)((nh >> 5) & 31u) - 15; }
            else { alpha += (int)(nh & 7u) - 3; ty += (int)((nh >> 4) & 7u) - 3; }
            if (alpha < 0) alpha = 0;
            if (alpha > 255) alpha = 255;
            if (ty > 255) ty = 255;
            if (ty < 0) ty = 0;
            int inv_a = 256 - alpha;
            yrp[gx] = (u8)((inv_a * bg + alpha * ty) >> 8);

            if (crow) {
                int ca = hit ? alpha : alpha + (alpha >> 2);
                if (ca > 255) ca = 255;
                int p2 = (gx & ~1);
                if (p2 != pend_p2) {
                    if (pend_p2 >= 0) stamp_chroma_put(crow, pend_p2, pend_ca, pend_cb, pend_cr, w);
                    pend_p2 = p2; pend_ca = ca; pend_cb = tcb; pend_cr = tcr;
                } else if (ca > pend_ca) { pend_ca = ca; pend_cb = tcb; pend_cr = tcr; }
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
    int lvl, sp, hl, hdf;
    nova_g9_stats[0]++;
    if (!(cfg & G9G_CFG_ON) || rq[19] != 0) return r;
    lvl = (int)(cfg & 3u);
    sp = (int)((cfg >> G9G_CFG_STAMP_SHIFT) & 3u);
    hl = (int)((cfg >> G9G_CFG_HAL_SHIFT) & 3u);
    hdf = g9g_hdf_lvl();
    w = rq[1]; h = rq[2]; st = rq[10];
    if ((lvl < G9G_LOW && sp == G9G_STAMP_OFF && hl == G9G_HAL_OFF && hdf == 0) || !w || !h || w > G9G_MAXW || st < w || (rq[0] != 0 && rq[0] != 1)) {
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
        /* When the camera applied a native effect (q bit 0 = 0) keep its pixels and add
         * NOVA's effects on top in the s_mode=0 path instead of replacing them. */
        if (!(q & 1u)) s_mode = 0, nova_g9_stats[3]++;
        else if (s_hold && (lvl > 0 || hl > 0)) s_mode = 0, nova_g9_stats[2]++;
        else s_mode = 1;
        s_epoch = nova_g9_progress_epoch;
        g9g_publish_progress((s_mode ? (lvl > 0 || hl > 0 || hdf > 0 || sp != 0)
                                     : (hl > 0 || hdf > 0 || sp != 0)) ? 1 : 0);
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
         * This changes only how the reported percentage advances, never rendering work. */
        int wh = (hl > 0 || hdf > 0) ? 400 : 0;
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
        if (lvl > 0) {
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
                    /* v4.70: chroma + luma in one strip-row pass over the haloed D/Dc (in place). */
                    g9g_p_range(c0, g1);
                    if (g9g_band_fused(D, Dc, D, Dc, w, h, st, (int)rq[0], lvl, (int)s_cls, seed) != 0) {
                        g9g_p_range(c0, c1);
                        g9g_chroma_band(D, Dc, Dc, w, h, st, (int)rq[0], lvl, (int)s_cls, seed);
                        g9g_p_range(g0, g1);
                        g9g_band_step(D, D, w, h, st, lvl, (int)s_cls, seed, nova_g9_step);
                    }
                } else {
                    g9g_p_range(g0, g1);
                    g9g_band_step(D, D, w, h, st, lvl, (int)s_cls, seed, nova_g9_step);
                }
            } else {
                if (g9g_cfg_chroma && !s_is_bw) {
                    /* v4.70: one strip-row pass reads A once for both chroma and luma, writes Dc and D. */
                    g9g_p_range(c0, g1);
                    if (g9g_band_fused(A, Ac, D, Dc, w, h, st, (int)rq[0], lvl, (int)s_cls, seed) != 0) {
                        g9g_p_range(c0, c1);
                        g9g_chroma_band(A, Ac, Dc, w, h, st, (int)rq[0], lvl, (int)s_cls, seed);
                        g9g_p_range(g0, g1);
                        g9g_band_step(A, D, w, h, st, lvl, (int)s_cls, seed, nova_g9_step);
                    }
                } else {
                    cpy(Dc, Ac, st * hc);
                    g9g_p_range(g0, g1);
                    g9g_band_step(A, D, w, h, st, lvl, (int)s_cls, seed, nova_g9_step);
                }
            }
        } else if (hl > 0) {
            g9g_p_range(h0, h1);
            halation_fill(A, Ac, D, Dc, w, h, st, fmt, hl, s_is_bw, row0, H);
        } else {
            cpy(D, A, st * h);
            cpy(Dc, Ac, st * hc);
        }
        if (hdf > 0) hdf_band(D, w, h, st, hdf, row0 != 0);
        if (sp) { g9g_p_range(s0, s1); g9g_stamp_band(D, Dc, w, h, st, (int)rq[0], W, H, row0, sp, s_yr, s_mon, s_day); }
        if (wt) g9g_publish_progress((row0 + h >= H) ? 100 : p_hi);
        FW_FLUSH(D, st * h); FW_FLUSH(Dc, st * hc);
        /* A/Ac are read-only inputs in s_mode=1 (b373: "keep A/Ac untouched"); only the output planes D/Dc
         * need flushing for the encoder.  The old two extra whole-plane flushes were pure overhead. */
        if (tid == 58) FW_CHGPRI(tid, 44);
        nova_g9_stats[1]++;
        s_tend = FW_TICKS(); nova_g9_stats[5] = s_tend - t0; nova_g9_stats[7] = s_cls | (u32)lvl << 8;
    } else {
        int work = (hl > 0 || hdf > 0 || sp != 0);
        if (work) g9g_p_range(p_lo, p_hi);
        if (hl > 0) g9g_halation_band(A, Ac, D, Dc, w, h, st, fmt, hl, s_is_bw, row0, H);
        if (hdf > 0) hdf_band(D, w, h, st, hdf, row0 != 0);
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
    nova_g9_reset_progress();                               /* a new configuration cancels any old bar */
    if (level < G9G_OFF) level = G9G_OFF;
    if (level > G9G_HIGH) level = G9G_HIGH;
    if (stamp < G9G_STAMP_OFF || stamp > G9G_STAMP_DOT) stamp = G9G_STAMP_OFF;
    if (hal < G9G_HAL_OFF || hal > G9G_HAL_ON) hal = G9G_HAL_OFF;
    if (level == G9G_OFF && stamp == G9G_STAMP_OFF && hal == G9G_HAL_OFF && g9g_cfg_hdf == 0) { g9g_hook_off(); return 0; }
    if (!bl_ok(SITE, (u32)nova_g9_blend)) return -3;
    bl_enc(SITE, (u32)nova_g9_blend, b);
    if (!is4(SITE, ORIG) && !is4(SITE, b)) return -1;
    nova_g9_cfg = G9G_CFG_ON
                | (stamp ? G9G_CFG_STAMP : 0u)
                | (hal ? G9G_CFG_HAL : 0u)
                | ((u32)hal << G9G_CFG_HAL_SHIFT)
                | ((u32)stamp << G9G_CFG_STAMP_SHIFT)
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
