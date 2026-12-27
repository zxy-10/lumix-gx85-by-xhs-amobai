/* NOVA menu content. Items marked FL_RESEARCH are placeholders for features whose firmware side is still being mapped. */
#include "s9menu.h"                                 /* S9: */
#include "menu.h"
#include "ui.h"
#include "gx80_state.h"
#include "feat.h"
#include "lutgroups.h"
#include "g9menu.h"   /* G9P */
#include "i18n.h"
#include "shutsnd.h"
#include "peaking.h"
#include "level.h"
#include "g9grain.h"
#include "lcdcal.h"
#define N(a) (int)(sizeof(a) / sizeof(a[0]))
#ifndef NOVA_VERSION
#define NOVA_VERSION "slim 1"
#endif
static int apply_pending, apply_at;   /* coalesced preview apply: 1=engine-only, 2=full look */
/* b227: under a Live LUT the Strength row is that LUT's opacity, so an edit goes to the engine plan (the 3D table is
 * blended by ui_lut_strength) instead of through feat_apply_look(), which would rebuild every Photo Style row for a
 * number that only the engine reads. */
/* v4.29: 140 ms used to fire a full look/engine rebuild between two quick taps on WB warmth / Strength / tone rows.
 * Wait 600 ms of quiet (and never while an arrow key is held) so a tap burst costs one rebuild, not one per tap. */
static void apply_schedule(int kind) { if (kind == 2 || !apply_pending) apply_pending = kind; apply_at = (int)menu_now() + 600; }
/* Tone-tuner rows are handled by the engine plan; never copy look_strength over ui_lut_strength here, the film and
 * the Live LUT have separate strength values. */
static void look_changed(item *it) { (void)it; if (!cfg.look && cfg.lut > 0) apply_schedule(1); else apply_schedule(2); }
/* Colour mixer and L.Monochrome D are written by feat_apply_look(), so they need a full look rebuild even while a
 * Live LUT is running; an engine-only apply dropped those edits. */
static void colour_changed(item *it) { (void)it; apply_schedule(2); }
/* Six-tab layout: film strength and Live LUT opacity are separate controls and no longer overwrite each other. */
static void film_strength_changed(item *it) { (void)it; if (cfg.look) apply_schedule(2); }
static void lut_opacity_changed(item *it) { (void)it; if (cfg.lut) apply_schedule(1); }
void pages_opacity_schedule(void) { if (cfg.lut) apply_schedule(1); }   /* v4.47: LUT page opacity steps coalesce too */
#ifdef NOVA_TEST
static void act_shot(item *it) { (void)it; feat_screenshot(); }   /* slim: developer tool, TEST build only */
#endif
static void theme_changed(item *it);
static void act_reset(item *it) { (void)it; feat_reset_all(); theme_changed(0); menu_toast(tr("NOVA settings reset"), 1600); }
static const char *inf_cfg(item *it) { (void)it; return feat_cfg_state(); }
/* word-wrapped small text */
static int wrap(const char *s, int x, int y, int w, u32 c)
{
    char line[64]; int n = 0, lines = 0; s = tr(s);
    while (*s) {
        const char *e = s; while (*e && *e != ' ') e++;
        int wl = (int)(e - s); char t[64]; int k = 0; for (int i = 0; i < n; i++) t[k++] = line[i]; if (n) t[k++] = ' '; for (int i = 0; i < wl && k < 62; i++) t[k++] = s[i]; t[k] = 0;
        if (n && g_text_w(&F_SMALL, t) > w) { line[n] = 0; g_text(&F_SMALL, x, y + lines * 19, line, c); lines++; n = 0; continue; }
        for (int i = 0; i < k; i++) line[i] = t[i]; n = k; s = *e ? e + 1 : e;
    }
    if (n) { line[n] = 0; g_text(&F_SMALL, x, y + lines * 19, line, c); lines++; }
    return lines;
}
static int preview_look = -1;            /* look shown in the side panel; -1 = the active one */
static void curve_panel(const page *p, int sel, int x, int y, int w, int h)
{
    (void)p; (void)sel; (void)h; int lk = preview_look >= 0 ? preview_look : cfg.look;
    int gx = x + 16, gy = y + 46, gw = w - 32, gh = 150;
    const char *nm = lk ? look_get(lk)->name : (tone_active() ? "Custom tone" : "Camera default");
    g_text(&F_BOLD, x + 16, y + 12, nm, T.text);
    g_rrect(gx, gy, gw, gh, 8, ui_gray(16));
    for (int i = 1; i < 4; i++) { g_fill(gx + gw * i / 4, gy + 4, 1, gh - 8, T.line); g_fill(gx + 4, gy + gh * i / 4, gw - 8, 1, T.line); }
    /* x axis in stops: 10 stops below sensor clip across the width; y linear output */
    static int ys[240], yl[240]; int W = gw - 8, H = gh - 10;
    static u32 ckey; u32 key = 0x811c9dc5u ^ (u32)lk ^ ((u32)gx << 10) ^ ((u32)gy << 20);       /* the curve is recomputed only when something it depends on changed, not for every band of every frame */
    { const u8 *q = (const u8 *)&cfg; for (unsigned i = 0; i < sizeof cfg; i++) key = (key ^ q[i]) * 0x01000193u; key ^= (u32)tone_active() << 1; key |= 1; }
    if (key != ckey) { ckey = key;
    static const u16 P2[17] = {65535,62757,60097,57550,55109,52773,50535,48393,46341,44376,42495,40693,38968,37316,35734,34219,32768};   /* 2^(-k/16) * 65536 */
    for (int i = 0; i < W; i++) {
        u32 st = (u32)(10 * 256) * (u32)(W - 1 - i) / (u32)(W - 1), si = st >> 8, fr = st & 255, k = fr >> 4, f = fr & 15;
        u32 m = (P2[k] * (16 - f) + P2[k + 1] * f) >> 4;                 /* 2^(-frac) in 0.16 */
        u32 xin = (u32)(((unsigned long long)(16384u >> si) * m) >> 16);
        ys[i] = (gy + gh - 5) * 16 - look_curve_y(-1, (int)xin) * H / 1024; yl[i] = (gy + gh - 5) * 16 - look_curve_y(lk, (int)xin) * H / 1024;
    } }
    for (int pass = 0; pass < 2; pass++) { const int *v = pass ? yl : ys; u32 col = pass ? T.accent : T.dim; int th = pass ? 22 : 12;   /* half thickness in 1/16 px */
        for (int i = 0; i < W; i++) { int a = v[i > 0 ? i - 1 : 0], b2 = v[i], lo = a < b2 ? a : b2, hi = a < b2 ? b2 : a;
            for (int py = (lo - th) / 16 - 1; py <= (hi + th) / 16 + 1; py++) { int c16 = py * 16 + 8, d = c16 < lo ? lo - c16 : (c16 > hi ? c16 - hi : 0), cov = (th + 8 - d) * 255 / 16;
                if (cov <= 0) continue; if (cov > 255) cov = 255; g_plot(gx + 4 + i, py, (col & 0xffffff) | ((u32)cov << 24)); } } }
    g_text(&F_SMALL, gx, gy + gh + 4, "shadows", T.dim); g_text_r(&F_SMALL, gx + gw, gy + gh + 4, "highlights", T.dim);
    int yy = gy + gh + 30;
    if (lk) {
        const look *L = look_get(lk); char b[40]; b[0] = 0;
        yy += 19 * wrap(L->desc, x + 16, yy, w - 32, T.dim) + 8;
        g_text(&F_SMALL, x + 16, yy, L->group < N_LOOK_GROUPS ? look_groups[L->group] : "My looks", T.text);
        b[0] = 0; s_cat(b, "Mix "); fmt_int(b + 4, cfg.look_strength); s_cat(b, "%"); g_text_r(&F_SMALL, x + w - 16, yy, b, T.text);
    } else wrap("The camera's own curve for the selected Photo Style.", x + 16, yy, w - 32, T.dim);
}
/* ---- browsers: looks grouped by category; LUT tab is a direct flat selectable list ---- */
static item look_items[140 + MAX_USER_LOOKS]; static page look_pages[N_LOOK_GROUPS + 1]; static item look_index[N_LOOK_GROUPS + 2]; static page pg_look_browser;
static item lut_items[MAXLUT + 4]; static page pg_lut_browser = {"LUT", IC_LAYERS, lut_items, 1, 0};
static const page pg_lut_mgmt;
static const char *inf_look_on(item *it) { return cfg.look == it->min ? "Active" : ""; }
static const char *inf_lut_on(item *it) { return cfg.lut == it->min ? "Active" : ""; }
static void pick_look(item *it) { feat_look_set(cfg.look == it->min ? 0 : it->min); feat_apply_look(); menu_toast(cfg.look ? look_get(cfg.look)->name : "Look off", 1200); }
static void pick_lut(item *it) { feat_lut_select(cfg.lut == it->min ? 0 : it->min); menu_toast(cfg.lut ? feat_lut_display_name(cfg.lut - 1) : (it->min ? "Could not load LUT" : "LUT off"), 1200); }
static void look_side(const page *p, int sel, int x, int y, int w, int h) { preview_look = p->items[sel].min; curve_panel(p, sel, x, y, w, h); preview_look = -1; }
static const char *inf_cur_look(item *it) { (void)it; return cfg.look ? look_get(cfg.look)->name : "Off"; }
static const char *inf_cur_lut(item *it) { (void)it; return (cfg.lut > 0 && cfg.lut <= n_luts) ? feat_lut_display_name(cfg.lut - 1) : (n_luts ? "Off" : "No NOVALUTS.BIN"); }
static void look_off(item *it) { (void)it; feat_look_set(0); feat_apply_look(); menu_toast("Look off", 1000); }
static void lut_off(item *it) { (void)it; feat_lut_select(0); menu_toast("LUT off", 1000); }
static const char *inf_count(item *it) { static char b[12]; fmt_int(b, it->max); return b; }
static void browsers_init(void)
{
    int n = 0, k = 1;
    look_index[0] = (item){"No look", IT_ACTION, 0, IC_RADIO_BUTTON_UNCHECKED, 0,0,0, 0,0,0,0, look_off, 0, "Camera curves and colour", 0};
    for (int g = 0; g < N_LOOK_GROUPS; g++) {
        int first = n;
        for (int i = 0; i < n_looks && n < 140; i++) if (looks[i].group == g)
            look_items[n++] = (item){looks[i].name, IT_ACTION, 0, looks[i].mono ? IC_FILTER_B_AND_W : IC_FILTER_VINTAGE, 0,0,0, i + 1,0,0,0, pick_look, 0, looks[i].desc, inf_look_on};
        if (n == first) continue;
        look_pages[g] = (page){look_groups[g], IC_FILTER_VINTAGE, look_items + first, n - first, look_side};
        look_index[k++] = (item){look_groups[g], IT_SUB, 0, IC_FOLDER, 0,0,0, 0, n - first,0,0, 0, &look_pages[g], "Tone curve and colour response, set SET to switch on or off", inf_count};
    }
    { int first = n;
      for (int i = 0; i < n_user_looks; i++) { const look *L = look_get(n_looks + 1 + i); look_items[n++] = (item){L->name, IT_ACTION, 0, IC_STAR, 0,0,0, n_looks + 1 + i,0,0,0, pick_look, 0, L->desc, inf_look_on}; }
      if (n > first) { look_pages[N_LOOK_GROUPS] = (page){"My looks", IC_STAR, look_items + first, n - first, look_side}; look_index[k++] = (item){"My looks", IT_SUB, 0, IC_STAR, 0,0,0, 0, n - first,0,0, 0, &look_pages[N_LOOK_GROUPS], "LOOKnn.GXL files from the card (tools/mklook.py)", inf_count}; }
      pg_look_browser = (page){"Look library", IC_FILTER_VINTAGE, look_index, k, curve_panel}; }
    /* Six-tab layout: the LUT tab opens straight onto this selectable list. Controls that used to be separate
     * sub-pages are rows here; card management is one sub-page at the bottom. No nested browser is needed. */
    n = 0;
    lut_items[n++] = (item){"Opacity", IT_INT, 0, IC_LAYERS, &ui_lut_strength, 0,0, 0,100,10,"%", lut_opacity_changed, 0, "0% = the base only (camera style, or plain V-Log L), 100% = the full LUT", 0};
    lut_items[n++] = (item){"No LUT", IT_ACTION, 0, IC_RADIO_BUTTON_UNCHECKED, 0,0,0, 0,0,0,0, lut_off, 0, "Switch the 3D LUT stage off", 0};
    for (int gi = 0; gi < N_LUT_GROUPS; gi++) {
        int g = gi == 0 ? LUT_GROUP_CARD : gi <= LUT_GROUP_CARD ? gi - 1 : gi;
        for (int i = 0; i < n_luts && n < MAXLUT + 3; i++) if (lut_group[i] == g)
            lut_items[n++] = (item){feat_lut_display_name(i), IT_ACTION, 0, g == LUT_GROUP_CARD ? IC_GRADIENT : IC_LAYERS, 0,0,0, i + 1,0,0,0, pick_lut, 0, "SET loads it into the camera's 9x9x9 colour table", inf_lut_on};
    }
    lut_items[n++] = (item){"Card LUT management", IT_SUB, 0, IC_FOLDER, 0,0,0, 0, 0,0,0, 0, &pg_lut_mgmt, "LUT slots, input base, .cube conversion, delete and Chinese names", 0};
    pg_lut_browser.items = lut_items; pg_lut_browser.n = n; pg_lut_browser.title = "LUT";
}
static item it_tone[] = {
 {"Contrast", IT_INT, FL_LOCAL, IC_CONTRAST, &cfg.t_contrast, 0,0, -50,50,5,0, look_changed, 0, "S-curve around middle grey", 0},
 {"Shadows", IT_INT, FL_LOCAL, IC_BRIGHTNESS_6, &cfg.t_shadows, 0,0, -50,50,5,0, look_changed, 0, "Open or deepen the dark tones", 0},
 {"Highlights", IT_INT, FL_LOCAL, IC_WB_SUNNY, &cfg.t_highlights, 0,0, -50,50,5,0, look_changed, 0, "Brighten or hold back the bright tones", 0},
 {"Midtones", IT_INT, FL_LOCAL, IC_EXPOSURE, &cfg.t_mid, 0,0, -50,50,5,0, look_changed, 0, "Overall brightness without moving black or white", 0},
 {"Black level", IT_INT, FL_LOCAL, IC_GRADIENT, &cfg.t_black, 0,0, 0,30,1,"%", look_changed, 0, "Raise the darkest output (matte look, video pedestal)", 0},
 {"White level", IT_INT, FL_LOCAL, IC_GRADIENT, &cfg.t_white, 0,0, 0,30,1,"%", look_changed, 0, "Lower the brightest output", 0},
};
static const page pg_tone = {"Tone tuner", IC_SHOW_CHART, it_tone, N(it_tone), curve_panel};
static const u32 BANDCOL[8] = { RGB(232,52,52), RGB(240,140,60), RGB(240,212,60), RGB(80,190,80), RGB(60,200,200), RGB(70,110,235), RGB(150,90,230), RGB(225,70,190) };
static void mixer_panel(const page *p, int sel, int x, int y, int w, int h)
{
    (void)p; (void)h; const int *ms = &cfg.cm_s0, *mh = &cfg.cm_h0;
    g_text(&F_BOLD, x + 16, y + 12, "Colour mixer", T.text);
    for (int i = 0; i < 8; i++) { int yy = y + 46 + i * 26, bw = (w - 60) * (100 + ms[i]) / 200; if (bw < 2) bw = 2;
    g_rrect(x + 16, yy + 3, 16, 16, 8, BANDCOL[i]); g_rrect(x + 42, yy + 7, w - 60, 8, 4, ui_gray(16)); g_rrect(x + 42, yy + 7, bw, 8, 4, (sel % 8) == i ? T.accent : BANDCOL[i]);
        g_fill(x + 42 + (w - 60) / 2, yy + 4, 1, 14, T.dim);
        if (mh[i]) { char b[8]; b[0] = 0; if (mh[i] > 0) s_cat(b, "+"); fmt_int(b + (mh[i] > 0), mh[i]); g_text_r(&F_SMALL, x + w - 6, yy - 1, b, T.dim); } }
    g_text(&F_SMALL, x + 16, y + 262, "bar = saturation, number = hue", T.dim);
}
#define MIX(i, f, lbl, help) {lbl, IT_INT, FL_EXP|FL_LOCAL, IC_PALETTE, &cfg.f, 0,0, -100,100,5,"%", colour_changed, 0, help, 0}
#define HUE(i, f, lbl) {lbl, IT_INT, FL_EXP|FL_LOCAL, IC_TUNE, &cfg.f, 0,0, -24,24,1,0, colour_changed, 0, "Rotates this colour band (units to be calibrated)", 0}
static void look_changed(item *it);
static item it_mixh[] = { HUE(0, cm_h0, "Reds"), HUE(1, cm_h1, "Oranges / skin"), HUE(2, cm_h2, "Yellows"), HUE(3, cm_h3, "Greens"), HUE(4, cm_h4, "Cyans"), HUE(5, cm_h5, "Blues"), HUE(6, cm_h6, "Violets"), HUE(7, cm_h7, "Magentas") };
static const page pg_mixh = {"Hue per colour", IC_TUNE, it_mixh, N(it_mixh), mixer_panel};
static item it_mix[] = { MIX(0, cm_s0, "Reds", "Saturation of this colour band only"), MIX(1, cm_s1, "Oranges / skin", "Skin tones live here"), MIX(2, cm_s2, "Yellows", 0), MIX(3, cm_s3, "Greens", "Foliage"), MIX(4, cm_s4, "Cyans", 0), MIX(5, cm_s5, "Blues", "Skies"), MIX(6, cm_s6, "Violets", 0), MIX(7, cm_s7, "Magentas", 0),
 {"Hue per colour", IT_SUB, FL_EXP, IC_TUNE, 0, 0,0, 0,0,0,0, 0, &pg_mixh, "Shift each band towards its neighbours", 0} };
static const page pg_mix = {"Colour mixer", IC_PALETTE, it_mix, N(it_mix), mixer_panel};
/* b243: feat_status() is the last message the whole feature set produced, not this row's own state, so every
 * changed callback used to re-announce whatever was last said (usually "Film loaded") on rows that merely changed
 * a number. Each callback now snapshots the message, applies, and only toasts when the text actually differs. */
static void st_snap(char *d) { const char *s = feat_status(); int i = 0; while (s[i] && i < 79) { d[i] = s[i]; i++; } d[i] = 0; }
static void toast_new(const char *before, u32 ms) { const char *a = before, *b = feat_status(); while (*a && *a == *b) { a++; b++; } if (*a || *b) menu_toast(feat_status(), ms); }
static void native_changed(item *it) { (void)it; char b[80]; st_snap(b); feat_apply_native(); toast_new(b, 2200); }
/* FL_LOCAL preview settings: the displayed value changes at once; repeated key presses coalesce the expensive
 * engine/LUT re-apply. Any non-local setting, leaving the menu or the idle deadline commits the last value. */
static void engine_changed(item *it) { (void)it; apply_schedule(2); }
/* v4.20: grain/HDF/tone rows use the same value-first/coalesced pattern as FL_LOCAL engine rows.  The menu redraws
 * only the changed row + big preview value, and one feat_grain_changed() runs after the key burst settles (140 ms,
 * max 300 ms) or when leaving the page.  This avoids re-installing the grain code hooks on every Left/Right step. */
static int grain_pending; static u32 grain_at;
static void grain_flush(void)
{
    if (!grain_pending) return;
    grain_pending = 0;
    char b[80]; st_snap(b); feat_grain_changed(); toast_new(b, 1400);
}
static void grain_changed(item *it)
{
    (void)it;
    /* v4.25/v4.26: rapid tap bursts are usually < 800 ms apart, so wait 800 ms of quiet before a grain apply;
     * quick-tap arrow events are drained in small batches in the main loop (v4.26), while a held key suppresses
     * the timer entirely (v4.22).  Menu close flushes at once. */
    grain_pending = 1; grain_at = menu_now() + 800;
}
static void nr_changed(item *it) { (void)it; apply_schedule(1); }   /* rebuild image plan only; no film re-apply */
void pages_tick(u32 now_ms)
{
    u32 held = nova_raw_keys() & (K_UP | K_DOWN | K_LEFT | K_RIGHT | K_DIAL);
    if (apply_pending && (int)(now_ms - (u32)apply_at) >= 0 && !held && !menu_input_busy()) pages_flush_pending();
    /* Never apply in the middle of a held arrow key / dial burst.  The old 600 ms max deadline fired while the
     * camera's own key-repeat was still running (repeat starts after ~0.4 s), causing one hitch per long press.
     * With a key still held the idle deadline is skipped; release then applies immediately. */
    if (grain_pending && (int)(now_ms - grain_at) >= 0 && !held && !menu_input_busy()) grain_flush();
}
void pages_flush_pending(void)
{
    if (apply_pending) {
        int p = apply_pending; apply_pending = 0;
        if (p == 2) feat_apply_look(); else feat_apply_engine();
    }
}
/* Grain/HDF/tone changes are deferred past cursor moves and page switches; only the idle timer or leaving the menu
 * commits them.  This keeps a pending grain re-install from stuttering an unrelated cursor step. */
void pages_flush_grain(void) { grain_flush(); }
static void hal_changed(item *it) { grain_changed(it); }
static const char *const GRAINS[] = {"Off", "Low", "Standard", "High"};
static const char *const COLOUR_GRAIN[] = {"Off", "On"};
static const char *const GRAIN_TONE[] = {"Positive", "Negative"};   /* 正片 / 负片 */
static const char *const NR4[] = {"NR 0", "NR 4 (Default)", "NR 8", "NR 12"};   /* four raw NR indices; both Fine-tune and Video use this mapping */
static const char *const DATE_STAMPS[] = {"Off", "7-segment", "Dot matrix"};
static const char *const STAMP_COLS[] = {"Amber", "Orange-red", "White"};
static const char *const DATE_FMT[] = {"Short", "Full year"};
static const char *const SHARP5[] = {"Weakest (-5)", "Default (body)", "Low (+3)", "Strong (+5)", "Max (beyond menu)"};
static const char *const LEVEL3[] = {"Low", "Standard", "High"};
static const char *const RANGE3[] = {"Highlights", "Standard", "Midtones"};
static const char *const DIFF3[] = {"Tight", "Standard", "Wide"};
static const char *const HALCOL3[] = {"Deep red", "Red-orange", "Amber"};
static const char *const HDF4[] = {"Off", "Low", "Standard", "High"};
/* b454: Halation is a collapsible group.  The header still shows the effect state
 * and a compact summary of its four levels; SET / Right / tap expands or folds the rows. */
static int fold_hal;
static int lvl3(int v) { return v < 0 ? 0 : (v > 2 ? 2 : v); }
static const char *inf_hal_fold(item *it)
{
    (void)it; static char b[96]; char *p; b[0] = 0;
    if (!g9g_cfg_hal) { s_cat(b, tr("Off")); return b; }
    p = s_cat(b, tr("On")); p = s_cat(p, " - ");
    p = s_cat(p, tr(LEVEL3[lvl3(g9g_cfg_hal_amt)])); p = s_cat(p, "/");
    p = s_cat(p, tr(RANGE3[lvl3(g9g_cfg_hal_range)])); p = s_cat(p, "/");
    p = s_cat(p, tr(DIFF3[lvl3(g9g_cfg_hal_diff)])); p = s_cat(p, "/");
    s_cat(p, tr(HALCOL3[lvl3(g9g_cfg_hal_col)]));
    return b;
}
static item it_looks[] = {
 {"Looks", IT_HEADER, 0, -1, 0,0,0,0,0,0,0,0,0,0,0},
 {"Look", IT_SUB, FL_EXP, IC_FILTER_VINTAGE, 0, 0,0, 0,0,0,0, 0, &pg_look_browser, "Film stocks (3D LUT films), cinema and camera looks", inf_cur_look},
 {"Strength", IT_INT, FL_LOCAL, IC_TUNE, &cfg.look_strength, 0,0, 0,100,10,"%", film_strength_changed, 0, "Film: blends its 3D LUT toward neutral (0) / full film (100). Other looks: camera curve to look", 0},
 {"WB warmth", IT_INT, FL_LOCAL, IC_THERMOSTAT, &wb_shift_ab, 0,0, -12,12,1,0, engine_changed, 0, "Amber (+) or blue (-) white balance shift before the film LUT. Peek (DISP.) to tune live", 0},
 {"WB tint", IT_INT, FL_LOCAL, IC_TUNE, &wb_shift_gm, 0,0, -12,12,1,0, engine_changed, 0, "Green (+) or magenta (-) white balance shift before the film LUT", 0},
 {"Grain and effects", IT_HEADER, 0, -1, 0,0,0,0,0,0,0,0,0,0,0},
{"Grain (photos)", IT_CHOICE, FL_EXP|FL_LOCAL, IC_TEXTURE, &cfg.grain, GRAINS, N(GRAINS), 0,0,0,0, grain_changed, 0, 0, 0},
{"Colour grain", IT_CHOICE, FL_EXP|FL_LOCAL, IC_TEXTURE, &g9g_cfg_chroma, COLOUR_GRAIN, N(COLOUR_GRAIN), 0,0,0,0, grain_changed, 0, "Cyan/Magenta/Yellow dye-cloud grain: Off / On. On = the former High strength.", 0},
{"Grain tone", IT_CHOICE, FL_EXP|FL_LOCAL, IC_TEXTURE, &g9g_cfg_amp_neg, GRAIN_TONE, N(GRAIN_TONE), 0,0,0,0, grain_changed, 0, "Positive: grain in highlights, weaker midtones. Negative: grain in shadows and midtones, cleaner highlights. Pure black and white stay clean; switch to taste.", 0},
{"HDF diffusion", IT_CHOICE, FL_EXP|FL_LOCAL, IC_BLUR_ON, &g9g_cfg_hdf, HDF4, N(HDF4), 0,0,0,0, grain_changed, 0, "Soft highlight bloom for a dreamy film look", 0},
 {"Date stamp", IT_CHOICE, FL_EXP|FL_LOCAL, IC_TIMER, &g9g_cfg_stamp, DATE_STAMPS, N(DATE_STAMPS), 0,0,0,0, grain_changed, 0, 0, 0},
 {"Date colour", IT_CHOICE, FL_EXP|FL_LOCAL, IC_COLORIZE, &g9g_cfg_stamp_col, STAMP_COLS, N(STAMP_COLS), 0,0,0,0, grain_changed, 0, "Date stamp colour: Amber / Orange-red / White (used while Date stamp is on)", 0},
 {"Date format", IT_CHOICE, FL_EXP|FL_LOCAL, IC_TUNE, &g9g_cfg_stamp_fmt, DATE_FMT, N(DATE_FMT), 0,0,0,0, grain_changed, 0, "Date stamp format: Short = 'YY MM DD, Full year = YYYY年MM月DD日 (used while Date stamp is on; fixed bottom-right)", 0},
 {"Halation", IT_FOLD, 0, IC_COLORIZE, &fold_hal, 0,0, 0,5,0,0, 0, 0, "Film halation settings (amount, range, diffusion, colour). SET/Right opens this group in the right column. JPEG photos only", inf_hal_fold},
 {"Halation effect", IT_TOGGLE, FL_EXP|FL_LOCAL, IC_BLUR_ON, &g9g_cfg_hal, 0,0, 0,0,0,0, hal_changed, 0, "Film halation: red-orange halo around highlights. JPEG photos only", 0},
{"Halation amount", IT_CHOICE, FL_EXP|FL_LOCAL, IC_TUNE, &g9g_cfg_hal_amt, LEVEL3, N(LEVEL3), 0,0,0,0, grain_changed, 0, "Halation strength: Low / Standard / High", 0},
{"Halation range", IT_CHOICE, FL_EXP|FL_LOCAL, IC_SCIENCE, &g9g_cfg_hal_range, RANGE3, N(RANGE3), 0,0,0,0, grain_changed, 0, "Halation range: Highlights / Standard / Midtones", 0},
{"Halation diffusion", IT_CHOICE, FL_EXP|FL_LOCAL, IC_BLUR_ON, &g9g_cfg_hal_diff, DIFF3, N(DIFF3), 0,0,0,0, grain_changed, 0, "Halation diffusion: Tight / Standard / Wide", 0},
{"Halation colour", IT_CHOICE, FL_EXP|FL_LOCAL, IC_COLORIZE, &g9g_cfg_hal_col, HALCOL3, N(HALCOL3), 0,0,0,0, grain_changed, 0, "Halation colour: Deep red / Red-orange / Amber", 0},
 {"Tone tuner", IT_SUB, FL_NEW, IC_SHOW_CHART, 0, 0,0, 0,0,0,0, 0, &pg_tone, "Contrast, shadows, highlights and levels on any style", 0},
 {"Colour mixer", IT_SUB, FL_NEW, IC_PALETTE, 0, 0,0, 0,0,0,0, 0, &pg_mix, "Saturation and hue for eight colour bands", 0},
};
static const char *const GATE[] = {"Off", "4:3 24p"};   /* [video-fix 6] owner: one option only; 30p and 16:9 removed */
static void video_changed(item *it) { (void)it; char b[80]; st_snap(b); feat_apply_video(); toast_new(b, 2000); }
static const char *const VQN[] = {"Camera menu", "FHD 60p 200M ALL-I", "FHD 30p 200M ALL-I", "FHD 24p 200M ALL-I", "FHD 60p 100M", "FHD 30p 100M", "FHD 24p 100M", "FHD 60p 50M", "FHD 30p 50M"};   /* b28: HD 720 60p removed (AVCHD id) */
static const char *const C24[] = {"Off", "24.00p (crop)", "23.98p full width", "24.00p full width"};
static void sscan_changed(item *it) { (void)it; char b[80]; st_snap(b); feat_apply_sscan(); toast_new(b, 1800); }
static void sscan_hz_changed(item *it) { (void)it; if (cfg.sscan) feat_apply_sscan(); }
static const char *inf_sshz(item *it) { (void)it; static char b[20]; b[0] = 0; char *p = b + fmt_int(b, cfg.sscan_hz / 100); *p++ = '.'; *p++ = (char)('0' + cfg.sscan_hz / 10 % 10); *p++ = (char)('0' + cfg.sscan_hz % 10); *p = 0; s_cat(p, " Hz"); return b; }
static item it_video[] = {
 {"Hidden quality", IT_CHOICE, FL_EXP, IC_MOVIE_FILTER, &cfg.vq, VQN, N(VQN), 0,0,0,0, video_changed, 0, "Hidden encoder modes (MP4). Clips can be played in the camera; wait a few seconds after recording before playback. Set back to Camera menu before power-off", 0},
 {"Open gate", IT_CHOICE, FL_EXP, IC_ASPECT_RATIO, &cfg.open_gate, GATE, N(GATE), 0,0,0,0, video_changed, 0, "Creative Video mode and leaving 4K Photo are manual; set Rec Format MP4. NOVA clears Hidden quality / 4K 24p, sets Aspect Ratio 4:3 and Rec Quality 4K 24p, and applies once the camera is ready. Output 3328x2496 24p (crop 1.11). Not while recording.", 0},
 {"4K 24p", IT_CHOICE, FL_EXP, IC_MOVIE_FILTER, &cfg.c24, C24, N(C24), 0,0,0,0, video_changed, 0, "Set Rec Quality 4K 24p first. 24.00p crop, or 23.98/24.00p full width (Aspect Ratio 16:9). Not with Open gate / Hidden quality", 0},
 {"Enhance detail / sharpness", IT_CHOICE, FL_EXP | FL_LOCAL, IC_SCIENCE, &cfg.texture, SHARP5, N(SHARP5), 0,0,0,0, engine_changed, 0, "Sharpening from weakest to strongest: Weakest forces camera -5; Default leaves the camera setting untouched; Low (+3) and Strong (+5) match the camera menu; Max exceeds the menu limit. Use Weakest or Default at high ISO.", 0},
 {"Noise reduction strength", IT_CHOICE, FL_EXP | FL_LOCAL, IC_DEBLUR, &cfg.video_nr, NR4, N(NR4), 0,0,0,0, nr_changed, 0, "Noise reduction strength: NR 0, NR 4, NR 8 or NR 12. NR 0 is below the camera menu's -5 minimum and experimental; NR 12 is the camera menu's +5 maximum.", 0},
 {"Synchro Scan", IT_HEADER, 0, -1, 0,0,0,0,0,0,0,0,0,0,0},
 {"Synchro Scan", IT_TOGGLE, FL_EXP, IC_SHUTTER_SPEED, &cfg.sscan, 0,0, 0,0,0,0, sscan_changed, 0, "Creative Video mode: shutter 1/frequency to remove banding from screens and lights; the camera keeps showing its Tv", 0},
 {"Frequency", IT_INT, FL_EXP, IC_TUNE, &cfg.sscan_hz, 0,0, 2400,100000,10,0, sscan_hz_changed, 0, "0.1 Hz steps. Peek (DISP.) and turn the dial to tune it while watching the picture", inf_sshz},
};
static const char *const LEVEL_SIZES[] = {"Stock", "Compact", "Mini"};
static void level_changed(item *it) { (void)it; level_apply(); menu_toast(level_status(), 1800); }
static const char *const PEAK_SENS[] = {"Off", "Boost +1", "Boost +2", "Ultra", "Fixed 8", "Fixed 4"};
static const char *const PEAK_COLS[] = {"Camera", "Cyan", "Magenta", "Neon red", "Lime", "Pure white", "Amber"};
static void peaking_changed(item *it) { (void)it; peaking_apply(); menu_toast(peaking_status(), 1800); }
static const char *inf_peaking(item *it) { (void)it; return peaking_info(); }
static item it_peaking[] = {
 {"Peaking edge detection", IT_HEADER, 0, -1, 0,0,0,0,0,0,0,0,0,0,0},
 {"Peaking sensitivity", IT_CHOICE, FL_EXP, IC_FILTER_CENTER_FOCUS, &peak_cfg_sens, PEAK_SENS, N(PEAK_SENS), 0,0,0,0, peaking_changed, 0, "Lowers the VOU hardware edge threshold so fine edges trigger peaking accurately (zero CPU overhead)", 0},
 {"Suppress ISO raise", IT_TOGGLE, FL_EXP, IC_ISO, &peak_cfg_noiso, 0,0, 0,0,0,0, peaking_changed, 0, "Stops the camera from multiplying peaking threshold at high ISO in Boost +1/+2/Ultra modes", 0},
 {"Peaking colour", IT_CHOICE, FL_EXP, IC_PALETTE, &peak_cfg_color, PEAK_COLS, N(PEAK_COLS), 0,0,0,0, peaking_changed, 0, "Custom hardware VOU highlight colour (overrides camera menu colour)", 0},
};
static const page pg_peaking = {"Focus peaking boost", IC_FILTER_CENTER_FOCUS, it_peaking, N(it_peaking), 0};
/* Six-tab layout: Photo owns camera Photo Styles, still detail, exposure and focus. Video NR/sharpness stay on Video. */
static item it_photo[] = {
 {"Photo Styles", IT_HEADER, 0, -1, 0,0,0,0,0,0,0,0,0,0,0},
 {"Cinelike D / V in Photo Style", IT_TOGGLE, FL_EXP, IC_LOCK_OPEN, &cfg.cinelike, 0,0, 0,0,0,0, native_changed, 0, "The firmware's hidden styles 8 and 9 in the camera's own menu", 0},
 {"L.Monochrome D in Photo Style", IT_TOGGLE, FL_EXP, IC_FILTER_B_AND_W, &cfg.lmonod, 0,0, 0,0,0,0, colour_changed, 0, "The camera's L.Monochrome gets Panasonic's L.Monochrome D curve; its name stays L.Monochrome", 0},
 {"Photo detail", IT_HEADER, 0, -1, 0,0,0,0,0,0,0,0,0,0,0},
 {"Noise reduction strength", IT_CHOICE, FL_LOCAL, IC_DEBLUR, &cfg.nr_mode, NR4, N(NR4), 0,0,0,0, nr_changed, 0, "Noise reduction strength: NR 0, NR 4, NR 8 or NR 12. NR 0 is below the camera menu's -5 minimum and experimental; NR 12 is the camera menu's +5 maximum.", 0},
 {"Enhance detail / sharpness", IT_CHOICE, FL_LOCAL, IC_SCIENCE, &cfg.still_sharp, SHARP5, N(SHARP5), 0,0,0,0, engine_changed, 0, "Sharpening from weakest to strongest: Weakest forces camera -5; Default leaves the camera setting untouched; Low (+3) and Strong (+5) match the camera menu; Max exceeds the menu limit. Use Weakest or Default at high ISO.", 0},
 G9P_EXPO_ITEMS,   /* G9P: photo ISO and metering */
 G9P_FOCUS_ITEMS,  /* G9P: AF point scope */
 {"Focus peaking boost", IT_SUB, FL_EXP, IC_FILTER_CENTER_FOCUS, 0, 0,0, 0,0,0,0, 0, &pg_peaking, "Hardware VOU peaking sensitivity and custom colour (zero CPU overhead)", inf_peaking},
};
static const char *const THEMES[] = {"Cloud", "Mint", "Sky", "Peach", "Lavender", "Teal", "Black", "Rose", "Sand", "Ocean", "Plum"};
static const char *const SHUTSND_SLOTS[] = {"Sound 1", "Sound 2", "Sound 3", "Sound 4", "Sound 5"};
static const char *const SHUTSND_LOUD[] = {"Low", "Medium", "High", "Max"};
static void shutsnd_toggle_changed(item *it)
{
    (void)it;
    if (shutsnd_apply() < 0 && shutsnd_cfg_on) shutsnd_cfg_on = 0;
    else if (shutsnd_cfg_on) shutsnd_test_play();
    menu_toast(shutsnd_status(), 2200);
}
static void shutsnd_slot_changed(item *it)
{
    (void)it;
    if (shutsnd_cfg_on) {
        if (shutsnd_apply() < 0) shutsnd_cfg_on = 0;
        else shutsnd_test_play();
    } else {
        shutsnd_test_play();
    }
    menu_toast(shutsnd_status(), 2200);
}
static void shutsnd_vol_changed(item *it)
{
    (void)it;
    if (!shutsnd_cfg_on) return;
    if (shutsnd_apply() < 0) shutsnd_cfg_on = 0;
    else shutsnd_test_play();
    menu_toast(shutsnd_status(), 2200);
}
static void act_shutsnd_test(item *it) { (void)it; shutsnd_test_play(); menu_toast(shutsnd_status(), 2000); }
static const char *inf_shutsnd(item *it) { (void)it; return shutsnd_info(); }
/* b322: the Interface page is the personalisation page now. Everything that changes how NOVA itself looks or sounds
 * lives here -- accent colour, night mode, the level gauge style and the custom shutter sound --
 * instead of being split between Interface, Overlays and a Tools sub-page. */
static const page pg_cal;
static item it_disp[] = {
 {"Menu background", IT_CHOICE, 0, IC_PALETTE, &cfg.theme, THEMES, N(THEMES), 0,0,0,0, theme_changed, 0, "Menu background: ten light palettes, plus Black for a dark background with light text", 0},
 G9P_DISP_ITEMS,   /* G9P */
 {"Level gauge", IT_HEADER, 0, -1, 0,0,0,0,0,0,0,0,0,0,0},
 {"Level size", IT_CHOICE, FL_NEW, IC_TUNE, &level_cfg_size, LEVEL_SIZES, N(LEVEL_SIZES), 0,0,0,0, level_changed, 0, "Shrinks the electronic level gauge lines and pitch bars", 0},
 {"Custom shutter sound", IT_HEADER, 0, -1, 0,0,0,0,0,0,0,0,0,0,0},
 {"Shutter sound", IT_TOGGLE, FL_EXP, IC_GRAPHIC_EQ, &shutsnd_cfg_on, 0,0, 0,0,0,0, shutsnd_toggle_changed, 0, 0, 0},
 {"Sound slot", IT_CHOICE, FL_EXP, IC_SD_CARD, &shutsnd_cfg_slot, SHUTSND_SLOTS, N(SHUTSND_SLOTS), 0,0,0,0, shutsnd_slot_changed, 0, "Select SHUTTER1..5.WAV on card (slot 1 also checks SHUTTER.WAV)", 0},
 {"Loudness", IT_CHOICE, FL_EXP, IC_EQUALIZER, &shutsnd_cfg_vol, SHUTSND_LOUD, N(SHUTSND_LOUD), 0,0,0,0, shutsnd_vol_changed, 0, 0, 0},
 {"Test shutter sound", IT_ACTION, FL_EXP, IC_BOLT, 0, 0,0, 0,0,0,0, act_shutsnd_test, 0, "Play the selected WAV immediately", inf_shutsnd},
 {"Screen calibration", IT_SUB, FL_NEW|FL_LIVE, IC_TUNE, 0, 0,0, 0,0,0,0, 0, &pg_cal, "24-patch sRGB chart + 15-axis rear-LCD colour calibration, saved in NOVA.CFG", 0},
};
/* b467: small read-only diagnostics page in Tools (no config, no engine work). */
static const char *inf_sys_fw(item *it) { (void)it; return "2026/12/14"; }
static const char *inf_sys_shots(item *it) { (void)it; static char b[16]; fmt_int(b, (int)p_peek32(0x41e04)); return b; }
static const char *inf_sys_batt(item *it)
{
    (void)it; static char b[20]; int p = p_battery_pct();
    if (p < 0) { int bars = p_battery_bars(); if (bars < 0) return "Unknown"; fmt_int(b, bars); s_cat(b, " bars"); return b; }
    fmt_int(b, p); s_cat(b, "%"); return b;
}
static const char *inf_sys_card(item *it)
{
    (void)it; static char b[24];
    if (!st_card_present()) return "No card";
    st_u32 mb = st_card_free_mb(); if (mb > 999999u) mb = 999999u;
    fmt_int(b, (int)mb); s_cat(b, " MB"); return b;
}
static const char *inf_sys_temp(item *it)
{
    (void)it; static char b[24]; int a = st_temp_a_kelvin(), c = st_temp_b_kelvin();
    if (a < 200 || a > 500) return "Unknown";
    if (c < 200 || c > 500) c = a;
    fmt_int(b, (a + c) / 2 - 273); s_cat(b, " C"); return b;
}
static void act_donate(item *it);
static void act_update_qr(item *it);
static item it_sys[] = {
 {"Shutter count", IT_INFO, 0, IC_PHOTO_CAMERA, 0, 0,0, 0,0,0,0, 0, 0, "Releases counted by the camera since it was made", inf_sys_shots},
 {"Battery", IT_INFO, 0, IC_BOLT, 0, 0,0, 0,0,0,0, 0, 0, 0, inf_sys_batt},
 {"Card free", IT_INFO, 0, IC_SD_CARD, 0, 0,0, 0,0,0,0, 0, 0, 0, inf_sys_card},
 {"Temperature", IT_INFO, 0, IC_THERMOSTAT, 0, 0,0, 0,0,0,0, 0, 0, 0, inf_sys_temp},
#ifdef NOVA_TEST
 {"Screenshot", IT_ACTION, FL_EXP, IC_SCREENSHOT_MONITOR, 0, 0,0, 0,0,0,0, act_shot, 0, "Save the screen overlay to the card as a BMP", 0},
#endif
 G9P_TOOLS_ITEMS,   /* G9P: camera settings backup/restore */
 {"Reset NOVA settings", IT_ACTION, FL_DANGER | FL_EXP, IC_RESTART_ALT, 0, 0,0, 0,0,0,0, act_reset, 0, "Reset all NOVA settings, LUT bases and look tunes to defaults; writes a defaults NOVA.CFG", 0},
 {"Update firmware", IT_ACTION, 0, IC_RESTART_ALT, 0, 0,0, 0,0,0,0, act_update_qr, 0, "Scan with Xiaohongshu to follow the author for updates", 0},
 {"Support the developer", IT_ACTION, 0, IC_STAR, 0, 0,0, 0,0,0,0, act_donate, 0, "Shows the developer's reward code", 0},
};
/* b504: display colour calibration (GX9-inspired 24-patch sRGB chart + 15 session-only axes). */
/* b504a: the 15 values live in cfg.lcdc[] and are persisted as lcdc0..lcdc14 in NOVA.CFG. */
static void cal_changed(item *it)
{
    int idx = (int)(it->val - cfg.lcdc);
    if (idx < 0 || idx >= LCDCAL_N) return;
    lcdcal_set(idx, cfg.lcdc[idx]);
    lcdcal_set_original(0);
    lcdcal_apply();                       /* silent no-op for hardware if the LCD stage fingerprint differs */
}
static void cal_reset_action(item *it)
{
    (void)it;
    for (int i = 0; i < LCDCAL_N; i++) cfg.lcdc[i] = 0;
    lcdcal_reset();
    lcdcal_restore();
    menu_toast(tr("Screen calibration reset"), 1200);
}
static void cal_side(const page *p, int sel, int x, int y, int w, int h)
{
    (void)p; (void)sel; (void)h;
    static const u8 cc[24][3] = {
        {115,82,68},{194,150,130},{98,122,157},{87,108,67},{133,128,177},{103,189,170},
        {214,126,44},{80,91,166},{193,90,99},{94,60,108},{157,188,64},{224,163,46},
        {56,61,150},{70,148,73},{175,54,60},{231,199,31},{187,86,149},{8,133,161},
        {243,243,242},{200,200,200},{160,160,160},{122,122,121},{85,85,85},{52,52,52}
    };
    int gx = x + 14, gw = w - 28;
    g_text(&F_BOLD, x + 14, y + 10, "24 / sRGB", T.text);
    g_text_r(&F_SMALL, x + w - 14, y + 14,
             lcdcal_original() ? tr("REFERENCE") : lcdcal_hw_ok() ? tr("LIVE LCD") : tr("PREVIEW"), T.accent);
    g_rrect(gx, y + 38, gw, 4 * 32 + 8, 8, ui_gray(16));
    int gap = 4, pw = (gw - 16 - 5 * gap) / 6, ph = 25;
    for (int i = 0; i < 24; i++) {
        int px = gx + 8 + (i % 6) * (pw + gap), py = y + 46 + (i / 6) * (ph + gap);
        g_fill(px, py, pw, ph, lcdcal_preview_rgb(cc[i][0], cc[i][1], cc[i][2]));
    }
    int ry = y + 46 + 4 * (ph + gap) + 8, rw = gw - 16;
    for (int i = 0; i < 16; i++) {
        int vv = i * 17;
        g_fill(gx + 8 + i * rw / 16, ry, rw / 16 + 1, 18, lcdcal_preview_rgb(vv, vv, vv));
    }
    g_text(&F_SMALL, gx + 2, ry + 26, tr("Preview uses the same 15 axes as the panel."), T.dim);
    g_text(&F_SMALL, gx + 2, ry + 45, tr("Saved to NOVA.CFG and restored at boot."), T.dim);
}
#define CAL_ROW(name, idx) {name, IT_INT, FL_LIVE|FL_COMPARE, IC_TUNE, &cfg.lcdc[idx], 0,0, -LCDCAL_LIM,LCDCAL_LIM,1, 0, cal_changed, 0, 0, 0}
static item it_cal[] = {
    {"Brightness",    IT_INT, FL_LIVE|FL_COMPARE, IC_TUNE, &cfg.lcdc[0],  0,0, -LCDCAL_LIM,LCDCAL_LIM,1, 0, cal_changed, 0, "Overall screen brightness; saved to NOVA.CFG", 0},
    {"Contrast",      IT_INT, FL_LIVE|FL_COMPARE, IC_TUNE, &cfg.lcdc[1],  0,0, -LCDCAL_LIM,LCDCAL_LIM,1, 0, cal_changed, 0, "LCD contrast around mid grey", 0},
    {"Saturation",    IT_INT, FL_LIVE|FL_COMPARE, IC_TUNE, &cfg.lcdc[2],  0,0, -LCDCAL_LIM,LCDCAL_LIM,1, 0, cal_changed, 0, "Global chroma gain of the rear LCD", 0},
    {"Temp blue/yellow", IT_INT, FL_LIVE|FL_COMPARE, IC_TUNE, &cfg.lcdc[3], 0,0, -LCDCAL_LIM,LCDCAL_LIM,1, 0, cal_changed, 0, "Positive = warmer/yellow; negative = cooler/blue", 0},
    {"Tint magenta/green", IT_INT, FL_LIVE|FL_COMPARE, IC_TUNE, &cfg.lcdc[4], 0,0, -LCDCAL_LIM,LCDCAL_LIM,1, 0, cal_changed, 0, "Positive = green; negative = magenta", 0},
    {"Midtones",      IT_INT, FL_LIVE|FL_COMPARE, IC_TUNE, &cfg.lcdc[5],  0,0, -LCDCAL_LIM,LCDCAL_LIM,1, 0, cal_changed, 0, "Gamma-like bell adjustment centred on mid grey", 0},
    {"R gain",        IT_INT, FL_LIVE|FL_COMPARE, IC_TUNE, &cfg.lcdc[6],  0,0, -LCDCAL_LIM,LCDCAL_LIM,1, 0, cal_changed, 0, "Red-channel gain", 0},
    {"R offset",      IT_INT, FL_LIVE|FL_COMPARE, IC_TUNE, &cfg.lcdc[7],  0,0, -LCDCAL_LIM,LCDCAL_LIM,1, 0, cal_changed, 0, "Red-channel black offset", 0},
    {"R saturation",  IT_INT, FL_LIVE|FL_COMPARE, IC_TUNE, &cfg.lcdc[8],  0,0, -LCDCAL_LIM,LCDCAL_LIM,1, 0, cal_changed, 0, "Red-axis slope around neutral", 0},
    {"G gain",        IT_INT, FL_LIVE|FL_COMPARE, IC_TUNE, &cfg.lcdc[9],  0,0, -LCDCAL_LIM,LCDCAL_LIM,1, 0, cal_changed, 0, "Green-channel gain", 0},
    {"G offset",      IT_INT, FL_LIVE|FL_COMPARE, IC_TUNE, &cfg.lcdc[10], 0,0, -LCDCAL_LIM,LCDCAL_LIM,1, 0, cal_changed, 0, "Green-channel black offset", 0},
    {"G saturation",  IT_INT, FL_LIVE|FL_COMPARE, IC_TUNE, &cfg.lcdc[11], 0,0, -LCDCAL_LIM,LCDCAL_LIM,1, 0, cal_changed, 0, "Green-axis slope around neutral", 0},
    {"B gain",        IT_INT, FL_LIVE|FL_COMPARE, IC_TUNE, &cfg.lcdc[12], 0,0, -LCDCAL_LIM,LCDCAL_LIM,1, 0, cal_changed, 0, "Blue-channel gain", 0},
    {"B offset",      IT_INT, FL_LIVE|FL_COMPARE, IC_TUNE, &cfg.lcdc[13], 0,0, -LCDCAL_LIM,LCDCAL_LIM,1, 0, cal_changed, 0, "Blue-channel black offset", 0},
    {"B saturation",  IT_INT, FL_LIVE|FL_COMPARE, IC_TUNE, &cfg.lcdc[14], 0,0, -LCDCAL_LIM,LCDCAL_LIM,1, 0, cal_changed, 0, "Blue-axis slope around neutral", 0},
    {"Reset calibration", IT_ACTION, FL_NEW, IC_RESTART_ALT, 0, 0,0, 0,0,0,0, cal_reset_action, 0, "Return all 15 axes to neutral and restore the stock LCD tone stage", 0},
};
static const page pg_cal = {"Screen calibration", IC_TUNE, it_cal, N(it_cal), cal_side};
static void act_donate(item *it) { (void)it; menu_donate(); }   /* b225: the support screen (reward code + text) */
static void act_update_qr(item *it) { (void)it; menu_update_qr(); }   /* b478: firmware update QR */
/* Six primary tabs: Film / LUT / Video / Photo / Interface / System. */
static const page pg_looks = {"Film", IC_PALETTE, it_looks, N(it_looks), curve_panel};
static const page pg_video = {"Video", IC_VIDEOCAM, it_video, N(it_video), 0};
static const page pg_photo = {"Photo", IC_PHOTO_CAMERA, it_photo, N(it_photo), 0};
static const page pg_disp = {"Interface", IC_STYLE, it_disp, N(it_disp), 0};
static const page pg_system = {"System", IC_INFO, it_sys, N(it_sys), 0};
/* b471: the home slot that was My Menu is now the card LUT toolbox. */
static const char *inf_card_slots(item *it)
{
    (void)it; static char b[24]; int n = feat_card_lut_count();
    char *p = b + fmt_int(b, n); *p++ = '/'; fmt_int(p, feat_card_lut_limit()); return b;
}
static const char *inf_card_names(item *it) { (void)it; return "\\LUTS\\NAMES.TXT"; }
static const char *inf_card_fmt(item *it) { (void)it; return "FUJICC=富士CC"; }
static const char *inf_card_base(item *it)
{
    (void)it;
    if (cfg.lut > 0 && cfg.lut <= n_luts && feat_lut_is_card(cfg.lut - 1)) return feat_lut_base(cfg.lut - 1) ? "V-Log L" : "Camera style";
    return "No card LUT";
}
static void act_card_base(item *it)
{
    (void)it;
    if (cfg.lut > 0 && cfg.lut <= n_luts && feat_lut_is_card(cfg.lut - 1)) {
        feat_lut_set_base(cfg.lut - 1, !feat_lut_base(cfg.lut - 1));
        menu_toast(feat_lut_base(cfg.lut - 1) ? "Base V-Log L: the LUT gets V-Log input" : "Base camera style: on top of the Photo Style", 1600);
    } else menu_toast("Apply a card LUT first", 1600);
}
static void act_card_convert(item *it) { (void)it; menu_card_convert(); }
static void act_card_delete(item *it) { (void)it; menu_card_delete(); }
static item it_card[] = {
 {"LUT slots", IT_INFO, 0, IC_SD_CARD, 0, 0,0, 0,0,0,0, 0, 0, 0, inf_card_slots},
 {"Card LUT input base", IT_ACTION, 0, IC_TUNE, 0, 0,0, 0,0,0,0, act_card_base, 0, "For the running card LUT: V-Log L input or on top of the Photo Style", inf_card_base},
 {"Card cube conversion", IT_ACTION, 0, IC_LAYERS, 0, 0,0, 0,0,0,0, act_card_convert, 0, "Fill free GX3 slots from \\LUTS .cube files; extra cubes stay .cube", 0},
 {"Delete card LUTs", IT_ACTION, 0, IC_REMOVE, 0, 0,0, 0,0,0,0, act_card_delete, 0, "Delete LUTxx.GX3 or \\LUTS\\*.cube from the card", 0},
 {"Chinese names file", IT_INFO, 0, IC_INFO, 0, 0,0, 0,0,0,0, 0, 0, "UTF-8 file on the card, in the \\LUTS folder", inf_card_names},
 {"Chinese name format", IT_INFO, 0, IC_INFO, 0, 0,0, 0,0,0,0, 0, 0, "One per line: file name=Chinese name, e.g. FUJICC=富士CC", inf_card_fmt},
};
static const page pg_lut_mgmt = {"Card LUT management", IC_LAYERS, it_card, N(it_card), 0};
static const page *const TABS[] = {&pg_looks, &pg_lut_browser, &pg_video, &pg_photo, &pg_disp, &pg_system};
/* 2026-12-19 UI polish: clearer pastel fields, bright clean cards and richer theme inks.
 * Same 11 themes, same number of constants, no RAM. Also queried by the theme swatch preview. */
static const u32 theme_bg[] = { RGB(220,228,245), RGB(203,237,221), RGB(199,226,253), RGB(255,218,198), RGB(225,216,249), RGB(195,235,236), RGB(8,10,16), RGB(249,213,229), RGB(244,229,196), RGB(196,225,244), RGB(232,211,243) };
static const u32 theme_card[] = { RGB(250,252,255), RGB(244,252,247), RGB(245,250,255), RGB(255,247,240), RGB(248,245,255), RGB(244,252,252), RGB(20,22,30), RGB(255,246,250), RGB(255,251,241), RGB(245,251,255), RGB(253,246,255) };
static const u32 theme_acc[] = { RGB(54,78,132), RGB(0,125,88), RGB(14,94,178), RGB(189,78,44), RGB(101,66,174), RGB(0,116,122), RGB(255,196,0), RGB(179,51,94), RGB(146,100,35), RGB(15,98,143), RGB(113,57,146) };
int pages_theme_colors(int ti, u32 *c) { if (ti < 0 || ti > 10 || !c) return 0; c[0] = theme_bg[ti]; c[1] = theme_card[ti]; c[2] = theme_acc[ti]; c[3] = theme_acc[ti]; return 1; }
static void theme_changed(item *it)
{
    (void)it;
    const u32 *bg = theme_bg, *card = theme_card, *acc = theme_acc;
    /* b479: Sand/Olive removed. One-time remap of the old 0..7 indices:
     * 0 Cloud,1 Mint,2 Sky,3 Sand->Cloud,4 Peach->3,5 Lavender->4,6 Teal->5,7 Olive->Cloud. */
    if (cfg.theme_ver != 1) {
        static const unsigned char map[] = {0,1,2,0,3,4,5,0};
        cfg.theme = (cfg.theme >= 0 && cfg.theme < 8) ? map[cfg.theme] : 0;
        cfg.theme_ver = 1;
    }
    int ti = cfg.theme; if (ti < 0 || ti > 10) { ti = 0; cfg.theme = 0; }
    T.accent = RGB(255,196,0); T.accent_text = RGB(20,16,0);
    T.bg = (bg[ti] & 0xffffff) | ((u32)(cfg.opacity * 255 / 100) << 24);
    if (ti == 6) ui_set_light(0, bg[ti], card[ti], acc[ti]);   /* b501: Black is the one dark theme: pure black field, dark blocks, light text */
    else ui_set_light(1, bg[ti], card[ti], acc[ti]);
}
void pages_luts_changed(void) { browsers_init(); }   /* b21: card LUTs rescanned (feat.c) */
void pages_init(void)
{
    browsers_init();
    menu_init(TABS, N(TABS));
    theme_changed(0);
    s9_init();                                                              /* S9: */
}
