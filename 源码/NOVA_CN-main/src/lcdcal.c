/* b504: GX85 rear-LCD calibration engine.  HAL evidence for the LCD tone stage is the same one used by
 * the earlier G9 night-mode port: program RAM table 0x1d75f44 has 33 words per output (LCD=even),
 * commit selector 0x1d75f3c (0 = LCD), output-stage MMIO 0x7c05646c..; chroma gain low16 at
 * 0x7c056418.  The stock identity slope is 16 per 16-code segment.  We alter only the LCD variant
 * and commit it; the EVF variant remains stock. */
#include "lcdcal.h"

#define MTX_STATE   0x01d75f3cu
#define MTX_TABLE   0x01d75f44u
#define ACT_OUT     0x01d766c4u
#define HW_MTX      0x7c05646cu
#define HW_SAT      0x7c056418u
#define IRQ_LOCK    0x00031cccu
#define IRQ_RESTORE 0x00031d60u

static signed char v[LCDCAL_N];
static u32 orig_tab[33];
static u16 orig_sat;
static u8 ready, inited, installed, have_sat, original_mode;
static int cl(int x, int lo, int hi) { return x < lo ? lo : x > hi ? hi : x; }
static u32 tab_addr(u32 i) { return MTX_TABLE + i * 8u; }   /* LCD variant = even word */
static u32 active_out(void) { return p_peek32(ACT_OUT); }

static int hw_check(void)
{
    u32 ao;
    if (p_peek32(0x002d3670) != 0x4d14b570u) return 0;
    if (p_peek32(0x002d3684) != 0xeb023480u) return 0;
    if (p_peek32(0x002d3688) != 0xf85606c1u) return 0;
    if (p_peek32(0x002d36c4) != MTX_STATE) return 0;
    if (p_peek32(0x002d36c8) != HW_MTX) return 0;
    ao = p_peek32(ACT_OUT); if (ao > 1u) return 0;      /* b520: u32, so no signed <0 test */
    u32 w0 = p_peek32(tab_addr(0));
    if (w0 > 1u || p_peek32(tab_addr(11)) > 1u || p_peek32(tab_addr(22)) > 1u) return 0;
    return 1;
}
static int init(void)
{
    /* b520: a failed check used to latch inited=1 forever, so a call made before the LCD
     * stage was up left calibration dead until power-cycle. Retry until it passes; only
     * a success freezes the stock snapshot (apply() must not see a re-read of its own table). */
    if (inited) return ready;
    ready = hw_check();
    if (ready) {
        for (u32 i = 0; i < 33; i++) orig_tab[i] = p_peek32(tab_addr(i));
        orig_sat = (u16)p_peek32(HW_SAT);
        have_sat = 1;
        inited = 1;
    }
    return ready;
}
int lcdcal_hw_ok(void) { return init() && ready; }

int lcdcal_get(int idx) { return (idx >= 0 && idx < LCDCAL_N) ? v[idx] : 0; }
void lcdcal_reset(void) { for (int i = 0; i < LCDCAL_N; i++) v[i] = 0; original_mode = 0; }
void lcdcal_set(int idx, int value) { if (idx >= 0 && idx < LCDCAL_N) v[idx] = (signed char)cl(value, -LCDCAL_LIM, LCDCAL_LIM); }
int lcdcal_any(void) { for (int i = 0; i < LCDCAL_N; i++) if (v[i]) return 1; return 0; }
void lcdcal_load(const int *vals)
{
    for (int i = 0; i < LCDCAL_N; i++) lcdcal_set(i, vals[i]);
    original_mode = 0;
    if (lcdcal_any()) lcdcal_apply(); else lcdcal_restore();
}
/* Keep the temporary LCD stage alive across wake / output re-init.  Usually a no-op write of the same table. */
void lcdcal_tick(void) { if (lcdcal_any() && ready && !original_mode) lcdcal_apply(); }
int lcdcal_original(void) { return original_mode; }
void lcdcal_set_original(int on)
{
    on = on ? 1 : 0;
    if (original_mode == on) return;
    original_mode = (u8)on;
    if (original_mode) lcdcal_restore();          /* show the stock LCD/preview while keeping the 15 saved values */
    else if (lcdcal_any()) lcdcal_apply();
}

/* 24-patch preview: GX9's 15-axis formula, in 8-bit integer arithmetic. */
u32 lcdcal_preview_rgb(int r, int g, int b)
{
    if (original_mode) return 0xff000000u | ((u32)cl(r,0,255) << 16) | ((u32)cl(g,0,255) << 8) | (u32)cl(b,0,255);
    int c[3] = {r, g, b};
    int y = (77 * r + 150 * g + 29 * b + 128) >> 8;
    u32 col = 0xff000000u;
    for (int j = 0; j < 3; j++) {
        int x = c[j];
        x += ((x - y) * v[2]) / 40;
        x += ((x - 128) * v[1]) / 50;
        x += v[0] + (j == 0 ? v[3] : j == 1 ? (v[3] / 2 + v[4]) : (-v[3])) + (j == 1 ? 0 : -(v[4] / 2));
        x = cl(x, 0, 255);
        /* b520: was /2048 -- at mid-grey v5=50 that is +396 and the whole range clips.
         * /32768 matches curve_y() (±25 code at mid for v5=±50). */
        x += (x * (255 - x) * v[5]) / 32768;
        x = cl(x, 0, 255);
        x += (x * v[6 + j * 3]) / 50 + v[7 + j * 3] + ((x - y) * v[8 + j * 3]) / 40;
        col = (col << 8) | (u32)cl(x, 0, 255);
    }
    return col | 0xff000000u;              /* 0xAARRGGBB for gfx.c */
}

/* Per-channel 8-bit target curve for the 16-segment LCD tone LUT. */
static int curve_y(int ch, int x)
{
    int y = x;
    int brightness = v[0];                  /* -50..50 -> about +-50 code */
    int contrast = v[1];                    /* slope +-50% */
    int temp = v[3];                        /* + = yellow/warm: R up, B down */
    int tint = v[4];                        /* + = green: G up, R/B down */
    int mid = v[5];
    int gain = v[6 + ch * 3];               /* +-50% */
    int offs = v[7 + ch * 3];               /* +-40 code */
    int csat = v[8 + ch * 3];               /* per-channel saturation -> slope */
    int c8 = cl(y, 0, 255);
    c8 += brightness;                       /* b520: once only, ±50 code (was added again below) */
    c8 = 128 + ((c8 - 128) * (100 + contrast)) / 100;
    c8 = 128 + ((c8 - 128) * (100 + csat)) / 100;
    c8 = (c8 * (100 + gain)) / 100;
    c8 += offs * 4 / 5;
    if (ch == 0) c8 += temp * 3 / 5 - tint * 3 / 10;
    else if (ch == 1) c8 += temp * 3 / 10 + tint * 3 / 5;
    else c8 += -temp * 3 / 5 - tint * 3 / 10;
    /* Midtone bell: strongest at code 128, zero at both ends.  b520: was /16384, and
     * c8*(255-c8) maxes at 16256 so the integer quotient was always 0 -- Midtones was a
     * no-op on the real LCD while the preview moved.  Same scale as lcdcal_preview_rgb(). */
    c8 += (c8 * (255 - c8) * mid) / 32768;
    return cl(c8, 0, 255);
}

static void sat_write(u16 value)
{
    u32 cpsr = p_call(IRQ_LOCK, 0, 0, 0, 0);
    p_poke32(HW_SAT, (p_peek32(HW_SAT) & 0xffff0000u) | value);
    p_call(IRQ_RESTORE, cpsr, 0, 0, 0);
}

void lcdcal_apply(void)
{
    if (!init() || !ready) return;
    u32 want[33];
    for (int ch = 0; ch < 3; ch++) {
        u32 *w = &want[ch * 11];
        w[0] = 1; w[1] = 0x44444444u; w[2] = 0x44444444u;
        int prev = curve_y(ch, 0);
        for (int seg = 0; seg < 16; seg++) {
            int next = curve_y(ch, seg * 16 + 16);
            int inc = cl(next - prev, 0, 63);
            prev = next;
            int wi = 3 + seg / 2;
            if ((seg & 1) == 0) w[wi] = (u32)(u16)inc;
            else w[wi] |= (u32)(u16)inc << 16;
        }
    }
    u32 cpsr = p_call(IRQ_LOCK, 0, 0, 0, 0);
    for (u32 i = 0; i < 33; i++) p_poke32(tab_addr(i), want[i]);
    if (active_out() == 0u) p_poke32(MTX_STATE, 0u);
    p_call(IRQ_RESTORE, cpsr, 0, 0, 0);
    installed = 1;
    /* Global saturation: shared LCDIF chroma gain, Q6.  Native stock around 0x40. */
    int sat = (int)orig_sat + (int)v[2] * 24 / 50;
    sat = cl(sat, 16, 120);
    sat_write((u16)sat);
}

void lcdcal_restore(void)
{
    if (!installed || !ready) return;
    u32 cpsr = p_call(IRQ_LOCK, 0, 0, 0, 0);
    for (u32 i = 0; i < 33; i++) p_poke32(tab_addr(i), orig_tab[i]);
    if (active_out() == 0u) p_poke32(MTX_STATE, 0u);
    p_call(IRQ_RESTORE, cpsr, 0, 0, 0);
    if (have_sat) sat_write(orig_sat);
    installed = 0;
}
