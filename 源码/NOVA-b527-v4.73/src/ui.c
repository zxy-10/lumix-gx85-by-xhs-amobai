/* NOVA design system and shared widgets: ports of the M-Film film OS (fos_ui.c, fos_pages.c) to NOVA's renderer. */
#include "ui.h"
#include "i18n.h"
#include "can.h"
#include "filmdb.h"
#include "menu.h"
u32 C_BG, C_PANEL, C_PANEL_HI, C_LINE, C_TEXT, C_TEXT2, C_TEXT3, C_ACCENT, C_ACCENT2, C_RED, C_CARD, C_ROW, C_SEP, C_KEY, C_DOTOFF, C_SEL;
static int light_mode;
static u32 surface_a = 255;
u32 ui_gray(int l) { if (light_mode) l = 255 - l; return can_ramp(R_GRAY, l); }
static u32 mixc(u32 a, u32 b, int f) { u32 r = 0; for (int s = 0; s < 24; s += 8) { int ca = (a >> s) & 255, cb = (b >> s) & 255; r |= (u32)(ca + (cb - ca) * f / 256) << s; } return r | 0xff000000u; }
void ui_theme(u32 acc)
{
    if ((acc & 0xffffff) == 0xffc400 || !acc) { C_ACCENT = can_ramp(R_AMBER, 186); C_ACCENT2 = can_ramp(R_AMBER, 120); }
    else { C_ACCENT = acc | 0xff000000u; C_ACCENT2 = mixc(can_ramp(R_GRAY, 6), acc, 165); }
    /* b483: the cursor-selected row is a very dark, slightly theme-tinted block so it stands out
     * clearly against every light background; theme accent stays for dots, pills, chips and buttons. */
    /* One clear selected colour on every theme: the theme accent itself (light ink on it). */
    u32 sel = C_ACCENT;
    if (surface_a < 255u) sel = RGB(236,240,248);
    C_SEL = (sel & 0xffffffu) | surface_a << 24;
}
static void ui_base_colors(void)
{
    /* Dark / Black theme: cool graphite steps so raised cards and focus surfaces read clearly.
     * Light themes replace every one of these above except the shared red and dot-off. */
    C_BG = RGB(13,15,21); C_PANEL = RGB(31,35,47); C_PANEL_HI = RGB(43,49,65); C_LINE = RGB(61,69,88); C_TEXT = RGB(242,244,249); C_TEXT2 = RGB(176,184,201); C_TEXT3 = RGB(127,139,159);
    C_RED = can_ramp(R_RED, 150); C_CARD = RGB(23,26,36); C_ROW = RGB(39,44,58); C_SEP = RGB(45,52,68); C_KEY = RGB(108,120,144); C_DOTOFF = ui_gray(46);
}
void ui_init(void)
{
    light_mode = 0; ui_base_colors();
    ui_theme(0);
}
/* b478: a light theme inverts the grey scale (so cards, pills, selected rows and text all keep
 * their intended contrast) and tints the blocks with the theme's background/colour. */
void ui_set_light(int on, u32 bg, u32 card, u32 accent)
{
    light_mode = on; ui_base_colors();
    if (on) {
        C_BG = bg; C_CARD = card;
        C_PANEL = mixc(card, bg, 100); C_PANEL_HI = mixc(C_PANEL, accent, 64);
        C_ROW = mixc(card, accent, 32);
        C_TEXT = ui_gray(240); C_TEXT2 = ui_gray(185); C_TEXT3 = ui_gray(158);
        C_LINE = mixc(card, C_TEXT, 146); C_SEP = mixc(card, C_TEXT, 104);   /* softer borders / separators, still visible on cards */
        C_KEY = mixc(C_ACCENT, C_TEXT3, 120);   /* themed keycap/scroll outlines instead of neutral grey */
    }
    ui_theme(accent);
    T.text = C_TEXT; T.dim = C_TEXT3; T.line = C_LINE; T.row = C_CARD; T.row_sel = C_ROW;
    T.accent = accent; T.accent_text = ui_gray(14);
}
u32 ui_bg_alpha(void) { u32 a = T.bg >> 24; return a < 140 ? 140 : a; }
/* With a card wallpaper only the selected row is glass; opaque cards are much cheaper to paint. */
void ui_surface_alpha(u32 a)
{
    if (a > 255u) a = 255u;
    surface_a = a;
    if (a < 255u) C_SEL = (RGB(236,240,248) & 0xffffffu) | a << 24;
    else ui_theme(T.accent);
    T.row = C_CARD; T.row_sel = C_SEL;
}
u32 ui_sel_ink(void) { return surface_a < 255u ? can_ramp(R_GRAY, 16) : ui_gray(16); }
u32 ui_sel_bar(void) { return surface_a < 255u ? C_ACCENT : ui_gray(20); }
int ui_glass(void) { return surface_a < 255u; }
/* ---- animation (fos_ui.c, in fixed point) ---- */
int spring_step(spring *s, int target, int dt, int hz100, int zeta100)
{
    int w = 6434 * hz100 / 100;                             /* 2 pi hz, 1/1024 */
    long long w2 = (long long)w * w; int dmp = 2 * zeta100 * w / 100;   /* 1/2^20, 1/1024 */
    /* A long list jump can be tens of thousands of 16.16 px. The fixed-point velocity cannot carry that: the
     * acceleration term alone overflowed and the spring stopped half way or kept bouncing. Start anything beyond
     * 2,048 px from the cut-off point instead; no visible motion is lost at that distance and every other spring
     * is far below it. Also clamp one integration step's velocity change. */
    if ((long long)target - s->x > (1 << 27)) { s->x = target - (1 << 27); s->v = 0; }
    else if ((long long)target - s->x < -(1 << 27)) { s->x = target + (1 << 27); s->v = 0; }
    while (dt > 0) {
        int h = dt > 8 ? 8 : dt, hk = h * 65536 / 1000;      /* step in seconds, 1/65536 */
        long long a = ((w2 * (long long)(target - s->x)) >> 20) - (((long long)dmp * s->v) >> 10);
        long long dv = (a * hk) >> 16;
        if (dv > (1 << 30)) dv = 1 << 30; else if (dv < -(1 << 30)) dv = -(1 << 30);
        s->v += (int)dv;
        s->x += (int)(((long long)s->v * hk) >> 16);
        dt -= 8;
    }
    int d = target - s->x;
    if (d < 100 && d > -100 && s->v < 1300 && s->v > -1300) { s->x = target; s->v = 0; return 0; }
    return 1;
}
int clamp12(int num, int den) { if (den <= 0) return 4096; if (num <= 0) return 0; if (num >= den) return 4096; if (num < 500000) return num * 4096 / den; return num / (den >> 12 ? den >> 12 : 1); }
int ease_out(int t) { if (t <= 0) return 0; if (t >= 4096) return 4096; int u = 4096 - t; return 4096 - (((u * u) >> 12) * u >> 12); }
int ease_in_out(int t)
{
    if (t <= 0) return 0; if (t >= 4096) return 4096;
    if (t < 2048) return ((4 * ((t * t) >> 12)) * t) >> 12;
    int u = 8192 - 2 * t; return 4096 - (((((u * u) >> 12) * u) >> 12) >> 1);
}
/* ---- status bar ---- */
void ui_wordmark(int x, int cy)
{
    for (int i = 0; i < 6; i++) {
        int a = i * 65536 / 6 + 3000, b = a + 65536 / 6;
        g_line8(x * 256 + g_cos(a) * 7 / 16, cy * 256 + g_sin(a) * 7 / 16, x * 256 + g_cos(b) * 7 / 16, cy * 256 + g_sin(b) * 7 / 16, 400, C_ACCENT);
    }
}
static int battery(int rx, int y)
{
    int bars = p_battery_bars(); if (bars < 0) return 0;
    int pct = bars >= 3 ? 100 : bars * 33; u32 c = pct <= 10 ? C_RED : pct <= 33 ? C_ACCENT : C_TEXT2; int x = rx - 25;
    g_rframe(x, y, 22, 12, 3, 1, ui_gray(120)); g_fill(x + 22, y + 4, 2, 4, ui_gray(120));
    int w = pct <= 0 ? 0 : 2 + pct * 16 / 100; if (w) g_rrect(x + 2, y + 2, w, 8, 1, c);
    return 25 + 16;
}
void ui_status_bar(const char *title, int back, int close, const char *pill, int pill_red)
{
    int y = 24, x0 = 26;
    if (back) { g_rrect(8, 5, 40, 26, 13, C_PANEL); ui_chev(26, 18, 2, C_TEXT2); x0 = 70; }
    ui_wordmark(x0, 18);
    int x = g_textb(&F_XS, x0 + 16, y, "NOVA", C_TEXT2, 40) + x0 + 16;
    if (title && *title) { g_fill(x + 12, 12, 1, 14, C_LINE); g_textb(&F_XS, x + 25, y, title, C_TEXT3, 40); }
    char clock[24]; clock[0] = 0; p_state_text(5, clock);
    int rx = SCR_W - 24;
    if (close) { g_rrect(rx - 34, 5, 34, 26, 13, C_PANEL);
        g_line8((rx - 22) * 256, 13 * 256, (rx - 12) * 256, 23 * 256, 420, C_TEXT2); g_line8((rx - 12) * 256, 13 * 256, (rx - 22) * 256, 23 * 256, 420, C_TEXT2); rx -= 50; }
    rx -= battery(rx, y - 12);
    if (clock[0]) rx -= g_textb_r(&F_MDB, rx, y + 1, clock, C_TEXT, 0) + 18;
    if (pill && *pill) {
        int w = g_textb_w(&F_XS, pill, 16); if (w > 220) w = 220;
        g_rrect(rx - w - 24, 9, w + 24, 20, 10, C_PANEL);
        g_disc((rx - w - 14) * 256, 19 * 256, 3 * 256, pill_red ? C_RED : C_ACCENT);
        g_textb_fit(&F_XS, rx - w - 6, y - 1, pill, C_TEXT2, 16, 220);
    }
}
/* ---- keycaps and hints ---- */
int ui_keycap_w(const char *k) { int a = k[0] == '<' || k[0] == '^' || k[0] == '>' || k[0] == 'v'; if (a && (!k[1] || k[1] == '>' || k[1] == 'v')) return k[1] ? 34 : 22; return g_textb_w(&F_XS, k, 16) + 14; }
int ui_keycap(int x, int base, const char *k)
{
    int w = ui_keycap_w(k);
    g_rframe(x, base - 15, w, 20, 6, 1, C_KEY);
    int arrow = (k[0] == '<' || k[0] == '^' || k[0] == '>' || k[0] == 'v') && (!k[1] || k[1] == '>' || k[1] == 'v');
    if (arrow) {
        int vert = k[0] == '^' || k[0] == 'v', d0 = k[0] == '<' ? 2 : k[0] == '>' ? 0 : k[0] == '^' ? 3 : 1;
        if (k[1]) { g_tri(x + 11, base - 5, 7, vert ? 3 : 2, C_TEXT2); g_tri(x + 23, base - 5, 7, vert ? 1 : 0, C_TEXT2); }
        else g_tri(x + 11, base - 5, 7, d0, C_TEXT2);
        return w;
    }
    g_textb(&F_XS, x + 7, base - 1, k, C_TEXT2, 16);
    return w;
}
static struct { int x0, x1; u32 bits; } hit[8]; static int nhit;
void ui_hints(const hint *h, int n)
{
    { int r0, r1; if (g_rows(&r0, &r1) && (r1 <= HINTS_Y - 26 || r0 >= HINTS_Y + 44)) return; }   /* b75: not this band -- skip the width measuring too, not just the drawing */
    int base = HINTS_Y + 23, need = 0;
    for (int i = 0; i < n; i++) need += ui_keycap_w(h[i].key) + 8 + g_textb_w(&F_SM, h[i].label, 0);
    int gap = 20, room = SCR_W - 48 - need; if (n > 1 && room < gap * (n - 1)) gap = room / (n - 1); if (gap < 8) gap = 8;
    int x = 24; nhit = 0;
    for (int i = 0; i < n && i < 8; i++) {
        int x0 = x; x += ui_keycap(x, base, h[i].key) + 8;
        x += g_textb(&F_SM, x, base - 1, h[i].label, C_TEXT2, 0);
        hit[nhit].x0 = x0 - gap / 2; hit[nhit].x1 = x + gap / 2; hit[nhit].bits = h[i].bits; nhit++; x += gap;
    }
}
int ui_hint_hit(int x, int y, u32 *bits)
{
    if (y < HINTS_Y - 6) return 0;
    for (int i = 0; i < nhit; i++) if (x >= hit[i].x0 && x < hit[i].x1 && hit[i].bits) { *bits = hit[i].bits; return 1; }
    return 0;
}
void ui_dots(int x, int y, int n, int filled, u32 on) { for (int i = 0; i < n; i++) g_rrect(x + i * 13, y, 10, 4, 2, i < filled ? on : C_DOTOFF); }
void ui_row_highlight(int x, int w, int y, int h) { g_rrect(x, y, w, h, 14, C_SEL); g_rrect(x, y + 9, 5, h - 18, 2, ui_sel_bar()); }
void ui_chev(int x, int cy, int dir, u32 c) { g_tri(x, cy, 8, dir, c); }
void ui_toggle(int rx, int cy, int k)
{
    int w = 44, h = 24, x = rx - w, y = cy - h / 2;
    u32 on = can_ramp(R_AMBER, 40 + k * 146 / 4096), off = C_SEP;
    if ((C_ACCENT & 0xffffff) != (can_ramp(R_AMBER, 186) & 0xffffff)) on = mixc(ui_gray(30), C_ACCENT, 60 + k * 196 / 4096);
    g_rrect(x, y, w, h, h / 2, k > 2048 ? on : off);
    g_disc((x + 12 + k * (w - 24) / 4096) * 256, cy * 256, 9 * 256, ui_gray(244));
}
void ui_slider(int x0, int w, int cy, int k, int zero, int ticks, int selected)
{
    g_fill(x0, cy, w, 2, C_LINE);
    if (ticks > 0) for (int i = 0; i <= ticks; i++) { int x = x0 + i * w / ticks, big = zero > 0 && x == x0 + zero * w / 4096; g_fill(x, cy - (big ? 6 : 3), 1, big ? 13 : 7, big ? C_TEXT3 : C_SEP); }
    int kx = x0 + k * w / 4096, mid = x0 + zero * w / 4096;
    if (kx != mid) g_fill(kx < mid ? kx : mid, cy, kx < mid ? mid - kx : kx - mid, 2, selected ? C_ACCENT : C_ACCENT2);
    g_disc(kx * 256 + 128, cy * 256 + 128, 8 * 256, selected ? ui_gray(244) : ui_gray(170));
}
/* ---- the film OS's own line icons (fos_ui.c ui_icon), plus LUT and info ---- */
void ui_icon(int kind, int cx, int cy, u32 c)
{
    int X = cx * 256, Y = cy * 256, w = 2 * 256;
    switch (kind) {
    case ICON_FILM: g_rframe(cx - 8, cy - 10, 13, 21, 3, 2, c); g_fill(cx - 5, cy - 13, 7, 3, c); g_rrect(cx + 5, cy - 4, 8, 9, 1, c); break;
    case ICON_ROLL: g_rframe(cx - 12, cy - 9, 24, 18, 2, 2, c); for (int i = 0; i < 4; i++) { g_fill(cx - 9 + i * 6, cy - 7, 3, 2, c); g_fill(cx - 9 + i * 6, cy + 5, 3, 2, c); } g_fill(cx - 1, cy - 4, 2, 8, c); break;
    case ICON_FINDER: g_rframe(cx - 12, cy - 9, 24, 18, 2, 2, c); g_ring(X, Y, 5 * 256, w, c); g_line8(X - 5 * 256, Y, X + 5 * 256, Y, 300, c); break;
    case ICON_LENS: for (int i = 0; i < 6; i++) { int t = i * 65536 / 6 + 4000;
        g_line8(X + g_cos(t) * 11 / 16, Y + g_sin(t) * 11 / 16, X + g_cos(t + 65536 / 6) * 11 / 16, Y + g_sin(t + 65536 / 6) * 11 / 16, w, c);
        g_line8(X + g_cos(t) * 11 / 16, Y + g_sin(t) * 11 / 16, X + g_cos(t + 65536 / 3) * 5 / 16, Y + g_sin(t + 65536 / 3) * 5 / 16, 350, c); } break;
    case ICON_PRINTS: g_fill(cx - 13, cy - 11, 2, 14, c); g_fill(cx - 13, cy - 11, 18, 2, c); g_rframe(cx - 8, cy - 6, 21, 16, 2, 2, c); g_tri(cx + 1, cy + 5, 7, 3, c); g_disc((cx + 8) * 256, (cy - 1) * 256, 2 * 256, c); break;
    case ICON_SYSTEM: g_ring(X, Y, 7 * 256, 3 * 256, c); for (int i = 0; i < 8; i++) { int t = i * 65536 / 8; g_line8(X + g_cos(t) * 8 / 16, Y + g_sin(t) * 8 / 16, X + g_cos(t) * 12 / 16, Y + g_sin(t) * 12 / 16, 3 * 256, c); } break;
    case ICON_LUT:      /* a 3D table: a cube in outline with its lattice */
        { int s = 9, d = 5; g_rframe(cx - s - 2, cy - s + 3, 2 * s, 2 * s, 2, 2, c);
          g_line8((cx - s - 1) * 256, (cy - s + 4) * 256, (cx - s - 1 + d) * 256, (cy - s + 4 - d) * 256, 450, c);
          g_line8((cx + s - 3) * 256, (cy - s + 4) * 256, (cx + s - 3 + d) * 256, (cy - s + 4 - d) * 256, 450, c);
          g_line8((cx + s - 3) * 256, (cy + s + 2) * 256, (cx + s - 3 + d) * 256, (cy + s + 2 - d) * 256, 450, c);
          g_line8((cx - s - 1 + d) * 256, (cy - s - 1) * 256, (cx + s - 3 + d) * 256, (cy - s - 1) * 256, 450, c);
          g_line8((cx + s + 2) * 256, (cy - s - 1) * 256, (cx + s + 2) * 256, (cy + s - 3) * 256, 450, c);
          g_fill(cx - 2, cy - s + 4, 1, 2 * s - 2, c); g_fill(cx - s - 1, cy + 3, 2 * s - 2, 1, c); } break;
    case ICON_INFO: g_ring(X, Y, 10 * 256, 2 * 256, c); g_fill(cx - 1, cy - 2, 2, 8, c); g_disc(X, Y - 5 * 256, 300, c); break;
    }
}
/* word-wrapped text, y = first baseline; returns the lines used.
 * b52: a paged variant. skip lines are laid out but not drawn, so a caller with a fixed box can show page N of the
 * same paragraph. The return value is the last line index reached; when that page ended with a fitted (clipped) line
 * -- i.e. there is more text after it -- the value comes back negative so the caller knows to offer another page. */
int ui_wrap_from(const font *f, const char *s, int x, int y, int w, int lh, u32 c, int centre, int maxlines, int skip)
{
    char line[96]; int n = 0, lines = 0, drawn = 0;
    if (!s || maxlines <= 0 || skip < 0) return 0;
    { int r0, r1; if (g_rows(&r0, &r1) && (y + maxlines * lh < r0 || y - lh > r1)) return 0; }   /* b30: whole block outside this band */
    s = tr(s);                                                          /* phase 4: wrap the translation, not the English */
    while (*s && drawn < maxlines) {
        const char *e = s; while (*e && *e != ' ') e++;
        char t[96]; int k = 0; for (int i = 0; i < n; i++) t[k++] = line[i]; if (n) t[k++] = ' '; for (int i = 0; i < (int)(e - s) && k < 94; i++) t[k++] = s[i]; t[k] = 0;
        if (n && g_textb_w(f, t, 0) > w) {
            line[n] = 0;
            if (drawn == maxlines - 1) { for (int i = 0; i < k && i < 94; i++) line[i] = t[i]; line[k] = 0;
                if (lines >= skip) { if (centre) g_textb_cfit(f, x + w / 2, y + (lines - skip) * lh, line, c, 0, w); else g_textb_fit(f, x, y + (lines - skip) * lh, line, c, 0, w); }
                return -(lines + 1); }
            if (lines >= skip) { if (centre) g_textb_c(f, x + w / 2, y + (lines - skip) * lh, line, c, 0); else g_textb(f, x, y + (lines - skip) * lh, line, c, 0); drawn++; }
            lines++; n = 0; continue;
        }
        if (!n && g_textb_w(f, t, 0) > w) {
            /* b52: the Chinese help text has clauses with no spaces inside them, so a whole sentence arrives here as
             * one "word" wider than the line and used to be drawn clipped at the card edge. Break inside it at a
             * character edge instead -- a Chinese line may break between any two characters. */
            int m = 0;
            while (m < k) {
                unsigned char b0 = (unsigned char)s[m];
                int cw = (b0 & 0xF0) == 0xE0 ? 3 : (b0 & 0xE0) == 0xC0 ? 2 : 1;
                if (m + cw > k) break;
                char u[96]; int q = 0; for (int i = 0; i < m + cw && q < 94; i++) u[q++] = s[i]; u[q] = 0;
                if (g_textb_w(f, u, 0) > w) break;
                m += cw;
            }
            if (!m) { unsigned char b0 = (unsigned char)s[0]; m = (b0 & 0xF0) == 0xE0 ? 3 : (b0 & 0xE0) == 0xC0 ? 2 : 1; if (m > k) m = k; }
            char u[96]; int q = 0; for (int i = 0; i < m && q < 94; i++) u[q++] = s[i]; u[q] = 0;
            if (drawn == maxlines - 1) { if (centre) g_textb_cfit(f, x + w / 2, y + (lines - skip) * lh, u, c, 0, w); else g_textb_fit(f, x, y + (lines - skip) * lh, u, c, 0, w); return -(lines + 1); }
            if (lines >= skip) { if (centre) g_textb_c(f, x + w / 2, y + (lines - skip) * lh, u, c, 0); else g_textb(f, x, y + (lines - skip) * lh, u, c, 0); drawn++; }
            lines++; s += m; n = 0; continue;
        }
        for (int i = 0; i < k; i++) line[i] = t[i]; n = k; s = *e ? e + 1 : e;
    }
    if (n && drawn < maxlines) { line[n] = 0; if (lines >= skip) { if (centre) g_textb_cfit(f, x + w / 2, y + (lines - skip) * lh, line, c, 0, w); else g_textb_fit(f, x, y + (lines - skip) * lh, line, c, 0, w); } lines++; }
    return lines;
}
int ui_wrap(const font *f, const char *s, int x, int y, int w, int lh, u32 c, int centre, int maxlines)
{ int r = ui_wrap_from(f, s, x, y, w, lh, c, centre, maxlines, 0); return r < 0 ? maxlines : r; }

/* b499: right-card help layout. The old wrapper filled lines greedily and left one dense paragraph.
 * This one splits the text at sentence/point boundaries (。；！？, ". " and "; "), balances each point's
 * lines around the same width, centres every line, puts a small gap between points and centres the
 * whole block in the card area. All help text in the right card goes through it. */
#define UH_MAX 40
#define UH_GAP 6
typedef struct { unsigned short off; unsigned char len, gap; unsigned short w; } uh_line;
static struct { const font *f; const char *s; int w, n; unsigned h; uh_line ln[UH_MAX]; } uh;
static unsigned uh_hash(const char *s) { unsigned h = 2166136261u; while (*s) { h ^= (unsigned char)*s++; h *= 16777619u; } return h; }
static int uh_clen(const char *s) { unsigned char c = (unsigned char)*s; return c >= 0xf0 ? 4 : c >= 0xe0 ? 3 : c >= 0xc0 ? 2 : 1; }
static unsigned uh_cp(const char *s)
{
    const unsigned char *p = (const unsigned char *)s;
    if (p[0] < 0xc0) return p[0];
    if (p[0] < 0xe0) return ((unsigned)(p[0] & 31) << 6) | (p[1] & 63);
    if (p[0] < 0xf0) return ((unsigned)(p[0] & 15) << 12) | ((unsigned)(p[1] & 63) << 6) | (p[2] & 63);
    return ((unsigned)(p[0] & 7) << 18) | ((unsigned)(p[1] & 63) << 12) | ((unsigned)(p[2] & 63) << 6) | (p[3] & 63);
}
static int uh_prev(const char *s, int p, int e) { int k = e - 1; while (k > p && ((unsigned char)s[k] & 0xc0) == 0x80) k--; return k; }
static int uh_alnum(unsigned char c) { return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'); }
/* Characters that keep an ASCII token together for line breaking: file names, LUT names, 0x..., L.Monochrome, B&W. */
static int uh_wordch(unsigned char c) { return uh_alnum(c) || c == '_' || c == '.' || c == '\\' || c == '/' || c == '-' || c == '+' || c == '*' || c == '%' || c == '#' || c == '@' || c == '=' || c == '~' || c == '&' || c == '\'' || c == '"' || c == ':'; }
static int uh_closing(const char *s)
{
    unsigned c = uh_cp(s);
    return c == ',' || c == '.' || c == ';' || c == ':' || c == '!' || c == '?' || c == ')' || c == ']' || c == '}' ||
           c == 0xFF0C || c == 0x3002 || c == 0x3001 || c == 0xFF1B || c == 0xFF1A || c == 0xFF01 || c == 0xFF1F ||
           c == 0xFF09 || c == 0x300B || c == 0x300D || c == 0x300F || c == 0x3009;
}
static int uh_close_at(const char *s, int i)
{
    if (!uh_closing(s + i)) return 0;
    if (s[i] == '.' && uh_wordch((unsigned char)s[i + 1])) return 0;   /* ".cube" / ".GXC" is a name, not a full stop */
    return 1;
}
static int uh_opening(const char *s)
{
    unsigned c = uh_cp(s);
    return c == '(' || c == '[' || c == '{' || c == 0xFF08 || c == 0x300A || c == 0x300C || c == 0x300E || c == 0x3008;
}
static int uh_abbrev(const char *s, int i)
{
    if (i > 0 && s[i - 1] >= '0' && s[i - 1] <= '9') return 1;                                  /* 0.5 */
    if (i >= 3 && s[i - 2] == '.' && ((s[i - 3] == 'e' && s[i - 1] == 'g') || (s[i - 3] == 'i' && s[i - 1] == 'e'))) return 1;  /* e.g. / i.e. */
    if (i >= 2 && s[i - 2] == 'v' && s[i - 1] == 's') return 1;                                 /* vs. */
    if (i >= 2 && s[i - 2] == 'N' && s[i - 1] == 'o') return 1;                                 /* No. */
    return 0;
}
static int uh_end(const char *s, int i)
{
    unsigned c = uh_cp(s + i);
    if (c == '\n' || c == 0x3002 || c == 0xFF1B || c == 0xFF01 || c == 0xFF1F) return 1;
    if (c == ';' || c == '!' || c == '?') return s[i + 1] == ' ' || s[i + 1] == 0 || s[i + 1] == '\n';
    if (c == '.') return (s[i + 1] == ' ' || s[i + 1] == 0 || s[i + 1] == '\n') && !uh_abbrev(s, i);
    return 0;
}
static int uh_w(const font *f, const char *s, int off, int len)
{
    char b[128]; int i;
    if (len > 127) len = 127;
    for (i = 0; i < len; i++) b[i] = s[off + i];
    b[len] = 0;
    return g_textb_w(f, b, 0);
}
static int uh_wrap(const font *f, const char *s, int b0, int b1, int W, int maxw, int gap, uh_line *out, int cap, int *sumw)
{
    int n = 0, p = b0, sum = 0;
    while (p < b1 && n < cap) {
        while (p < b1 && (s[p] == ' ' || s[p] == '\t')) p++;
        if (p >= b1) break;
        int e = p, last_space = -1;
        while (e < b1) {
            int cl = uh_clen(s + e); if (e + cl > b1) break;
            int ne = e + cl;
            int w = uh_w(f, s, p, ne - p);
            if (w > W) { if (e == p) e = ne; break; }
            e = ne;
            if (s[e - 1] == ' ' || s[e - 1] == '\t') last_space = e - 1;
        }
        if (e == p) { int cl = uh_clen(s + p); e = p + cl; if (e > b1) e = b1; }
        int ee;
        if (e < b1) {
            if (uh_wordch((unsigned char)s[e - 1]) && uh_wordch((unsigned char)s[e])) {
                if (last_space > p) e = last_space;
                else {
                    int ts = e; while (ts > p && uh_wordch((unsigned char)s[ts - 1])) ts--;
                    if (ts > p) e = ts;
                    else {
                        int te = e; while (te < b1 && uh_wordch((unsigned char)s[te])) te++;
                        if (uh_w(f, s, p, te - p) <= maxw) e = te;
                        else {
                            /* b520: the token is itself wider than maxw ("spaces/Chinese/underscores").
                             * Break after the last separator inside it so the English word is not cut. */
                            int ts2 = e, brk = -1;
                            while (ts2 > p) {
                                ts2 = uh_prev(s, p, ts2);
                                unsigned char c = (unsigned char)s[ts2];
                                if (c == '/' || c == '\\' || c == '.' || c == '-' || c == '_') { brk = ts2 + 1; break; }
                            }
                            if (brk > p) e = brk;
                        }
                    }
                }
            }
            ee = e;
            while (ee > p && (s[ee - 1] == ' ' || s[ee - 1] == '\t')) ee--;
            if (ee == p) ee = e;
            /* Prefer a line end after a comma / list separator when the line is already at least half
             * full: fewer Chinese words get cut in the middle. */
            int bp = -1;
            for (int k = p; k < ee; ) {
                int cl = uh_clen(s + k); unsigned c = uh_cp(s + k);
                if (c == 0xFF0C || c == 0x3001 || c == 0xFF1B || c == ',' || c == ';') bp = k + cl;
                k += cl;
            }
            if (bp > p && bp < ee && uh_w(f, s, p, bp - p) * 2 >= W) { e = bp; ee = bp; }
            int nx = ee; while (nx < b1 && (s[nx] == ' ' || s[nx] == '\t')) nx++;
            for (int g = 0; g < 3 && nx < b1 && uh_close_at(s, nx); g++) {
                /* Keep the closing mark on this line when it still fits the hard maximum: moving the
                 * break back one character would split an English word ("CUB" -> "CU" + "B,"). */
                int bk = nx; while (bk < b1 && uh_close_at(s, bk)) bk += uh_clen(s + bk);
                if (uh_w(f, s, p, bk - p) <= maxw) { e = bk; ee = bk; break; }
                int pe = uh_prev(s, p, ee); if (pe <= p) break;
                int ts = pe; while (ts > p && uh_wordch((unsigned char)s[ts - 1])) ts--;
                if (ts > p) { ee = ts; e = ts; } else { ee = pe; e = pe; }
                nx = ee; while (nx < b1 && (s[nx] == ' ' || s[nx] == '\t')) nx++;
            }
            for (int g = 0; g < 2 && ee > p + 1; g++) {
                int lc = uh_prev(s, p, ee);
                if (!uh_opening(s + lc)) break;
                ee = lc; e = lc;
            }
            while (ee > p && (s[ee - 1] == ' ' || s[ee - 1] == '\t')) ee--;   /* trim after the bracket moves */
            if (ee == p) ee = e;
        } else {
            ee = e;
            while (ee > p && (s[ee - 1] == ' ' || s[ee - 1] == '\t')) ee--;
            if (ee == p) ee = e;
        }
        int len = ee - p; if (len > 127) len = 127;
        if (len <= 0) break;
        int w = uh_w(f, s, p, len);
        out[n].off = (unsigned short)p; out[n].len = (unsigned char)len;
        out[n].gap = (unsigned char)(n == 0 ? gap : 0); out[n].w = (unsigned short)w;
        sum += w; n++;
        p = e;
    }
    if (sumw) *sumw = sum;
    return n;
}
static void uh_block(const font *f, const char *s, int b0, int b1, int W, int gap)
{
    uh_line a[UH_MAX], b[UH_MAX];
    int sum = 0, n0 = uh_wrap(f, s, b0, b1, W, W, gap, a, UH_MAX, &sum);
    if (n0 <= 0) return;
    if (n0 > 1) {
        int target = (sum + n0 - 1) / n0; if (target < 1) target = 1; if (target > W) target = W;
        for (int it = 0; it < 16; it++) {
            int cs = 0, cn = uh_wrap(f, s, b0, b1, target, W, gap, b, UH_MAX, &cs);
            if (cn > 0 && cn <= n0) { for (int k = 0; k < cn; k++) a[k] = b[k]; n0 = cn; break; }
            if (target >= W) break;
            target += (W - target) / 8 + 1; if (target > W) target = W;
        }
    }
    for (int k = 0; k < n0 && uh.n < UH_MAX; k++) uh.ln[uh.n++] = a[k];
}
static void uh_build(const font *f, const char *s, int W)
{
    uh.f = f; uh.s = s; uh.w = W; uh.n = 0;
    int pos = 0, blk = 0;
    while (s[pos] && uh.n < UH_MAX) {
        while (s[pos] == ' ' || s[pos] == '\t' || s[pos] == '\n') pos++;
        if (!s[pos]) break;
        int b0 = pos, b1 = pos;
        while (s[b1]) { if (uh_end(s, b1)) break; b1 += uh_clen(s + b1); }
        int next = b1;
        if (s[next]) { next += uh_clen(s + next); if (s[next - 1] != '\n') while (s[next] == ' ' || s[next] == '\t') next++; }
        while (b1 > b0 && (s[b1 - 1] == ' ' || s[b1 - 1] == '\t')) b1--;
        if (b1 > b0) { uh_block(f, s, b0, b1, W, blk ? UH_GAP : 0); blk++; }
        pos = next;
    }
}
static void uh_prepare(const font *f, const char *s, int w)
{
    const char *t = tr(s);
    unsigned h = uh_hash(t);
    if (uh.f == f && uh.s == t && uh.w == w && uh.h == h) return;
    uh_build(f, t, w);
    uh.h = h;
}
int ui_help_lines(const font *f, const char *s, int w)
{
    if (!f || !s || !*s || w <= 0) return 0;
    uh_prepare(f, s, w);
    return (int)uh.n;
}
int ui_help(const font *f, const char *s, int x, int area_top, int w, int lh, int area_h, u32 c, int maxlines, int *page)
{
    if (!f || !s || !*s || maxlines <= 0 || w <= 0 || area_h <= 0) return 0;
    uh_prepare(f, s, w);
    int n = uh.n; if (!n) return 0;
    int pages = (n + maxlines - 1) / maxlines; if (pages < 1) pages = 1;
    int pager = pages > 1, use_h = area_h - (pager ? 28 : 0); if (use_h < 1) use_h = area_h;
    if (page) { if (*page < 0) *page = 0; if (*page >= pages) *page = pages - 1; }
    int pg = page ? *page : 0;
    int start = pg * maxlines, end = start + maxlines; if (end > n) end = n;
    int h = lh;
    for (int i = start + 1; i < end; i++) { h += lh; if (uh.ln[i].gap) h += uh.ln[i].gap; }
    /* Substantial blocks are centred vertically (top/bottom margins equal); short ones stay near the value line. */
    int off = (h * 5 >= use_h * 3 && use_h > h) ? (use_h - h) / 2 : 0;
    int y = area_top + off + f->ascent;
    char b[128];
    for (int i = start; i < end; i++) {
        if (i > start) { y += lh; if (uh.ln[i].gap) y += uh.ln[i].gap; }
        int len = uh.ln[i].len; if (len > 127) len = 127;
        for (int k = 0; k < len; k++) b[k] = uh.s[uh.ln[i].off + k];
        b[len] = 0;
        g_textb_cfit(f, x + w / 2, y, b, c, 0, w);
    }
    return n;
}
void ui_caption(int cx, int y, const char *s, int maxw)
{
    char b[64]; g_upper(b, s, sizeof b);
    int tr = 48; while (tr > 0 && g_textb_w(&F_XS, b, tr) > maxw) tr -= 8;
    g_textb_cfit(&F_XS, cx, y, b, C_TEXT3, tr, maxw);
}
void ui_pill_button(int x, int y, int w, int h, const char *label, int primary, int focused)
{
    if (primary) g_rrect(x, y, w, h, h / 2, C_ACCENT); else { g_rrect(x, y, w, h, h / 2, C_PANEL_HI); g_rframe(x, y, w, h, h / 2, 1, C_LINE); }
    if (focused) g_rframe(x - 3, y - 3, w + 6, h + 6, h / 2 + 3, 3, primary ? ui_gray(240) : C_ACCENT);
    g_textb_c(&F_MDB, x + w / 2, y + h / 2 + 7, label, primary ? ui_gray(14) : C_TEXT, 0);
}
/* ---- toast (fos_ui.c toast_draw) ---- */
static char toast[80]; static u32 toast_t0, toast_len;
void ui_toast_show(const char *m, u32 ms, u32 now) { int i = 0; while (m[i] && i < 78) { toast[i] = m[i]; i++; } toast[i] = 0; toast_t0 = now; toast_len = ms < 900 ? 900 : ms; }
int ui_toast_active(u32 now) { return toast[0] && now - toast_t0 < toast_len; }
int ui_toast_draw(u32 now)
{
    if (!toast[0]) return 0;
    u32 t = now - toast_t0; if (t >= toast_len) return 0;
    int in = ease_out(clamp12((int)t, 180)), out = clamp12((int)(toast_len - t), 300), k = in * out >> 12, a = k * 255 >> 12;
    int w = g_textb_w(&F_MD, toast, 0) + 48, y = HINTS_Y - 54 + (4096 - in) * 10 / 4096;    /* touch pass: 20 px text, 44 px pill */
    if (w > SCR_W - 32) w = SCR_W - 32;
    g_rrect(360 - w / 2, y, w, 44, 22, ALPHA(ui_gray(34), a)); g_rframe(360 - w / 2, y, w, 44, 22, 1, ALPHA(ui_gray(58), a));
    g_textb_cfit(&F_MD, 360, y + 29, toast, ALPHA(C_TEXT, a), 0, w - 32);
    return 1;
}
/* b72: ui_iris() (the seven-blade shutter) is gone -- it only served the menu's iris wipe, which no longer exists */

/* ==== touch pass (night 4): touch targets and touch-sized widgets ==== */
#define UI_HITS 112
static uihit hits[UI_HITS]; static int nhits, hit_rec;
void ui_hits_begin(int rec) { hit_rec = rec; if (rec) nhits = 0; }
void ui_hits_relist(void)
{
    int w = 0;
    for (int i = 0; i < nhits; i++) if (!(hits[i].kind & HK_LIST)) hits[w++] = hits[i];
    nhits = w; hit_rec = 1;
}
void ui_hit(int x, int y, int w, int h, int id, int kind)
{
    if (!hit_rec || (nova_abl & 1u)) return;                      /* b59: bit 0 switches registration off */
    if (x < 0) { w += x; x = 0; } if (y < 0) { h += y; y = 0; } if (x + w > SCR_W) w = SCR_W - x; if (y + h > SCR_H) h = SCR_H - y;
    if (w <= 0 || h <= 0) return;
    /* b54: one entry per target. When the first band of a frame is not redrawn (list glide, a stale top band) the table is
     * not cleared and every row appended its targets again: UI_HITS filled up with copies of the same handful of ids and
     * every further target was dropped -- touches stopped answering. Re-registering an id now moves it to the end (the
     * last registration is the topmost, as before). */
    if (!(nova_abl & 2u)) for (int i = 0; i < nhits; i++) if (hits[i].id == id) {
        uihit t = hits[i]; for (int k = i; k + 1 < nhits; k++) hits[k] = hits[k + 1]; hits[--nhits] = t; break;
    }
    if (nhits >= UI_HITS) return;
    uihit *t = &hits[nhits++]; t->x = (short)x; t->y = (short)y; t->w = (short)w; t->h = (short)h; t->id = id; t->kind = (unsigned short)kind;
}
int ui_hit_count(void) { return nhits; }
const uihit *ui_hit_get(int i) { return i >= 0 && i < nhits ? &hits[i] : 0; }
int ui_hit_rect(int id, int *x, int *y, int *w, int *h)
{
    for (int i = nhits - 1; i >= 0; i--) if (hits[i].id == id) { *x = hits[i].x; *y = hits[i].y; *w = hits[i].w; *h = hits[i].h; return 1; }
    return 0;
}
/* topmost target containing the point; otherwise the nearest one within slop (never through a modal layer) */
int ui_hit_find(int x, int y, int slop, int *kind)
{
    int best = -1, bd = slop * slop + 1, stop = 0;
    for (int i = nhits - 1; i >= 0; i--) if (hits[i].kind & HK_MODAL) { stop = i; break; }
    for (int i = nhits - 1; i >= stop; i--) { const uihit *t = &hits[i];
        if (x >= t->x && x < t->x + t->w && y >= t->y && y < t->y + t->h) { if (kind) *kind = t->kind; return t->id; } }
    for (int i = nhits - 1; i >= stop; i--) { const uihit *t = &hits[i]; if (t->kind & HK_MODAL) continue;
        int dx = x < t->x ? t->x - x : x >= t->x + t->w ? x - (t->x + t->w - 1) : 0, dy = y < t->y ? t->y - y : y >= t->y + t->h ? y - (t->y + t->h - 1) : 0, d = dx * dx + dy * dy;
        if (d < bd) { bd = d; best = i; } }
    if (best < 0) return -1;
    if (kind) *kind = hits[best].kind; return hits[best].id;
}
/* a filled shape with a 1 px border as two filled spans (g_rframe walks every pixel of the shape: ~5x dearer per frame) */
static void rrect_bordered(int x, int y, int w, int h, int r, u32 fill, u32 border) { g_rrect(x, y, w, h, r, border); g_rrect(x + 1, y + 1, w - 2, h - 2, r > 1 ? r - 1 : 0, fill); }
void ui_press_fill(int x, int y, int w, int h, int r) { g_rrect(x, y, w, h, r, ALPHA(ui_gray(200), 52)); }
static void glyph_x(int cx, int cy, int r, u32 c) { g_line8((cx - r) * 256, (cy - r) * 256, (cx + r) * 256, (cy + r) * 256, 640, c); g_line8((cx + r) * 256, (cy - r) * 256, (cx - r) * 256, (cy + r) * 256, 640, c); }
static void glyph_chev(int cx, int cy, int r, int left, u32 c)
{
    int d = left ? 1 : -1; g_line8((cx + d * r / 2) * 256, (cy - r) * 256, (cx - d * r / 2) * 256, cy * 256, 680, c); g_line8((cx - d * r / 2) * 256, cy * 256, (cx + d * r / 2) * 256, (cy + r) * 256, 680, c);
}
/* the top bar: [< Back]  Title ............  pill  clock  battery  [eye] [x].  Targets are 120 x 84 (back), 106 x 84 (peek,
 * close), the visible buttons 92 / 56 x 44.  slim = the shelf / detail look (small caps title, 36 px art row) */
void ui_topbar(const char *title, int back, int slim, const char *pill, int pressed_id, int peek, int close_on, int pct_on)
{
    int by = slim ? 4 : 10, bh = slim ? 40 : 44, x0 = 24;
    if (back) {
        int tw = g_textb_w(&F_MDB, "Back", 0), w = 96; if (tw > 40) w = tw + 56; if (w > 150) w = 150;   /* phase 4: a longer translation widens the pill */
        g_rrect(12, by, w, bh, bh / 2, pressed_id == UI_BACK ? C_PANEL_HI : C_PANEL);
        glyph_chev(34, by + bh / 2, 8, 1, C_TEXT); g_textb_fit(&F_MDB, 48, by + bh / 2 + 7, "Back", C_TEXT, 0, w - 44);
        ui_hit(0, 0, w + 16, TOP_HIT, UI_BACK, 0); x0 = w + 28;
    }
    if (slim) { ui_wordmark(x0 + 4, by + bh / 2); int x = g_textb(&F_XS, x0 + 20, by + bh / 2 + 6, "NOVA", C_TEXT2, 40) + x0 + 20;
        if (title && *title) { g_fill(x + 12, by + bh / 2 - 7, 1, 14, C_LINE); g_textb(&F_XS, x + 25, by + bh / 2 + 6, title, C_TEXT3, 40); } }
    else if (title && *title) { if (!back) { ui_wordmark(x0 + 2, by + bh / 2); x0 += 22; } g_textb_fit(&F_LG, x0, by + bh / 2 + 10, title, C_TEXT, 0, 424 - x0); }
    int rx = SCR_W - 12, cw = 56;
    if (close_on) {                                   /* b233: the home page drops it -- Fn2 closes, and a drag from the left edge does too */
        g_rrect(rx - cw, by, cw, bh, bh / 2, pressed_id == UI_CLOSE ? C_PANEL_HI : C_PANEL); glyph_x(rx - cw / 2, by + bh / 2, 8, C_TEXT);
        ui_hit(SCR_W - 106, 0, 106, TOP_HIT, UI_CLOSE, 0); rx -= cw + 50;
    }
    if (peek) {
        g_rrect(rx - cw, by, cw, bh, bh / 2, pressed_id == UI_PEEK ? C_PANEL_HI : C_PANEL); g_icon(icons_M, IC_VISIBILITY, rx - cw / 2 - 14, by + bh / 2 - 14, C_TEXT);
        ui_hit(SCR_W - 224, 0, 106, TOP_HIT, UI_PEEK, 0); rx -= cw + 18;
    }
    char clock[24]; clock[0] = 0; p_state_text(5, clock);
    { int bars = p_battery_bars(); if (bars >= 0) { int pct = bars >= 3 ? 100 : bars * 33, x = rx - 25, y = by + bh / 2 - 6; u32 c = pct <= 10 ? C_RED : pct <= 33 ? C_ACCENT : C_TEXT2;
        g_rframe(x, y, 22, 12, 3, 1, ui_gray(120)); g_fill(x + 22, y + 4, 2, 4, ui_gray(120)); int w = pct <= 0 ? 0 : 2 + pct * 16 / 100; if (w) g_rrect(x + 2, y + 2, w, 8, 1, c); rx -= 25 + 12; } }
    if (pct_on) {                                     /* b323: the digits the three-step icon cannot show */
        int pv = p_battery_pct();
        if (pv >= 0) { char t[8];
            if (pv >= 100) { t[0] = '1'; t[1] = '0'; t[2] = '0'; t[3] = '%'; t[4] = 0; }
            else { t[0] = (char)('0' + pv / 10); t[1] = (char)('0' + pv % 10); t[2] = '%'; t[3] = 0; }
            int w = g_textb_r(&F_XS, rx, by + bh / 2 + 5, t, pv <= 10 ? C_RED : C_TEXT2, 0); rx -= w + 10; } }
    if (clock[0]) rx -= g_textb_r(&F_MDB, rx, by + bh / 2 + 7, clock, C_TEXT2, 0) + 14;
    if (pill && *pill && !slim) {
        int lim = rx - (back ? 124 : 24) - (title ? g_textb_w(&F_LG, title, 0) : 0) - 60, w = g_textb_w(&F_XS, pill, 16); if (w > lim) w = lim;
        if (w > 40) { g_rrect(rx - w - 24, by + bh / 2 - 11, w + 24, 22, 11, C_PANEL); g_disc((rx - w - 14) * 256, (by + bh / 2) * 256, 3 * 256, C_ACCENT);
            g_textb_fit(&F_XS, rx - w - 6, by + bh / 2 + 5, pill, C_TEXT2, 16, w); }
    } else if (pill && *pill && slim) {
        int w = g_textb_w(&F_XS, pill, 16); if (w > 360) w = 360;   /* room for film + LUT together */
        g_rrect(rx - w - 24, by + bh / 2 - 10, w + 24, 20, 10, C_PANEL); g_disc((rx - w - 14) * 256, (by + bh / 2) * 256, 3 * 256, C_ACCENT);
        g_textb_fit(&F_XS, rx - w - 6, by + bh / 2 + 5, pill, C_TEXT2, 16, w);
    }
}
void ui_button(int x, int y, int w, int h, const char *label, int primary, int focused, int pressed)
{
    u32 bg = primary ? (pressed ? can_ramp(R_AMBER, 150) : C_ACCENT) : (pressed ? C_PANEL : C_PANEL_HI);
    if (primary) g_rrect(x, y, w, h, h / 2, bg); else rrect_bordered(x, y, w, h, h / 2, bg, C_LINE);
    if (focused) g_rframe(x - 4, y - 4, w + 8, h + 8, h / 2 + 4, 3, primary ? ui_gray(240) : C_ACCENT);
    g_textb_cfit(&F_MDB, x + w / 2, y + h / 2 + 7, label, primary ? ui_gray(14) : C_TEXT, 0, w - 24);
}
void ui_chip(int x, int y, int w, int h, const char *label, int on, int focused, int pressed)
{
    u32 bg = on ? C_ACCENT : pressed ? C_ROW : C_PANEL;
    if (on) g_rrect(x, y, w, h, 16, bg); else rrect_bordered(x, y, w, h, 16, bg, C_LINE);
    if (focused) g_rframe(x - 4, y - 4, w + 8, h + 8, 19, 3, on ? ui_gray(240) : C_ACCENT);
    int tx = x + w / 2;
    if (on) { int tw = g_textb_w(&F_MDB, label, 0); if (tw > w - 56) tw = w - 56; tx += 12; int cx = tx - tw / 2 - 16, cy = y + h / 2;
        g_line8((cx - 6) * 256, cy * 256, (cx - 1) * 256, (cy + 5) * 256, 560, ui_gray(14)); g_line8((cx - 1) * 256, (cy + 5) * 256, (cx + 7) * 256, (cy - 5) * 256, 560, ui_gray(14)); }
    g_textb_cfit(&F_MDB, tx, y + h / 2 + 7, label, on ? ui_gray(14) : C_TEXT, 0, w - (on ? 56 : 24));
}
void ui_switch(int rx, int cy, int k)
{
    int w = 64, h = 36, x = rx - w, y = cy - h / 2;
    u32 on = can_ramp(R_AMBER, 40 + k * 146 / 4096), off = C_SEP;
    if ((C_ACCENT & 0xffffff) != (can_ramp(R_AMBER, 186) & 0xffffff)) on = mixc(ui_gray(30), C_ACCENT, 60 + k * 196 / 4096);
    g_rrect(x, y, w, h, h / 2, k > 2048 ? on : off);
    g_disc((x + 18 + k * (w - 36) / 4096) * 256, cy * 256, 14 * 256, ui_gray(244));
}
void ui_stepbtn(int cx, int cy, int plus, int pressed, int enabled)
{
    u32 bg = pressed ? C_ACCENT : C_PANEL_HI, fg = pressed ? ui_gray(14) : enabled ? C_TEXT : C_TEXT3;
    g_disc(cx * 256, cy * 256, 32 * 256, bg); if (!pressed) g_ring(cx * 256, cy * 256, 32 * 256, 256, C_LINE);
    g_rrect(cx - 11, cy - 2, 22, 4, 2, fg); if (plus) g_rrect(cx - 2, cy - 11, 4, 22, 2, fg);
}
void ui_slider_big(int x0, int w, int cy, int k, int zero, int ticks, int active)
{
    g_rrect(x0, cy - 3, w, 6, 3, C_LINE);
    if (ticks > 0 && ticks <= 20) for (int i = 0; i <= ticks; i++) { int x = x0 + i * w / ticks, big = zero > 0 && x == x0 + zero * w / 4096; g_fill(x, cy + 8, 1, big ? 10 : 6, big ? C_TEXT3 : C_SEP); }
    int kx = x0 + k * w / 4096, mid = x0 + zero * w / 4096;
    if (kx != mid) g_rrect(kx < mid ? kx : mid, cy - 3, kx < mid ? mid - kx : kx - mid, 6, 3, C_ACCENT);
    g_disc(kx * 256 + 128, cy * 256 + 128, (active ? 18 : 15) * 256, ui_gray(244));
    if (active) g_ring(kx * 256 + 128, cy * 256 + 128, 18 * 256, 2 * 256, C_ACCENT);
}
void ui_bubble(int cx, int bottom, const char *s)
{
    int w = g_textb_w(&F_LG, s, 0) + 28, h = 42, x = cx - w / 2; if (x < 4) x = 4; if (x + w > SCR_W - 4) x = SCR_W - 4 - w;
    g_rrect(x, bottom - h - 8, w, h, 12, C_ACCENT); g_tri(cx < x + 12 ? x + 12 : cx > x + w - 12 ? x + w - 12 : cx, bottom - 6, 8, 1, C_ACCENT);
    g_textb_c(&F_LG, x + w / 2, bottom - 8 - 11, s, ui_gray(14), 0);
}
void ui_scrollbar(int x, int y, int h, int pos, int vis, int total, int active)
{
    if (total <= vis || h <= 0) return;
    int th = h * vis / total; if (th < 36) th = 36; int ty = y + (h - th) * (pos < 0 ? 0 : pos > total - vis ? total - vis : pos) / (total - vis);
    if (pos < 0) { th += pos; ty = y; } else if (pos > total - vis) th -= pos - (total - vis);   /* rubber band squeezes the thumb */
    if (th < 12) th = 12; if (ty + th > y + h) ty = y + h - th;
    g_rrect(x, y, 4, h, 2, C_SEP); g_rrect(x, ty, 4, th, 2, active ? C_ACCENT2 : C_KEY);
}
