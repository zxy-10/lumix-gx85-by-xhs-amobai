/* b503: GX85 compact side-bar HUD, inspired by NOVA GX9's minimalist live-view HUD.
 * Works on the UI/OSD plane only.  Runs in the GUI swap hook after eglWaitClient, replaces the
 * native informational overlay with transparent centre + two slim black bars, and never touches
 * Plane A/B/C (native AF box, peaking/level/histogram overlays).  All drawing is integer-only. */
#include "minihud.h"
#include "hud.h"
#include "feat.h"
#include "gx80.h"
#include "gx80_state.h"

#define MH_W        720
#define MH_H        480
#define MH_STRIDE   1280u
#define MH_BAR      40
#define MH_RX       680
#define MH_KEEP_Y0  200
#define MH_KEEP_Y1  445

#define MH_RGBA(r,g,b,a) (((u32)(r) << 24) | ((u32)(g) << 16) | ((u32)(b) << 8) | (u32)(a))
#define MH_BLACK    MH_RGBA(0,0,0,255)
#define MH_WHITE    MH_RGBA(250,250,252,255)
#define MH_SUB      MH_RGBA(186,192,204,245)
#define MH_DIM      MH_RGBA(126,132,146,225)
#define MH_ORANGE   MH_RGBA(244,126,44,255)
#define MH_GOLD     MH_RGBA(232,194,102,255)
#define MH_AMBER    MH_RGBA(250,198,52,255)
#define MH_GREEN    MH_RGBA(92,218,132,255)
#define MH_RED      MH_RGBA(255,92,84,255)

extern int p_battery_pct(void);

/* ---------------- tiny 4x5 condensed font (zero-FPU, no font file needed) ---------------- */
static const char MH_CHARS[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ/-.+:<>%? ";
static const u8 MH_GLYPH[][5] = {
    {6,9,9,9,6}, {2,6,2,2,7}, {6,9,2,4,15}, {14,1,6,1,14}, {9,9,15,1,1},
    {15,8,14,1,14}, {6,8,14,9,6}, {15,1,2,4,4}, {6,9,6,9,6}, {6,9,7,1,6},
    {6,9,15,9,9}, {14,9,14,9,14}, {7,8,8,8,7}, {14,9,9,9,14}, {15,8,14,8,15},
    {15,8,14,8,8}, {7,8,11,9,7}, {9,9,15,9,9}, {14,4,4,4,14}, {1,1,1,9,6},
    {9,10,12,10,9}, {8,8,8,8,15}, {9,15,15,9,9}, {9,13,11,9,9}, {6,9,9,9,6},
    {14,9,14,8,8}, {6,9,9,11,7}, {14,9,14,10,9}, {7,8,6,1,14}, {15,4,4,4,4},
    {9,9,9,9,6}, {9,9,9,9,6}, {9,9,15,15,9}, {9,9,6,9,9}, {9,9,6,4,4}, {15,1,6,8,15},
    {1,2,2,4,8}, {0,0,15,0,0}, {0,0,0,0,4}, {0,4,14,4,0}, {0,4,0,4,0},
    {4,2,1,2,4}, {1,2,4,2,1}, {15,9,2,4,6}, {6,9,2,0,2}, {0,0,0,0,0}
};
static int mh_ci(char c)
{
    if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
    for (int i = 0; MH_CHARS[i]; i++) if (MH_CHARS[i] == c) return i;
    return -1;
}
static int mh_len(const char *s) { int n = 0; while (s[n]) n++; return n; }
static int mh_wide(char c) { return c == 'M' || c == 'W'; }
static int mh_text_w(const char *s, int sc)
{
    int w = 0;
    for (; *s; s++) w += ((mh_wide(*s) ? 6 : 5) * sc);
    return w ? w - sc : 0;
}
/* draw text, scale 1 = 4x5 px, scale 2 = 8x10 px. Returns advance in px. */
static int mh_text(u32 *fb, const char *s, int x, int y, int sc, u32 col)
{
    /* M and W get one extra column: 5x5 glyphs stay unambiguous inside the narrow bars. */
    static const u8 MW[2][5] = { {17,27,21,17,17}, {17,17,21,27,17} };
    int cx = x;
    for (; *s; s++) {
        int gi = mh_ci(*s);
        int wide = mh_wide(*s), gw = wide ? 5 : 4;
        if (gi >= 0) {
            const u8 *g = MH_GLYPH[gi];
            for (int r = 0; r < 5; r++) for (int c = 0; c < gw; c++) if ((wide ? MW[*s == 'W'][r] : g[r]) & (1u << (gw - 1 - c))) {
                for (int dy = 0; dy < sc; dy++) {
                    int yy = y + r * sc + dy; if (yy < 0 || yy >= MH_H) continue;
                    u32 *row = fb + (u32)yy * MH_STRIDE;
                    for (int dx = 0; dx < sc; dx++) { int xx = cx + c * sc + dx; if (xx >= 0 && xx < MH_W) row[xx] = col; }
                }
            }
        }
        cx += (gw + 1) * sc;
    }
    return cx - x;
}
static void mh_text_c(u32 *fb, const char *s, int xc, int y, int sc, u32 col)
{
    int w = mh_text_w(s, sc);
    mh_text(fb, s, xc - w / 2, y, sc, col);
}
static void mh_fill(u32 *fb, int x, int y, int w, int h, u32 col)
{
    if (x < 0) { w += x; x = 0; } if (y < 0) { h += y; y = 0; }
    if (x + w > MH_W) w = MH_W - x; if (y + h > MH_H) h = MH_H - y;
    for (int yy = y; yy < y + h; yy++) { u32 *row = fb + (u32)yy * MH_STRIDE; for (int xx = x; xx < x + w; xx++) row[xx] = col; }
}
static void mh_puts(char *d, const char *s)
{
    int i = 0; while (s[i] && i < 15) { d[i] = s[i]; i++; } d[i] = 0;
}
static void mh_num(char *d, u32 v)
{
    char t[11]; int n = 0;
    do { t[n++] = (char)('0' + v % 10u); v /= 10u; } while (v && n < 10);
    int k = 0; while (n > 0) d[k++] = t[--n]; d[k] = 0;
}
static void mh_upper(char *d, const char *s) { int i = 0; for (; s[i] && i < 15; i++) d[i] = (s[i] >= 'a' && s[i] <= 'z') ? (char)(s[i] - 'a' + 'A') : s[i]; d[i] = 0; }

/* ---------------- state -> short label text ---------------- */
static void mh_state_read(char *mode, char *focus, char *area, char *qual, char *wb, char *meter,
                          char *tv, char *av, char *iso, int *ev3, int *bat, u32 *shots)
{
    int md = st_mode();
    if (md == ST_MODE_P) mh_puts(mode, "P");
    else if (md == ST_MODE_A) mh_puts(mode, "A");
    else if (md == ST_MODE_S) mh_puts(mode, "S");
    else if (md == ST_MODE_M) mh_puts(mode, "M");
    else if (md == 0x16) mh_puts(mode, "IA");
    else if (md == 0x27) mh_puts(mode, "MOV");
    else mh_puts(mode, "A");

    int fm = st_focus_mode();
    mh_puts(focus, fm == ST_FOCUS_MF ? "MF" : fm == ST_FOCUS_AFC ? "AFC" : fm == ST_FOCUS_AFF ? "AFF" : "AFS");
    int ar = st_af_area_raw();
    mh_puts(area, ar == 0 ? "FACE" : ar == 2 ? "TRK" : ar == 7 ? "49A" : ar == 8 ? "CUST" : ar == 4 ? "PIN" : "1A");
    int q = st_quality_raw();
    mh_puts(qual, q == 3 ? "RAW" : (q == 4 || q == 5) ? "R+J" : "JPG");
    int w = st_wb_mode_raw();
    mh_puts(wb, w == 0 ? "AWB" : w == 1 ? "DAY" : w == 2 ? "CLD" : w == 3 ? "SHD" : w == 5 ? "INC" : w == 6 ? "FLS" :
                (w >= 9 && w <= 12) ? "WB1" : w == 13 ? "KELV" : "WB");
    int me = st_metering_raw();
    mh_puts(meter, me == 1 ? "MULT" : me == 2 ? "CENT" : me == 0 ? "SPOT" : "MTR");

    char tmp[16];
    st_fmt_shutter(tmp, st_tv_apex256()); mh_upper(tv, tmp);
    for (int i = 0; tv[i]; i++) if (tv[i] == '"') tv[i] = 'S';
    st_fmt_aperture(tmp, st_av_apex256()); mh_upper(av, tmp);
    int raw = st_iso_index_raw();
    if (raw <= 1) mh_puts(iso, "AUTO");
    else {
        static const u16 isos[25] = {100,125,160,200,250,320,400,500,640,800,1000,1250,1600,2000,2500,3200,4000,5000,6400,8000,10000,12800,16000,20000,25600};
        int idx = raw >= 5 && raw <= 24 ? raw - 5 : raw == 26 ? 20 : raw == 28 ? 21 : raw == 29 ? 22 : raw == 30 ? 23 : raw == 32 ? 24 : 15;
        mh_num(iso, isos[idx]);
    }
    int e = st_ec_thirds(); if (e > 15) e = 15; if (e < -15) e = -15; *ev3 = e;
    int b = p_battery_pct(); if (b < 0) b = 0; if (b > 100) b = 100; *bat = b;
    int sh = st_shots_left(); *shots = sh >= 9999 ? 9999u : sh < 0 ? 0u : (u32)sh;
}

/* ---------------- glyphs / icons ---------------- */
static void mh_mode_badge(u32 *fb, int cy, const char *mode)
{
    int cx = 20, R = 13, r = 10;
    for (int y = cy - R; y <= cy + R; y++) for (int x = cx - R; x <= cx + R; x++) {
        int dx = x - cx, dy = y - cy, d = dx * dx + dy * dy;
        if (d <= R * R && d >= r * r) fb[(u32)y * MH_STRIDE + (u32)x] = MH_ORANGE;
    }
    if (mh_len(mode) <= 1) mh_text_c(fb, mode, cx, cy - 5, 2, MH_WHITE);
    else mh_text_c(fb, mode, cx, cy - 3, 1, MH_WHITE);
}
/* small lightning bolt in the left bar */
static void mh_flash(u32 *fb, int x, int y, u32 col)
{
    static const u8 b[7] = {2, 4, 8, 31, 2, 4, 8};
    for (int r = 0; r < 7; r++) for (int c = 0; c < 5; c++) if (b[r] & (16u >> c)) {
        fb[(u32)(y + r) * MH_STRIDE + (u32)(x + c * 2)] = col;
        fb[(u32)(y + r) * MH_STRIDE + (u32)(x + c * 2 + 1)] = col;
    }
}
static void mh_ev_scale(u32 *fb, int ev3)
{
    int rx = 700, tick_x = 705, top = 48, pitch = 6;
    mh_text_c(fb, "+", rx, 37, 1, MH_DIM);
    for (int i = 0; i <= 12; i++) {
        int ty = top + i * pitch, zero = i == 6, major = (i % 3) == 0;
        int lw = zero ? 19 : major ? 12 : 6, lh = major ? 2 : 1;
        mh_fill(fb, tick_x - lw / 2, ty - (lh / 2), lw, lh, zero ? MH_WHITE : major ? MH_SUB : MH_DIM);
    }
    mh_text_c(fb, "-", rx, top + 12 * pitch + 1, 1, MH_DIM);
    int cl = ev3; if (cl > 6) cl = 6; if (cl < -6) cl = -6;
    int iy = top + (6 - cl) * pitch;
    mh_fill(fb, rx - 14, iy - 1, 5, 3, ev3 == 0 ? MH_WHITE : MH_ORANGE);
    char eb[8]; int a = ev3 < 0 ? -ev3 : ev3;
    if (ev3 == 0) { mh_puts(eb, "0.0"); }
    else {
        eb[0] = ev3 > 0 ? '+' : '-';
        eb[1] = (char)('0' + a / 3); int rem = a % 3; eb[2] = '.'; eb[3] = rem == 0 ? '0' : rem == 1 ? '3' : '7'; eb[4] = 0;
    }
    mh_text_c(fb, eb, rx, 132, 2, ev3 == 0 ? MH_SUB : MH_ORANGE);
}
static void mh_battery(u32 *fb, int pct)
{
    int x = 684, y = 7, w = 28, h = 11;
    for (int i = 0; i < w; i++) { fb[(u32)y * MH_STRIDE + (u32)(x + i)] = MH_SUB; fb[(u32)(y + h - 1) * MH_STRIDE + (u32)(x + i)] = MH_SUB; }
    for (int j = 0; j < h; j++) { fb[(u32)(y + j) * MH_STRIDE + (u32)x] = MH_SUB; fb[(u32)(y + j) * MH_STRIDE + (u32)(x + w - 1)] = MH_SUB; }
    mh_fill(fb, x + w, y + 3, 2, 5, MH_SUB);
    int fill = (pct * (w - 4)) / 100;
    mh_fill(fb, x + 2, y + 2, fill, h - 4, pct <= 20 ? MH_RED : MH_GREEN);
    char b[8]; b[0] = (char)('0' + (pct / 100) % 10); if (pct < 100) { b[0] = (char)('0' + (pct / 10) % 10); b[1] = (char)('0' + pct % 10); b[2] = '%'; b[3] = 0; } else { b[1] = '0'; b[2] = '0'; b[3] = '%'; b[4] = 0; }
    if (pct < 10) { b[0] = (char)('0' + pct); b[1] = '%'; b[2] = 0; }
    mh_text_c(fb, b, 700, 23, 1, pct <= 20 ? MH_RED : MH_SUB);
}

int minihud_want(void)
{
    int st = hud_style();
    if (!st) return 0;
    if (st & (HUD_ST_MOVIE | HUD_ST_REC | HUD_ST_INFO_OFF | HUD_ST_LVF | HUD_ST_VF_STYLE)) return 0;
    if (ST_R16(ST_S2 + 0x67c) != 0x100) return 0;
    return 1;
}

void minihud_render(u32 fbaddr)
{
    if (fbaddr != 0x0564cd00u && fbaddr != 0x059d0d00u) return;
    u32 *fb = (u32 *)fbaddr;
    char mode[16], focus[16], area[16], qual[16], wb[16], meter[16], tv[16], av[16], iso[16];
    int ev3, bat; u32 shots;
    mh_state_read(mode, focus, area, qual, wb, meter, tv, av, iso, &ev3, &bat, &shots);
    /* Transparent centre: only the UI plane is cleared; hardware planes A/B/C stay native. */
    for (int y = 0; y < MH_H; y++) {
        int keep = (y >= MH_KEEP_Y0 && y < MH_KEEP_Y1);
        u32 *row = fb + (u32)y * MH_STRIDE;
        int clearw = keep ? 672 : MH_W;
        for (int x = 0; x < clearw; x++) row[x] = 0;
        for (int x = 0; x < MH_BAR; x++) row[x] = MH_BLACK;
        if (!keep) for (int x = MH_RX; x < MH_W; x++) row[x] = MH_BLACK;
    }
    /* right bar top */
    mh_battery(fb, bat);
    mh_ev_scale(fb, ev3);
    /* right bar bottom (outside native touch tabs) */
    mh_text_c(fb, "SHOTS", 700, 451, 1, MH_DIM);
    char sh[12]; if (shots >= 9999u) mh_puts(sh, "9999"); else mh_num(sh, shots);
    mh_text_c(fb, sh, 700, 461, 2, MH_SUB);

    /* left bar: mode + camera status */
    mh_mode_badge(fb, 16, mode);
    mh_text_c(fb, "LUT", 20, 34, 1, (cfg.lut || cfg.look) ? MH_GOLD : MH_DIM);
    mh_text_c(fb, focus, 20, 44, 2, st_focus_mode() == ST_FOCUS_MF ? MH_AMBER : MH_WHITE);
    mh_text_c(fb, area, 20, 59, 2, MH_SUB);
    mh_text_c(fb, qual, 20, 74, 2, MH_SUB);
    mh_text_c(fb, wb, 20, 89, 2, MH_SUB);
    mh_text_c(fb, meter, 20, 104, 2, MH_SUB);
    mh_flash(fb, 15, 120, MH_SUB);
    mh_fill(fb, 4, 136, 32, 1, MH_RGBA(232,194,102,90));

    /* compact exposure row: Tv / Av / ISO, moved out of the picture and made much smaller */
    int sc = mh_len(tv) <= 4 ? 2 : 1;
    mh_text_c(fb, tv, 20, 143, sc, MH_WHITE);
    sc = mh_len(av) <= 4 ? 2 : 1;
    mh_text_c(fb, av, 20, 161, sc, MH_WHITE);
    mh_text_c(fb, "ISO", 20, 178, 1, MH_DIM);
    sc = mh_len(iso) <= 4 ? 2 : 1;
    mh_text_c(fb, iso, 20, 187, sc, MH_GOLD);

    /* flush the visible rows (all 45 cache lines; the preserved right strip shares no written line) */
    for (int y = 0; y < MH_H; y++) {
        int keep = (y >= MH_KEEP_Y0 && y < MH_KEEP_Y1);
        dcache_clean(fb + (u32)y * MH_STRIDE, keep ? 2688u : 2880u);
    }
}
