/* NOVA menu engine, restyled after the M-Film film OS (ml-dev/filmos: fos_ui.c, fos_pages.c, fos_shelf.c).
 *
 * Screens: Home (the loaded film on a card, the sections as big rows), settings pages (any page of pages.c: list with
 * toggles / choices / sliders / sub-pages, selection highlight with an amber bar, preview card, help line), the film
 * shelf (canisters on a lit stage), the Live LUT browser (list + colour chart of the LUT), tools that
 * draw themselves (menu_run_app). Everything is drawn band by band through gfx.c; what is expensive is worked out in
 * menu_tick, once per frame. Touch: tap = select + activate, drags scroll (with a short glide), sliders follow the
 * finger, the shelf follows horizontal swipes. Keys: arrows, SET (K_MENU), Fn2 back, DISP peek, dial = next. */
#include "menu.h"
#include "i18n.h"
#include "lutc.h"
#include "cube.h"
#include "ui.h"
#include "can.h"
#include "feat.h"
#include "g9grain.h"
#include "lcdcal.h"
#include "peaking.h"
#include "lutgroups.h"
#include "s9menu.h"                                 /* S9: */
#include "donate_img.h"                              /* b225: the support page's reward code bitmap */
#include "update_qr.h"                               /* b478: firmware update QR (1-bit RLE) */
theme T = { RGBA(16,16,19,246), RGB(24,24,28), RGB(30,30,35), RGB(48,48,56), RGB(242,242,245), RGB(150,150,160),
            RGB(255,196,0), RGB(20,16,0), RGB(255,122,69), RGB(95,211,141), RGB(58,58,66) };
int menu_smooth = 1, ui_lut_strength = 100;
int fmt_int(char *d, int v) { char t[12]; int n = 0, neg = v < 0; u32 u = neg ? (u32)-v : (u32)v; do { t[n++] = '0' + u % 10; u /= 10; } while (u); int k = 0; if (neg) d[k++] = '-'; while (n) d[k++] = t[--n]; d[k] = 0; return k; }
int fmt_hex(char *d, u32 v, int digits) { for (int i = 0; i < digits; i++) { u32 x = (v >> (4 * (digits - 1 - i))) & 15; d[i] = x < 10 ? '0' + x : 'a' + x - 10; } d[digits] = 0; return digits; }
char *s_cat(char *d, const char *s) { while (*d) d++; while ((*d = *s++)) d++; return d; }
static int s_has(const char *s, const char *w) { for (; s && *s; s++) { int i = 0; while (w[i] && s[i] && (s[i] | 32) == (w[i] | 32)) i++; if (!w[i]) return 1; } return 0; }
static int s_eq(const char *a, const char *b);
static void upper(char *d, const char *s, int n) { g_upper(d, s, n); }   /* phase 4: translated first (gfx.c) */
#define ABS(v) ((v) < 0 ? -(v) : (v))
static inline int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
/* ---------------------------------------------------------------- layout (fos_pages.c; touch pass night 4: touch-first) */
#define P_X 12
#define P_W 468
#define LIST_Y (TOP_HIT + 2)
#define LIST_BOT_KEYS 438                         /* key hints visible (last input from the keys) */
#define LIST_BOT_TOUCH 474                        /* touch: the hint row is hidden, the list runs to the bottom */
#define LIST_H (list_bot() - LIST_Y)
#define ROW_H 48                                  /* b475: compact settings rows; 7 fit on one page */
#define LROW_H 64                                 /* compact Live LUT rows: title+source+V-LOG/709 still fit */
#define LUT_VROW_H 56                             /* fixed V-Log rows in the right pane */
#define LUT_COL_GAP 16
#define LUT_LEFT_W (((LUT_W - LUT_COL_GAP) * 2) / 3)
#define LUT_RIGHT_W (LUT_W - LUT_COL_GAP - LUT_LEFT_W)
#define LUT_RIGHT_X (P_X + LUT_LEFT_W + LUT_COL_GAP)
#define LUT_GRID_GAP 12
#define LUT_CELL_W ((LUT_LEFT_W - LUT_GRID_GAP) / 2)
#define LUT_CTRL_H 56                             /* Live LUT quick rows: compact so the LUT list is visible at once */
/* b487: film/LUT live preview as a translucent left-side list */
#define PK_X      12
#define PK_Y      64
#define PK_W      236
#define PK_ROWS   6
#define PK_RH     30
#define PK_HDR    44
#define PK_FTR    46
#define PK_H      (PK_HDR + PK_ROWS * PK_RH + PK_FTR)
/* b487: film/LUT live preview as a translucent left-side list */
#define HDR_H 34
#define FOLD_H ROW_H                              /* b475: collapsible groups use the same row height */
#define PAGE_ROWS 7                               /* b475: at most 7 rows visible per settings page */
#define PV_X 492
#define PV_Y LIST_Y
#define PV_W 216
#define PV_H (list_bot() - LIST_Y)
#define INL_X 372                                 /* b476: expanded options / group submenu panel, wider for full option names */
#define INL_W (PV_X + PV_W - INL_X)
#define LUT_W (SCR_W - 2 * P_X)                    /* b204: the Live LUT list runs the full width now the side panel is gone */
#define EDGE_W 36                                 /* a horizontal drag starting this close to the left edge = back */
#define DRAG_TH 10
#define CARD_X 24
#define CARD_Y 52
#define CARD_W 268
#define CARD_H 378
#define HOME_TOP 56                               /* b233: home runs the slim bar (44 px) plus an 8 px gap, not the 84 px bar */
#define HOME_BOT 440                              /* and runs down to 4 px above the key hints (HINTS_Y 444) */
#define HC_X 12                                   /* home: the film card and the tile grid, 12 px from each edge */
#define HC_Y HOME_TOP
#define HC_W 200
#define HC_H (HOME_BOT - HOME_TOP)
#define HG_X 224
#define HG_W (SCR_W - HG_X - 12)
#define GAP 12
#define HOME_X 312
#define HOME_W 384
#define FLOOR_Y 312                                /* b334: the canister floor draw_shelf() actually uses (was 262) */
#define DOTS_Y 290
#define BRAND_Y 320
#define NAME_Y 366
#define DESC_Y 392
#define CHIPS_Y 406
#define TABS_Y 56
/* ---------------------------------------------------------------- state */
enum { SC_HOME, SC_PAGE, SC_SHELF, SC_LUT, SC_APP };      /* b215: SC_DETAIL is gone -- PLAY on the shelf saves the film */
enum { SK_SHELF, SK_LUT, SK_PAGES };
enum { SECT_FINETUNE = 100 };
#define PROC(i) ((i) | 0x1000)                   /* a film OS line icon rather than a Material one */
typedef struct { const char *title; int icon, kind, tabs[3], ntabs; } section;
static section sects[12]; static int nsects, looks_tab = -1;
static const page *const *g_tabs; static int g_ntabs, g_open, compact;
typedef struct { int scr, sect; const page *pg; int sel, scroll; } frame;
static frame stk[10]; static int sp;
static u32 now, last_tick;                          /* b72: opened_at/tr_on/tr_t0 gone -- no iris wipe, no dim wipe */
static void (*app_draw)(int x, int y, int w, int h, u32 now); static int (*app_key)(u32 k);
static void cube_conv_draw(int x, int y, int w, int h, u32 now);
static int cube_conv_key(u32 k);
static void cube_done_toast(void);
static void card_del_draw(int x, int y, int w, int h, u32 now);
static int card_del_key(u32 k);
static void cd_open(void);
static void cd_show(void);
static void cd_do_delete(void);
static const char *app_title = "Tools";   /* b225: an app page can drop the top bar (menu_donate needs the full 412 px) */
static u32 accent_src = 1, accent_set;
/* a list: rows of mixed height, a selection with a gliding highlight, scrolling with a short glide */
#define MAXR 400
typedef struct { int n, x, w, top, vis; short h[MAXR]; int y[MAXR + 1]; int sel; spring scroll, hl, hlh; int scroll_to, fling; } list_t;   /* fling: px/s of momentum */
static list_t L;                                  /* the list of the current screen (home, page, LUT) */
static int band_vis(int y0, int y1);              /* v4.47: forward decl -- more_marks() and film_card() now band-guard their drawing */
static short pkflat[MAXR];                         /* b513: shared LUT index list for compact preview drawing / name prewarm */
static int pw_lo = -1, pw_hi, pw_n;                /* v4.47: LUT name prewarm window / stagger cursor for the compact preview */
static u32 pf_t0;                                  /* v4.72: when the preview cursor last moved (lookahead delay) */
static int pf_dir = 1;                             /* v4.72: last step direction, for next/prev ordering */
static int pf_toast_on;                            /* v4.72: compact preview had a toast last frame (needs one full clear) */
static int pf_full_gen = -1; static u32 pf_full_t0;/* v4.72: full LUT page / film shelf idle warming */
static void preview_prefetch_tick(void);           /* v4.72: idle-frame table prefetch for the compact preview */
/* the settings view */
typedef struct { item *it; const page *pg; short idx; } vrow;
#define MAX_VIEW_ROWS (MAXLUT + 24)           /* direct flat LUT tab can show every LUT plus its controls */
static vrow vr[MAX_VIEW_ROWS]; static int nvr; static const char *v_title; static spring knob[MAX_VIEW_ROWS];
static int pg_gen;                           /* b176: bumped by enter() -- the renderer warms up on a change */
static const item *hp_it; static short hp_pg; static short hp_more;   /* b52: which help page the preview card shows */
static item hdr_items[4];
/* LUT browser rows */
enum { LR_OFF, LR_STRENGTH, LR_HEADER, LR_LUT, LR_LUT2, LR_IMPORT, LR_BASE, LR_DELETE };
static unsigned char lr_kind[MAXR]; static short lr_val[MAXR], lr_val2[MAXR]; static int nlr, lut_col;
static int lut_vsel, lut_msel, lut_pane; static short lut_vlog_ids[3];
/* b227: what this page treats as "the LUT that is running". The arrows no longer apply synchronously (feat_lut_toggle,
 * applied by feat_tick), so cfg.lut lags one window behind the key -- without a shown value the ON badge, the Off row and
 * the "Off/Apply" hint would all still point at the previous table while the list has moved on. Set on entry from cfg.lut,
 * moved by lut_set_q() / lut_pill(), and re-synced from cfg.lut whenever nothing is pending (a LUT that fails to load
 * clears it). */
static int lut_shown = -1;
/* b461: card LUT manager app state */
#define CD_MAX 192
#define CD_COLS 2
#define CD_ROWS 4
#define CD_PAGE (CD_COLS * CD_ROWS)
static int cd_ids[CD_MAX], cd_n, cd_sel, cd_top, cd_confirm;
/* shelf */
static int sh_list[160], sh_n, sh_group, sh_target, sh_group_at[SH_COUNT];
static spring sh_pos;                              /* b72: sh_drop/sh_drop_dir gone -- a shelf change no longer drops in */
/* b184: recent[] / nrecent are gone -- the shelf's first page is the user's own favourites now, kept in NOVA.CFG */
static int chip_w[3], chip_x[3], chip_vx[3];
/* detail: b215 -- the film detail screen is gone (dt_film / dt_focus / the 2187 B table buffer with it) */
/* home: b72 -- the film turned a quarter turn as it arrived; gone, it buys a few frames on the way in */
/* sheets: choice picker and "are you sure" */
static item *picker, *confirm; static int pick_sel; static spring sheet;
/* b475: a choice expands as a vertical options column in the right card (third-level menu). */
static item *inline_pick; static int inline_sel, inline_top;
/* b476: Halation opens as a right-side submenu instead of inline child rows. */
static item *group_open; static const page *group_pg; static int group_idx, group_sel;
extern void cn_warm(const void *f, const char *const *v, int n);   /* cn/src/cn.c: batch-fetch a face's glyphs for strings about to be drawn */
/* touch pass: the adjust sheet (numbers: big - / + with hold-to-repeat, a wide slider), picker layout, pending choice */
static item *adj;                                    /* the number being adjusted (the Live LUT opacity uses lut_op_item) */
static int pick_cols, pick_chip_w, pick_list, pick_pend = -1, conf_focus;
static spring sh_scroll; static int sh_scroll_to, sh_fling;  /* long picker list: scroll in px (spring + fling) */
/* touch */
  enum { M_NONE, M_SCROLL, M_SHELF, M_SHELFV, M_EDGE, M_SWIPE, M_SCRUB, M_SLIDER, M_SHEET, M_INLINE };
static struct { int down, drag, axis, x0, y0, x, y, lx, ly, start, mode, id, kind, sval, repeated, nrep; u32 t0, lt, tn, next; int vel; } tc;
static int touch_mode;                               /* 1 after a touch, 0 after a key: decides whether the key hints show */
static u32 tap_t; static int tap_x = -1, tap_y;           /* last tap that changed the screen (two quick taps must not fall through) */
static int list_bot(void) { return touch_mode ? LIST_BOT_TOUCH : LIST_BOT_KEYS; }
static int home_ft;                                  /* home: the key cursor is on the card's Fine-tune button */
static const char *toast_pending;
/* ---------------------------------------------------------------- helpers */
static int selectable(const item *it) { return it && it->type != IT_HEADER; }
/* b228: the one predicate for "there is something the Fine-tune page can edit". It reads what the user sees, not
 * cfg.lut: a flip is only applied when the pending look flushes, and feat_tick() holds that while the whole menu is
 * open (not just the peek), so right after switching the Live LUT off cfg.lut still said "on" and the home page went
 * on offering Fine-tune -- for as long as the menu stayed open. lut_shown is written the moment the key is read
 * (lut_set_q / lut_pill) and re-synced from cfg.lut whenever nothing is pending, so it is never behind a keypress. */
/* b227/b381: a film or Live LUT is tunable in the stills/live position; the Creative Video
 * position intentionally hides the Fine-tune entry (its stills-only rows do not apply to video). */
static int ft_live(void) { return !feat_video_guard() && (cfg.look > 0 || (lut_shown > 0 && lut_shown <= n_luts)); }
static void value_text(const item *it, char *b)
{
    b[0] = 0;
    if (it->info) { const char *s = it->info((item *)it); if (s) s_cat(b, s); return; }
    if (it->type == IT_TOGGLE && it->val) s_cat(b, *it->val ? "On" : "Off");
    else if (it->type == IT_CHOICE && it->val && it->choices) s_cat(b, it->choices[clampi(*it->val, 0, it->nch - 1)]);
    else if (it->type == IT_INT && it->val) { if (*it->val > 0 && it->min < 0) s_cat(b, "+"); fmt_int(b + (b[0] ? 1 : 0), *it->val); if (it->unit) s_cat(b, it->unit); }
}
/* b479: the modified dot uses the built-in default table only (saves the old 2 KB
 * first-open snapshot; settings without a default mapping simply show no dot). */
static int item_modified(const item *it)
{
    if (!it || !it->val) return 0;
    int found = 0, def = feat_default_value(it->val, &found);
    return found && *it->val != def;
}
/* b475: unavailable rows stay in place, are painted at 40 %, and carry the reason on the right. */
static int item_blocked(const item *it, const char **why)
{
    const char *w = 0;
    if (!it) { if (why) *why = ""; return 0; }
    if (it->flags & FL_RESEARCH) w = "COMING LATER";
    else if (it->type != IT_FOLD && it->type != IT_HEADER) {
        if (p_recording() && (s_has(it->label, "open gate") || s_has(it->label, "4k 24p") || s_has(it->label, "hidden quality") ||
                              s_has(it->label, "synchro scan") || s_has(it->label, "frequency") || s_has(it->label, "enhance detail") ||
                              s_has(it->label, "hdf") || s_has(it->label, "halation") ||
                              s_has(it->label, "card cube conversion") || s_has(it->label, "delete card luts") || s_has(it->label, "card lut input base")))
            w = "Not while recording";
        else if (s_has(it->label, "card cube conversion") && feat_cube_count() <= 0) w = "No .cube files";
        else if (s_has(it->label, "delete card luts") && feat_card_lut_count() <= 0) w = "No card LUTs";
        else if (it->type != IT_TOGGLE && s_has(it->label, "halation ") && !g9g_cfg_hal) w = "Halation is off";
        /* v4.63: when grain strength is Off, Grain tone and Colour grain are greyed out and cannot be selected. */
        else if ((s_has(it->label, "grain tone") || s_has(it->label, "colour grain")) && cfg.grain == 0) w = "Grain is off";
        else if (s_has(it->label, "frequency") && !cfg.sscan) w = "Synchro Scan is off";
        else if ((s_has(it->label, "suppress iso") || s_has(it->label, "peaking colour")) && peak_cfg_sens == 0) w = "Peaking is off";
    }
    if (why) *why = w ? w : "";
    return w != 0;
}
static void change(item *it, int d)
{
    if (!it || !it->val) return;
    { const char *why = 0; if (item_blocked(it, &why)) { menu_toast(why, 1600); return; } }
    if (!(it->flags & FL_LOCAL)) pages_flush_pending();
    if (it->type == IT_TOGGLE) *it->val = !*it->val;
    else if (it->type == IT_CHOICE) *it->val = (*it->val + d + it->nch) % it->nch;
    else if (it->type == IT_INT) { int v = *it->val + d * (it->step ? it->step : 1); if (v < it->min) v = it->min; if (v > it->max) v = it->max; if (v == *it->val) return; *it->val = v; }
    else return;
    if (it->changed) it->changed(it);
}
static const char *film_name(int f) { if (f <= 0) return "Camera style"; const filmspec *s = can_spec(f); return s->stock[0] ? s->stock : look_get(f)->name; }
static const char *film_brand(int f) { const filmspec *s = can_spec(f); return f > n_looks ? "MY LOOKS" : s->brand; }
void menu_toast(const char *m, u32 ms) { if (g_open) ui_toast_show(m, ms, now); else if (s9_is_open()) s9_toast(m, ms); else feat_note(m, ms); }   /* S9: */    /* closed: the HUD chip shows it */
static int is_wide_int(const item *it) { int st = it->step ? it->step : 1; return (it->max - it->min) / st > 40; }
/* ---------------------------------------------------------------- the list engine */
static void list_layout(int n, int x, int w, int top, int vis)
{
    L.n = n; L.x = x; L.w = w; L.top = top; L.vis = vis; L.y[0] = 0;
    for (int i = 0; i < n; i++) L.y[i + 1] = L.y[i] + L.h[i];
}
static int list_max_scroll(void) { int m = L.y[L.n] - L.vis; return m > 0 ? m : 0; }
static void list_show(int i, int snap)
{
    (void)snap;
    int t = L.scroll_to, top = L.y[i], bot = L.y[i + 1];
    if (i > 0 && (L.h[i - 1] == HDR_H || (stk[sp].scr == SC_PAGE && vr[i - 1].it->type == IT_FOLD)) && top - L.h[i - 1] < t) top -= L.h[i - 1];
    if (top < t) t = top; if (bot > t + L.vis) t = bot - L.vis;
    t = clampi(t, 0, list_max_scroll());
    L.scroll_to = t; L.fling = 0;
    L.scroll.x = t << 16; L.scroll.v = 0;
    L.hl.x = L.y[i] << 16; L.hlh.x = L.h[i] << 16; L.hl.v = L.hlh.v = 0;
}
static int list_ok(int i);
static void list_move(int dir, int wrap)
{
    /* v4.47: no flush here -- a pending tone/WB/engine apply rides the 600 ms idle window across cursor moves,
     * so a quick browse does not pay a full look rebuild on the first unrelated step.  enter()/menu_close() commit. */
    if (!L.n) return;                                  /* b518: an empty list has nothing to move to (and wrap would divide by zero) */
    int s = L.sel, guard = 0;
    /* v4.64: greyed/blocked rows are skipped by the key cursor.  On the grain page, with Grain strength = Off the
     * Grain tone and Colour grain rows are blocked (item_blocked -> "Grain is off"); arrows/Dial now step over them. */
    do { s += dir; if (s < 0 || s >= L.n) { if (!wrap) return; s = (s + L.n) % L.n; } }
    while ((!list_ok(s) || (stk[sp].scr == SC_PAGE && item_blocked(vr[s].it, 0))) && ++guard < L.n);
    L.sel = s; list_show(s, 1);
}
/* momentum: the list keeps the finger's speed and slows down (tau 330 ms); past either end the speed dies within ~40 ms
 * and the spring pulls the list back (rubber band). b138's fling_step(), restored for touch scroll only: the keys still
 * snap through list_show(), so nothing in the keyboard path glides. */
static int fling_step(spring *sc, int *fling, int *to, int mx, int dt)
{
    int pm = *fling * dt, x = sc->x + (pm / 1000) * 65536 + (pm % 1000) * 65536 / 1000, pos = x >> 16,   /* no 64-bit division on the camera */ over = pos < 0 ? -pos : pos > mx ? pos - mx : 0;
    *fling -= *fling * dt / (over ? 30 : 230); if (over > 55) *fling = 0;
    sc->x = x; sc->v = 0; if (*fling > -30 && *fling < 30) *fling = 0;
    *to = clampi(pos, 0, mx); return 1;
}
static int list_tick(int dt)
{
    int m = 0, held = tc.down && tc.mode == M_SCROLL;
    if (L.fling && !held) m |= fling_step(&L.scroll, &L.fling, &L.scroll_to, list_max_scroll(), dt);
    else if (!held && (L.scroll.x != (L.scroll_to << 16) || L.scroll.v)) m |= spring_step(&L.scroll, L.scroll_to << 16, dt, 340, 105);
    if (L.n) { L.hl.x = L.y[L.sel] << 16; L.hlh.x = L.h[L.sel] << 16; }
    L.hl.v = L.hlh.v = 0;
    return m;
}
static int list_row_at(int y) { int sy = (L.scroll.x >> 16) + y - L.top; for (int i = 0; i < L.n; i++) if (sy >= L.y[i] && sy < L.y[i + 1]) return i; return -1; }
/* ---------------------------------------------------------------- sections */
static int tab_of(const char *w) { for (int i = 0; i < g_ntabs; i++) if (s_has(g_tabs[i]->title, w)) return i; return -1; }
/* b222: the section list carries no subtitle any more. menu.c used to keep a v_sub (taken from section.sub or page.sub)
 * that no drawing code ever read -- the bar only ever shows status(title) -- so the whole thing was dead weight: the
 * strings in .rodata, and a string join of the first three row labels on every enter(). */
static void add_sect(const char *title, int icon, int kind, int t0, int t1)
{
    section *s = &sects[nsects++]; s->title = title; s->icon = icon; s->kind = kind; s->ntabs = 0;
    if (t0 >= 0) s->tabs[s->ntabs++] = t0; if (t1 >= 0) s->tabs[s->ntabs++] = t1;
}
void menu_init(const page *const *tabs, int n)
{
    g_tabs = tabs; g_ntabs = n; nsects = 0; can_init(); ui_init();
    /* Six main entries: the classic film shelf and native two-column Live LUT list stay the first two.
     * Video / Photo / Interface / System are the remaining four tabs. */
    looks_tab = tab_of("film");
    int lut_tab = tab_of("lut");
    add_sect("Film Simulation", PROC(ICON_FILM), SK_SHELF, looks_tab, -1);
    add_sect("Live LUT", PROC(ICON_LUT), SK_LUT, lut_tab, -1);
    for (int i = 0; i < n && i < 16 && nsects < 10; i++)
        if (i != looks_tab && i != lut_tab) add_sect(tabs[i]->title, tabs[i]->icon, SK_PAGES, i, -1);
    sp = 0; stk[0].scr = SC_HOME; stk[0].sel = 0; stk[0].scroll = 0;
    for (int g = 0; g < SH_COUNT; g++) sh_group_at[g] = -1;
}
int menu_is_open(void) { return g_open || s9_is_open(); }   /* S9: */
int menu_compact(void) { return g_open && compact && !picker && !confirm && !adj; }
/* v4.28: quick-tap batching is only for isolated ordinary settings pages.  Compact preview, the full LUT page,
 * pickers, confirm/adjust overlays and apps each have their own per-step handling and stay one key per frame. */
int menu_tap_batch(void) { return g_open && !compact && !picker && !confirm && !adj && (stk[sp].scr == SC_PAGE || stk[sp].scr == SC_LUT || stk[sp].scr == SC_SHELF); }   /* v4.47: LUT/shelf arrows only move the cursor; merge them too */
int menu_input_busy(void) { return tc.down && (tc.drag || tc.mode == M_SLIDER || tc.mode == M_SCRUB); }
static int mr_pos = -1, m_dirty_top, m_dirty_bot, peek_cleared;    /* scroll pos tracking, dirty range, peek clear flag */
static int fold_seq;                                  /* b454: bump on fold/unfold so tap guards and redraw see it */
static void enter(int fresh);
static void warm_page(int scr);                     /* b83: defined with the picker, called from enter() */
static int lut_flat_list(short *out);
static int row_y(int i);
static void peek_pick(int i);                       /* b487: left-panel film/LUT preview row tap */
static void (*s9_ret)(int);                         /* S9: set while a NOVA screen runs on behalf of the S9 menu */
static void s9_return(int closed) { pages_flush_pending(); pages_flush_grain(); void (*r)(int) = s9_ret; s9_ret = 0; g_open = 0; app_draw = 0; picker = confirm = 0; adj = 0; L.fling = 0; sh_fling = 0; sp = 0; if (r) r(closed); }   /* S9: */
static int force_classic;                           /* S9 (build 3): held MENU opens this menu even in the S9 style */
void menu_open_classic(void) { force_classic = 1; menu_open(); force_classic = 0; }
void menu_open(void)
{
    if (s9_enabled && !s9_ret && !force_classic) { s9_open(); return; }   /* S9: the S9-style menu replaces this one */
    g_open = 1; picker = confirm = 0; adj = 0; compact = 0; peek_cleared = 0; m_dirty_top = 0; tc.down = 0; L.fling = 0; sh_fling = 0;
    sheet.x = sheet.v = 0; mr_pos = -2; enter(0);   /* b75: a fresh open must repaint every band once */
}
void menu_close(void) { pages_flush_pending(); pages_flush_grain(); g_open = 0; picker = confirm = 0; adj = 0; inline_pick = 0; group_open = 0; peek_cleared = 0; m_dirty_top = 0; app_draw = 0; L.fling = 0; sh_fling = 0; if (stk[sp].scr == SC_APP) sp--; 
    if (s9_ret) s9_return(1); else if (s9_is_open()) s9_close(); }   /* S9: */
void menu_run_app(void (*draw)(int, int, int, int, u32), int (*key)(u32))
{
    if (draw && !g_open && s9_is_open()) { g_open = 1; sp = 0; stk[0].scr = SC_HOME; s9_ret = s9_back_from_nova; }   /* S9: a tool started from the S9 menu */
    app_draw = draw; app_key = key; app_title = "Tools";
    if (draw && sp + 1 < 10) { stk[sp].sel = L.sel; stk[sp].scroll = L.scroll_to; sp++; stk[sp].scr = SC_APP; }
}
void menu_run_app_title(void (*draw)(int, int, int, int, u32), int (*key)(u32), const char *title)
{
    menu_run_app(draw, key);
    app_title = title;
}
/* ---------------------------------------------------------------- building screens */
static void view_add(item *it, const page *pg, int idx) { if (nvr < MAX_VIEW_ROWS) { vr[nvr].it = it; vr[nvr].pg = pg; vr[nvr].idx = (short)idx; nvr++; } }
static int skip_in_finetune(const item *it)
{
    if (it->type == IT_HEADER) return 1;                                            /* b496: Fine-tune is 7 option rows only; the section bars are gone */
    if (it->type == IT_SUB && it->sub && s_has(it->sub->title, "librar")) return 1;   /* the look and LUT browsers: the shelf and Live LUT replace them */
    /* b434: the owner wants these rows out of the Fine-tune page (they stay on the Looks page):
     * the two Photo Style options and the manual WB warmth / tint shifts. */
    if (s_has(it->label, "Photo Style")) return 1;
    if (s_has(it->label, "WB warmth") || s_has(it->label, "WB tint")) return 1;
    /* b440: Strength is fixed at its default 100 in the Fine-tune page; the global row on
     * the Looks page still works. */
    if (s_eq(it->label, "Strength")) return 1;   /* b511: only the film/LUT Strength row; do not hide "Noise reduction strength" */
    /* b227: under a Live LUT there is no film to vary and no look colour to gate (the LUT is the colour), so those two
     * rows are left out of its Fine-tune page -- everything else (WB, tone, mixer, grain, texture, opacity) applies. */
    if (!cfg.look && lut_shown > 0 && lut_shown <= n_luts) { if (s_has(it->label, "variant")) return 1; if (s_has(it->label, "Look colour")) return 1; }   /* b228: same test as ft_live(), not cfg.look -- a pending flip has not touched cfg.lut yet */
    return s_has(it->label, "LUT");                                                    /* LUT settings live in Live LUT */
}
static int knob_of(const item *it) { int r = it->max - it->min; if (r <= 0) r = 1; return (((clampi(*it->val, it->min, it->max) - it->min) << 12) / r) << 4; }
/* b454: add one page's items, skipping the children of a folded IT_FOLD group.  IT_FOLD->max is
 * the number of following rows in that group (Glow 5, Halation 5), so the Date stamp row between
 * the two groups is not swallowed by Glow's fold. */
static void view_add_folded(const page *p, int for_finetune)
{
    int hide = 0;
    for (int i = 0; i < p->n; i++) {
        item *it = &p->items[i];
        int hidden = hide > 0;
        if (hide > 0) hide--;
        if (it->type == IT_FOLD) {
            if (!hidden && (!for_finetune || !skip_in_finetune(it))) view_add(it, p, i);
            if (it->max > 0) hide = it->max;        /* b476: children live in the right-side submenu, never inline */
            continue;
        }
        if (it->type == IT_HEADER) hide = 0;
        if (hidden) continue;
        if (for_finetune && skip_in_finetune(it)) continue;
        view_add(it, for_finetune ? 0 : p, for_finetune ? -1 : i);
    }
}
static void build_view(frame *f)
{
    nvr = 0;
    if (f->pg) { const page *p = f->pg; v_title = p->title; view_add_folded(p, 0); }
    else if (f->sect == SECT_FINETUNE) {
        v_title = "Fine-tune";
        /* b227: under a Live LUT the Strength row edits that LUT's opacity (the same 0..100 number the Live LUT page
         * shows), so the page starts from what the LUT page left and look_changed() hands edits back there. With a film
         * loaded nothing changes: cfg.look_strength is that film's own stored strength. */
        if (!cfg.look && lut_shown > 0 && lut_shown <= n_luts) cfg.look_strength = ui_lut_strength;
        /* b351: the Fine-tune view no longer draws the look page's side panel (the tone curve graph); pg = 0 makes
         * preview_item() fall through to the normal item card (icon, value, choices, help). */
        if (looks_tab >= 0) view_add_folded(g_tabs[looks_tab], 1);
        while (nvr && vr[nvr - 1].it->type == IT_HEADER) nvr--;
    } else {
        const section *s = &sects[f->sect]; v_title = s->title;
        for (int k = 0; k < s->ntabs; k++) { const page *p = g_tabs[s->tabs[k]];
            if (k) { item *h = &hdr_items[k]; h->label = p->title; h->type = IT_HEADER; h->icon = -1; view_add(h, p, -1); }
            view_add_folded(p, 0); }
    }
    for (int i = 0; i < nvr; i++) { L.h[i] = vr[i].it->type == IT_HEADER ? HDR_H : vr[i].it->type == IT_FOLD ? FOLD_H : ROW_H; const item *it = vr[i].it; knob[i].x = it->type == IT_TOGGLE && it->val && *it->val ? Q16(1) : 0; knob[i].v = 0;
        if (it->type == IT_INT && it->val && !is_wide_int(it)) knob[i].x = knob_of(it); }
    { int vis = LIST_H; if (vis > PAGE_ROWS * ROW_H) vis = PAGE_ROWS * ROW_H; list_layout(nvr, P_X, P_W, LIST_Y, vis); }
}
static int lut_raw_name_eq(int i, const char *s)
{
    int k = 0;
    if (i < 0 || i >= n_luts) return 0;
    while (s[k] && lut_name[i][k] == s[k]) k++;
    return s[k] == 0 && lut_name[i][k] == 0;
}
static int lut_find_raw_name(const char *s)
{
    for (int i = 0; i < n_luts; i++) if (lut_raw_name_eq(i, s)) return i;
    return -1;
}
static void build_lut(void)
{
    nlr = 0;
    for (int i = 0; i < MAXR; i++) { lr_val[i] = -1; lr_val2[i] = -1; }
    /* Fixed three-area page: left list owns Off/Opacity/card LUTs and scrolls alone; right top is three V-Log,
     * right bottom is always-visible card LUT management. */
    lr_kind[nlr] = LR_OFF; nlr++; lr_kind[nlr] = LR_STRENGTH; nlr++;
    lut_vlog_ids[0] = (short)lut_find_raw_name("V-Log to 709");
    lut_vlog_ids[1] = (short)lut_find_raw_name("V-Log L V-Gamut");
    lut_vlog_ids[2] = (short)lut_find_raw_name("V-Log L lift");
    int pending = -1;
    for (int i = 0; i < n_luts && nlr < MAXR - 2; i++) if (lut_group[i] == LUT_GROUP_CARD && !feat_lut_hidden(i)) {
        if (pending < 0) pending = i;
        else { lr_kind[nlr] = LR_LUT2; lr_val[nlr] = (short)pending; lr_val2[nlr] = (short)i; nlr++; pending = -1; }
    }
    if (pending >= 0) { lr_kind[nlr] = LR_LUT; lr_val[nlr] = (short)pending; nlr++; }
    /* A running film-companion table stays visible until another table is picked. */
    if (cfg.lut > 0 && cfg.lut <= n_luts && feat_lut_hidden(cfg.lut - 1)) {
        lr_kind[nlr] = LR_LUT; lr_val[nlr] = (short)(cfg.lut - 1); nlr++;
    }
    for (int i = 0; i < nlr; i++) L.h[i] = (lr_kind[i] == LR_LUT || lr_kind[i] == LR_LUT2) ? LROW_H : LUT_CTRL_H;
    list_layout(nlr, P_X, LUT_LEFT_W, LIST_Y, LIST_H);
}
static void build_home(void)
{
    for (int i = 0; i < nsects; i++) L.h[i] = 1;                     /* touch pass: a grid of tiles; the list only carries the cursor */
    list_layout(nsects, HG_X, HG_W, 0, 1000); home_ft = 0;
}
static int list_ok(int i)
{
    switch (stk[sp].scr) { case SC_PAGE: return selectable(vr[i].it); case SC_LUT: return lr_kind[i] != LR_HEADER; default: return 1; }
}
/* b459: two-column Live LUT rows.  LR_LUT2 carries two LUT indices (lr_val/lr_val2);
 * LR_LUT stays a full-width row (hidden active table, or the odd last LUT of a pack).
 * lut_col is the selected cell inside an LR_LUT2 row. */
static int lut_row_cells(int r)
{
    if (r < 0 || r >= nlr) return 0;
    if (lr_kind[r] == LR_LUT2) return lr_val2[r] >= 0 ? 2 : 1;
    if (lr_kind[r] == LR_LUT) return 1;
    return 0;
}
static int lut_cell_at(int r, int c)
{
    if (r < 0 || r >= nlr) return -1;
    if (lr_kind[r] == LR_LUT2) return c == 1 ? lr_val2[r] : (c == 0 ? lr_val[r] : -1);
    if (lr_kind[r] == LR_LUT) return c == 0 ? lr_val[r] : -1;
    return -1;
}
static int lut_sel_lut(void)
{
    if (lut_pane == 1)
        for (int i = 0; i < 3; i++) if (lut_vsel == i) return lut_vlog_ids[i];
    if (L.sel >= 0 && L.sel < nlr && lr_kind[L.sel] == LR_LUT) return lr_val[L.sel];
    return lut_cell_at(L.sel, lut_col);
}
static int lut_find(int k, int *col)
{
    for (int r = 0; r < nlr; r++) for (int c = 0; c < 2; c++)
        if (lut_cell_at(r, c) == k) { lut_pane = 0; if (col) *col = c; return r; }
    for (int v = 0; v < 3; v++) if (lut_vlog_ids[v] == k) { lut_pane = 1; lut_vsel = v; if (col) *col = 0; return 0; }
    return -1;
}
static void lut_jump_pack(int d)
{
    int i;
    if (d > 0) {
        i = L.sel + 1; while (i < nlr && lr_kind[i] != LR_HEADER) i++;
        if (i >= nlr || lr_val[i] == -3) return;
        i++; while (i < nlr && !list_ok(i)) i++;
    } else {
        i = L.sel - 1; while (i >= 0 && lr_kind[i] != LR_HEADER) i--;
        if (i < 0) return;
        for (;;) {   /* skip the synthetic "Built-in" (-2) section header: it is not a pack */
            i--; while (i >= 0 && lr_kind[i] != LR_HEADER) i--;
            if (i < 0) return;
            if (lr_val[i] != -2 && lr_val[i] != -3) break;
        }
        i++; while (i < nlr && !list_ok(i)) i++;
    }
    if (i >= 0 && i < nlr) { L.sel = i; lut_col = 0; list_show(i, 1); }
}
static void lut_move_row(int d)
{
    list_move(d, 1);
    lut_pane = 0;
    if (lr_kind[L.sel] != LR_LUT2) lut_col = 0;
}
/* step through the visible LUTs in display order (rows, left then right); used by LUT
 * peek so Left/Right still apply one LUT at a time in the two-column layout. */
static int lut_step_item(int d)
{
    short arr[MAXR]; int cur = lut_sel_lut(), pos = -1, n = lut_flat_list(arr), target = -1;
    for (int i = 0; i < n; i++) if (arr[i] == cur) pos = i;
    if (!n) return -1;
    target = pos >= 0 ? pos + d : (d > 0 ? 0 : n - 1);
    if (target < 0 || target >= n) return -1;
    int k = arr[target];
    for (int r = 0; r < nlr; r++) for (int c = 0; c < 2; c++) if (lut_cell_at(r, c) == k) {
        L.sel = r; lut_col = c; lut_pane = 0; list_show(r, 1); return k;
    }
    for (int v = 0; v < 3; v++) if (lut_vlog_ids[v] == k) { lut_pane = 1; lut_vsel = v; return k; }   /* V-Log end of the flat list */
    return -1;
}
/* the shelves */
static int film_cmp(int a, int b);
static int shelf_of(int f) { if (f > n_looks) return SH_CARD; if (f == 0) return SH_LUMIX; return can_spec(f)->shelf; }
static int shelf_fill(int g, int want)
{
    int at = 0; sh_group = g; sh_n = 0;
    if (g == SH_FAV) {                                               /* b184: every film with its saved bit set, in shelf order */
        for (int f = 1; f <= look_count() && sh_n < 160; f++) if (feat_fav(f)) { if (f == want) at = sh_n; sh_list[sh_n++] = f; }
    } else {
        if (g == SH_LUMIX) { if (want == 0) at = 0; sh_list[sh_n++] = 0; }
        for (int f = 1; f <= look_count() && sh_n < 160; f++) if (shelf_of(f) == g) sh_list[sh_n++] = f;
    }
    for (int i = 1; i < sh_n; i++) { int v = sh_list[i], j = i; while (j > 0 && film_cmp(sh_list[j - 1], v) > 0) { sh_list[j] = sh_list[j - 1]; j--; } sh_list[j] = v; }
    for (int i = 0; i < sh_n; i++) if (sh_list[i] == want) at = i;
    return at;
}
static int brand_rank(const char *b)
{
    static const char *const order[] = { "KODAK", "FUJIFILM", "CINESTILL", "ILFORD", "AGFA", "LOMOGRAPHY", "ROLLEI", "POLAROID", "NOVA LAB", "LUMIX" };
    for (int i = 0; i < 10; i++) { const char *a = order[i], *q = b; while (*a && *a == *q) a++, q++; if (!*a && !*q) return i; } return 10;
}
static int film_cmp(int a, int b)                 /* shelf order: brand as M-Film's shelf (Kodak first), then stock, then source */
{
    if (!a || !b) return a ? 1 : b ? -1 : 0;
    const filmspec *x = can_spec(a), *y = can_spec(b); int r = brand_rank(x->brand) - brand_rank(y->brand); if (r) return r;
    const char *p = x->stock, *q = y->stock; while (*p && *p == *q) p++, q++; if (*p != *q) return (u8)*p - (u8)*q;
    return a - b;
}
/* b446: the shelf now carries only the new film stocks; hide a stock shelf that has no films
 * (and keep the old B&W rule: the B&W look filter is not shown separately). */
static int shelf_has(int g)
{
    for (int f = 1; f <= look_count(); f++) if (shelf_of(f) == g) return 1;
    return 0;
}
static int shelf_visible(int g)
{
    if (g == SH_FAV) return 1;                 /* always exists (it says how to fill itself) */
    if (g == SH_CARD) return look_count() > n_looks;
    if (g == SH_BW) return 0;
    return shelf_has(g);
}
static void chips_layout(void)
{
    static const char *lab[3] = { "ISO", "PROCESS", "TYPE" }; const char *wide[3] = { "3200", "ECN-2", "Formula" }; int total = 0;
    for (int i = 0; i < 3; i++) { chip_w[i] = g_textb_w(&F_XS, lab[i], 24) + g_textb_w(&F_MDB, wide[i], 0) + 32; total += chip_w[i] + (i ? 10 : 0); }
    int x = 360 - total / 2; for (int i = 0; i < 3; i++) { chip_x[i] = x; chip_vx[i] = x + 12 + g_textb_w(&F_XS, lab[i], 24) + 8; x += chip_w[i] + 10; }
}
static void shelf_enter(void)
{
    int f = cfg.look; if (f < 0 || f > look_count()) f = 0;
    sh_target = shelf_fill(SH_FAV, f);                              /* b184: the film that is in the camera first -- on its
                                                                     * favourites page when it is saved there */
    if (f && (!sh_n || sh_list[sh_target] != f)) sh_target = shelf_fill(shelf_of(f), f);   /* no film: the favourites page itself */
    if (!f && !sh_n) {
        /* First run with no favourites: do not open an empty 0/0 page whose SET/PLAY hints are dead. Start on the first
         * shelf that actually has films; the 收藏 page stays reachable with Up/Down and still explains how to fill it. */
        for (int g = 1; g < SH_COUNT; g++) if (shelf_visible(g) && shelf_fill(g, 0) > 0) break;
    }
    sh_pos.x = sh_target << 16; sh_pos.v = 0; chips_layout();   /* b91: no slide-in -- the shelf used to start 0.6 of a card to the left and spring back, which is the sideways drift on entry */
}
static void shelf_switch(int dir)
{
    int g = sh_group, guard = 0; sh_group_at[g] = sh_target;
    do { g = (g + dir + SH_COUNT) % SH_COUNT; } while (!shelf_visible(g) && ++guard < SH_COUNT);
    int cur = cfg.look; int at = shelf_fill(g, cur);
    sh_target = sh_group_at[g] >= 0 && sh_group_at[g] < sh_n ? sh_group_at[g] : at;
    sh_pos.x = sh_target << 16; sh_pos.v = 0;
}
static void load_film_ex(int f, int toggle)
{
    feat_look_set(f);                                                  /* b194: switch, keeping each film's own fine-tune */
    /* b183: `toggle` = the peek pill, which flips the film on and off. Those flips are coalesced (feat_look_toggle). */
    if (menu_is_open()) { if (toggle) feat_look_toggle(); else feat_look_defer(); }   /* b28: never apply from the key handler */
    else feat_apply_look();
}
static void load_film(int f) { load_film_ex(f, 0); }                /* b183: a shelf step, applied like before */
/* b144: "Try live" (DISP, the touch button, held Fn1) loads the film the cursor is on. Entering peek used to only set
 * `compact`, so the picture kept whatever had been loaded last and the strip showed a film that was not the one under
 * the cursor -- the label promised a live try of the highlighted film and delivered the previous one. Loading from the
 * key handler is safe: load_film() defers the apply to feat_tick. The Live LUT page keeps b108's rule (nothing is
 * applied on entry, the On/Off pill decides), so this only touches the shelf. */
static void peek_enter(void)
{
    pf_t0 = now; pf_dir = 1;
    { static const char *const pv[] = { "Favourite films", "Colour films", "Slide films", "B&W films", "Cinema films", "LUMIX films", "Creative films", "Card films", "Live LUT" };
      cn_warm(&F_SM, pv, (int)(sizeof pv / sizeof pv[0])); }   /* b493: preview titles are cold F_SM glyphs; fetch before the first frame */
    if (stk[sp].scr == SC_LUT) {
        /* v4.47: warm only the visible window synchronously (1-2 SD opens instead of 5-7); the rest fills in one
         * batch per idle frame while the preview stays open.  The old full-list warm read glyphs the 16 KB pool
         * could not keep, so the visible rows still came out cold on entry. */
        int pwn = lut_flat_list(pkflat);
        int cur = lut_sel_lut(), sel = 0;
        for (int i = 0; i < pwn; i++) if (pkflat[i] == cur) { sel = i; break; }
        int top = sel - PK_ROWS / 2; if (top < 0) top = 0;
        if (top > pwn - PK_ROWS) top = pwn - PK_ROWS;
        if (top < 0) top = 0;
        int e = top + PK_ROWS + 2; if (e > pwn) e = pwn;
        for (int i = top; i < e; i += 16) {
            const char *nm[16]; int jn = 0;
            for (int j = i; j < e && j < i + 16; j++) nm[jn++] = feat_lut_display_name(pkflat[j]);
            cn_warm(&F_SM, nm, jn);
        }
        pw_lo = top - 1; pw_hi = e; pw_n = pwn;
    } else { pw_lo = -1; pw_n = 0; }
    if (stk[sp].scr == SC_SHELF && sh_n && sh_list[sh_target] != cfg.look) load_film(sh_list[sh_target]);
    else if (stk[sp].scr == SC_LUT) {
        if (lut_shown > 0) {
            int col = 0, r = lut_find(lut_shown - 1, &col);    /* b489: open the preview on the running LUT */
            if (r >= 0) { L.sel = r; lut_col = col; list_show(r, 1); }
        } else if (lut_sel_lut() < 0) lut_step_item(0);        /* cursor was on Off/Opacity: land on the first LUT */
    }
}
/* screen entry; fresh = 1 when pushed (not returning) */
static void enter(int fresh)
{
    pages_flush_pending();   /* v4.47: navigation commits a pending apply once, here, instead of on every unrelated cursor step */
    pages_flush_grain();     /* v4.47: a pending grain/HDF re-install commits on the way out of the page too, not only on menu close */
    inline_pick = 0; group_open = 0; group_sel = 0;
    frame *f = &stk[sp];
    switch (f->scr) {
    case SC_HOME: build_home(); break;
    case SC_PAGE: build_view(f); break;
    case SC_LUT: build_lut(); break;
    case SC_SHELF: if (fresh) shelf_enter(); break;
    default: break;
    }
    if (f->scr == SC_HOME || f->scr == SC_PAGE || f->scr == SC_LUT) {
        L.sel = clampi(f->sel, 0, L.n ? L.n - 1 : 0);
        if (fresh) { L.sel = 0; if (f->scr == SC_LUT) { lut_pane = 0; int want = lut_shown > 0 ? lut_shown : cfg.lut, col = 0; int r = want > 0 ? lut_find(want - 1, &col) : -1; if (r >= 0) { L.sel = r; lut_col = col; } else { lut_col = 0; lut_pane = 0; } } }
        if (L.n) { int g = 0; while ((!list_ok(L.sel) || (f->scr == SC_PAGE && item_blocked(vr[L.sel].it, 0))) && g++ < L.n) L.sel = (L.sel + 1) % L.n; }
        if (f->scr == SC_LUT) { if (lut_col > 1) lut_col = 0; if (lut_pane < 0 || lut_pane > 2) lut_pane = 0; }
        L.scroll_to = fresh ? 0 : f->scroll; if (L.n) list_show(L.sel, 1);
        else { L.fling = 0; L.scroll.x = L.scroll_to << 16; L.scroll.v = 0; }   /* empty list: park it here (list_tick no longer forces it) */
    }
    if (f->scr == SC_HOME || f->scr == SC_PAGE || f->scr == SC_LUT) warm_page(f->scr);   /* b83: fill the pool before the frame that shows this page */
    tc.down = 0; compact = 0; peek_cleared = 0; m_dirty_top = 0;
    pg_gen++;                                    /* b176: this is an entry frame; see render() in fw.c */
}
int menu_page_gen(void) { return pg_gen; }
static void push(int scr, int sect, const page *pg)
{
    if (sp + 1 >= 10) return;
    stk[sp].sel = L.sel; stk[sp].scroll = L.scroll_to; sp++;
    stk[sp].scr = scr; stk[sp].sect = sect; stk[sp].pg = pg; stk[sp].sel = 0; stk[sp].scroll = 0;
    enter(1);
}
static void pop(void) { if (stk[sp].scr == SC_APP) app_draw = 0; if (s9_ret && sp <= 1) { s9_return(0); return; } if (sp == 0) { menu_close(); return; } sp--; enter(0); }   /* S9: */
static void home(void) { if (s9_ret) { s9_return(0); return; } app_draw = 0; sp = 0; enter(0); }   /* S9: */
static void open_section(int i)
{
    if (i < 0 || i >= nsects) return;
    if (sects[i].kind == SK_SHELF) push(SC_SHELF, i, 0); else if (sects[i].kind == SK_LUT) push(SC_LUT, i, 0); else push(SC_PAGE, i, 0);
}
/* S9: */
const page *const *menu_pages(int *n) { *n = g_ntabs; return g_tabs; }
void menu_delegate(int what, const page *pg, void (*ret)(int))
{
    g_open = 1; picker = confirm = 0; adj = 0; compact = 0; tc.down = 0; sheet.x = sheet.v = 0; app_draw = 0; L.fling = 0; sh_fling = 0;
    sp = 0; stk[0].scr = SC_HOME; stk[0].sel = 0; stk[0].scroll = 0; s9_ret = ret;
    int k = what == 0 ? SK_SHELF : SK_LUT;
    if (what == 2) { push(SC_PAGE, -1, pg); return; }
    for (int i = 0; i < nsects; i++) if (sects[i].kind == k) { open_section(i); return; }
    s9_return(0);
}
void menu_goto_tab(int t) { compact = 0; picker = confirm = 0; adj = 0; L.fling = 0; sh_fling = 0; sp = 0; enter(0); for (int i = 0; i < nsects; i++) for (int k = 0; k < sects[i].ntabs; k++) if (sects[i].tabs[k] == t) { open_section(i); return; } }
/* b105/b106: held Fn1 on the camera's own screen lands on the films -- and not on the shelf page as it is drawn when
 * you walk into it, but on the state that page has after DISP ("Try live"): one strip, the picture left visible, the
 * arrows loading one film after another live. That is the whole of the peek mode: `compact`. Setting it here costs
 * nothing -- no page has to be built and no glyph has to be warmed, which is why the shelf is opened without
 * menu_open() (that one runs enter(0) on the home page and warm_page(SC_HOME), twelve strings read off the card
 * before the first frame). enter(1) resets compact, so it is set after push(). The home page is built lazily: if the
 * user backs out past the shelf, pop() calls enter(), which calls build_home() -- and only then are its glyphs warmed. */
/* b107: the two hold gestures (Fn1 = films, Fn2 = Live LUT) share everything but the section they land on. */
static int open_peek(int kind)
{
    if (menu_is_open()) return 0;
    if (s9_enabled) { menu_open(); return 0; }          /* the S9 style has its own menu: do not mix the two stacks */
    g_open = 1; picker = confirm = 0; adj = 0; compact = 0; tc.down = 0; L.fling = 0; sh_fling = 0;
    sheet.x = sheet.v = 0; mr_pos = -2; app_draw = 0;
    sp = 0; stk[0].scr = SC_HOME; stk[0].sel = 0; stk[0].scroll = 0;
    for (int i = 0; i < nsects; i++) if (sects[i].kind == kind) { open_section(i); compact = 1; peek_enter(); return 1; }
    menu_close(); return 0;
}
void menu_open_shelf(void) { open_peek(SK_SHELF); }
/* ---------------------------------------------------------------- activation */
/* ---- touch pass: picker sheet (chips for short lists, a scrolling list of big rows for long ones) and adjust sheet ---- */
#define SHEET_TOP_MIN 72
#define CHIP_H 72
#define OPT_H 84
static int risky(const item *it) { return it && (it->flags & FL_DANGER); }
static int pick_rows(void) { return picker ? (picker->nch + pick_cols - 1) / pick_cols : 0; }
static int sheet_h(void)
{
    if (adj) return 252;
    if (confirm) return 214;
    if (!picker) return 0;
    int extra = pick_pend >= 0 ? 96 : 0;
    if (pick_list) return SCR_H - SHEET_TOP_MIN;
    return 84 + pick_rows() * (CHIP_H + GAP) + 12 + extra;
}
static int pick_list_vis(void) { return SCR_H - SHEET_TOP_MIN - 84 - (pick_pend >= 0 ? 96 : 8); }
static int pick_list_max(void) { int m = picker->nch * OPT_H - pick_list_vis(); return m > 0 ? m : 0; }
/* b87: the panel takes the whole lower screen (sheet_h() is SCR_H - SHEET_TOP_MIN for a long list), so every band
 * below its top edge holds nothing but the panel and the nine pixels either side of it. Composing the page into those
 * bands was a full text pass for pixels nobody can see, and it is most of what makes the sheet appear a band at a
 * time on a display that scans one band per write. Those bands get a flat surround instead and the sheet draws over
 * it. The top edge stays composed normally: that is where the rounded corner and the dimmed page still show. */
static int sheet_covers_band(void)
{
    if (!(picker || confirm || adj) || sheet.x < Q16(1)) return 0;
    int y = SCR_H - sheet_h(); if (y < SHEET_TOP_MIN) y = SHEET_TOP_MIN;
    int y0, y1; if (!g_rows(&y0, &y1)) return 0;
    return y0 >= y + 24 && y1 <= SCR_H;                        /* 24 = the border plus the 21 px corner radius */
}
static void pick_show(int k, int snap)
{
    (void)snap;
    if (!pick_list) return;
    int t = sh_scroll_to, top = k * OPT_H, vis = pick_list_vis();
    if (top < t) t = top; if (top + OPT_H > t + vis) t = top + OPT_H - vis;
    sh_scroll_to = clampi(t, 0, pick_list_max()); sh_fling = 0; sh_scroll.x = sh_scroll_to << 16; sh_scroll.v = 0;
}
/* b83: the layout decision split out, because the page now prewarms the pickers it carries and has to know which of
 * them will open as a long list (the expensive ones) before anything is clicked. */
static void pick_layout(const item *it, int *cols, int *chipw)
{
    int mw = 0; for (int k = 0; k < it->nch; k++) { int w = g_textb_w(&F_MDB, it->choices[k], 0); if (w > mw) mw = w; }
    int cw3 = (SCR_W - 48 - 2 * GAP) / 3, cw2 = (SCR_W - 48 - GAP) / 2;
    int c = mw + 64 <= cw3 ? 3 : mw + 64 <= cw2 ? 2 : 1;
    *cols = c; *chipw = c == 3 ? cw3 : cw2;
}
static int pick_is_list(const item *it)
{
    int c = 1, cw = 0; pick_layout(it, &c, &cw);
    return c == 1 || (it->nch + c - 1) / c > 3;
}
/* b83: read this page's picker glyphs while the page is painting, not on the click that opens the sheet.
 *
 * open_picker() used to call cn_warm() itself, i.e. the camera was fetching from the card during the very frame that
 * had to show the panel -- the "loading" the sheet still had after b80 removed its animation. The two shapes a sheet
 * can take draw their options in different faces (a long list in F_ROW, a row of chips in F_MDB) and their title in
 * F_LG, so each picker is prewarmed in the face it will actually use -- one copy, not both. That still covers every
 * sheet this page can open, and the pool holds five or six of them. */
static void warm_page(int scr)
{
    /* b85: the screen comes in as an argument. It used to be read back from stk[sp].scr inside, which is the same
     * value only because push() writes it before enter() -- one refactor away from warming the wrong page, and a
     * silent failure of the whole mechanism.
     *
     * b89: one cn_warm() call per string was the mistake. cn_warm() opens and closes the glyph file every time it is
     * called, so the price of prewarming is set by the number of CALLS, not the number of glyphs: b88 warmed twelve
     * home titles with twelve opens and a page with twenty-odd, all of it synchronous inside enter(), i.e. exactly
     * before the first frame. That is the pause -- a hitch where there used to be only the band-by-band roll. The
     * glyphs were always the cheap part; collecting them per face first and opening once turns twenty-odd opens into
     * three, and the same read that took a couple of hundred milliseconds lands inside one frame's budget. */
    if (scr == SC_HOME) {
        const char *tv[16]; int n = 0;
        for (int i = 0; i < nsects && n < 16; i++) tv[n++] = sects[i].title;
        if (n) cn_warm(&F_MDB, tv, n);
        if (n) cn_warm(&F_LG, tv, n);                                   /* v4.47: the big tiles draw the titles in F_LG too */
        static const char *const hx[] = { "Live LUT", "No film", "Camera colour", "Tap to load a film", "IN CAMERA", "Fine-tune", "Off", "ON" };
        cn_warm(&F_XS, hx, (int)(sizeof hx / sizeof hx[0]));
        static const char *const hsm[] = { "Live LUT", "No film", "Camera colour", "Tap to load a film", "IN CAMERA", "Off" };
        cn_warm(&F_SM, hsm, (int)(sizeof hsm / sizeof hsm[0]));
        return;
    }
    if (scr == SC_LUT) {
        const char *nm[96]; int n = 0;
        for (int i = 0; i < n_luts && n < 96; i++)
            if (lut_group[i] == LUT_GROUP_CARD && !feat_lut_hidden(i)) nm[n++] = feat_lut_display_name(i);
        if (n) cn_warm(&F_MDB, nm, n);                                  /* v4.47: warm every card LUT name, not only the first 16 */
        static const char *const lab[] = { "Off", "Opacity", "Import card LUTs", "Card LUT input base", "Delete card LUTs",
                                           "V-Log to 709", "V-Log L V-Gamut", "V-Log L lift" };
        cn_warm(&F_MDB, lab, (int)(sizeof lab / sizeof lab[0]));
        static const char *const small[] = { "V-Log", "Card LUT management", "Camera colour", "Card", "ON", "Live LUT", "No LUT" };
        cn_warm(&F_XS, small, (int)(sizeof small / sizeof small[0]));
        static const char *const lrow[] = { "Off", "Opacity" };          /* the two fixed list rows draw in F_ROW */
        cn_warm(&F_ROW, lrow, 2);
        { const char *t = "Live LUT"; cn_warm(&F_LG, &t, 1); }           /* status() title face */
        return;
    }
    if (scr != SC_PAGE) return;

    const char *lg[80], *row[72], *mdb[64], *hlp[80], *xs[24];
    static char valbuf[64][48];
    int nval = 0;
    int nlg = 0, nrow = 0, nmdb = 0, nhlp = 0, nxs = 0;
    /* v4.47: warm only what the first screen can actually show.  Every page's help/options used to fill the 16 KB
     * glyph pool, so the visible rows' glyphs fell out and the "stutter after a few switches" came back. */
    { item *si = (L.sel >= 0 && L.sel < nvr) ? vr[L.sel].it : 0;
      if (si && si->help && si->help[0]) hlp[nhlp++] = si->help; }
    { static const char *const hints[] = { "Select", "Change", "Choose", "Step", "Toggle", "Compare", "Open", "Run", "Run…", "Back", "Peek", "More", "Prev" };
      for (int i = 0; i < (int)(sizeof hints / sizeof hints[0]) && nhlp < 80; i++) hlp[nhlp++] = hints[i]; }
    if (nhlp) cn_warm(&F_SM, hlp, nhlp);
    /* this first screen's row labels and inline/group titles first: they are what the first frame draws */
    for (int i = 0; i < nvr; i++) {
        item *it = vr[i].it; if (!it || it->type == IT_HEADER) continue;
        int y = row_y(i); if (y + L.h[i] < L.top - 2 || y > L.top + L.vis + 2) continue;
        if (nrow < 72) row[nrow++] = it->label;
        if (it->type == IT_CHOICE && it->choices && it->nch > 3 && nxs < 24) xs[nxs++] = it->label;   /* inline panel title face */
    }
    if (nlg < 80) lg[nlg++] = "Open";
    if (nlg < 80) lg[nlg++] = "Run";
    if (nlg < 80) lg[nlg++] = "Run…";
    if (nlg < 80) lg[nlg++] = stk[sp].pg ? stk[sp].pg->title : v_title;
    for (int i = 0; i < nvr && nlg < 80; i++) {
        item *it = vr[i].it; if (!it || it->type == IT_HEADER) continue;
        if (it->type == IT_CHOICE && it->choices) {
            if (it->nch > 3) for (int k = 0; k < it->nch && nmdb < 64; k++) mdb[nmdb++] = it->choices[k];   /* inline options draw in F_MDB */
            int v = it->val ? *it->val : 0; if (v < 0) v = 0; if (v >= it->nch) v = it->nch - 1;
            if (nlg < 80) lg[nlg++] = it->choices[v];                    /* the big preview value only */
        } else if (it->type == IT_TOGGLE) {
            if (nlg < 80) lg[nlg++] = "On";
            if (nlg < 80) lg[nlg++] = "Off";
            if (nmdb < 64) mdb[nmdb++] = "On";
            if (nmdb < 64) mdb[nmdb++] = "Off";
        } else if ((it->type == IT_SUB || it->type == IT_ACTION) && it->label) {
            if (nlg < 80) lg[nlg++] = it->label;
        } else if (it->type == IT_INT && it->val && nval < 64 && nlg < 80) {
            char *vb = valbuf[nval]; value_text(it, vb);
            if (vb[0]) { lg[nlg++] = vb; if (nmdb < 64) mdb[nmdb++] = vb; nval++; }
        }
    }
    if (nlg)  cn_warm(&F_LG,  lg,  nlg);
    if (nmdb) cn_warm(&F_MDB, mdb, nmdb);
    if (nrow) cn_warm(&F_ROW, row, nrow);
    if (nxs)  cn_warm(&F_XS,  xs,  nxs);
}
static void open_picker(item *it)
{
    picker = it; pick_sel = it->val ? clampi(*it->val, 0, it->nch - 1) : 0; pick_pend = -1; sh_fling = 0;
    pick_layout(it, &pick_cols, &pick_chip_w);
    pick_list = pick_cols == 1 || pick_rows() > 3;
    if (pick_list) { pick_cols = 1; sh_scroll_to = 0; pick_show(pick_sel, 1); if (pick_sel > 1) { sh_scroll_to = clampi((pick_sel - 1) * OPT_H, 0, pick_list_max()); sh_scroll.x = sh_scroll_to << 16; } }
    /* b81: the sheet now appears instantly, so anything it has to fetch from the card arrives late and shows up as the
     * panel unrolling band by band -- the old slide-in, in the wrong direction. b83: warm_page() has already put this
     * page's long lists in the pool, so these two calls usually find everything and touch nothing. They stay for the
     * paths that never see a page -- a sheet opened from a preview card or from the LUT page's own controls. */
    { const char *t = it->label; cn_warm(&F_LG, &t, 1); }
    if (pick_list) cn_warm(&F_ROW, it->choices, it->nch);
    else           cn_warm(&F_MDB, it->choices, it->nch);
}
static void pick_apply(int k)
{
    item *it = picker; picker = 0; pick_pend = -1; sh_fling = 0;
    if (it && it->val && k >= 0 && k < it->nch && *it->val != k) { *it->val = k; if (it->changed) it->changed(it); }
}
static void lut_op_changed(item *it) { (void)it; pages_opacity_schedule(); }   /* v4.47: coalesce opacity steps; pages_tick flushes on quiet/menu close */
static item lut_op_item = { "Opacity", IT_INT, 0, IC_LAYERS, &ui_lut_strength, 0, 0, 0, 100, 10, "%", lut_op_changed, 0, "0% = the base only (camera style, or plain V-Log L), 100% = the full LUT", 0 };
static int rep_mult = 1;
static void set_int(item *it, int v)
{
    int st = it->step ? it->step : 1; v = clampi(v, it->min, it->max); v = it->min + (v - it->min + (v >= it->min ? st / 2 : 0)) / st * st; v = clampi(v, it->min, it->max);
    if (it->val && *it->val != v) { *it->val = v; if (it->changed) it->changed(it); }
}
static void open_adjust(item *it) { adj = it; const char *t = it->label; cn_warm(&F_LG, &t, 1); }   /* b81: sheet title, bulk-fetched before the frame */
#define ADJ_TRACK_X 160
#define ADJ_TRACK_W 400
static void adj_from_x(int x)
{
    if (!adj || !adj->val) return; int r = adj->max - adj->min, k = clampi(x - ADJ_TRACK_X, 0, ADJ_TRACK_W);
    set_int(adj, adj->min + (r <= 4000000 ? k * r / ADJ_TRACK_W : r / ADJ_TRACK_W * k));
}
#define IOPT_MIN_H 44
#define IOPT_MAX_H 70                            /* b509: cap touch rows; 62..70 px is comfortable without huge buttons */
/* b508: expanded choices spread over the whole right card top-to-bottom.  Up to seven rows stay large
 * enough for a finger; longer lists scroll with the same full-height rows instead of shrinking to 30 px. */
static int inline_rows(void)
{
    int n = inline_pick ? inline_pick->nch : 0, r = (PV_H - 38) / IOPT_MIN_H;
    if (r < 1) r = 1;
    return n > 0 && n < r ? n : r;
}
static void inline_show(void)
{
    int n = inline_pick ? inline_pick->nch : 0, rows = inline_rows();
    if (!n) { inline_top = 0; return; }
    if (inline_sel < 0) inline_sel = 0; if (inline_sel >= n) inline_sel = n - 1;
    if (inline_sel < inline_top) inline_top = inline_sel;
    if (inline_sel >= inline_top + rows) inline_top = inline_sel - rows + 1;
    if (inline_top > n - rows) inline_top = n - rows;
    if (inline_top < 0) inline_top = 0;
}
static void inline_close(void) { if (inline_pick) { inline_pick = 0; m_dirty_top = 0; } }   /* v4.47: no pg_gen bump: the open/close transition already returns a full-screen dirty range (menu_dirty_top) */
static void inline_open(item *it)
{
    if (!it || !it->val || !it->choices || it->nch <= 0) return;
    { const char *t = it->label; cn_warm(&F_XS, &t, 1); }   /* v4.47: the panel title is F_XS; fetch before the visible frame (pg_gen no longer hides a cold fetch) */
    inline_pick = it; inline_sel = clampi(*it->val, 0, it->nch - 1); inline_top = 0; inline_show();
    L.fling = 0; L.scroll_to = L.scroll.x >> 16; L.scroll.x = L.scroll_to << 16; L.scroll.v = 0;
    m_dirty_top = 0;
}
static void inline_move(int d)
{
    if (!inline_pick) return;
    int n = inline_pick->nch; inline_sel = (inline_sel + d + n) % n; inline_show();
}
static int inline_rh(void) { int rows = inline_rows(), rh = (PV_H - 38) / rows; if (rh > IOPT_MAX_H) rh = IOPT_MAX_H; return rh > 0 ? rh : 1; }
static int inline_top_max(void) { int n = inline_pick ? inline_pick->nch : 0, rows = inline_rows(), m = n - rows; return m > 0 ? m : 0; }
static void inline_apply(int k)
{
    item *it = inline_pick; inline_pick = 0;
    if (it && it->val && k >= 0 && k < it->nch && *it->val != k) { *it->val = k; if (it->changed) it->changed(it); }
    m_dirty_top = 0;
}
static int group_count(void) { return group_open ? group_open->max : 0; }
static item *group_child(int k)
{
    if (!group_open || !group_pg || k < 0 || k >= group_count()) return 0;
    int i = group_idx + 1 + k; if (i < 0 || i >= group_pg->n) return 0;
    return &group_pg->items[i];
}
static void group_close(void) { if (group_open) { group_open = 0; group_sel = 0; m_dirty_top = 0; } }   /* v4.47: no pg_gen bump (see inline_close) */
static void group_move(int d)
{
    int n = group_count(); if (!n) return;
    group_sel = (group_sel + d + n) % n;
}
static void group_open_item(item *it)
{
    if (!it || it->type != IT_FOLD) return;
    const page *pg = 0; int gi = -1;
    for (int i = 0; i < nvr; i++) if (vr[i].it == it) { pg = vr[i].pg; gi = vr[i].idx; break; }
    if (!pg || gi < 0 || gi + 1 >= pg->n) return;
    { const char *t = it->label; cn_warm(&F_XS, &t, 1); }   /* v4.47: the group panel title is F_XS */
    inline_pick = 0; group_open = it; group_pg = pg; group_idx = gi; group_sel = 0;
    L.fling = 0; L.scroll_to = L.scroll.x >> 16; L.scroll.x = L.scroll_to << 16; L.scroll.v = 0;
    m_dirty_top = 0;
}
static void activate(item *it, int from_touch_x)
{
    if (!it) return;
    { const char *why = 0; if (item_blocked(it, &why)) { menu_toast(why, 1600); return; } }
    switch (it->type) {
    case IT_TOGGLE: change(it, 1); break;
    case IT_CHOICE: (void)from_touch_x; inline_open(it); break;
    case IT_ACTION: if ((it->flags & FL_DANGER) || s_has(it->label, "restore default")) { confirm = it; conf_focus = 1; const char *t = it->label; cn_warm(&F_LG, &t, 1); } else if (it->changed) it->changed(it); break;   /* b81: confirm title, bulk-fetched */
    case IT_SUB: if (it->sub) push(SC_PAGE, -1, it->sub); break;
    case IT_FOLD: group_open_item(it); break;
    case IT_INT: if ((it->flags & FL_COMPARE) && from_touch_x < 0) { lcdcal_set_original(!lcdcal_original()); break; }   /* b507: SET = reference compare; Left/Right still step */
        if (from_touch_x >= 0 && it->val) { open_adjust(it); break; }
        if (from_touch_x < 0 && it->val) { int st = it->step ? it->step : 1; if (*it->val + st > it->max) { *it->val = it->min; if (it->changed) it->changed(it); } else change(it, 1); } break;
    default: break;
    }
}
/* b116: the arrows apply at once again. b112/b113 deferred the apply until the arrows went quiet, to hide the cost of
 * a .cube that was not converted yet -- but that is exactly what the user saw as "the picture freezes while the bar
 * still moves, then it races through them". The cost itself is gone: the card now carries .GX3 tables (2203 bytes,
 * read straight into the section by feat_lut_table) instead of ~1 MB .cube text, so one apply is a few milliseconds
 * and there is nothing left to hide. Do not reintroduce a delay here without measuring p_ticks() first. */
/* b227: u2s() went with the "slow apply" toast -- nothing applies synchronously from this page any more. */
/* b183: the peek pill defers the flip to feat_tick (feat_lut_toggle), so a run of flips costs one apply, not one
 * per tap. The picture and the pill are the feedback; no toast, or every frame of the peek would be a full repaint. */
static void lut_pill(int idx) { int want = idx < 0 ? 0 : idx + 1; feat_lut_toggle(want); lut_shown = want; }
/* b227: when nothing is waiting to be applied, cfg.lut is the truth again (a LUT that fails to load clears it, and
 * a stashed film restored under an LUT changes nothing here but keeps the two in step). */
static void lut_sync(void) { if (!feat_look_defer_pending()) lut_shown = cfg.lut; }
static void lut_set_q(int idx, int quiet)
{
    /* b227: the arrows used to apply the LUT synchronously, one full rebuild per tap, while the film shelf has deferred
     * and coalesced its steps since b182 -- that difference is the stutter felt when flipping quickly between the two
     * peek screens. Same machinery for both now: feat_lut_toggle() parks the choice and feat_tick's leading/trailing
     * edge (look_window) runs it, so a quick run of taps costs one or two applies instead of one per tap. The name goes
     * to the toast right away, from the target, because cfg.lut is only written when the apply runs. */
    int want = idx < 0 ? 0 : idx + 1;
    feat_lut_toggle(want);
    lut_shown = want;
    if (quiet) return;
    menu_toast(want && want <= n_luts ? feat_lut_display_name(want - 1) : "Live LUT off", 1200);
}
static void lut_set(int idx) { lut_set_q(idx, 0); }
/* b107: held Fn2 on the camera's own screen lands on the Live LUT page in the same peek state: the picture stays
 * visible, one bar at the bottom, every arrow press applying a LUT at once. build_lut() lists "On the card" first, so
 * the card's own .cube files are four rows from the top. The cursor starts on the first LUT (or on the one that is on)
 * but nothing is applied: b108's On/Off pill decides, so a LUT the user switched off stays off the next time. */
void menu_open_lut(void)
{
    lut_sync();                                   /* lut_shown is -1 before the first draw; use the running cfg.lut */
    if (!open_peek(SK_LUT) || !compact || lut_shown > 0) return;
    for (int r = 0; r < nlr; r++) for (int c = 0; c < 2; c++)
        if (lut_cell_at(r, c) >= 0) { L.sel = r; lut_col = c; lut_pane = 0; list_show(r, 1); return; }
}
static void cube_import_go(item *it)
{
    (void)it;
    if (p_recording()) { menu_toast("Not while recording", 1600); return; }
    if (feat_cube_count() <= 0) { menu_toast("No .cube files in \\LUTS", 1600); return; }
    if (!feat_cube_batch_start()) return;
    menu_run_app(cube_conv_draw, cube_conv_key);
    app_title = "Convert card cubes";
}
static item cube_import_confirm = {"Import card LUTs", IT_ACTION, FL_DANGER, IC_SD_CARD, 0, 0,0, 0,0,0,0, cube_import_go, 0,
    "Convert all .cube files in \\LUTS? Converted sources are removed from the card; keep computer backups first.", 0};
void menu_card_convert(void)
{
    if (p_recording()) { menu_toast("Not while recording", 1600); return; }
    if (feat_cube_count() <= 0) { menu_toast("No .cube in \\LUTS - use 8.3 uppercase names (e.g. FUJICC.CUB)", 2600); return; }
    conf_focus = 1; confirm = &cube_import_confirm;
}
static void cube_focus_first_new(void)
{
    const char *n = feat_cube_first_new();
    if (!n || !n[0]) return;
    for (int i = 0; i < n_luts; i++) if (lut_group[i] == LUT_GROUP_CARD) {
        int k = 0; while (n[k] && lut_name[i][k] == n[k]) k++;
        if (!n[k] && !lut_name[i][k]) {
            int col = 0, r = lut_find(i, &col);
            if (r >= 0) { L.sel = r; lut_col = col; lut_pane = 0; list_show(r, 1); }
            return;
        }
    }
}
void menu_card_delete(void) { if (p_recording()) { menu_toast("Not while recording", 1600); return; } cd_open(); menu_run_app(card_del_draw, card_del_key); app_title = "Card LUTs"; }
static void lut_base_toggle(void)
{
    feat_look_flush_now();                       /* ON badge may already show the new card LUT while apply is still queued */
    if (cfg.lut > 0 && cfg.lut <= n_luts && feat_lut_is_card(cfg.lut - 1)) {
        feat_lut_set_base(cfg.lut - 1, !feat_lut_base(cfg.lut - 1));
        menu_toast(feat_lut_base(cfg.lut - 1) ? "Base V-Log L: the LUT gets V-Log input" : "Base camera style: on top of the Photo Style", 1600);
    } else menu_toast("Apply a card LUT first", 1600);
}
static void lut_activate(int r, int dx)
{
    switch (lr_kind[r]) {
    case LR_OFF: lut_set(-1); break;
    case LR_STRENGTH: { int o = ui_lut_strength; ui_lut_strength = clampi(ui_lut_strength + (dx ? dx : 1) * 10, 0, 100); if (!dx && o == 100) ui_lut_strength = 0;
        if (ui_lut_strength != o && lut_shown > 0) pages_opacity_schedule(); break; }  /* v4.47: the live table follows the strength on the idle flush */
    case LR_LUT: case LR_LUT2: { int k = lut_sel_lut(); if (k >= 0) lut_set(lut_shown == k + 1 ? -1 : k); break; }
    case LR_IMPORT: menu_card_convert(); break;
    case LR_BASE: lut_base_toggle(); break;
    case LR_DELETE: menu_card_delete(); break;
    }
}
/* ---------------------------------------------------------------- keys */
/* b52: turn the help page in the preview card -- PLAY, or a tap on the pager line */
static void help_turn(const item *it)
{
    if (!it || !it->help || hp_it != it) return;
    /* b520: last page used to jump back to page 0 (labelled "<"). Step back one page instead. */
    if (hp_more) hp_pg++; else if (hp_pg) hp_pg--;
}
static void key_page(u32 k)
{
    item *it = L.n ? vr[L.sel].it : 0;
    if (k & K_UP) list_move(-1, 1);
    if (k & K_DOWN || k & K_DIAL) list_move(1, 1);
    if (k & K_LEFT) { if (it && it->type == IT_FOLD) activate(it, -1); else if (it && (it->type == IT_TOGGLE || it->type == IT_CHOICE || it->type == IT_INT)) change(it, -1); else pop(); }
    if (k & K_RIGHT) { if (it && it->type == IT_FOLD) activate(it, -1); else if (it && (it->type == IT_TOGGLE || it->type == IT_CHOICE || it->type == IT_INT)) change(it, 1); else if (it && it->type == IT_SUB) activate(it, -1); }
    if (k & K_MENU) activate(it, -1);
    if (k & K_PLAY) help_turn(it);
}
static void key_lut(u32 k)
{
    if (k & K_FN1) { open_adjust(&lut_op_item); return; }
    if (lut_pane == 0) {
        if (k & K_UP) { list_move(-1, 1); if (L.n && lr_kind[L.sel] != LR_LUT2) lut_col = 0; }
        if (k & (K_DOWN | K_DIAL)) { list_move(1, 1); if (L.n && lr_kind[L.sel] != LR_LUT2) lut_col = 0; }
        if (k & K_LEFT) {
            if (lr_kind[L.sel] == LR_STRENGTH) lut_activate(L.sel, -1);   /* hint "<> Change": actually change opacity */
            else if (lut_col) lut_col = 0;
        }
        if (k & K_RIGHT) {
            if (lr_kind[L.sel] == LR_STRENGTH) lut_activate(L.sel, 1);
            else if (lr_kind[L.sel] == LR_LUT2 && lut_col == 0 && lr_val2[L.sel] >= 0) lut_col = 1;
            else if (lr_kind[L.sel] == LR_LUT || lr_kind[L.sel] == LR_LUT2 || lr_kind[L.sel] == LR_OFF) {
                /* Also reachable from Off (and therefore from an empty card LUT list): the right pane still holds
                 * V-Log and the import/base/delete buttons, which keyboard users must be able to reach. */
                lut_pane = 1; lut_col = 0; int cur = lut_shown > 0 ? lut_shown - 1 : lut_sel_lut();
                lut_vsel = 0; for (int v = 0; v < 3; v++) if (lut_vlog_ids[v] == cur) lut_vsel = v;
            }
        }
        if (k & K_MENU) { lut_pane = 0; lut_activate(L.sel, 0); }
    } else if (lut_pane == 1) {
        if (k & K_UP) { if (lut_vsel > 0) lut_vsel--; }
        if (k & (K_DOWN | K_DIAL)) { if (lut_vsel < 2) lut_vsel++; }
        if (k & K_LEFT) lut_pane = 0;
        if (k & K_RIGHT) { lut_pane = 2; lut_msel = 0; }
        if (k & K_MENU) { int id = lut_vlog_ids[lut_vsel]; if (id >= 0) lut_set(lut_shown == id + 1 ? -1 : id); }
    } else {
        if (k & K_UP) { if (lut_msel > 0) lut_msel--; }
        if (k & (K_DOWN | K_DIAL)) { if (lut_msel < 2) lut_msel++; }
        if (k & K_LEFT) lut_pane = 1;
        if (k & K_MENU) { if (lut_msel == 0) menu_card_convert(); else if (lut_msel == 1) lut_base_toggle(); else menu_card_delete(); }
    }
}
static void shelf_step(int d)
{
    int t = sh_target + d;
    if (t < 0 || t >= sh_n) return;
    sh_target = t;
    sh_pos.x = t << 16; sh_pos.v = 0;   /* v4.47: key steps snap like the compact preview (peek_film_step); the spring is for touch drags.  This stops the ~150-250 ms ten-band no_hash storm after every Left/Right. */
}
static void shelf_load(void)
{
    if (!sh_n) return; int f = sh_list[sh_target];
    if (f == cfg.look && f) { load_film(0); menu_toast("Film unloaded: camera style", 1500); return; }
    load_film(f); sh_pos.x = sh_target << 16; sh_pos.v = 0;
}
/* b215: the film detail screen is gone and its one action worth keeping -- the favourite bit -- moved onto the shelf.
 * PLAY (and AF/AE lock, which opened the detail before) saves / unsaves the film under the cursor. No toast: the pill
 * on the name block changes and a toast would keep menu_animating() true for its whole life (the b182/b183 lesson).
 * On the favourites page the list it was reached from has to follow, so the cursor is put back inside it here, before
 * the shelf is drawn again (b184's code, unchanged). Film 0 on the LUMIX page is the camera style and has no bit. */
static void shelf_fav(void)
{
    if (!sh_n) return;
    int f = sh_list[clampi(sh_target, 0, sh_n - 1)];
    if (f < 1) return;
    feat_fav_toggle(f);
    if (sh_group == SH_FAV) { shelf_fill(SH_FAV, f); if (sh_target >= sh_n) sh_target = sh_n ? sh_n - 1 : 0; sh_pos.x = sh_target << 16; sh_pos.v = 0; }
}
/* b216: Fine-tune from the shelf. The detail screen that held the button went in b215 and the home card's button is a
 * long way round, so Fn1 tunes the film under the cursor. It is loaded first when it is not the active one: load_film()
 * defers the apply to feat_tick (b28), but cfg.look is already the new film, so the page opens on the right values. */
static void shelf_tune(void)
{
    if (!sh_n) return;
    int f = sh_list[clampi(sh_target, 0, sh_n - 1)];
    if (f < 1) return;                                          /* 0 on the LUMIX page is the camera style: nothing to tune */
    if (f != cfg.look) load_film(f);
    push(SC_PAGE, SECT_FINETUNE, 0);
}
static void key_shelf(u32 k)
{
    if (k & K_LEFT) shelf_step(-1);
    if (k & (K_RIGHT | K_DIAL)) shelf_step(1);
    if (k & K_UP) shelf_switch(-1);
    if (k & K_DOWN) shelf_switch(1);
    if (k & K_MENU) shelf_load();
    if (k & K_FN1) shelf_tune();                          /* b216: was nowhere -- the detail screen's button is gone */
    if (k & (K_PLAY | K_AFAE)) shelf_fav();                  /* b215: was "open the film detail" */
}
/* home (touch pass): the film card (with its Fine-tune button) and a block of tiles sized by how often each is used */
static int tile_band(int i)                            /* 0 the Live LUT, 1 Video / Exposure & Focus, 2 the rest */
{
    return i <= 1 ? 0 : i <= 3 ? 1 : 2;
}
static void tile_rect(int i, int *x, int *y, int *w, int *h)          /* i: section 1..nsects-1 */
{
    /* b234: area follows use, not arithmetic. The film card keeps the whole left column, and of the eight pages the
     * Live LUT is the one people come back to shot after shot, so it gets a single 484 x 160 block across the top;
     * Video and Exposure & Focus are set once a session and share a 96 px band; Overlays, Interface, Tools and About
     * are configured once and then left alone, so they sit as four 112 x 104 cells at the bottom. Band heights come
     * out of the 384 px between HOME_TOP and HOME_BOT (less the 12 px gaps) in the ratio 160 : 96 : 104, and a band
     * with no sections hands its share to the others. */
    static const int BW[3] = { 160, 96, 104 };
    int cnt[3] = { 0, 0, 0 }, sum = 0, nb = 0, top[3], hh[3];
    for (int k = 1; k < nsects; k++) cnt[tile_band(k)]++;
    for (int b = 0; b < 3; b++) if (cnt[b]) { sum += BW[b]; nb++; }
    if (!sum) { *x = HG_X; *y = HOME_TOP; *w = HG_W; *h = HOME_BOT - HOME_TOP; return; }
    int avail = (HOME_BOT - HOME_TOP) - (nb - 1) * GAP, cum = 0, prev = 0, yy = HOME_TOP;
    for (int b = 0; b < 3; b++) {
        if (!cnt[b]) { top[b] = yy; hh[b] = 0; continue; }            /* an empty band costs no gap and keeps its neighbours taller */
        cum += BW[b]; int end = avail * cum / sum;
        top[b] = yy; hh[b] = end - prev; yy += hh[b] + GAP; prev = end;
    }
    int b = tile_band(i), k = 0;
    for (int j = 1; j < i; j++) if (tile_band(j) == b) k++;            /* where in its band */
    int cols = cnt[b] > 4 ? 4 : cnt[b]; if (cols < 1) cols = 1;
    int rows = (cnt[b] + cols - 1) / cols, r = k / cols, c = k % cols;
    int left = cnt[b] - r * cols, m = left < cols ? (left < 1 ? 1 : left) : cols;
    int cw = (HG_W - (m - 1) * GAP) / m, chh = (hh[b] - (rows - 1) * GAP) / rows;
    *w = cw; *x = HG_X + c * (cw + GAP); *y = top[b] + r * (chh + GAP); *h = chh;
}
#define FT_H 96                                       /* the card's Fine-tune button zone */
static void home_rect(int c, int *x, int *y, int *w, int *h)
{
    if (c < 0) { *x = HC_X; *y = HC_Y + HC_H - FT_H; *w = HC_W; *h = FT_H; return; }
    if (c == 0) { *x = HC_X; *y = HC_Y; *w = HC_W; *h = ft_live() ? HC_H - FT_H : HC_H; return; }
    tile_rect(c, x, y, w, h);
}
/* arrow keys on the home grid: the nearest element in that direction; one that overlaps the current one across the
 * direction of travel wins over one that does not (the card's right neighbour is the first tile of its row) */
/* b228: nothing on the home grid draws the list bar, but list_tick() still springs it, so every cursor move there
 * called the menu "animating" for ~200 ms -- ten bands a frame with no pixel to change. Park it on the selection. */
static void hl_park(void) { if (L.n) { L.hl.x = L.y[L.sel] << 16; L.hl.v = 0; L.hlh.x = L.h[L.sel] << 16; L.hlh.v = 0; } }
static void home_move(int dx, int dy)
{
    int cur = home_ft ? -1 : L.sel, best = -99, bd = 1 << 30, ax, ay, aw, ah; home_rect(cur, &ax, &ay, &aw, &ah);
    for (int c = ft_live() ? -1 : 0; c < nsects; c++) { if (c == cur) continue; int bx, by, bw, bh; home_rect(c, &bx, &by, &bw, &bh);
        /* Vertical direction must use the gap between the current edge and the candidate's facing edge for BOTH
         * directions.  Up used ay - (by+bh), which is negative for every tile above the cursor, so Up was mostly a
         * dead key (and with a wider tolerance it picked the full-height film card -- "Up moves left"). */
        int acx = ax + aw / 2, acy = ay + ah / 2, bcx = bx + bw / 2, bcy = by + bh / 2;
        if (dx && (dx > 0 ? bcx <= acx + 8 : bcx >= acx - 8)) continue;   /* candidate must really be in that direction */
        if (dy && (dy > 0 ? bcy <= acy + 8 : bcy >= acy - 8)) continue;
        if (dy < 0 && cur >= 1 && c == 0) continue;          /* never let Up from the right grid jump to the film card */
        if (cur == 0 && dy > 0) {
            /* With a running film/LUT the card's Fine-tune button is the next stop on Down; only without one fall
             * through to the first tile row (Video / Photo).  Skipping the button made it unreachable by cursor. */
            if (ft_live()) { if (c != -1) continue; }
            else if (tile_band(c) != 1) continue;
        }
        int along = dx ? (dx > 0 ? bx - (ax + aw) : ax - (bx + bw)) : (dy > 0 ? by - (ay + ah) : ay - (by + bh));
        if (!(cur == 0 && dy > 0) && along < -120) continue;  /* card is full height: allow its Down to the row below */
        int ov = dx ? (by < ay + ah && by + bh > ay) : (bx < ax + aw && bx + bw > ax);
        int across = ov ? 0 : dx ? ABS((by + bh / 2) - (ay + ah / 2)) : ABS((bx + bw / 2) - (ax + aw / 2));
        int d = along * 4 + across * 2 + (ov ? (dx ? by : bx) / 8 : 0); if (d < bd) { bd = d; best = c; } }
    if (best != -99) { home_ft = best < 0; if (best >= 0) L.sel = best; hl_park(); }
}
static void key_home(u32 k)
{
    /* b227: `tunable` = a film or a Live LUT is running -- both have something the Fine-tune page can edit, and both
     * draw the button, so every place that used to test cfg.look only tests this instead. */
    int tunable = ft_live();
    if (!tunable) home_ft = 0;                                   /* b223: the button is not there without one of them */
    if (k & K_FN1) { if (tunable) push(SC_PAGE, SECT_FINETUNE, 0); return; }   /* b216: the same page the card's button opens */
    if (k & K_UP) home_move(0, -1);
    if (k & K_DOWN) home_move(0, 1);
    if (k & K_LEFT) home_move(-1, 0);
    if (k & K_RIGHT) home_move(1, 0);
    if (k & K_DIAL) { if (home_ft) { home_ft = 0; L.sel = 1 % nsects; } else if (L.sel == 0 && tunable) home_ft = 1; else L.sel = (L.sel + 1) % nsects; hl_park(); }
    if (k & K_MENU) { if (home_ft && tunable) push(SC_PAGE, SECT_FINETUNE, 0); else open_section(L.sel); }
}
static void key_picker(u32 k)
{
    item *it = picker; int n = it->nch, c = pick_list ? 1 : pick_cols;
    if (k & K_UP) pick_sel = pick_sel - c >= 0 ? pick_sel - c : pick_list ? n - 1 : pick_sel;
    if (k & K_DOWN) pick_sel = pick_sel + c < n ? pick_sel + c : pick_list ? 0 : pick_sel;
    if (k & K_DIAL) pick_sel = (pick_sel + 1) % n;
    if (!pick_list && (k & K_LEFT)) pick_sel = (pick_sel + n - 1) % n;
    if (!pick_list && (k & K_RIGHT)) pick_sel = (pick_sel + 1) % n;
    if (k & (K_UP | K_DOWN | K_DIAL | K_LEFT | K_RIGHT)) { if (pick_pend >= 0) pick_pend = pick_sel; pick_show(pick_sel, 0); }
    if ((k & K_MENU) || (pick_list && (k & K_RIGHT))) { if (risky(it) && pick_pend != pick_sel) pick_pend = pick_sel; else pick_apply(pick_sel); return; }
    if (k & (K_FN2 | K_HALF) || (pick_list && (k & K_LEFT))) { picker = 0; pick_pend = -1; sh_fling = 0; }
}
static void key_adjust(u32 k)
{
    if (k & (K_LEFT | K_DOWN)) change(adj, -1);
    if (k & (K_RIGHT | K_UP | K_DIAL)) change(adj, 1);
    if (k & (K_MENU | K_FN2 | K_HALF)) adj = 0;
}
static int peek_film_step(int d)
{
    pf_dir = d; pf_t0 = now;
    shelf_step(d);
    /* b185: the shelf is not drawn in the preview, but its spring keeps running after sh_target -- and the spring, not
     * the film apply, is what kept a fast flick stuttering. menu_animating() reads this pair (bits 0x0010/0x0020) and
     * render() skips the band hash whenever the menu counts as animating, so every step restarted a ten-band, 1.38 MB
     * frame -- every frame -- for the ~200 ms the spring needs. Flicking through films never let it finish, so the
     * picture was recomposed ten times over while the camera was trying to render live view. Put the strip where the
     * cursor already is on the step itself; exiting the preview then lands on the right film instead of sliding to it. */
    sh_pos.x = sh_target << 16; sh_pos.v = 0;
    if (sh_n) { load_film(sh_list[sh_target]); } return 1;
}
/* b108: the On/Off pill. Both peek pages can leave the effect on the picture or take it off, and the choice stays
 * where it was left: it is cfg.look / cfg.lut, i.e. the same two values the full pages write, so it survives a power
 * cycle and the next hold gesture opens on "Off" instead of applying something behind the user's back. */
static void peek_toggle(void)
{
    int s = stk[sp].scr;
    if (s == SC_SHELF) {
        /* b183: no toast. The picture itself and the status pill already say on or off, and a toast keeps
         * menu_animating() true for its whole life -- a ten-band repaint on every frame while the pill is flipped
         * back and forth. That, more than the apply, is what made flipping feel like a freeze. */
        if (cfg.look) load_film_ex(0, 1);
        else if (sh_n) load_film_ex(sh_list[sh_target], 1);
        return;
    }
    if (s == SC_LUT) {
        if (lut_shown > 0) lut_pill(-1);
        else { int k = lut_sel_lut(); if (k < 0) k = lut_step_item(0); if (k >= 0) lut_pill(k); }
    }
}
/* b449: the film shelf preview uses the same key map and the same top hint bar as the Live LUT
 * preview: SET toggles the film On/Off, Left/Right/Dial step the film, DISP/Fn2 close.  Up/Down
 * no longer toggle on the shelf (the LUT preview never used them); SET is the one toggle key. */
static void key_peek(u32 k)
{
    int s = stk[sp].scr;
    if (k & K_MENU) {
        if (s == SC_LUT || s == SC_SHELF) { peek_toggle(); return; }   /* b420: SET = On/Off */
        compact = 0; return;
    }
    if (k & (K_DISP | K_FN2)) { compact = 0; return; }
    if (s == SC_SHELF) {
        if (k & (K_UP | K_LEFT)) peek_film_step(-1);
        if (k & (K_DOWN | K_DIAL)) peek_film_step(1);
        if (k & K_RIGHT) { if (sh_n) { int f = sh_list[clampi(sh_target, 0, sh_n - 1)]; if (f >= 1) { compact = 0; shelf_tune(); } } }
        return;
    }
    if (s == SC_LUT) {
        if (k & (K_UP | K_LEFT)) { int kk = lut_step_item(-1); if (kk >= 0) { lut_set_q(kk, 1); pf_dir = -1; pf_t0 = now; } }
        if (k & (K_DOWN | K_DIAL)) { int kk = lut_step_item(1); if (kk >= 0) { lut_set_q(kk, 1); pf_dir = 1; pf_t0 = now; } }
        if (k & K_RIGHT) { if (lut_shown > 0) { compact = 0; push(SC_PAGE, SECT_FINETUNE, 0); } }
        return;
    }
    if (s == SC_PAGE) { item *it = L.n ? vr[L.sel].it : 0; if (k & K_UP) list_move(-1, 1); if (k & K_DOWN) list_move(1, 1);
        if (it && it->type == IT_FOLD) { if (k & (K_LEFT | K_RIGHT | K_DIAL)) { compact = 0; group_open_item(it); } }   /* b476: open group submenu */
        else { if (k & K_LEFT) change(it, -1); if (k & (K_RIGHT | K_DIAL)) change(it, 1); } }
}
void menu_key(u32 k, u32 held)
{
    (void)held;
    if (!g_open && s9_is_open()) { s9_key(k, held); return; }   /* S9: */
    if (!g_open) return;
    if (k & (K_FN2 | K_DISP)) pages_flush_pending();   /* v4.47: commit a pending apply when actually leaving the page (back / peek) */
    if (k) { touch_mode = 0; L.fling = 0; sh_fling = 0; }            /* the hints follow the input used last; a key ends a touch glide */
    if (k & K_HALF) { menu_close(); return; }
    if (stk[sp].scr == SC_APP) { if ((k & K_FN2) || (app_key && !app_key(k))) pop(); return; }
    if (confirm) { if (k & (K_UP | K_DOWN | K_RIGHT | K_DIAL)) conf_focus = !conf_focus;
        if (k & K_MENU) { item *it = confirm; confirm = 0; if (conf_focus && it->changed) it->changed(it); } else if (k & (K_FN2 | K_LEFT)) confirm = 0; return; }
   if (adj) { key_adjust(k); return; }
   if (picker) { key_picker(k); return; }
   if (inline_pick) {
       if (k & (K_FN2 | K_LEFT)) { inline_close(); return; }
       if (k & K_UP) { inline_move(-1); return; }
       if (k & (K_DOWN | K_DIAL)) { inline_move(1); return; }
       if (k & (K_MENU | K_RIGHT)) { inline_apply(inline_sel); return; }
       return;
   }
   if (group_open) {
       if (k & (K_FN2 | K_LEFT)) { group_close(); return; }
       if (k & K_UP) { group_move(-1); return; }
       if (k & (K_DOWN | K_DIAL)) { group_move(1); return; }
       if (k & (K_MENU | K_RIGHT)) { item *c = group_child(group_sel); if (c) activate(c, -1); return; }
       return;
   }
   if (compact) { key_peek(k); return; }
    if (k & K_DISP) { compact = 1; peek_enter(); return; }
    if (k & K_FN2) { pop(); return; }
    switch (stk[sp].scr) {
    case SC_HOME: key_home(k); break;
    case SC_PAGE: key_page(k); break;
    case SC_LUT: key_lut(k); break;
    case SC_SHELF: key_shelf(k); break;
    }
}
/* ---------------------------------------------------------------- touch (touch pass, night 4)
 * Every screen registers its targets while it draws (ui_hit, first band of the frame), so what is on screen is exactly
 * what can be hit. Press: the target under the finger (or the nearest within TOUCH_SLOP) shows its pressed state.
 * Release on the same target = tap; moving more than DRAG_TH px turns the touch into a drag: vertical in a list scrolls
 * (momentum, rubber band), horizontal on a number row scrubs the value, from the left edge goes back, elsewhere on a section
 * page switches section; a release off the target cancels. Steppers repeat while held (380 ms, then faster). */
#define HT(t, i) ((t) << 12 | ((i) & 0xfff))
 enum { T_ROW = 1, T_TILE, T_CARD, T_FT, T_OPT, T_OK, T_CANCEL, T_DONE, T_SCRIM, T_MINUS, T_PLUS, T_SLIDE, T_SHTAB, T_CAN, T_INFO, T_PEEK, T_HPG, T_APPBK, T_LUT, T_CDEL, T_CDELOK, T_IOPT, T_GOPT, T_PNL, T_PLIST, T_LVLOG, T_LIMPORT, T_LBASE, T_LDELETE };
static int section_page(void) { const frame *f = &stk[sp]; return f->scr == SC_PAGE && !f->pg && f->sect >= 0 && f->sect < nsects && !s9_ret; }
static int in_list(int x, int y) { return y >= L.top && y < L.top + L.vis && x >= L.x && x < L.x + L.w; }
/* the scrolling part of the long picker: below its title bar, inside the sheet's border */
static int in_sheet_list(int x, int y)
{
    int sy, top, vis;
    if (!picker || !pick_list) return 0;
    sy = SCR_H - sheet_h(); if (sy < SHEET_TOP_MIN) sy = SHEET_TOP_MIN;
    top = sy + 84; vis = pick_list_vis();
    return y >= top && y < top + vis && x >= 8 && x < SCR_W - 8;
}
static int pressed_id(void)
{
    if (!tc.down || tc.id < 0 || tc.mode == M_SLIDER || (tc.drag && tc.mode != M_NONE)) return -1;
    return !tc.drag || ui_hit_find(tc.x, tc.y, TOUCH_SLOP, 0) == tc.id ? tc.id : -1;
}
static int scrub_value(const item *it, int sval, int dx)
{
    if (!is_wide_int(it)) return sval + dx * (it->max - it->min) / 300;
    int st = it->step ? it->step : 1, n = dx / 8; n += n * ABS(dx) / 120; return sval + n * st;
}
static int ui_sig(void) { return stk[sp].scr | sp << 4 | (picker != 0) << 8 | (confirm != 0) << 9 | (adj != 0) << 10 | compact << 11 | (int)(stk[sp].sect & 0xff) << 12 | (fold_seq & 0x3f) << 20 | (inline_pick != 0) << 26 | (group_open != 0) << 27; }
static void fire(int id, int x, int y)
{
    int t = id >> 12, i = id & 0xfff, s = stk[sp].scr, sig = ui_sig();
    if (id == UI_BACK) { if (inline_pick) { inline_close(); return; } if (group_open) { group_close(); return; } if (sp > 0 || s9_ret) pop(); }
    else if (id == UI_PEEK) { compact = 1; peek_enter(); }
    else if (id == UI_CLOSE) { menu_close(); return; }
    else switch (t) {
    case T_ROW:
        if (s == SC_PAGE && i < nvr) {
            if (inline_pick) { int same = (vr[i].it == inline_pick); inline_close(); if (same) break; }
            if (group_open) { int same = (vr[i].it == group_open); group_close(); if (same) break; }
            item *it = vr[i].it; L.sel = i; activate(it, x);
        }
        else if (s == SC_LUT && i < nlr) { L.sel = i; lut_col = 0; lut_pane = 0;
            if (lr_kind[i] == LR_STRENGTH) open_adjust(&lut_op_item); else lut_activate(i, 0); }
        break;
    case T_LUT: if (s == SC_LUT) { int r = i >> 1, c = i & 1; if (r < nlr && lut_cell_at(r, c) >= 0) { L.sel = r; lut_col = c; lut_pane = 0; lut_activate(r, 0); } } break;
    case T_LVLOG: if (s == SC_LUT && i >= 0 && i < 3) { int id = lut_vlog_ids[i]; if (id >= 0) { lut_pane = 1; lut_vsel = i; lut_set(lut_shown == id + 1 ? -1 : id); } } break;
    case T_LIMPORT: if (s == SC_LUT) { lut_pane = 2; lut_msel = 0; menu_card_convert(); } break;
    case T_LBASE: if (s == SC_LUT) { lut_pane = 2; lut_msel = 1; lut_base_toggle(); } break;
    case T_LDELETE: if (s == SC_LUT) { lut_pane = 2; lut_msel = 2; menu_card_delete(); } break;
    case T_CDEL: if (s == SC_APP && i >= 0 && i < cd_n) { cd_sel = i; cd_confirm = 0; cd_show(); } break;
    case T_CDELOK: if (s == SC_APP) { if (!cd_confirm) cd_confirm = 1; else cd_do_delete(); } break;
    case T_TILE: L.sel = i; home_ft = 0; open_section(i); break;
    case T_CARD: L.sel = 0; home_ft = 0; open_section(0); break;
    case T_FT: if (!ft_live()) break; home_ft = s == SC_HOME; push(SC_PAGE, SECT_FINETUNE, 0); break;
    case T_OPT: if (picker) { pick_sel = i; if (risky(picker)) pick_pend = i; else pick_apply(i); } break;
    case T_OK: if (confirm) { item *it = confirm; confirm = 0; if (it->changed) it->changed(it); } else if (picker && pick_pend >= 0) pick_apply(pick_pend); break;
    case T_CANCEL: confirm = 0; picker = 0; pick_pend = -1; sh_fling = 0; break;
    case T_APPBK: pop(); break;                             /* b225: the Back pill of a full-bleed app page */
    case T_DONE: case T_SCRIM: if (t == T_SCRIM && i) break; adj = 0; picker = 0; confirm = 0; pick_pend = -1; sh_fling = 0; break;
    case T_MINUS: case T_PLUS: if (adj) { int st = adj->step ? adj->step : 1; set_int(adj, *adj->val + (t == T_PLUS ? 1 : -1) * st * rep_mult); } break;
    case T_SHTAB: if (i != sh_group && shelf_visible(i)) { int g = 0; while (sh_group != i && g++ < SH_COUNT) shelf_switch(i > sh_group ? 1 : -1); } break;
    case T_CAN: { int d = i - 8; if (!d) shelf_load(); else if (sh_n) sh_target = clampi(sh_target + d, 0, sh_n - 1); } break;
    case T_INFO: shelf_fav(); break;                       /* b215: the name block saves the film (it opened the detail before) */
    case T_PEEK: if (i == 3) { compact = 1; peek_enter(); } else if (i == 5) peek_toggle(); else if (i == 6) { /* b450: black strip swallowed, only the switch acts */ } else if (i == 0) key_peek(K_LEFT); else if (i == 1) key_peek(K_RIGHT); else compact = 0; break;
    case T_PLIST: if (s == SC_SHELF || s == SC_LUT) peek_pick(i); break;
    case T_HPG: if (s == SC_PAGE && L.n) help_turn(vr[L.sel].it); break;
    case T_IOPT: if (s == SC_PAGE && inline_pick) { inline_sel = i; inline_apply(i); } break;
    case T_GOPT: if (s == SC_PAGE && group_open) { item *c = group_child(i); if (c) { group_sel = i; activate(c, -1); } } break;
    case T_PNL: if (s == SC_PAGE) { if (inline_pick) inline_close(); else if (group_open) group_close(); } break;
    }
    if (ui_sig() != sig) { tap_t = now; tap_x = x; tap_y = y; }
}
static int drag_mode(void)
{
    int s = stk[sp].scr;
    if (inline_pick && tc.axis == 2 && tc.x0 >= INL_X && tc.x0 < INL_X + INL_W && tc.y0 >= PV_Y && tc.y0 < PV_Y + PV_H)
        return M_INLINE;                     /* vertical drag inside the expanded choice panel scrolls its own rows */
    if (inline_pick || group_open) return M_NONE;
    if (compact) {
        /* b450: a drag starting on the bottom strip must not step film/LUT either; only the
         * ON/OFF pill answers touch there, and a drag on the pill is not a toggle. */
        if ((s == SC_SHELF || s == SC_LUT) && tc.y0 >= SCR_H - 100) return M_NONE;
        if ((s == SC_SHELF || s == SC_LUT) && tc.x0 >= PK_X && tc.x0 < PK_X + PK_W && tc.y0 >= PK_Y && tc.y0 < PK_Y + PK_H) return M_NONE;  /* b487: left list panel */
        return tc.axis == 1 ? M_SWIPE : M_NONE;
    }
    if (picker && pick_list && tc.axis == 2 && tc.y0 >= SHEET_TOP_MIN + 84) return M_SHEET;
    if (picker || confirm || adj) return M_NONE;
    if (tc.axis == 1 && tc.x0 < EDGE_W && (sp > 0 || s9_ret || s == SC_HOME)) return M_EDGE;   /* b233: home has no close button */
    if (s == SC_PAGE && stk[sp].sect == SECT_FINETUNE) return M_NONE;   /* b496: 7 rows fit exactly; no list scrolling */
    if ((s == SC_PAGE || s == SC_LUT) && in_list(tc.x0, tc.y0)) {
        if (tc.axis == 2) return M_SCROLL;
        if (tc.kind & HK_SCRUB) return M_SCRUB;
        return M_NONE; }
    /* b334: the stage starts right of the 92 px category rail (x 12..104) -- a horizontal swipe that starts on a
     * rail button must select a shelf, not drag the films; and the drag band follows the canisters down to their
     * floor (312) instead of the old 262. */
    if (s == SC_SHELF && tc.x0 >= 112 && tc.y0 > TABS_Y + 36 && tc.y0 < FLOOR_Y + 30) return tc.axis == 1 ? M_SHELF : M_SHELFV;
    return M_NONE;
}
static int page_scrub(int i);
static int lut_scrub(int i);
static void emit_list_hits(int (*scrub)(int))
{
    for (int i = 0; i < L.n; i++) {
        int y = row_y(i); if (y + L.h[i] < L.top - 2 || y > L.top + L.vis + 2) continue;
        if (stk[sp].scr == SC_LUT && lr_kind[i] == LR_LUT2) {
            int gap = LUT_GRID_GAP, cw = LUT_CELL_W, y0 = y < L.top ? L.top : y, y1 = y + L.h[i] > L.top + L.vis ? L.top + L.vis : y + L.h[i];
            for (int c = 0; c < 2; c++) if (lut_cell_at(i, c) >= 0 && y1 - y0 > 8) {
                int x = P_X + c * (cw + gap);
                ui_hit(x, y0, cw, y1 - y0, HT(T_LUT, i * 2 + c), HK_LIST | (y1 - y0 < L.h[i] ? HK_CLIPPED : 0));
            }
            continue;
        }
        if (list_ok(i)) {
            int y0 = y < L.top ? L.top : y, y1 = y + L.h[i] > L.top + L.vis ? L.top + L.vis : y + L.h[i];
            if (y1 - y0 > 8) ui_hit(L.x, y0, L.w, y1 - y0, HT(T_ROW, i), HK_LIST | (y1 - y0 < L.h[i] ? HK_CLIPPED : 0) | (scrub && scrub(i) ? HK_SCRUB : 0));
        }
    }
}
static void sync_list_hits(void)
{
    int s = stk[sp].scr;
    if (!g_open || compact || picker || confirm || adj || (s != SC_PAGE && s != SC_LUT)) return;
    ui_hits_relist();
    emit_list_hits(s == SC_PAGE ? page_scrub : lut_scrub);
    ui_hits_begin(0);
}
static void emit_sheet_hits(int y, int vis, int sc)
{
    int top = y + 84, n = picker->nch;
    for (int k = 0; k < n; k++) {
        int yy = top + k * OPT_H - sc; if (yy + OPT_H < top || yy > top + vis) continue;
        int y0 = yy < top ? top : yy, y1 = yy + OPT_H > top + vis ? top + vis : yy + OPT_H;
        if (y1 - y0 > 8) ui_hit(8, y0, SCR_W - 16, y1 - y0, HT(T_OPT, k), HK_LIST | (y1 - y0 < OPT_H ? HK_CLIPPED : 0));
    }
}
static void sync_sheet_hits(void)
{
    if (!g_open || !picker || !pick_list) return;
    int y = SCR_H - sheet_h(); if (y < SHEET_TOP_MIN) y = SHEET_TOP_MIN;
    ui_hits_relist();
    emit_sheet_hits(y, pick_list_vis(), sh_scroll.x >> 16);
    ui_hits_begin(0);
}
static item *scrub_item(void)
{
    int r = tc.id & 0xfff, s = stk[sp].scr;
    if (s == SC_PAGE && r < nvr && vr[r].it->type == IT_INT && vr[r].it->val) return vr[r].it;
    if (s == SC_LUT && r < nlr && lr_kind[r] == LR_STRENGTH) return &lut_op_item;
    return 0;
}
int menu_touch_on = 1;                                                /* b199: always on -- the Interface "Touch control" switch is gone, so nothing ever sets this to 0 */
void menu_touch(int x, int y, int state)
{
    if (!menu_touch_on) { tc.down = 0; return; }                     /* kept as a guard; unreachable now */
    if (!g_open && s9_is_open()) { s9_touch(x, y, state); return; }   /* S9: */
    if (!g_open) return;
    u32 t = p_ticks();
    if (state == 1) {
        touch_mode = 1;
        if (tap_x >= 0 && now - tap_t < 300 && ABS(x - tap_x) < 50 && ABS(y - tap_y) < 50) { tc.down = 0; return; }   /* the second of two quick taps after a screen change */
        tc.down = 1; tc.drag = 0; tc.axis = 0; tc.x0 = tc.lx = tc.x = x; tc.y0 = tc.ly = tc.y = y; tc.t0 = tc.lt = t; tc.tn = now; tc.next = now + 380;
        tc.vel = 0; tc.mode = M_NONE; tc.repeated = 0; tc.nrep = 0; tc.kind = 0;
        tc.id = ui_hit_find(x, y, TOUCH_SLOP, &tc.kind);
        /* a touch that catches a fast-moving list only stops it (b138's in_list rule): tc.id = -1 so the release cannot
         * fire a row, and clearing tc.kind keeps a scrub row from starting. A slower glide (|fling| <= 300) is a normal tap. */
        if ((L.fling > 300 || L.fling < -300) && in_list(x, y)) { tc.id = -1; tc.kind = 0; }
        if ((sh_fling > 300 || sh_fling < -300) && in_sheet_list(x, y)) { tc.id = -1; tc.kind = 0; }
        L.fling = 0; sh_fling = 0;
        if (tc.kind & HK_SLIDER) { tc.mode = M_SLIDER; adj_from_x(x); }
        return; }
    if (!tc.down) return;
    if (state == 3) {
        int dx = x - tc.x0, dy = y - tc.y0;
        if (!tc.drag && (ABS(dx) > DRAG_TH || ABS(dy) > DRAG_TH)) {
            tc.drag = 1; tc.axis = ABS(dx) > ABS(dy) ? 1 : 2;
            if (tc.mode != M_SLIDER) tc.mode = drag_mode();
            if (tc.mode == M_SCROLL) tc.start = L.scroll.x >> 16;
            if (tc.mode == M_SHEET) tc.start = sh_scroll.x >> 16;
            if (tc.mode == M_INLINE) tc.start = inline_top;
            if (tc.mode == M_SHELF) tc.start = sh_pos.x;
            if (tc.mode == M_SCRUB) { item *it = scrub_item(); if (it) { tc.sval = *it->val; L.sel = tc.id & 0xfff; } else tc.mode = M_NONE; }
        }
        if (tc.drag) {
            int dtm = (int)(t - tc.lt); if (dtm > 0) { int v = ((tc.axis == 1 ? x - tc.lx : y - tc.ly) * 1000) / dtm; tc.vel = (tc.vel + v) / 2; }
            if (tc.mode == M_SCROLL) { int m = list_max_scroll(), sc = clampi(tc.start - dy, 0, m); L.scroll.x = sc << 16; L.scroll.v = 0; L.scroll_to = sc; sync_list_hits(); }
            if (tc.mode == M_SHEET) { int m = pick_list_max(), sc = clampi(tc.start - dy, 0, m); sh_scroll.x = sc << 16; sh_scroll.v = 0; sh_scroll_to = sc; sync_sheet_hits(); }
            if (tc.mode == M_INLINE) { inline_top = clampi(tc.start - dy / inline_rh(), 0, inline_top_max()); m_dirty_top = 0; }
            if (tc.mode == M_SHELF) { int p = tc.start - dx * 65536 / 150; sh_pos.x = clampi(p, -Q16(1) / 3, ((sh_n - 1) << 16) + Q16(1) / 3); sh_pos.v = 0; sh_target = clampi((sh_pos.x + 32768) >> 16, 0, sh_n - 1); }
            if (tc.mode == M_SCRUB) { item *it = scrub_item(); if (it) set_int(it, scrub_value(it, tc.sval, dx)); }
        }
        if (tc.mode == M_SLIDER) adj_from_x(x);
        tc.lx = x; tc.ly = y; tc.lt = t; tc.x = x; tc.y = y; return; }
    if (state != 2) return;
    tc.down = 0; tc.x = x; tc.y = y;
    int dx = x - tc.x0, dy = y - tc.y0, v = tc.vel > 4000 ? 4000 : tc.vel < -4000 ? -4000 : tc.vel;
    if (tc.mode == M_SLIDER || tc.repeated) return;
    if (!tc.drag || tc.mode == M_NONE) { if (tc.id >= 0 && ui_hit_find(x, y, TOUCH_SLOP, 0) == tc.id) fire(tc.id, x, y); return; }
    /* a flick keeps its release speed (b138: |v| > 150 px/s, clamped to ±4000 above); a slow drag snaps where it stopped */
    switch (tc.mode) {
    case M_SCROLL:
        if (v > 150 || v < -150) L.fling = -v;
        else { L.scroll_to = clampi(L.scroll.x >> 16, 0, list_max_scroll()); L.scroll.x = L.scroll_to << 16; L.scroll.v = 0; }
        sync_list_hits(); break;
    case M_SHEET:
        if (v > 150 || v < -150) sh_fling = -v;
        else { sh_scroll_to = clampi(sh_scroll.x >> 16, 0, pick_list_max()); sh_scroll.x = sh_scroll_to << 16; sh_scroll.v = 0; }
        sync_sheet_hits(); break;
    case M_INLINE: {
        int rows = inline_rows(), m = inline_top_max();
        inline_top = clampi(inline_top, 0, m);
        if (inline_sel < inline_top) inline_sel = inline_top;
        else if (inline_sel >= inline_top + rows) inline_sel = inline_top + rows - 1;
        m_dirty_top = 0; break; }
    case M_SHELF: { int p = sh_pos.x - v * 65536 / 150 * 22 / 100; sh_target = clampi((p + 32768) >> 16, 0, sh_n - 1); } break;
    case M_SHELFV: if (dy < -50 || dy > 50) shelf_switch(dy < 0 ? 1 : -1); break;
    case M_EDGE: if (dx > 70) { pop(); tap_t = now; tap_x = x; tap_y = y; } break;
    case M_SWIPE:
        if (compact && (dx < -50 || dx > 50)) {
            int sc = stk[sp].scr;
            if (sc == SC_SHELF || sc == SC_LUT) key_peek(dx < 0 ? K_DOWN : K_UP);   /* b487: swipe on picture = next / previous film or LUT */
            else key_peek(dx < 0 ? K_RIGHT : K_LEFT);
        }
        break;
    default: break;
    }
}
/* ---------------------------------------------------------------- tick */
/* b72: iris_on() gone -- the menu now appears at once instead of wiping open over 380 ms */
/* b166: the shelf change is a plain horizontal slide. The roll (rot), the lift off the floor and the
 * shrink were dropped: none of them cost RAM, but the roll dragged the label under the pixel grid -- the
 * canister's right edge twitched while a film went past -- and the extra motion read as fussy. What is
 * left is one number, the spring's x, plus the dim that this file already applied to the sides. */
static void pose_of(int d, can_pose *p, int spread, int cx, int floor_y)   /* b231 shelf: stage centre and floor are explicit */
{
    int ad = ABS(d), n = ad > 65536 ? 65536 : ad, f = clampi(ad - 65536, 0, Q16(18) / 10), sx = d < 0 ? -1 : 1;
    p->cx8 = cx * 256 + sx * (int)((((long long)n * 192 + (long long)f * 122) >> 8) * spread >> 8);
    p->scale = 256;
    p->light = clampi(256 - (n * 108 >> 16) - (f * 77 >> 16), 0, 256);
    p->rot = 0;
    p->floor_y = floor_y;
}
u32 menu_now(void) { return now; }
void menu_tick(u32 now_ms)
{
    int dt = (int)(now_ms - last_tick); if (dt < 0 || dt > 60) dt = 33; last_tick = now_ms; now = now_ms;
    pages_tick(now_ms);                                                         /* commit a coalesced value-only apply */
    s9_tick(now_ms);                                                          /* S9: */
    if (T.accent != accent_set) { accent_src = T.accent; ui_theme(accent_src); accent_set = T.accent = C_ACCENT; T.accent_text = ui_gray(14); T.text = C_TEXT; T.dim = C_TEXT3; T.line = C_LINE; T.row = C_CARD; T.row_sel = C_ROW; }
    if (!g_open) return;
    if (toast_pending) { menu_toast(toast_pending, 1500); toast_pending = 0; }
    int s = stk[sp].scr;
    if (s == SC_APP && app_key == cube_conv_key) {
        static u32 cv_done_at;
        if (feat_cube_batch_active()) cv_done_at = 0;
        else {
            if (!cv_done_at) cv_done_at = now_ms ? now_ms : 1;
            if ((u32)(now_ms - cv_done_at) >= 1400u) {
                cv_done_at = 0;
                feat_cube_take_rescan_pending();
                pop();
                cube_focus_first_new();
                cube_done_toast();
                return;
            }
        }
    } else if (s == SC_LUT && feat_cube_take_rescan_pending()) {
        enter(0);
        cube_focus_first_new();
        cube_done_toast();
    }
    if (s == SC_HOME || s == SC_PAGE || s == SC_LUT) {
        int before = L.scroll.x;
        list_tick(dt);
        /* the rows moved (inertia, or the spring that settles it): refresh the hit rects for the position on screen */
        if (L.scroll.x != before) sync_list_hits();
    }
    if (s == SC_PAGE) for (int i = 0; i < nvr; i++) { const item *it = vr[i].it; int tg;
        if (it->type == IT_TOGGLE) tg = it->val && *it->val ? Q16(1) : 0; else if (it->type == IT_INT && it->val && !is_wide_int(it)) tg = knob_of(it); else continue;
        if (knob[i].x != tg || knob[i].v) spring_step(&knob[i], tg, dt, 440, 105); }
    sheet.x = (picker || confirm || adj) ? Q16(1) : 0; sheet.v = 0;
    if (picker && pick_list) {
        int held = tc.down && tc.mode == M_SHEET, before = sh_scroll.x;
        if (sh_fling && !held) fling_step(&sh_scroll, &sh_fling, &sh_scroll_to, pick_list_max(), dt);
        else if (!held && (sh_scroll.x != (sh_scroll_to << 16) || sh_scroll.v)) spring_step(&sh_scroll, sh_scroll_to << 16, dt, 340, 105);
        if (sh_scroll.x != before) sync_sheet_hits();
    } else sh_fling = 0;
    if (tc.down && !tc.drag && (tc.kind & HK_REPEAT) && tc.id >= 0 && (int)(now - tc.next) >= 0) {      /* press and hold: auto-repeat, faster and faster */
        rep_mult = tc.nrep >= 24 && adj && is_wide_int(adj) ? 10 : 1;
        fire(tc.id, tc.x, tc.y); rep_mult = 1; tc.repeated = 1; tc.nrep++; tc.next = now + (tc.nrep < 5 ? 120 : tc.nrep < 16 ? 70 : 40);
    }
    if (compact && s == SC_LUT && pw_n && !nova_raw_keys()) {          /* v4.47: one 16-name batch per idle frame warms the rest of the LUT list */
        const char *nm[16]; int jn = 0;
        while (jn < 16) {
            int take;
            if (pw_lo >= 0) take = pw_lo--;
            else if (pw_hi < pw_n) take = pw_hi++;
            else break;
            nm[jn++] = feat_lut_display_name(pkflat[take]);
        }
        if (jn) cn_warm(&F_SM, nm, jn);
        if (pw_lo < 0 && pw_hi >= pw_n) pw_n = 0;
    }
    preview_prefetch_tick();
    can_frame();
    if (s == SC_HOME && cfg.look) can_want(cfg.look);
    if (s == SC_SHELF) {
        int goal = sh_target << 16;
        if (!(tc.down && tc.drag && tc.mode == 2) && (sh_pos.x != goal || sh_pos.v)) spring_step(&sh_pos, goal, dt, 210, 86);
        int c = clampi((sh_pos.x + 32768) >> 16, 0, sh_n - 1);
        /* b186: in the preview nothing draws a canister -- draw_peek() is the whole frame -- yet this asked for seven
         * (the pool holds five) on every tick, so each step evicted and re-painted the film labels that were about to
         * scroll off anyway. They are painted on the tick the preview ends, before that frame is drawn. */
        if (!compact) for (int d = 0; d <= 3 && sh_n; d++) { if (c + d < sh_n) can_want(sh_list[c + d]); if (d && c - d >= 0) can_want(sh_list[c - d]); }
    }
}
u32 nova_mask;                               /* b172 diag: which term said the page was still moving -- in the title pill */
int menu_animating(void)
{
    if (!g_open) return s9_animating();                                       /* S9: */
    int s = stk[sp].scr, m = 0;
    /* b172: the truth value is exactly the b171 expression; it is only split up so the pill can name the term that is
     * stuck instead of making us guess which one. A page that reads 30/10 in the pill forever is one of these bits
     * never clearing -- that is a bug, not an animation. */
    /* b185: in the preview (compact) the strip is all that is drawn -- draw_peek(), and it has nothing that animates.
     * The page underneath nevertheless keeps its list springs and its shelf spring running, invisibly: an arrow key in
     * the preview moved L.sel / sh_target and bought ~200 ms of "still animating", i.e. a ten-band frame per frame
     * while the live picture was what the user was looking at. Only a sheet opened on top of the preview animates. */
    if (compact && !picker && !confirm && !adj) { if (ui_toast_active(now)) m |= 0x1000; nova_mask = (u32)m; return m; }
    /* b172 bits: 0x0001 scroll spring / rubber band, 0x0040 fling, 0x0100 picker list. The touch inertia and the spring
     * that settles it are the only list motion now (keys and selection still snap); without these bits the loop would stop
     * ticking the moment the finger lifts and the glide would freeze mid-air. */
    if (s == SC_HOME || s == SC_PAGE || s == SC_LUT) { if (L.fling) m |= 0x0040; if (L.scroll.x != (L.scroll_to << 16) || L.scroll.v) m |= 0x0001; }
    if (picker && pick_list && (sh_fling || sh_scroll.x != (sh_scroll_to << 16) || sh_scroll.v)) m |= 0x0100;
    if (s == SC_PAGE) for (int i = 0; i < nvr; i++) if (knob[i].v) m |= 0x0008;
    if (s == SC_SHELF) { if (sh_pos.v) m |= 0x0010; if (sh_pos.x != (sh_target << 16)) m |= 0x0020; }
    if (s == SC_APP) m |= 0x0080;
    if (sheet.x != ((picker || confirm || adj) ? Q16(1) : 0)) m |= 0x0200;
    if (tc.down && (tc.drag || tc.mode == M_SLIDER)) m |= 0x0400;
    if (ui_toast_active(now)) m |= 0x1000;
    nova_mask = (u32)m;
    return m;
}
int menu_hl_window(int *y0, int *y1) { (void)y0; (void)y1; return 0; }
/* ---------------------------------------------------------------- drawing: shared */
static void pill_text(char *b)
{
    /* v4.1: a film and a Live LUT can run together, so the status pill names BOTH whenever both are active (film
     * first, then "LUT name"); a single active item still gets its own pill. */
    b[0] = 0;
    if (cfg.look > 0 && cfg.look <= look_count()) s_cat(b, look_get(cfg.look)->name);
    if (lut_shown > 0 && lut_shown <= n_luts) {
        if (b[0]) s_cat(b, "  ·  ");
        s_cat(b, tr("LUT ")); s_cat(b, feat_lut_display_name(lut_shown - 1));
    }
}
/* b219: the bar carries neither the film pill nor the peek (eye) button any more -- on the home page (b219) nor on the
 * pages below it (b220). The film card on the home page says which film is loaded, and the Live LUT list shows the active
 * LUT with its ON badge, so the pill repeated what the body already spelled out. peek_on also decides the touch target,
 * so no invisible 106 x 84 zone is left behind; DISP still opens the peek from the keyboard on every screen. */
static void status_x(const char *title, int pill_on, int peek_on)
{
    int y0, y1;
    /* b175: draw_page() runs once per band, so this ran ten times a frame -- and every run calls into the camera
     * firmware: p_state_text(5, ...) goes through st_rtc_get(), which copies the clock with interrupts masked. Nine
     * of those ten runs painted nothing at all, because their band lies below a bar that is only 44 px tall. On the
     * camera this region measured 81% of the draw time -- the whole frame's 14 ms, spent nine times over on work
     * nobody can see. Only the band that can actually show the bar draws it now. Touch targets are unaffected:
     * ui_hits_begin() records them on the first band only, and that is one of the bands that still draws. */
    if (!g_rows(&y0, &y1) || y0 >= TOP_H) return;
    char pill[128]; pill[0] = 0; if (pill_on) pill_text(pill);
    ui_topbar(title, sp > 0 || s9_ret != 0, 0, pill, pressed_id(), peek_on, 1, 0);
}
static void status(const char *title) { status_x(title, 0, 0); }   /* b220: same bare bar on the pages below the home screen */
static void status_slim(const char *title, int peek)           /* the shelf: its own art row, same big buttons */
{
    char pill[128], t[24]; pill_text(pill); upper(t, title, sizeof t);
    ui_topbar(t, sp > 0 || s9_ret != 0, 1, peek ? pill : 0, pressed_id(), peek, 1, 0);
}
/* b233: the home page gets the slim bar (wordmark, the Live LUT pill, the clock, the battery) and no close button:
 * holding the last 84 px of the bar for a 56 px "x" left the grid pushed down by 30 px for nothing. Fn2 still closes
 * the menu, and on touch a drag from the left edge does the same thing (drag_mode / M_EDGE). */
static void status_home(void)
{
    int y0, y1; if (!g_rows(&y0, &y1) || y0 >= HOME_TOP) return;
    char pill[128]; pill[0] = 0; pill_text(pill);
    ui_topbar("", 0, 1, pill, pressed_id(), 0, 0, 1);   /* b323: home carries the battery percentage */
}
static void icon_at(int ic, int cx, int cy, u32 c) { if (ic & 0x1000) ui_icon(ic & 0xfff, cx, cy, c); else if (ic >= 0 && ic < IC_COUNT) g_icon(icons_M, ic, cx - 14, cy - 14, c); }
static void more_marks(void)
{
    int sc = L.scroll.x >> 16, act = (tc.down && tc.mode == M_SCROLL) || L.fling != 0;
    ui_scrollbar(L.x + L.w + 2, L.top + 6, L.vis - 12, sc, L.vis, L.y[L.n], act);
    if (!band_vis(TOP_H - 4, TOP_H + 48)) return;                     /* v4.47: the x/n counter and the fade only exist in the top bands */
    if (sc < list_max_scroll() - 2) { g_vgrad(L.x, L.top + L.vis - 18, L.w, 18, 0, ALPHA(ui_gray(8), 200)); }   /* a soft edge: more below */
    /* b448: every scrolling menu now shows where the cursor is (the film shelf and the pickers
     * already had their own "x / n").  Count only selectable rows so headers do not inflate it. */
    if (stk[sp].scr == SC_LUT) {
        if (lut_pane == 0) {                     /* count LUT cells, not list rows (Off/Opacity are not LUTs) */
            int n = 0, rank = 0;
            for (int r = 0; r < nlr; r++) for (int c = 0; c < 2; c++) {
                int k = lut_cell_at(r, c); if (k < 0) continue;
                n++;
                if (r == L.sel && (lut_row_cells(r) == 1 || c == lut_col)) rank = n;
            }
            if (n && rank) { char b[24]; char *p = b; p += fmt_int(p, rank); p = s_cat(p, " / "); fmt_int(p, n);
                g_textb_r(&F_XS, L.x + L.w - 8, TOP_H + 20, b, C_TEXT3, 0); }
        }
        /* keep the scrollbar above, but the counter is hidden in the V-Log/management pane and for Off/Opacity */
    } else {
        int n = 0, rank = 0;
        for (int i = 0; i < L.n; i++) if (list_ok(i)) { n++; if (i == L.sel) rank = n; }
        if (n) { char b[24]; char *p = b; p += fmt_int(p, rank); p = s_cat(p, " / "); fmt_int(p, n);
            g_textb_r(&F_XS, L.x + L.w - 8, TOP_H + 20, b, C_TEXT3, 0); }
    }
}
static int row_y(int i) { return L.top + L.y[i] - (L.scroll.x >> 16); }
static int rows_moving;
static int list_moving(void)
{
    return L.fling != 0 || (tc.down && tc.mode == M_SCROLL) || L.scroll.x != (L.scroll_to << 16) || L.scroll.v != 0;
}
static int band_vis(int y0, int y1) { int a, b; if (!g_rows(&a, &b)) return 0; return y1 > a && y0 < b; }   /* touch pass: skip what the current band cannot show */
static void header_row(const char *label, int y, int count)
{
    char b[48]; upper(b, label, sizeof b);
    int w = g_textb(&F_XS, P_X + 20, y + HDR_H - 12, b, C_ACCENT2, 48);
    if (count > 0) { char c[12]; fmt_int(c, count); w += 10 + g_textb(&F_XS, P_X + 30 + w, y + HDR_H - 12, c, C_ACCENT2, 16); }
    g_fill(P_X + 32 + w, y + HDR_H - 16, P_W - 52 - w, 1, C_SEP);
}
static void section_dots(void)
{
    int sy0, sy1; if (!section_page() || !g_rows(&sy0, &sy1) || sy0 >= TOP_H + 20) return;   /* b175: same guard -- the
        * dots sit right under the bar, so only the bands that cover them need to draw */

    
    int n = 0, cur = 0; for (int i = 0; i < nsects; i++) if (sects[i].kind == SK_PAGES) { if (i == stk[sp].sect) cur = n; n++; }
    int x0 = P_X + P_W / 2 - (n * 14) / 2;
    for (int k = 0; k < n; k++) { if (k == cur) g_rrect(x0 + k * 14 - 4, TOP_H + 8, 14, 4, 2, C_ACCENT); else g_disc((x0 + k * 14 + 3) * 256, (TOP_H + 10) * 256, 2 * 256 + 64, ui_gray(60)); }
}
/* ---------------------------------------------------------------- settings page */
static const char *set_label(const item *it)
{
    if (!it) return "Open";
    switch (it->type) { case IT_TOGGLE: return "Toggle"; case IT_INT: return (it->flags & FL_COMPARE) ? "Compare" : "Step"; case IT_CHOICE: return it->nch <= 3 ? "Change" : "Choose"; case IT_ACTION: return it->flags & FL_DANGER ? "Run…" : "Run"; case IT_SUB: case IT_FOLD: return "Open"; default: return "Open"; }
}
static void tag(int x, int cy, const char *t, u32 c) { int w = g_textb_w(&F_XS, t, 24) + 12; g_rframe(x, cy - 10, w, 20, 10, 1, c); g_textb(&F_XS, x + 6, cy + 5, t, c, 24); }
static void chev(int x, int cy, u32 c) { g_line8((x - 4) * 256, (cy - 8) * 256, (x + 3) * 256, cy * 256, 560, c); g_line8((x + 3) * 256, cy * 256, (x - 4) * 256, (cy + 8) * 256, 560, c); }
/* b475: every current value is a thin-outline capsule.  On the inverse (light) selected row the
 * capsule is dark-outlined and light-filled so it stays distinct from the row highlight. */
static void pill_colors(int sel, int dis, u32 *fill, u32 *line, u32 *fg)
{
    if (sel) {
        *fill = ui_gray(16); *line = dis ? ALPHA(ui_gray(240), 90) : ui_gray(240);
        *fg = dis ? ALPHA(ui_gray(240), 120) : ui_gray(240);
    } else {
        /* Untinted pills were neutral grey on every palette; use the theme's soft panel and hairline. */
        *fill = C_PANEL; *line = dis ? ALPHA(C_TEXT2, 70) : C_LINE;
        *fg = dis ? ALPHA(C_TEXT2, 142) : C_TEXT;
    }
}
static int value_pill(int rx, int cy, const char *b, int sel, int dis)
{
    int tw = g_textb_w(&F_MDB, b, 0); if (tw > 164) tw = 164;
    int w = tw + 26; if (w < 54) w = 54;
    u32 fill, line, fg; pill_colors(sel, dis, &fill, &line, &fg);
    g_rrect(rx - w, cy - 15, w, 30, 15, fill);
    g_rframe(rx - w, cy - 15, w, 30, 15, 1, line);
    g_textb_cfit(&F_MDB, rx - w / 2, cy + 6, b, fg, 0, w - 18);
    return w;
}
static int label_fit(int x, int base, const char *s, u32 c, int room)
{
    if (g_textb_w(&F_ROW, s, 0) <= room) return g_textb(&F_ROW, x, base, s, c, 0);
    return g_textb_fit(&F_MDB, x, base - 1, s, c, 0, room);
}
/* b454: a foldable group header.  It borrows the section-header typography (small caps, hairline)
 * but is a real row: chevron (down = open, right = closed), label, and the state summary on the
 * right.  Tapping/Entering it toggles the group; the highlight comes from draw_list_rows. */
static void fold_row(int i, int y, int sel)
{
    const item *it = vr[i].it; int open = (group_open == it), cy = y + FOLD_H / 2, base = cy + 7;
    u32 c = sel ? ui_sel_ink() : C_TEXT;
    int cx = P_X + 16;
    if (open) {
        g_line8((cx - 7) * 256, (cy - 5) * 256, cx * 256, (cy + 6) * 256, 680, c);
        g_line8(cx * 256, (cy + 6) * 256, (cx + 7) * 256, (cy - 5) * 256, 680, c);
    } else {
        g_line8((cx - 4) * 256, (cy - 8) * 256, (cx + 6) * 256, cy * 256, 680, c);
        g_line8((cx + 6) * 256, cy * 256, (cx - 4) * 256, (cy + 8) * 256, 680, c);
    }
    icon_at(it->icon, P_X + 40, cy, sel ? ui_sel_ink() : C_TEXT2);
    char lab[48]; upper(lab, it->label, sizeof lab);
    int lx = P_X + 60, rx = P_X + P_W - 18;
    char b[80]; value_text(it, b);
    int right = 0;
    if (b[0]) { int sw = value_pill(rx, cy, b, sel, 0); right = sw + 12; }
    int room = rx - right - 14 - lx; if (room < 0) room = 0;
    label_fit(lx, base, lab, c, room);
}
static void prow(int i, int y, int sel)
{
    const item *it = vr[i].it; char b[64];
    if (it->type == IT_HEADER) { header_row(it->label, y, 0); return; }
    if (it->type == IT_FOLD) { fold_row(i, y, sel); return; }
    int h = L.h[i], cy = y + h / 2, base = cy + 7, rx = P_X + P_W - 18, lx = P_X + 48, right = 0;
    const char *why = 0; int dis = item_blocked(it, &why);
    u32 lc = sel ? ui_sel_ink() : ui_gray(205);
    u32 ic = sel ? ui_sel_ink() : C_TEXT2;
        if (dis) { lc = ALPHA(lc, 132); ic = ALPHA(ic, 132); }
    icon_at(it->icon, P_X + 25, cy, ic);
    value_text(it, b);
    if (dis) {
        int rw = why ? g_textb_w(&F_SM, why, 0) : 0; if (rw > 168) rw = 168;
        if (rw) { g_textb_fit(&F_SM, rx - rw, base - 1, why, sel ? ALPHA(ui_sel_ink(), 135) : ALPHA(C_TEXT2, 160), 0, rw); right = rw + 12; }
    } else switch (it->type) {
    case IT_TOGGLE:
    case IT_INT:
        right = value_pill(rx, cy, b, sel, dis) + 12; break;
    case IT_CHOICE:
        right = value_pill(rx, cy, b, sel, dis) + 12; break;
    case IT_SUB: {
        right = 20;
        if (b[0]) right = value_pill(rx - 20, cy, b, sel, dis) + 30;
        chev(rx - 4, cy, sel ? ui_sel_ink() : C_TEXT3); break; }
    case IT_ACTION: {
        right = 20;
        if (b[0]) right = value_pill(rx - 20, cy, b, sel, dis) + 30;
        chev(rx - 4, cy, sel ? ui_sel_ink() : C_TEXT3); break; }
    case IT_INFO:
        if (b[0]) right = value_pill(rx, cy, b, sel, dis) + 12; break;
    }
    int dot = item_modified(it);
    int room = rx - right - 14 - lx - (dot ? 10 : 0); if (room < 0) room = 0;
    int w = label_fit(lx, base, it->label, lc, room);
    if (dot && room > 4) g_disc((lx + w + 7) * 256, cy * 256, 3 * 256, dis ? ALPHA(sel ? ui_sel_ink() : C_ACCENT2, 102) : sel ? ui_sel_ink() : C_ACCENT2);
    else if (!dis && (it->flags & FL_NEW) && w + 56 < room) { if (!rows_moving) tag(lx + w + 10, cy, "NEW", sel ? ui_sel_ink() : C_ACCENT2); }
}
static void preview_item(const vrow *v)
{
    const item *it = v->it; int cx = PV_X + PV_W / 2; char b[64];
    int ft = stk[sp].scr == SC_PAGE && stk[sp].sect == SECT_FINETUNE;
    if (!ft && v->pg && v->pg->side && v->idx >= 0) { v->pg->side(v->pg, v->idx, PV_X, PV_Y, PV_W, PV_H); return; }   /* b496: no curve card in Fine-tune (Glow/Halation used to inherit the Looks curve) */
    const char *why = 0; int dis = item_blocked(it, &why);
    if (it->flags & FL_EXP) g_textb_c(&F_XS, cx, PV_Y + 26, "EXPERIMENTAL", C_ACCENT2, 40);
    if (it->flags & FL_RESEARCH) g_textb_c(&F_XS, cx, PV_Y + 26, "COMING LATER", C_TEXT3, 40);
    if (it->val == &cfg.theme) {
        u32 tc[4];
        if (pages_theme_colors(cfg.theme, tc)) {
            int sw = 24, gap = 6, tot = 4 * sw + 3 * gap, sx = cx - tot / 2;
            for (int k = 0; k < 4; k++) {
                int x = sx + k * (sw + gap);
                g_rrect(x, PV_Y + 16, sw, 10, 5, tc[k]);
                g_rframe(x, PV_Y + 16, sw, 10, 5, 1, C_LINE);
            }
        }
    }
    icon_at(it->icon, cx, PV_Y + 58, dis ? ALPHA(C_ACCENT, 104) : C_ACCENT);
    value_text(it, b);
    if (!b[0]) s_cat(b, tr(it->type == IT_SUB ? "Open" : it->type == IT_ACTION ? "Run" : it->label));
    g_textb_cfit(&F_LG, cx, PV_Y + 104, b, dis ? ALPHA(C_TEXT, 150) : C_TEXT, 0, PV_W - 24);
    int hy = PV_Y + 130;
    if (dis && why && !(it->flags & FL_RESEARCH)) { g_textb_cfit(&F_SM, cx, hy, why, ALPHA(C_TEXT2, 180), 0, PV_W - 24); hy += 24; }
    if (hp_it != it) { hp_it = it; hp_pg = 0; hp_more = 0; }
    int lines = (PV_Y + PV_H - 24 - hy) / 20; if (lines > 7) lines = 7;   /* b499: 7 lines fit, blocks + gaps included */
    if (lines > 0 && it->help && !(nova_abl & 8u)) {
        int area_top = hy - F_SM.ascent;
        int area_h = (PV_Y + PV_H - 24) - area_top;          /* full help area; ui_help reserves the pager row when needed */
        int fit = ((area_h - 28) + 6) / 26; if (fit > 7) fit = 7; if (fit < 1) fit = 1; if (lines > fit) lines = fit;
        int page = hp_pg;
        int total = ui_help(&F_SM, it->help, PV_X + 10, area_top, PV_W - 20, 20, area_h, C_TEXT2, lines, &page);
        hp_pg = (short)page;
        hp_more = (hp_pg + 1) * lines < total;
        if (hp_more || hp_pg > 0) { char n[16], d[6]; n[0] = 0; fmt_int(d, hp_pg + 1); s_cat(n, d); s_cat(n, hp_more ? "  >" : "  <"); g_textb_c(&F_XS, cx, PV_Y + PV_H - 34, n, C_TEXT3, 20); }
    }

}
/* the rows of the current list: highlight, rows, separators, targets (the visible part of every selectable row) */
static void draw_list_rows(void (*row)(int, int, int), int (*scrub)(int))
{
    g_clip(0, L.top, L.x + L.w + 6, L.vis);
    rows_moving = list_moving();
    int sc = L.scroll.x >> 16, pid = pressed_id();
    if (L.n) {
        int hy = L.top + (L.hl.x >> 16) - sc, hh = L.hlh.x >> 16;
        if (stk[sp].scr == SC_PAGE) { g_rrect(L.x, hy, L.w, hh, 14, C_SEL); g_rrect(L.x + 2, hy + 9, 5, hh - 18, 2, ui_sel_bar()); }
        else if (!(stk[sp].scr == SC_LUT && (lut_pane != 0 || lr_kind[L.sel] == LR_LUT2))) ui_row_highlight(L.x, L.w, hy, hh);
    }
    for (int i = 0; i < L.n; i++) {
        int y = row_y(i); if (y + L.h[i] < L.top - 2 || y > L.top + L.vis + 2) continue;
        if (band_vis(y - 2, y + L.h[i] + 2)) {
            if (pid == HT(T_ROW, i)) ui_press_fill(L.x, y + 2, L.w, L.h[i] - 4, 14);
            row(i, y, i == L.sel);
            { int fold_i = stk[sp].scr == SC_PAGE && (vr[i].it->type == IT_FOLD || (i + 1 < nvr && vr[i + 1].it->type == IT_FOLD));
              if (i < L.n - 1 && i != L.sel && i + 1 != L.sel && L.h[i] != HDR_H && L.h[i + 1] != HDR_H && !fold_i) g_fill(L.x + 48, y + L.h[i], L.w - 64, 1, C_SEP); } }
    }
    emit_list_hits(scrub);
    g_noclip(); more_marks();
}
static int page_scrub(int i) { const item *it = vr[i].it; return it->type == IT_INT && it->val && !item_blocked(it, 0); }
static void list_fit(void)
{
    int h = LIST_H;
    if (stk[sp].scr == SC_PAGE && h > PAGE_ROWS * ROW_H) h = PAGE_ROWS * ROW_H;
    L.vis = h;
    if (L.scroll_to > list_max_scroll()) L.scroll_to = list_max_scroll();
}
static void scrub_bubble(void)
{
    if (!(tc.down && tc.mode == M_SCRUB)) return;
    item *it = scrub_item(); if (!it) return; char b[32]; value_text(it, b);
    int r = tc.id & 0xfff, y = row_y(r); ui_bubble(clampi(tc.x, 60, PV_X - 60), y + 4, b);
}
/* b475: third-level choices open as a vertical column in the right card. */
static void inline_options(void)
{
    const item *it = inline_pick; if (!it) return;
    int rows = inline_rows(), n = it->nch, y0 = PV_Y + 38, avail = PV_H - 38;
    int rh = avail / rows; if (rh > IOPT_MAX_H) rh = IOPT_MAX_H;
    char t[48]; upper(t, it->label, sizeof t);
    g_textb_fit(&F_XS, INL_X + 14, PV_Y + 22, t, C_TEXT3, 24, INL_W - 28);
    for (int k = inline_top; k < n && k < inline_top + rows; k++) {
        int slot = k - inline_top, yy = y0 + slot * rh, yb = yy + rh, cy = yy + rh / 2;
        int sel = (k == inline_sel), cur = it->val && *it->val == k;
        ui_hit(INL_X + 6, yy, INL_W - 12, rh, HT(T_IOPT, k), 0);
    if (sel) { g_rrect(INL_X + 6, yy + 3, INL_W - 12, rh - 6, 14, C_SEL); g_rrect(INL_X + 8, yy + rh / 2 - 14, 4, 28, 2, ui_sel_bar()); }
        g_textb_fit(&F_MDB, INL_X + 18, cy + 7, it->choices[k], sel ? ui_sel_ink() : cur ? C_ACCENT2 : C_TEXT2, 0, INL_W - 52);
        if (cur) g_disc((INL_X + INL_W - 20) * 256, cy * 256, 5 * 256, sel ? ui_sel_ink() : C_ACCENT2);
        if (!sel && k + 1 < n) g_fill(INL_X + 18, yb - 1, INL_W - 36, 1, C_SEP);
    }
    if (n > rows) ui_scrollbar(INL_X + INL_W - 8, y0, rows * rh, inline_top, rows, n, 0);
}
/* b476: Halation opens as a right-side submenu of its child settings. */
static void group_panel(void)
{
    const item *g = group_open; if (!g || !group_pg) return;
    char t[48]; upper(t, g->label, sizeof t);
    g_textb_fit(&F_XS, INL_X + 14, PV_Y + 22, t, C_TEXT3, 24, INL_W - 100);
    const char *why = 0;
    if (p_recording() && s_has(g->label, "halation")) why = "Not while recording";
    else if (s_has(g->label, "halation") && !g9g_cfg_hal) why = "Halation is off";
    if (why) g_textb_r(&F_XS, INL_X + INL_W - 14, PV_Y + 22, why, ALPHA(C_TEXT2, 160), 0);
    else { char b[64]; value_text(g, b); if (b[0]) g_textb_r(&F_XS, INL_X + INL_W - 14, PV_Y + 22, b, C_TEXT3, 0); }
    int n = group_count(), y0 = PV_Y + 40, avail = PV_H - 40;
    if (n <= 0) return;
    int gh = avail / n; if (gh > IOPT_MAX_H) gh = IOPT_MAX_H;
    for (int k = 0; k < n; k++) {
        item *c = group_child(k); if (!c) continue;
        int yy = y0 + k * gh, yb = yy + gh, rh = gh;
        int sel = (k == group_sel), cy = yy + rh / 2, base = cy + 7;
        const char *wr = 0; int dis = item_blocked(c, &wr);
        ui_hit(INL_X + 6, yy, INL_W - 12, rh, HT(T_GOPT, k), 0);
    if (sel) { g_rrect(INL_X + 6, yy + 3, INL_W - 12, rh - 6, 14, C_SEL); g_rrect(INL_X + 8, yy + rh / 2 - 14, 4, 28, 2, ui_sel_bar()); }
        u32 ic = sel ? ui_sel_ink() : C_TEXT2, lc = sel ? ui_sel_ink() : ui_gray(205);
        if (dis) { ic = ALPHA(ic, 132); lc = ALPHA(lc, 132); }
        icon_at(c->icon, INL_X + 24, cy, ic);
        char b[64]; value_text(c, b);
        int rx = INL_X + INL_W - 12, rw = b[0] ? value_pill(rx, cy, b, sel, dis) + 10 : 0;
        int dot = item_modified(c), lx = INL_X + 44;
        int room = rx - rw - 6 - lx - (dot ? 10 : 0); if (room < 0) room = 0;
        int w = label_fit(lx, base, c->label, lc, room);
        if (dot && room > 4) g_disc((lx + w + 7) * 256, cy * 256, 3 * 256, dis ? ALPHA(sel ? ui_sel_ink() : C_ACCENT2, 102) : sel ? ui_sel_ink() : C_ACCENT2);
        else if (!dis && (c->flags & FL_NEW) && w + 40 < room) tag(lx + w + 10, cy, "NEW", sel ? ui_sel_ink() : C_ACCENT2);
        if (!sel && k + 1 < n) g_fill(INL_X + 18, yb - 1, INL_W - 36, 1, C_SEP);
    }
}
static void draw_page(void)
{
    list_fit();
    can_backdrop();
    status(stk[sp].pg ? stk[sp].pg->title : v_title);
    section_dots();
    draw_list_rows(prow, page_scrub);
    if (inline_pick || group_open) ui_hit(INL_X, PV_Y, INL_W, PV_H, HT(T_PNL, 0), 0);
    { int vis = band_vis(PV_Y - 2, PV_Y + PV_H + 2);
      if (vis) {                                     /* v4.47: the panel surface and the text preview only in their own bands (the measure used to run 10x per frame) */
        int px = (inline_pick || group_open) ? INL_X : PV_X, pw = (inline_pick || group_open) ? INL_W : PV_W;
        g_rrect(px, PV_Y, pw, PV_H, 16, C_PANEL_HI);   /* preview is the focal information card: soft theme tint */
      }
      /* inline/group panels keep running on every band: they register their own touch hits on the first band */
      { int px2 = (inline_pick || group_open) ? INL_X : PV_X, pw2 = (inline_pick || group_open) ? INL_W : PV_W;
        if (L.n) { g_clip(px2, PV_Y, pw2, PV_H); if (inline_pick) inline_options(); else if (group_open && !inline_pick) group_panel(); else if (vis) preview_item(&vr[L.sel]); g_noclip(); } }
    }
    const item *it = L.n ? vr[L.sel].it : 0;
    int paged = it && hp_it == it && (hp_more || hp_pg > 0);
    if (!touch_mode) {
        if (inline_pick) { hint h[] = { { "^v", "Choose", K_DOWN }, { "SET", "Apply", K_MENU }, { "Fn2", "Back", K_FN2 } }; ui_hints(h, 3); }
        else if (group_open) { hint h[] = { { "^v", "Select", K_DOWN }, { "SET", "Change", K_MENU }, { "Fn2", "Back", K_FN2 } }; ui_hints(h, 3); }
        else {
            /* Only advertise keys that actually do something for this row type: actions/info have no Left/Right
             * change, and IT_INFO has no SET action.  (Toggles, choices, integers, folds and SUB pages do.) */
            hint h[6]; int nh = 0;
            h[nh].key = "^v"; h[nh].label = "Select"; h[nh].bits = K_DOWN; nh++;
            if (it && (it->type == IT_TOGGLE || it->type == IT_CHOICE || it->type == IT_INT || it->type == IT_FOLD || it->type == IT_SUB)) {
                h[nh].key = "<>"; h[nh].label = "Change"; h[nh].bits = K_RIGHT; nh++;
            }
            if (it && it->type != IT_INFO) { h[nh].key = "SET"; h[nh].label = set_label(it); h[nh].bits = K_MENU; nh++; }
            h[nh].key = "Fn2"; h[nh].label = "Back"; h[nh].bits = K_FN2; nh++;
            h[nh].key = "DISP"; h[nh].label = "Peek"; h[nh].bits = K_DISP; nh++;
            if (paged) { h[nh].key = "PLAY"; h[nh].label = hp_more ? "More" : "Prev"; h[nh].bits = K_PLAY; nh++; }
            ui_hints(h, nh);
        }
    }
    scrub_bubble();
}
/* ---------------------------------------------------------------- home */
static void home_tile(int i, int focus, int pressed)
{
    const section *s = &sects[i]; int x, y, w, h; tile_rect(i, &x, &y, &w, &h);
    ui_hit(x, y, w, h, HT(T_TILE, i), 0);
    if (!band_vis(y - 4, y + h + 4)) return;
    /* The LUT tile must agree with the subtitle / film card / top pill while a selection is still pending (menu open):
     * those all read lut_shown, not cfg.lut, which only changes when the deferred apply runs. */
    int on = s->kind == SK_LUT && lut_shown > 0 && lut_shown <= n_luts;
    g_rrect(x, y, w, h, 16, pressed ? ui_gray(30) : focus ? C_PANEL_HI : on ? C_ROW : C_CARD);
    if (pressed) ui_press_fill(x, y, w, h, 16);
    if (w > 300 && h >= 120) {                           /* b234: the Live LUT block -- the largest cell, so it carries the table's name */
        int cy = y + h / 2;
        g_disc((x + 62) * 256, cy * 256, 38 * 256, (focus || on) ? C_CARD : C_ROW);
        icon_at(s->icon, x + 62, cy, focus || on ? C_ACCENT : C_TEXT2);
        g_textb_fit(&F_LG, x + 120, cy - 4, s->title, C_TEXT, 0, w - 200);
    const char *sub = lut_shown > 0 && lut_shown <= n_luts ? feat_lut_display_name(lut_shown - 1) : "Off";
        g_textb_fit(&F_SM, x + 120, cy + 28, sub, on ? C_ACCENT2 : C_TEXT3, 0, w - 200);
        if (on) g_disc((x + w - 26) * 256, (y + 28) * 256, 6 * 256, C_ACCENT);
    } else if (h < 78) {                                 /* b233: a short cell: one line, icon beside the title */
        g_disc((x + 34) * 256, (y + h / 2) * 256, 22 * 256, (focus || on) ? C_CARD : C_ROW);
        icon_at(s->icon, x + 34, y + h / 2, focus || on ? C_ACCENT : C_TEXT2);
        if (on) g_disc((x + w - 22) * 256, (y + h / 2 - 6) * 256, 5 * 256, C_ACCENT);
        g_textb_fit(&F_MDB, x + 62, y + h / 2 + 7, s->title, C_TEXT, 0, w - 76);
    } else if (w < 140) {                                /* b234: a 112 px cell: icon and title stacked and centred */
        int cx = x + w / 2;
        g_disc(cx * 256, (y + 34) * 256, 26 * 256, (focus || on) ? C_CARD : C_ROW);
        icon_at(s->icon, cx, y + 34, focus || on ? C_ACCENT : C_TEXT2);
        if (on) g_disc((x + w - 12) * 256, (y + 16) * 256, 4 * 256, C_ACCENT);
        g_textb_cfit(&F_SM, cx, y + h - 16, s->title, C_TEXT, 0, w - 12);
    } else {                                             /* 236 x 96: icon at the top left, the title along the bottom */
        g_disc((x + 34) * 256, (y + 26) * 256, 24 * 256, (focus || on) ? C_CARD : C_ROW);
        icon_at(s->icon, x + 34, y + 26, focus || on ? C_ACCENT : C_TEXT2);
        if (on) g_disc((x + w - 22) * 256, (y + 20) * 256, 5 * 256, C_ACCENT);
        g_textb_fit(&F_MDB, x + 20, y + h - 16, s->title, C_TEXT, 0, w - 32);           /* "Exposure & Focus" measures 159 */
    }
    if (focus) g_rframe(x - 3, y - 3, w + 6, h + 6, 19, 3, C_ACCENT);
}
static void film_card(int focus_card, int focus_ft, int pid)
{
    int cx = HC_X + HC_W / 2, tunable = ft_live(), ch = tunable ? HC_H - FT_H : HC_H; char b[64];
    ui_hit(HC_X, HC_Y, HC_W, ch, HT(T_CARD, 0), 0);                       /* v4.47: hits register on the first band even though the body only draws in the card's own bands */
    if (tunable) ui_hit(HC_X, HC_Y + ch, HC_W, FT_H, HT(T_FT, 0), 0);
    if (!band_vis(HC_Y - 4, HC_Y + HC_H + 4)) return;                     /* v4.47: the canister/name/meter pass used to run on every band */
    /* b234: the card is 384 px tall since b233 and its contents were still placed around the 348 px it used to be, which
     * left a 52 px dead band above the Fine-tune button. Everything in the body is placed from dy instead, so the group
     * (label, canister, name, meter -- 226 px in all) sits centred in whatever height the card has. */
    int dy = (ch - 226) / 2 - 10; if (dy < 0) dy = 0;
    g_rrect(HC_X, HC_Y, HC_W, HC_H, 18, focus_card ? C_PANEL_HI : C_CARD);
    if (pid == HT(T_CARD, 0)) ui_press_fill(HC_X, HC_Y, HC_W, ch, 18);
    if (!cfg.look && lut_shown > 0 && lut_shown <= n_luts) {
        /* b227: a Live LUT is running with no film under it -- the card shows that LUT (name, base and opacity) instead
         * of "No film": the home page is where the user looks to see what the camera is set to, and until now a Live
         * LUT was invisible there. Same slots as a film: label above the canister, name, meter. */
        g_textb_c(&F_XS, cx, HC_Y + 24 + dy, "Live LUT", C_TEXT3, 48);
        g_disc(cx * 256, (HC_Y + 96 + dy) * 256, 54 * 256, ui_gray(24));
        icon_at(IC_LAYERS, cx, HC_Y + 96 + dy, C_ACCENT);
        int y = HC_Y + 184 + dy;
        g_textb_cfit(&F_XS, cx, y, feat_lut_base(lut_shown - 1) ? "V-Log L" : "Camera style", C_ACCENT, 48, HC_W - 20);
    g_textb_cfit(&F_LG, cx, y + 28, feat_lut_display_name(lut_shown - 1), C_TEXT, 0, HC_W - 20);
        int n = 20, fw = 6, gap = 2, sw = n * (fw + gap) - gap, sx = cx - sw / 2, sy = y + 42, lit = (ui_lut_strength + 4) / 5;
        for (int i = 0; i < n; i++) g_fill(sx + i * (fw + gap), sy, fw, 10, i < lit - 1 ? C_ACCENT2 : i == lit - 1 ? C_ACCENT : ui_gray(30));
    } else if (!cfg.look) {
        g_rframe(cx - 32, HC_Y + 44 + dy, 64, 106, 12, 2, ui_gray(48));
        g_textb_cfit(&F_LG, cx, HC_Y + 190 + dy, "No film", C_TEXT, 0, HC_W - 16);         /* phase 4: translations may be longer */
        g_textb_cfit(&F_SM, cx, HC_Y + 214 + dy, "Camera colour", C_TEXT3, 0, HC_W - 16);
        g_textb_cfit(&F_SM, cx, HC_Y + 236 + dy, "Tap to load a film", C_ACCENT2, 0, HC_W - 16);
    } else {
        g_textb_c(&F_XS, cx, HC_Y + 24 + dy, "IN CAMERA", C_TEXT3, 48);
        can_pose p = { cx * 256, HC_Y + 150 + dy, 150, 0, 256 };   /* b72: no arrival spin, no shadow */
        can_draw(cfg.look, &p);
        int y = HC_Y + 184 + dy; upper(b, film_brand(cfg.look), sizeof b);
        g_textb_cfit(&F_XS, cx, y, b, C_ACCENT, 48, HC_W - 20);
        g_textb_cfit(&F_LG, cx, y + 28, film_name(cfg.look), C_TEXT, 0, HC_W - 20);
        int n = 20, fw = 6, gap = 2, sw = n * (fw + gap) - gap, sx = cx - sw / 2, sy = y + 42, lit = (cfg.look_strength + 4) / 5;
        for (int i = 0; i < n; i++) g_fill(sx + i * (fw + gap), sy, fw, 10, i < lit - 1 ? C_ACCENT2 : i == lit - 1 ? C_ACCENT : ui_gray(30));
        /* b220: the "100%  ·  LUT On/Off" caption under the meter is gone -- the meter alone shows the strength, and the
         * LUT state has its own dot on the tile and its ON badge in the Live LUT list. */
    }
    if (focus_card) g_rframe(HC_X - 3, HC_Y - 3, HC_W + 6, ch + 3, 21, 3, C_ACCENT);
    if (tunable) g_fill(HC_X + 16, HC_Y + ch, HC_W - 32, 1, C_SEP);
    /* b223: no film, no fine-tune. The page edits the loaded film -- its curve, its colour family, its own stored
     * tone -- and with the camera style selected there is nothing under it to tune, so the button is not drawn and its
     * 200 x 96 touch target is not registered either (a hidden but live button is worse than a missing one). The FN1
     * row of the hint line goes with it.
     * b227: a Live LUT is tunable too (tone tuner, colour mixer, WB, grain and its opacity), so the button and its
     * target are there whenever either one of them is running. */
    if (tunable) { ui_button(HC_X + 14, HC_Y + ch + 20, HC_W - 28, 56, "Fine-tune", 0, focus_ft, pid == HT(T_FT, 0)); }
}
static void draw_home(void)
{
    lut_sync();
    can_backdrop(); status_home();               /* b227: the bar's pill names the Live LUT that is running */
    int pid = pressed_id(), kf = !touch_mode;
    film_card(kf && !home_ft && L.sel == 0, kf && home_ft, pid);
    for (int i = 1; i < nsects; i++) home_tile(i, kf && !home_ft && L.sel == i, pid == HT(T_TILE, i));
    if (!touch_mode) {
        int tunable = ft_live();                                     /* b228: one predicate, see ft_live() */
        if (tunable) { static const hint h[] = { { "<>", "Move", K_RIGHT }, { "^v", "Move", K_DOWN }, { "SET", "Open", K_MENU }, { "FN1", "Fine-tune", K_FN1 }, { "Fn2", "Close", K_FN2 }, { "DISP", "Peek", K_DISP } }; ui_hints(h, 6); }
        else { static const hint h[] = { { "<>", "Move", K_RIGHT }, { "^v", "Move", K_DOWN }, { "SET", "Open", K_MENU }, { "Fn2", "Close", K_FN2 }, { "DISP", "Peek", K_DISP } }; ui_hints(h, 5); }   /* b223: no film, no FN1 row */
    }
}
/* ---------------------------------------------------------------- Live LUT */
static const char *lut_src(int i) { return lut_group[i] == N_LUT_GROUPS - 1 ? "Card" : LUT_GROUP[lut_group[i]]; }
/* b459: one LUT cell.  Full width for LR_LUT, half width for LR_LUT2; sel = this cell has the
 * cursor, on = this LUT is the running one, frame draws the selected-cell outline. */
static void lut_cell(int k, int x, int y, int w, int h, int on, int frame, int dark)
{
    int rx = x + w - 10, lx = x + 12, cy = y + h / 2; char b[48]; u32 lc = dark ? ui_sel_ink() : ui_gray(205);
    /* Two-column card cells and the narrower V-Log pane use the 20px bold face and a compact ON pill. */
    g_textb_fit(&F_MDB, lx, cy - 2, feat_lut_display_name(k), on ? (dark ? ui_sel_ink() : C_ACCENT) : lc, 0, rx - (on ? 48 : 8) - lx);
    if (!rows_moving) { upper(b, lut_src(k), sizeof b); s_cat(b, feat_lut_base(k) ? "  ·  V-LOG" : "  ·  709"); g_textb_fit(&F_XS, lx, cy + 20, b, dark ? ALPHA(ui_sel_ink(), 150) : C_TEXT3, 24, rx - lx); }
    if (on) { u32 bg = (dark && !ui_glass()) ? ui_sel_ink() : C_ACCENT, fg = (dark && !ui_glass()) ? ui_gray(240) : ui_gray(14); g_rrect(rx - 44, cy - 12, 44, 24, 12, bg); g_textb_c(&F_XS, rx - 22, cy + 5, "ON", fg, 16); }
    if (frame) g_rframe(x + 3, y + 5, w - 6, h - 10, 13, 2, dark ? ui_sel_ink() : C_ACCENT);
}
static void lrow(int i, int y, int sel)
{
    if (stk[sp].scr == SC_LUT && lut_pane != 0) sel = 0;
    int h = L.h[i], rx = P_X + LUT_LEFT_W - 18, lx = P_X + 20, cy = y + h / 2; char c[24];
    u32 lc = sel ? ui_sel_ink() : ui_gray(205), sc = sel ? ALPHA(ui_sel_ink(), 150) : C_TEXT3;
    switch (lr_kind[i]) {
    case LR_HEADER: {
        if (lr_val[i] == -3) { header_row("Card LUT management", y, 0); return; }
        if (lr_val[i] == -4) { int gap = 16, cw = (LUT_W - gap) / 2, ry = y + HDR_H - 12;
            int x1 = P_X + 20, x2 = P_X + cw + gap + 20;
            int w1 = g_textb(&F_XS, x1, ry, "On the card", C_ACCENT2, 48);
            int w2 = g_textb(&F_XS, x2, ry, "V-Log", C_ACCENT2, 48);
            g_fill(x1 + w1 + 12, y + HDR_H - 16, P_X + cw - (x1 + w1 + 12), 1, C_SEP);
            g_fill(x2 + w2 + 12, y + HDR_H - 16, P_X + LUT_W - (x2 + w2 + 12), 1, C_SEP); return; }
        int g = lr_val[i], n = 0; for (int k = 0; k < n_luts; k++) if (!feat_lut_hidden(k)) n += g == -2 ? lut_group[k] < N_LUT_GROUPS - 1 : lut_group[k] == g; header_row(g == -2 ? "Built-in" : g == N_LUT_GROUPS - 1 ? "On the card" : LUT_GROUP[g], y, g == -2 ? n : g == N_LUT_GROUPS - 1 ? n : 0); return; }
    case LR_OFF:
        g_textb(&F_ROW, lx, cy - 2, "Off", lc, 0); if (!rows_moving) g_textb(&F_XS, lx, cy + 22, "CAMERA COLOUR", sc, 24);
        g_ring((rx - 12) * 256, cy * 256, 12 * 256, 2 * 256, lut_shown > 0 ? (sel ? ui_gray(60) : ui_gray(90)) : (sel ? ui_sel_ink() : C_ACCENT)); if (lut_shown <= 0) g_disc((rx - 12) * 256, cy * 256, 6 * 256, sel ? ui_sel_ink() : C_ACCENT); break;
    case LR_STRENGTH: {
        g_textb(&F_ROW, lx, cy + 8, "Opacity", lc, 0);
        fmt_int(c, ui_lut_strength); s_cat(c, "%"); int w = value_pill(rx, cy, c, sel, 0);
        ui_slider(rx - w - 14 - 120, 120, cy, ui_lut_strength * 4096 / 100, 0, 10, sel); break; }
    case LR_LUT: { int k = lr_val[i], on = lut_shown == k + 1; lut_cell(k, P_X, y, LUT_LEFT_W, h, on, 0, sel); break; }
    case LR_LUT2: { int gap = LUT_GRID_GAP, cw = LUT_CELL_W;
        g_fill(P_X + cw + gap / 2 - 1, y + 18, 1, h - 36, C_SEP);
        for (int c = 0; c < 2; c++) { int k = c ? lr_val2[i] : lr_val[i]; if (k < 0) continue;
            int x = P_X + c * (cw + gap), cellsel = sel && c == lut_col;
            if (cellsel) g_rrect(x + 2, y + 3, cw - 4, h - 6, 13, C_SEL);
            if (pressed_id() == HT(T_LUT, i * 2 + c)) ui_press_fill(x + 2, y + 6, cw - 4, h - 12, 14);
            lut_cell(k, x, y, cw, h, lut_shown == k + 1, cellsel, cellsel); }
        break; }
    case LR_IMPORT: { int slots = feat_card_lut_count(), lim = feat_card_lut_limit();
        g_textb(&F_ROW, lx, cy - 2, "Import card LUTs", lc, 0);
        if (!rows_moving) { char b[48]; char *p = b; p += fmt_int(p, slots); *p++ = '/'; p += fmt_int(p, lim); s_cat(p, " slots used  ·  CUB -> GX3"); g_textb_fit(&F_XS, lx, cy + 22, b, sc, 24, rx - lx - 30); }
        break; }
    case LR_BASE: {
        g_textb(&F_ROW, lx, cy - 2, "Card LUT input base", lc, 0);
        if (!rows_moving) { int iscard = cfg.lut > 0 && cfg.lut <= n_luts && feat_lut_is_card(cfg.lut - 1);
            const char *sub = iscard ? (feat_lut_base(cfg.lut - 1) ? "V-LOG L INPUT" : "CAMERA STYLE INPUT") : "APPLY A CARD LUT FIRST";
            g_textb(&F_XS, lx, cy + 22, sub, sc, 24); }
        break; }
    case LR_DELETE: {
        g_textb(&F_ROW, lx, cy - 2, "Delete card LUTs", lc, 0);
        if (!rows_moving) g_textb(&F_XS, lx, cy + 22, "REMOVE GX3 / CUB  ·  CONFIRM TWICE", sc, 24);
        break; }
    }
}
/* Narrow fixed V-Log pane: full professional name gets the whole row; ON is a compact accent dot, not a wide pill. */
static void lut_vlog_cell(int k, int x, int y, int w, int h, int on, int sel)
{
    int lx = x + 12, rx = x + w - 12, cy = y + h / 2;
    u32 fg = sel ? ui_sel_ink() : on ? C_ACCENT : ui_gray(205);
    g_textb_fit(&F_MDB, lx, cy + 6, feat_lut_display_name(k), fg, 0, rx - lx - (on ? 10 : 0));
    if (on) g_disc((rx - 4) * 256, cy * 256, 4 * 256, sel ? ui_sel_ink() : C_ACCENT);
    if (sel) g_rframe(x + 3, y + 5, w - 6, h - 10, 13, 2, ui_sel_ink());
}
static int lut_scrub(int i) { return lr_kind[i] == LR_STRENGTH; }
/* b546 fixed right pane: three professional V-Log tables on top, card management always visible below. */
static void draw_lut_right(void)
{
    int x = LUT_RIGHT_X;
    g_fill(P_X + LUT_LEFT_W + 7, LIST_Y + 4, 1, LIST_H - 8, C_SEP);
    g_textb(&F_XS, x + 14, LIST_Y + 15, "V-Log", C_ACCENT2, 48);
    int vy = LIST_Y + 24;
    static const u32 keys[3] = { T_LVLOG, T_LVLOG, T_LVLOG };
    (void)keys;
    for (int i = 0; i < 3; i++) {
        int k = lut_vlog_ids[i]; if (k < 0) continue;
        int y = vy + i * LUT_VROW_H, selected = lut_pane == 1 && lut_vsel == i;
        if (selected) g_rrect(x + 2, y + 3, LUT_RIGHT_W - 4, LUT_VROW_H - 6, 13, C_SEL);
        if (pressed_id() == HT(T_LVLOG, i)) ui_press_fill(x + 4, y + 4, LUT_RIGHT_W - 8, LUT_VROW_H - 8, 13);
        lut_vlog_cell(k, x, y, LUT_RIGHT_W, LUT_VROW_H, lut_shown == k + 1, selected);
        ui_hit(x + 2, y, LUT_RIGHT_W - 4, LUT_VROW_H, HT(T_LVLOG, i), 0);
    }
    int my = vy + 3 * LUT_VROW_H + 8;
    g_textb(&F_XS, x + 14, my + 14, "Card LUT management", C_ACCENT2, 40);
    static const char *const btn[3] = { "Import card LUTs", "Card LUT input base", "Delete card LUTs" };
    static const u32 tid[3] = { T_LIMPORT, T_LBASE, T_LDELETE };
    int pending = feat_cube_pending_count();
    for (int i = 0; i < 3; i++) {
        int by = my + 24 + i * 44;
        char lab[48]; lab[0] = 0; const char *s = btn[i];
        if (i == 0 && pending > 0) { char *p = lab; p = s_cat(p, tr("Import card LUTs")); *p++ = ' '; *p++ = '('; p += fmt_int(p, pending); *p++ = ')'; *p = 0; s = lab; }
        ui_button(x, by, LUT_RIGHT_W, 40, s, i == 0 && pending > 0, lut_pane == 2 && lut_msel == i, pressed_id() == HT(tid[i], 0));
        ui_hit(x, by, LUT_RIGHT_W, 40, HT(tid[i], 0), 0);
    }
}
static void draw_lut(void)
{
    lut_sync();
    list_fit();
    can_backdrop(); status("Live LUT");
    draw_list_rows(lrow, lut_scrub);
    if (nlr == 2 && band_vis(LIST_Y + 150, LIST_Y + 240)) {   /* only Off/Opacity: explain the empty card-LUT list */
        int cx = P_X + LUT_LEFT_W / 2;
        g_textb_c(&F_MDB, cx, LIST_Y + 164, tr("No LUT"), C_TEXT2, 0);
        g_textb_c(&F_XS, cx, LIST_Y + 194, tr("Import card LUTs"), C_TEXT3, 0);
    }
    draw_lut_right();
    int k = L.n ? lr_kind[L.sel] : 0, selk = lut_sel_lut();
    if (!touch_mode) {
        hint h[6]; int nh = 0;
        h[nh].key = "^v"; h[nh].label = lut_pane == 1 ? "V-Log" : lut_pane == 2 ? "Manage" : "Select"; h[nh].bits = K_DOWN; nh++;
        if (lut_pane == 1 || (lut_pane == 0 && (k == LR_LUT || k == LR_LUT2))) { h[nh].key = "<>"; h[nh].label = lut_pane == 1 ? "Switch" : "Columns"; h[nh].bits = K_RIGHT; nh++; }
        else if (lut_pane == 0 && k == LR_OFF) { h[nh].key = "<>"; h[nh].label = "V-Log"; h[nh].bits = K_RIGHT; nh++; }
        else if (lut_pane == 0 && k == LR_STRENGTH) { h[nh].key = "<>"; h[nh].label = "Change"; h[nh].bits = K_RIGHT; nh++; }
        const char *sk = lut_pane == 2 ? "Open" : lut_pane == 1 ? ((selk >= 0 && lut_shown == selk + 1) ? "Off" : "Apply") : k == LR_STRENGTH ? "Step" : (k == LR_OFF || (selk >= 0 && lut_shown == selk + 1) ? "Off" : "Apply");
        h[nh].key = "SET"; h[nh].label = sk; h[nh].bits = K_MENU; nh++;
        h[nh].key = "FN1"; h[nh].label = "Opacity"; h[nh].bits = K_FN1; nh++;
        h[nh].key = "Fn2"; h[nh].label = "Back"; h[nh].bits = K_FN2; nh++;
        h[nh].key = "DISP"; h[nh].label = "Peek"; h[nh].bits = K_DISP; nh++;
        ui_hints(h, nh);
    }
    if (tc.down && tc.mode == M_SCRUB) { char c[12]; fmt_int(c, ui_lut_strength); s_cat(c, "%"); ui_bubble(clampi(tc.x, 60, P_X + LUT_W - 60), row_y(tc.id & 0xfff) + 4, c); }
}
/* ---------------------------------------------------------------- film shelf (fos_shelf.c) */
static void draw_canisters(int spread, int fade_sides, int cx, int floor_y)
{
    struct { int i, d; } o[8]; int n = 0;
    for (int i = 0; i < sh_n && n < 8; i++) { int d = (i << 16) - sh_pos.x; if (ABS(d) > Q16(27) / 10) continue; o[n].i = i; o[n].d = d; n++; }
    for (int a = 0; a < n; a++) for (int b = a + 1; b < n; b++) if (ABS(o[b].d) > ABS(o[a].d)) { int ti = o[a].i, td = o[a].d; o[a] = o[b]; o[b].i = ti; o[b].d = td; }
    for (int k = 0; k < n; k++) {
        int f = sh_list[o[k].i], d = o[k].d, mid = ABS(d) < 32768; can_pose p;
        pose_of(d, &p, spread, cx, floor_y);
        if (!mid) p.light = p.light * (4096 - fade_sides) >> 12;
        if (p.light <= 4) continue;
        can_draw(f, &p);
        if (f && f == cfg.look) {
            int cx = p.cx8 >> 8, top = p.floor_y + 4, tw = g_textb_w(&F_XS, "IN CAMERA", 24);     /* under the canister: above it are the shelf names */
            g_rrect(cx - tw / 2 - 10, top, tw + 20, 18, 9, can_ramp(R_AMBER, 186 * p.light / 256));
            g_textb_c(&F_XS, cx, top + 13, "IN CAMERA", ui_gray(14), 24);
        }
    }
}
/* b216: the favourite star. g_convex() fills convex shapes only and a pentagram is not one, so its ten vertices are
 * filled here: four sub-scanlines per row, every span accumulated into the pixels it covers (coverage 0..255), which
 * gives an anti-aliased edge without a second rasteriser. Vertices in 1/256 px, inner radius 0.382 R (the pentagram's). */
static void star_fill(int cx, int cy, int rad, u32 rgb, int al)
{
    static const short uv[10][2] = { { 0, -10000 }, { 5878, -8090 }, { 9511, -3090 }, { 9511, 3090 }, { 5878, 8090 },
                                     { 0, 10000 }, { -5878, 8090 }, { -9511, 3090 }, { -9511, -3090 }, { -5878, -8090 } };
    int px[10], py[10], cov[64], x0 = cx - rad - 1, w = 2 * rad + 3;
    if (al <= 0 || w > 64) return;                                  /* b322: was 32 -- the shelf star is r 23 now */
    for (int i = 0; i < 10; i++) {                                  /* outer vertex, then the inner one 36 degrees on */
        int r = i & 1 ? (rad * 382 + 500) / 1000 : rad, k = r * 256;
        px[i] = cx * 256 + 128 + (k * uv[i][0] + (uv[i][0] > 0 ? 5000 : -5000)) / 10000;
        py[i] = cy * 256 + 128 + (k * uv[i][1] + (uv[i][1] > 0 ? 5000 : -5000)) / 10000;
    }
    for (int y = cy - rad - 1; y <= cy + rad + 2; y++) {
        for (int i = 0; i < w; i++) cov[i] = 0;
        for (int s = 0; s < 4; s++) {
            int yc = y * 256 + 32 + s * 64, xs[10], n = 0;
            for (int i = 0; i < 10; i++) {
                int j = i == 9 ? 0 : i + 1;
                if ((py[i] <= yc) == (py[j] <= yc)) continue;
                xs[n++] = px[i] + (yc - py[i]) * (px[j] - px[i]) / (py[j] - py[i]);   /* < 2^25: 32-bit is enough */
            }
            for (int i = 1; i < n; i++) { int v = xs[i], k = i; while (k && xs[k - 1] > v) { xs[k] = xs[k - 1]; k--; } xs[k] = v; }
            for (int i = 0; i + 1 < n; i += 2) {                    /* the star is simple: pairs of crossings bound it */
                for (int x = xs[i] >> 8; x <= (xs[i + 1] - 1) >> 8; x++) {
                    int lo = xs[i] > x * 256 ? xs[i] : x * 256, hi = xs[i + 1] < x * 256 + 256 ? xs[i + 1] : x * 256 + 256, k = x - x0;
                    if (hi > lo && k >= 0 && k < w) cov[k] += hi - lo;
                }
            }
        }
        for (int i = 0; i < w; i++) { int a = cov[i] >> 2; if (a <= 0) continue; if (a > 255) a = 255; g_fill(x0 + i, y, 1, 1, ALPHA(rgb, al * a / 255)); }
    }
}
/* b231 shelf layout, restored: categories on a left rail, one hero canister on the stage, the film's own
 * ISO / process / kind beside it, favourite star at the right, four keyboard hints. The vertical rail gives the
 * canister the centre of the whole 720 px stage instead of centring it under a full-width tab row. */
static void draw_shelf(void)
{
    can_backdrop(); status_slim("Film", 0);
    draw_canisters(256, 4060, 412, 312);   /* only the hero canister; pose_of() still dims neighbours out of view */
    int f = sh_n ? sh_list[clampi(sh_target, 0, sh_n - 1)] : 0;
    char c[16];
    /* b323: the ISO / process / LUT line at the right of the stage is gone at the owner's request -- the film card
     * under the canister already carries the name, and the shelf is a picture, not a spec sheet. */
    { char *p = c; p += fmt_int(p, sh_n ? sh_target + 1 : 0); p = s_cat(p, " / "); fmt_int(p, sh_n); }
    g_textb(&F_XS, 116, 326, c, C_TEXT3, 0);
    g_textb_cfit(&F_XL, 416, 404, f ? film_name(f) : "Camera style", C_TEXT, 0, 600);   /* b334: 116..716, clear of the rail and the right edge */
    if (f >= 1) {
        /* b323: the favourite button is a rounded rectangle now, the same shape and outline as the step buttons
         * (radius 14, 2 px frame) instead of the b322 disc, so it reads as one family with the rest of the shelf.
         * 64 x 84 with a 38 px star and the label inside, touch target 76 x 96. */
        int fav = feat_fav(f), bx = 646, by2 = 286, bw = 64, bh2 = 84, cx = bx + bw / 2;
        u32 ring = fav ? C_ACCENT : ui_gray(58);
        g_rrect(bx, by2, bw, bh2, 14, ALPHA(ui_gray(6), fav ? 165 : 120));
        if (pressed_id() == HT(T_INFO, 0)) ui_press_fill(bx, by2, bw, bh2, 14);
        g_rframe(bx, by2, bw, bh2, 14, 2, ring);
        star_fill(cx, by2 + 34, 19, fav ? C_ACCENT : C_TEXT, 255);
        g_textb_c(&F_XS, cx, by2 + 70, fav ? "Starred" : "Save", ALPHA(fav ? C_ACCENT : C_TEXT2, 255), 0);   /* b334: 已收藏, not 已保存 */
        ui_hit(bx - 6, by2 - 6, bw + 12, bh2 + 12, HT(T_INFO, 0), HK_NOPRESS);
    }
    if (sh_group == SH_FAV && !sh_n) {                              /* b184: an empty page says how to fill it */
        g_textb_c(&F_SM, 412, 206, "No favourite films yet", C_TEXT2, 0);
        g_textb_c(&F_SM, 412, 234, "Press PLAY to save a film", C_TEXT3, 0);
    }
    /* left category rail: six visible shelves normally, CARD appears only when the card has LUTs */
    { int vis[SH_COUNT], nv = 0;
      for (int g = 0; g < SH_COUNT; g++) if (shelf_visible(g)) vis[nv++] = g;
      int gap = 6, top = 52, bot = 432, hh = nv ? (bot - top - (nv - 1) * gap) / nv : 0;
      if (hh > 56) hh = 56; if (hh < 40) hh = 40;
      int y0 = top + (bot - top - (nv * hh + (nv - 1) * gap)) / 2;
      for (int k = 0; k < nv; k++) {
          int g = vis[k], y = y0 + k * (hh + gap), on = g == sh_group;
          g_rrect(12, y, 92, hh, 12, on ? C_ACCENT : C_CARD);
          g_rframe(12, y, 92, hh, 12, 1, on ? C_ACCENT : C_LINE);
          g_textb_cfit(&F_SM, 58, y + hh / 2 + 6, shelf_names[g], on ? ui_gray(14) : C_TEXT2, 0, 80);
          ui_hit(12, y, 92, hh, HT(T_SHTAB, g), 0);
      }
    }
    /* touch stage: the centre canister loads, the two side buttons step, the star saves */
    ui_hit(250, 48, 330, 280, HT(T_CAN, 8), HK_NOPRESS);
    if (touch_mode && sh_n) {
        int pid = pressed_id();
        for (int d = 0; d < 2; d++) {
            int cx = d ? 606 : 217, cy = 172, sgn = d ? 1 : -1, on = pid == HT(T_CAN, d ? 9 : 7);
            g_rrect(cx - 22, cy - 28, 44, 56, 12, on ? ui_gray(54) : ui_gray(26));
            g_rframe(cx - 22, cy - 28, 44, 56, 12, 1, ui_gray(60));
            u32 col = d ? C_ACCENT : C_TEXT2;
            g_line8((cx - sgn * 5) * 256, (cy - 12) * 256, (cx + sgn * 8) * 256, cy * 256, 800, col);
            g_line8((cx + sgn * 8) * 256, cy * 256, (cx - sgn * 5) * 256, (cy + 12) * 256, 800, col);
            ui_hit(cx - 26, cy - 32, 52, 64, HT(T_CAN, d ? 9 : 7), HK_NOPRESS);
        }
    }
    /* b323: the lone English line at the bottom of the shelf is gone (the touch gestures are self-evident once the
     * rail and the step buttons are visible); the key hints stay, they are real keycaps. */
    if (!touch_mode) {
        if (!sh_n) { hint h[] = { { "^v", "Switch", K_DOWN }, { "Fn2", "Back", K_FN2 } }; ui_hints(h, 2); }
        else { hint h[] = { { "<>", "Film", K_RIGHT }, { "SET", f && f == cfg.look ? "Unload" : "Load", K_MENU }, { "PLAY", "Save", K_PLAY }, { "Fn2", "Back", K_FN2 } }; ui_hints(h, 4); }
    }
}
/* ---------------------------------------------------------------- tools that draw themselves */
static void draw_app(void)
{
    can_backdrop(); if (app_title) status(app_title);
    if (app_draw) app_draw(24, TOP_HIT, SCR_W - 48, HINTS_Y - TOP_HIT - 8, now);
    if (!touch_mode) { hint h[] = { { "Fn2", "Back", K_FN2 } }; ui_hints(h, 1); }
}

/* ---------------------------------------------------------------- b460: one-click card .cube pre-conversion */
static const char *cube_reason(int rc)
{
    switch (rc) {
    case CUBE_E_OPEN: return tr("cannot open file");
    case CUBE_E_READ: return tr("read or card write error");
    case CUBE_E_NOSIZE: return tr("no LUT_3D_SIZE");
    case CUBE_E_SIZE: return tr("size must be 2..65");
    case CUBE_E_1D: return tr("1D/shaper LUT not supported");
    case CUBE_E_COUNT: return tr("row count != N^3");
    case CUBE_E_WORK: return tr("work buffer too small");
    case CUBE_E_DOMAIN: return tr("invalid DOMAIN_MIN/MAX");
    case CUBE_E_FS: return tr("card access error");
    default: return tr("unknown error");
    }
}
static void cube_conv_draw(int x, int y, int w, int h, u32 now)
{
    (void)now; (void)h;
    int done = 0, total = 0, ok = 0, skip = 0, fail = 0, active = feat_cube_batch_active();
    feat_cube_batch_progress(&done, &total, &ok, &skip, &fail);
    g_textb(&F_LG, x + 8, y + 36, "Convert card cubes", C_TEXT, 0);
    if (active && total > 0) {
        char b[80], *p = b; b[0] = 0; p = s_cat(p, tr("Converting")); p = s_cat(p, " "); p += fmt_int(p, done + 1); p = s_cat(p, " / "); fmt_int(p, total);
        g_textb(&F_MDB, x + 8, y + 76, b, C_TEXT, 0);
        const char *nm = feat_cube_batch_name(); if (nm && nm[0]) g_textb_fit(&F_SM, x + 8, y + 108, nm, C_ACCENT2, 0, w - 16);
    } else {
        char b[64], *p = b; b[0] = 0; p = s_cat(p, tr("Done")); p = s_cat(p, " "); p += fmt_int(p, done); p = s_cat(p, " / "); fmt_int(p, total);
        g_textb(&F_MDB, x + 8, y + 76, b, C_TEXT, 0);
        int frc = 0; char fname[CUBE_NAME_LEN + 1];
        if (fail > 0 && feat_cube_first_fail(fname, sizeof fname, &frc)) {
            char e[112], *q = e; e[0] = 0; q = s_cat(q, tr("Failed")); q = s_cat(q, ": "); q = s_cat(q, fname); q = s_cat(q, " - "); q = s_cat(q, cube_reason(frc));
            g_textb_fit(&F_SM, x + 8, y + 108, e, C_RED, 0, w - 16);
        }
        int nf = feat_cube_fail_count();
        for (int j = 1; j < nf && j < 4; j++) {
            int r2 = 0; char n2[CUBE_NAME_LEN + 1]; char e2[112], *q2 = e2; e2[0] = 0;
            if (!feat_cube_fail_at(j, n2, sizeof n2, &r2)) continue;
            q2 = s_cat(q2, tr("Failed")); q2 = s_cat(q2, ": "); q2 = s_cat(q2, n2); q2 = s_cat(q2, " - "); q2 = s_cat(q2, cube_reason(r2));
            g_textb_fit(&F_SM, x + 8, y + 258 + (j - 1) * 24, e2, C_RED, 0, w - 16);
        }
        if (nf > 4) { char more[64], *q3 = more; q3 = s_cat(q3, tr("Failed")); q3 = s_cat(q3, ": "); q3 += fmt_int(q3, nf - 4); q3 = s_cat(q3, " +"); g_textb_fit(&F_SM, x + 8, y + 330, more, C_RED, 0, w - 16); }
    }
    int bx = x + 8, bw = w - 16, by = y + 132, bh = 14;
    g_rrect(bx, by, bw, bh, 7, ui_gray(28));
    if (total > 0 && done > 0) { int fill = done * bw / total; if (fill > 0) g_rrect(bx, by, fill, bh, 7, C_ACCENT); }
    { char b[96], *p = b; b[0] = 0; p = s_cat(p, tr("GX3")); p = s_cat(p, " "); p += fmt_int(p, ok); p = s_cat(p, "   ");
      p = s_cat(p, tr("Cube")); p = s_cat(p, " "); p += fmt_int(p, skip); p = s_cat(p, "   ");
      p = s_cat(p, tr("Failed")); p = s_cat(p, " "); fmt_int(p, fail); g_textb(&F_MDB, x + 8, y + 190, b, C_TEXT, 0); }
    g_textb_fit(&F_SM, x + 8, y + 210, tr("File name: 1-8 letters/digits, e.g. FUJICC.CUB"), C_ACCENT2, 0, w - 16);
    g_textb_fit(&F_SM, x + 8, y + 234, tr("Chinese names: \\LUTS\\NAMES.TXT, one per line, e.g. FUJICC=富士CC"), C_ACCENT2, 0, w - 16);
    if (!active && feat_cube_fail_count() <= 1) {
        g_textb_fit(&F_SM, x + 8, y + 258, tr("33x33x33 .cube -> 9x9x9 in-camera; fill free GX3 slots first, rest stay .cube."), C_TEXT2, 0, w - 16);
        g_textb_fit(&F_SM, x + 8, y + 282, tr("Sources converted to GX3 are removed; overflow .cube keeps a .GXC cache."), C_TEXT3, 0, w - 16);
        g_textb_fit(&F_SM, x + 8, y + 306, tr("Hardware LUT is always 9x9x9; no 33x33x33 table is stored."), C_TEXT3, 0, w - 16);
        g_textb_fit(&F_SM, x + 8, y + 330, tr("Finished: returns to the LUT list automatically. Fn2 leaves early and conversion continues."), C_TEXT3, 0, w - 16);
    } else if (active) {
        g_textb_fit(&F_SM, x + 8, y + 258, tr("33x33x33 .cube -> 9x9x9 in-camera; fill free GX3 slots first, rest stay .cube."), C_TEXT2, 0, w - 16);
        g_textb_fit(&F_SM, x + 8, y + 282, tr("Sources converted to GX3 are removed; overflow .cube keeps a .GXC cache."), C_TEXT3, 0, w - 16);
        g_textb_fit(&F_SM, x + 8, y + 306, tr("Hardware LUT is always 9x9x9; no 33x33x33 table is stored."), C_TEXT3, 0, w - 16);
        g_textb_fit(&F_SM, x + 8, y + 330, tr("Finished: returns to the LUT list automatically. Fn2 leaves early and conversion continues."), C_TEXT3, 0, w - 16);
    }
    if (touch_mode) {
        ui_button(SCR_W - 148, 10, 136, 44, "Back", 0, 0, pressed_id() == HT(T_APPBK, 0));
        ui_hit(SCR_W - 160, 0, 160, 64, HT(T_APPBK, 0), 0);
    }
}
static int cube_conv_key(u32 k) { (void)k; return 1; }
static void cube_done_toast(void)
{
    int d, t, ok, skip, fail;
    feat_cube_batch_progress(&d, &t, &ok, &skip, &fail);
    char b[112], *p = b; b[0] = 0;
    p = s_cat(p, tr("Import done")); p = s_cat(p, ": "); p = s_cat(p, tr("GX3")); p = s_cat(p, " "); p += fmt_int(p, ok);
    p = s_cat(p, "   "); p = s_cat(p, tr("Cube")); p = s_cat(p, " "); p += fmt_int(p, skip);
    p = s_cat(p, "   "); p = s_cat(p, tr("Failed")); p = s_cat(p, " "); fmt_int(p, fail);
    menu_toast(b, 2400);
}
/* b461: card LUT manager (LUTxx.GX3 and \LUTS\*.cube); light list, SET twice
 * or touch Delete twice confirms, then feat_card_lut_delete() rescans. */
static void cd_show(void)
{
    int row = cd_sel / CD_COLS;
    int toprow = row - CD_ROWS + 1;
    if (toprow < 0) toprow = 0;
    if (cd_sel < cd_top || row < cd_top / CD_COLS || row >= cd_top / CD_COLS + CD_ROWS) cd_top = toprow * CD_COLS;
    if (cd_top < 0) cd_top = 0;
}
static void cd_reload(void)
{
    cd_n = feat_card_lut_count(); if (cd_n > CD_MAX) cd_n = CD_MAX;
    for (int i = 0; i < cd_n; i++) cd_ids[i] = feat_card_lut_at(i);
    if (cd_sel >= cd_n) cd_sel = cd_n ? cd_n - 1 : 0;
    if (cd_sel < 0) cd_sel = 0;
    cd_show();
    cd_confirm = 0;
}
static void cd_open(void) { cd_sel = 0; cd_top = 0; cd_confirm = 0; cd_reload(); }
static void cd_do_delete(void)
{
    if (cd_n <= 0 || cd_sel < 0 || cd_sel >= cd_n) return;
    int idx = cd_ids[cd_sel], active = (cfg.lut == idx + 1 || lut_shown == idx + 1);
    int rc = feat_card_lut_delete(idx);
    if (active) lut_shown = 0;
    cd_reload();
    lut_sync();
    menu_toast(rc == 0 ? "Card LUT deleted" : "Delete failed", 1200);
}
static void card_del_draw(int x, int y, int w, int h, u32 now)
{
    (void)now; (void)h;
    char b[80], *p = b; p += fmt_int(p, cd_n); p = s_cat(p, "/"); p += fmt_int(p, feat_card_lut_limit()); p = s_cat(p, " "); s_cat(p, tr("card LUTs (GX3 / CUB)"));
    g_textb_fit(&F_MDB, x + 8, y + 40, b, C_TEXT, 0, w - 16);
    if (!cd_n) { g_textb(&F_MDB, x + 8, y + 110, "No card LUTs", C_TEXT2, 0); return; }
    int gap = 10, cw = (w - 8 - gap) / 2;
    for (int row = 0; row < CD_ROWS; row++) for (int col = 0; col < CD_COLS; col++) {
        int i = cd_top + row * CD_COLS + col; if (i >= cd_n) continue;
        int xx = x + 4 + col * (cw + gap), yy = y + 60 + row * 52, sel = i == cd_sel;
        int idx = cd_ids[i], active = (cfg.lut == idx + 1 || lut_shown == idx + 1);
        if (sel) ui_row_highlight(xx, cw, yy, 46);
        g_textb_fit(&F_MDB, xx + 14, yy + 30, feat_lut_display_name(idx), active ? (sel ? ui_sel_ink() : C_ACCENT) : (sel ? ui_sel_ink() : C_TEXT2), 0, cw - (active ? 98 : 68));
        { const char *ty = feat_card_lut_is_cube(idx) ? "CUB" : "GX3"; char tb[20], *tp = tb; tb[0] = 0; if (active) tp = s_cat(tp, "ON "); s_cat(tp, ty);
          g_textb_r(&F_XS, xx + cw - 10, yy + 30, tb, sel ? ui_sel_ink() : (active ? C_ACCENT2 : C_TEXT3), 0); }
        ui_hit(xx, yy, cw, 46, HT(T_CDEL, i), 0);
    }
    ui_button(x + 8, y + 274, w - 16, 48, cd_confirm ? "Confirm delete" : "Delete selected", 1, 0, pressed_id() == HT(T_CDELOK, 0));
    ui_hit(x + 8, y + 274, w - 16, 48, HT(T_CDELOK, 0), 0);
    g_textb_fit(&F_XS, x + 8, y + 344, tr("Tap item to select, then Delete twice / SET twice to confirm"), C_TEXT3, 0, w - 16);
    if (touch_mode) {
        ui_button(SCR_W - 148, 10, 136, 44, "Back", 0, 0, pressed_id() == HT(T_APPBK, 0));
        ui_hit(SCR_W - 160, 0, 160, 64, HT(T_APPBK, 0), 0);
    }
}
static int card_del_key(u32 k)
{
    if (!cd_n) return 1;
    int old = cd_sel;
    if (k & K_LEFT) cd_sel--;
    if (k & K_RIGHT) cd_sel++;
    if (k & K_UP) cd_sel -= CD_COLS;
    if (k & K_DOWN) cd_sel += CD_COLS;
    if (k & K_DIAL) cd_sel++;
    if (cd_sel < 0) cd_sel = 0;
    if (cd_sel >= cd_n) cd_sel = cd_n - 1;
    if (cd_sel != old) { cd_confirm = 0; cd_show(); }
    if (k & K_MENU) { if (!cd_confirm) cd_confirm = 1; else cd_do_delete(); }
    return 1;
}
/* ---------------------------------------------------------------- b225: support the developer
 * The About page opens this as a self-drawn page (menu_run_app). Full-bleed on purpose: the code is 412 px tall and
 * needs almost the whole screen, so the top bar is dropped (app_title = 0) and the words go in the 260 px column on the
 * right; the only chrome is the Fn2 hint, plus a Back pill in touch mode.
 * The code is a *bitmap* of the original, not drawn from a payload: it is a sunburst (polar) reward code, which is not a
 * QR grid at all -- no encoder produces it and no decoder reads it (see donate_img.h). The gold "like" badge is painted
 * over the spot the original has it on, so it covers only pixels that were covered in the source too. */
static void donate_draw(int x, int y, int w, int h, u32 now)
{
    (void)x; (void)y; (void)w; (void)h; (void)now;
    const int qx = 16, qy = 28;
    g_fill(qx, qy, DONATE_W * DONATE_SCALE, DONATE_H * DONATE_SCALE, RGB(255, 255, 255));
    int by0, by1; if (!g_rows(&by0, &by1)) return;            /* only the rows of the band being composed */
    /* b326: the bitmap is half resolution (206 x 206) and every cell is painted as a 2 x 2 block, so the page keeps
     * its 412 px square. The band's first and last row map to source rows by division; one extra row covers a band
     * that starts or ends part-way through a block. */
    int r0 = clampi((by0 - qy) / DONATE_SCALE, 0, DONATE_H);
    int r1 = clampi((by1 - qy + DONATE_SCALE - 1) / DONATE_SCALE, 0, DONATE_H);
    for (int r = r0; r < r1; r++) {                           /* 1bpp rows -> runs, ~10 fills per row */
        const unsigned char *row = donate_bitmap[r];
        for (int c = 0; c < DONATE_W; ) {
            if (!((row[c >> 3] >> (7 - (c & 7))) & 1)) { c++; continue; }
            int e = c + 1;
            while (e < DONATE_W && ((row[e >> 3] >> (7 - (e & 7))) & 1)) e++;
            g_fill(qx + c * DONATE_SCALE, qy + r * DONATE_SCALE, (e - c) * DONATE_SCALE, DONATE_SCALE, RGB(0, 0, 0));
            c = e;
        }
    }
    { int bx = qx + DONATE_BADGE_X * DONATE_SCALE, by = qy + DONATE_BADGE_Y * DONATE_SCALE, br = DONATE_BADGE_R * DONATE_SCALE;
      g_disc(bx << 8, by << 8, br << 8, RGB(252, 181, 0));
      g_line8((bx - 12) << 8, by << 8, (bx - 3) << 8, (by + 10) << 8, 5 << 8, RGB(255, 255, 255));
      g_line8((bx - 3) << 8, (by + 10) << 8, (bx + 13) << 8, (by - 11) << 8, 5 << 8, RGB(255, 255, 255)); }
    g_textb_fit(&F_MD, 452, 172, "Support the developer", C_ACCENT, 0, 256);
    g_textb_fit(&F_SM, 452, 222, "If NOVA got you a few good shots,", C_TEXT, 0, 256);
    g_textb_fit(&F_SM, 452, 250, "buy the developer a coffee.", C_TEXT, 0, 256);
    g_textb_fit(&F_SM, 452, 278, "Support funds the next build.", C_TEXT, 0, 256);
    g_textb(&F_XS, 452, 322, "by xhs: A墨白", C_TEXT3, 0);
    if (touch_mode) { int pid = pressed_id(); ui_button(SCR_W - 148, 10, 136, 44, "Back", 0, 0, pid == HT(T_APPBK, 0)); ui_hit(SCR_W - 160, 0, 160, 64, HT(T_APPBK, 0), 0); }
}
static int donate_key(u32 k) { (void)k; return 1; }
void menu_donate(void) { menu_run_app(donate_draw, donate_key); app_title = 0; }
/* b478: firmware update page -- the owner's QR, 360 px, 1-bit RLE (7 KB) on a white card.
 * Scanning the card opens the update page; the firmware itself is not flashed from here. */
static void update_qr_draw(int x, int y, int w, int h, u32 now)
{
    (void)x; (void)y; (void)w; (void)h; (void)now;
    const int qx = 20, qy = 76;
    g_rrect(qx - 8, qy - 8, UQR_W + 16, UQR_H + 16, 16, RGB(255,255,255));
    int by0, by1; if (!g_rows(&by0, &by1)) return;
    int r0 = clampi(by0 - qy, 0, UQR_H), r1 = clampi(by1 - qy, 0, UQR_H);
    unsigned off = 0;
    for (int r = 0; r < UQR_H; r++) {
        unsigned cnt = uqr_nruns[r];
        if (r < r0 || r >= r1) {
            while (cnt--) { unsigned n = uqr_runs[off++]; if (n == 255) off++; }
            continue;
        }
        int xx = 0, black = 0;
        while (cnt--) {
            unsigned n = uqr_runs[off++]; if (n == 255) n += uqr_runs[off++];
            if (black) g_fill(qx + xx, qy + r, (int)n, 1, RGB(0,0,0));
            xx += (int)n; black ^= 1;
        }
    }
    int tx = 404;
    g_textb(&F_XS, tx, 108, "XIAOHONGSHU", C_ACCENT, 32);
    g_textb_fit(&F_LG, tx, 152, "Follow for updates", C_TEXT, 0, 284);
    g_textb_fit(&F_SM, tx, 196, "Scan with Xiaohongshu", C_TEXT2, 0, 284);
    g_textb_fit(&F_SM, tx, 222, "Follow for firmware updates", C_TEXT2, 0, 284);
    g_textb_fit(&F_SM, tx, 248, "Updates on Xiaohongshu", C_TEXT3, 0, 284);
    g_textb(&F_XS, tx, 318, "NOVA Chinese firmware", C_TEXT3, 0);
    if (touch_mode) { int pid = pressed_id(); ui_button(SCR_W - 148, 10, 136, 44, "Back", 0, 0, pid == HT(T_APPBK, 0)); ui_hit(SCR_W - 160, 0, 160, 64, HT(T_APPBK, 0), 0); }
}
static int update_qr_key(u32 k) { (void)k; return 1; }
void menu_update_qr(void) { menu_run_app(update_qr_draw, update_qr_key); app_title = 0; }
/* ---------------------------------------------------------------- b487: film / LUT preview as a translucent left panel
 * The reference is a live-view overlay: a semi-transparent panel on the left lists the films or LUTs,
 * title + counter on top, selected row with a bar and arrow, Up/Down to switch, Right to fine-tune. */
static const char *peek_shelf_title(int g)
{
    switch (g) {
    case SH_FAV:      return "Favourite films";
    case SH_COLOUR:   return "Colour films";
    case SH_SLIDE:    return "Slide films";
    case SH_BW:       return "B&W films";
    case SH_CINE:     return "Cinema films";
    case SH_LUMIX:    return "LUMIX films";
    case SH_CREATIVE: return "Creative films";
    default:          return "Card films";
    }
}
static int lut_flat_list(short *out)
{
    int n = 0;
    for (int r = 0; r < nlr; r++) for (int c = 0; c < 2; c++) {
        int k = lut_cell_at(r, c);
        if (k >= 0 && n < MAXR) out[n++] = (short)k;
    }
    /* The compact preview is a flat list of every selectable LUT.  The three V-Log tables live in the right pane of the
     * full page, but a running V-Log LUT must still be representable (it used to highlight the first card LUT, 1/12). */
    for (int v = 0; v < 3 && n < MAXR; v++) if (lut_vlog_ids[v] >= 0) out[n++] = lut_vlog_ids[v];
    return n;
}
/* v4.72: hide the first-visit card read of the compact preview.  About 80 ms after the cursor moved (and with no look
 * waiting to apply / finger down), fetch ONE table for a row next to the cursor: next, next+2 in the travel direction, then the
 * other side.  The table lands in feat.c's enlarged packed-table pool; the later real switch is then a cache hit.
 * Runs from menu_tick(), i.e. before the frame is drawn, but only on an idle tick -- never the step frame itself. */
static void preview_prefetch_tick(void)
{
    int s = stk[sp].scr;
    if (tc.down || feat_look_defer_pending()) return;   /* never fetch while a look is waiting to apply */
    if (!menu_compact()) {
        /* v4.73: while the full LUT page or film shelf sits idle, warm the WHOLE list into the enlarged pool, one
         * table per tick.  By the time Peek is entered the switches mostly hit; this removes the remaining first-visit
         * SD reads that used to land during fast switching (and the prefetch read on an idle frame). */
        if (s != SC_SHELF && s != SC_LUT) return;
        if (picker || confirm || adj) return;
        if (pg_gen != pf_full_gen) { pf_full_gen = pg_gen; pf_full_t0 = now ? now : 1u; return; }  /* entry frame settles first */
        if ((u32)(now - pf_full_t0) < 150u) return;
        if (nova_raw_keys()) return;                       /* only a truly idle page */
        if (s == SC_SHELF) {
            for (int i = 0; i < sh_n; i++) { int f = sh_list[i]; if (f <= 0) continue; if (feat_preview_warm_film(f) == 1) return; }
        } else {
            int n = lut_flat_list(pkflat);
            for (int i = 0; i < n; i++) if (feat_preview_warm_lut(pkflat[i]) == 1) return;
        }
        return;
    }
    if (!pf_t0) { pf_t0 = now ? now : 1u; return; }                         /* first tick after a cold entry: start the delay */
    if ((u32)(now - pf_t0) < 80u) return;
    if (s == SC_SHELF) {
        if (!sh_n) return;
        int cand[4] = { sh_target + pf_dir, sh_target + 2 * pf_dir, sh_target - pf_dir, sh_target - 2 * pf_dir };
        for (int k = 0; k < 4; k++) {
            int i = cand[k]; if (i < 0 || i >= sh_n) continue;
            int f = sh_list[i]; if (f <= 0) continue;                  /* camera style has no film table */
            if (feat_preview_warm_film(f) == 1) return;                /* did one card read; one per idle tick */
        }
    } else if (s == SC_LUT) {
        int n = lut_flat_list(pkflat); if (n <= 0) return;
        int cur = lut_sel_lut(), pos = -1;
        for (int i = 0; i < n; i++) if (pkflat[i] == cur) { pos = i; break; }
        if (pos < 0) return;
        int cand[4] = { pos + pf_dir, pos + 2 * pf_dir, pos - pf_dir, pos - 2 * pf_dir };
        for (int k = 0; k < 4; k++) {
            int i = cand[k]; if (i < 0 || i >= n) continue;
            if (feat_preview_warm_lut(pkflat[i]) == 1) return;
        }
    }
}
static void peek_pick(int i)
{
    pf_t0 = now;
    int s = stk[sp].scr;
    if (s == SC_SHELF) {
        if (i >= 0 && i < sh_n) { sh_target = i; sh_pos.x = i << 16; sh_pos.v = 0; load_film(sh_list[i]); }
        return;
    }
    if (s == SC_LUT) {
        short arr[MAXR]; int n = lut_flat_list(arr), col = 0;
        if (i < 0 || i >= n) return;
        int k = arr[i], row = lut_find(k, &col);       /* lut_find also selects the V-Log pane for the three V-Log tables */
        if (row >= 0 && k >= 0) { L.sel = row; lut_col = lut_pane ? 0 : col; lut_set_q(k, 1); }
    }
}
static void peek_footer(int fy)
{
    u32 white = RGB(255,255,255), dim = RGBA(255,255,255,150);
    int fx0 = PK_X + 16 + 13 + 17 + g_textb_w(&F_XS, tr("Switch"), 0) + 10 + 12 - 4;
    int fw = g_textb_w(&F_XS, tr("Fine-tune"), 0);
    ui_hit(fx0, fy - 16, fw + 24, 28, HT(T_PEEK, 1), 0);   /* touch: tap "Fine-tune"; registered before the band guard */
    if (!band_vis(fy - 18, fy + 28)) return;               /* b491: only the bands the footer reaches */
    int x = PK_X + 16;
    g_tri(x, fy - 5, 11, 3, white); x += 13;
    g_tri(x, fy - 5, 11, 1, white); x += 17;
    x += g_textb(&F_XS, x, fy, tr("Switch"), white, 0) + 10;
    g_fill(x, fy - 8, 3, 3, RGBA(255,255,255,120)); x += 12;
    g_tri(x, fy - 5, 11, 0, white); x += 14;
    g_textb(&F_XS, x, fy, tr("Fine-tune"), white, 0);
    char b[48], *p = b; b[0] = 0; p = s_cat(p, "SET "); p = s_cat(p, tr("On/Off")); p = s_cat(p, "  ·  DISP "); s_cat(p, tr("Exit"));
    g_textb(&F_XS, PK_X + 16, fy + 19, b, dim, 0);
}
static void draw_peek_list(int s)
{
    int n = 0, sel = 0;
    if (s == SC_SHELF) { n = sh_n; sel = clampi(sh_target, 0, n ? n - 1 : 0); }
    else {
        n = lut_flat_list(pkflat);
        int cur = lut_sel_lut();
        for (int i = 0; i < n; i++) if (pkflat[i] == cur) { sel = i; break; }
    }
    /* b488: keep the list still while the cursor moves; scroll only when it reaches an edge.
     * Centering the selection every frame made the highlight look stationary and the whole list jump. */
    static int pk_top, pk_scr;
    if (pk_scr != s) { pk_scr = s; pk_top = sel - PK_ROWS / 2; }
    if (sel < pk_top) pk_top = sel;
    if (sel >= pk_top + PK_ROWS) pk_top = sel - PK_ROWS + 1;
    if (pk_top > n - PK_ROWS) pk_top = n - PK_ROWS;
    if (pk_top < 0) pk_top = 0;
    int top = pk_top;
    int px = PK_X, py = PK_Y, pw = PK_W;
    int on = s == SC_SHELF ? cfg.look != 0 : lut_shown > 0;
    u32 white = RGB(255,255,255), soft = RGBA(255,255,255,190);
    ui_hit(0, 0, SCR_W, SCR_H, HT(T_PEEK, 2), HK_MODAL | HK_NOPRESS);
    ui_hit(px, py, pw, PK_H, HT(T_PEEK, 6), HK_NOPRESS);
    if (band_vis(py, py + PK_H)) {                           /* b492: hits stay registered on every band; only pixels are clipped */
        g_rrect(px, py, pw, PK_H, 16, RGBA(8,12,20,196));
        g_rframe(px, py, pw, PK_H, 16, 1, RGBA(255,255,255,42));
    }
    int pillx = px + pw - 58, pilly = py + 9, pillw = 46, pillh = 24;
    int ctrx = px + pw - 70;
    char cnt[16], *q = cnt;
    q += fmt_int(q, n ? sel + 1 : 0); *q++ = '/'; fmt_int(q, n);
    const char *title = s == SC_SHELF ? tr(peek_shelf_title(sh_group)) : tr("Live LUT");
    ui_hit(pillx - 6, pilly - 4, pillw + 12, pillh + 8, HT(T_PEEK, 5), 0);
    if (band_vis(py - 2, py + PK_HDR + 2)) {                 /* b491: title/counter/pill only in their own bands */
        g_textb_fit(&F_SM, px + 16, py + 29, title, white, 0, ctrx - (px + 16) - 8);
        g_textb_r(&F_XS, ctrx, py + 28, cnt, RGBA(255,255,255,150), 0);
        g_rrect(pillx, pilly, pillw, pillh, 12, on ? RGBA(64,120,220,240) : RGBA(255,255,255,32));
        g_textb_c(&F_XS, pillx + pillw / 2, pilly + 16, on ? "ON" : "OFF", on ? white : soft, 0);
    }
    int ry0 = py + PK_HDR;
    for (int r = 0; r < PK_ROWS; r++) {
        int idx = top + r; if (idx >= n) break;
        int yy = ry0 + r * PK_RH, base = yy + 20, is_sel = idx == sel;
        ui_hit(px + 6, yy, pw - 12, PK_RH, HT(T_PLIST, idx), 0);
        if (!band_vis(yy - 1, yy + PK_RH + 1)) continue;     /* b491: draw only rows in this band */
        if (is_sel) {
            g_rrect(px + 6, yy + 1, pw - 12, PK_RH - 2, 8, RGBA(96,132,210,145));
            g_rrect(px + 8, yy + 6, 3, PK_RH - 12, 1, white);
        }
        const char *nm = s == SC_SHELF ? film_name(sh_list[idx]) : feat_lut_display_name(pkflat[idx]);
        g_textb_fit(&F_SM, px + 20, base, nm, is_sel ? white : soft, 0, pw - 58);
        if (is_sel) g_tri(px + pw - 24, base - 6, 9, 0, white);
    }
    peek_footer(ry0 + PK_ROWS * PK_RH + 18);
}
/* ---------------------------------------------------------------- peek: one strip, the picture stays visible
 * touch pass: an 80 px strip with 112 x 96 previous / next buttons (hold = repeat on settings), the middle returns to the
 * menu; a swipe on the strip also steps; a tap on the picture returns */
static void draw_peek(void)
{
    int s0 = stk[sp].scr;
    if (s0 == SC_SHELF || s0 == SC_LUT) { draw_peek_list(s0); return; }
    lut_sync();
    int y = SCR_H - 92, x0 = 16, w = SCR_W - 32, h = 80, s = stk[sp].scr, pid = pressed_id(); char lab[64], val[64]; lab[0] = val[0] = 0;
    int sw = s == SC_SHELF || s == SC_LUT;                    /* b108: these two pages have an effect to switch off */
    int lock_bar = sw;                                         /* b450: the black strip is not a touch target; only ON/OFF */
    int on = s == SC_SHELF ? cfg.look != 0 : lut_shown > 0;      /* what the picture actually shows, not where the cursor is */
    if (s == SC_SHELF) { int f = cfg.look; if (f) { s_cat(lab, film_brand(f)); s_cat(val, film_name(f)); } else if (lut_shown > 0 && lut_shown <= n_luts) { s_cat(lab, "LIVE LUT"); s_cat(val, feat_lut_display_name(lut_shown - 1)); } else { s_cat(lab, "NOVA"); s_cat(val, "Camera style"); } }
    else if (s == SC_LUT) { int k = lut_shown > 0 && lut_shown <= n_luts ? lut_shown - 1 : -1; s_cat(lab, "LIVE LUT"); s_cat(val, k >= 0 ? feat_lut_display_name(k) : "Off"); }
    else if (s == SC_PAGE && L.n) { upper(lab, vr[L.sel].it->label, sizeof lab); value_text(vr[L.sel].it, val); }
    else { s_cat(lab, "NOVA"); s_cat(val, cfg.look ? film_name(cfg.look) : "Camera style"); }
    int steps = s == SC_SHELF || s == SC_LUT || s == SC_PAGE;
    int cx = sw ? 304 : 360;
    int cw = sw ? 348 : 420;                                  /* the pill takes the right end of the strip */
    ui_hit(0, 0, SCR_W, SCR_H, HT(T_PEEK, 2), HK_MODAL | HK_NOPRESS);
    g_rrect(x0, y, w, h, 22, ALPHA(ui_gray(48), 236)); g_rrect(x0 + 1, y + 1, w - 2, h - 2, 21, ui_gray(20));
    if (steps) for (int d = 0; d < 2; d++) { int bx = d ? x0 + w - 104 : x0 + 8, pr = pid == HT(T_PEEK, d);
        g_rrect(bx, y + 8, 96, h - 16, 16, pr ? C_ACCENT : ui_gray(30));
        u32 c = pr ? ui_gray(14) : C_TEXT; int dx = bx + 48, cy = y + h / 2, dd = d ? 1 : -1;
        g_line8((dx - dd * 5) * 256, (cy - 12) * 256, (dx + dd * 7) * 256, cy * 256, 800, c); g_line8((dx + dd * 7) * 256, cy * 256, (dx - dd * 5) * 256, (cy + 12) * 256, 800, c);
        }
    if (pid == HT(T_PEEK, 4)) ui_press_fill(x0 + 120, y + 6, w - 240, h - 12, 16);
    g_textb_cfit(&F_XS, cx, y + 28, lab, C_ACCENT, 48, cw - 60);
    g_textb_cfit(&F_LG, cx, y + 60, val[0] ? val : "—", C_TEXT, 0, cw);
    if (!lock_bar) ui_hit(132, y - 16, SCR_W - 264, SCR_H - (y - 16), HT(T_PEEK, 4), 0);
    if (sw) { int pr = pid == HT(T_PEEK, 5);
        int tgx = 496;
        g_rrect(tgx, y + 16, 88, 48, 16, pr ? ui_gray(60) : on ? C_ACCENT : ui_gray(34));
        g_textb_cfit(&F_MD, tgx + 44, y + 45, on ? "ON" : "OFF", on || pr ? ui_gray(14) : C_TEXT, 0, 80);
        if (lock_bar) ui_hit(0, y - 8, SCR_W, SCR_H - (y - 8), HT(T_PEEK, 6), HK_NOPRESS);   /* swallow bar taps */
        ui_hit(tgx - 4, y + 10, 96, 60, HT(T_PEEK, 5), 0); }
    else if (!touch_mode) g_textb_r(&F_XS, x0 + w - 120, y + 28, "DISP", C_TEXT3, 24);
    /* b451: the two arrow buttons stay touchable (registered after the bar-swallow target so
     * they remain on top); the rest of the strip, its centre text and the gaps stay inert. */
    if (steps) for (int d = 0; d < 2; d++)
        ui_hit(d ? SCR_W - 132 : 0, y - 16, 132, SCR_H - (y - 16), HT(T_PEEK, d), s == SC_PAGE ? HK_REPEAT : 0);
}
/* ---------------------------------------------------------------- sheets (fos_ui.c ui_sheet; touch pass: big options)
 * picker: a grid of 72 px chips for short lists, a scrolling list of 76 px rows for long ones; risky items ask Apply /
 * Cancel; confirm: two 300 x 64 buttons; adjust: the value large, - / + 120 x 100 (hold = repeat), a 400 px slider. */
static void sheet_frame(int y, int h, const char *title, int done_btn)
{
    ui_hit(0, 0, SCR_W, SCR_H, HT(T_SCRIM, 0), HK_MODAL | HK_NOPRESS);
    g_rrect(8, y, SCR_W - 16, h + 24, 22, ui_gray(48)); g_rrect(9, y + 1, SCR_W - 18, h + 22, 21, ui_gray(24));   /* border as two spans: cheaper than g_rframe */
    ui_hit(8, y, SCR_W - 16, SCR_H - y, HT(T_SCRIM, 1), HK_NOPRESS);  /* the sheet itself: a tap between targets does nothing */
    g_textb_fit(&F_LG, 32, y + 52, title, C_TEXT, 0, done_btn ? SCR_W - 220 : SCR_W - 64);
    if (done_btn) { int pid = pressed_id(); ui_button(SCR_W - 160, y + 20, 128, 48, done_btn == 2 ? "Cancel" : "Done", 0, 0, pid == HT(T_DONE, 0));
        ui_hit(SCR_W - 176, y, 168, 84, HT(T_DONE, 0), 0); }
}
static void draw_sheets(void)
{
    if (sheet.x <= 200) return;
    int s12 = sheet.x >> 4, e = ease_out(s12), pid = pressed_id(), kf = !touch_mode;
    int h = sheet_h(), y = SCR_H - h * e / 4096;
    if (y < SHEET_TOP_MIN) y = SHEET_TOP_MIN;
    g_dim(0, 0, SCR_W, y + 22, 256 - s12 * 130 / 4096);
    if (picker) {
        const item *it = picker; int n = it->nch, pend = pick_pend >= 0;
        sheet_frame(y, h, it->label, 2);
        if (!pick_list) {
            for (int k = 0; k < n; k++) { int r = k / pick_cols, c = k % pick_cols, cx = 24 + c * (pick_chip_w + GAP), cy = y + 84 + r * (CHIP_H + GAP);
                int on = pend ? k == pick_pend : (it->val && *it->val == k);
                ui_hit(cx - GAP / 2, cy - GAP / 2, pick_chip_w + GAP, CHIP_H + GAP, HT(T_OPT, k), 0);
                if (band_vis(cy - 6, cy + CHIP_H + 6)) ui_chip(cx, cy, pick_chip_w, CHIP_H, it->choices[k], on, kf && k == pick_sel, pid == HT(T_OPT, k)); }
        } else {
            int top = y + 84, vis = pick_list_vis(), sc = sh_scroll.x >> 16;
            g_clip(8, top, SCR_W - 16, vis);
            emit_sheet_hits(y, vis, sc);
            for (int k = 0; k < n; k++) { int yy = top + k * OPT_H - sc; if (yy + OPT_H < top || yy > top + vis) continue;
                int on = pend ? k == pick_pend : (it->val && *it->val == k);
                if (!band_vis(yy, yy + OPT_H + 1)) continue;
                if (pid == HT(T_OPT, k)) ui_press_fill(20, yy + 2, SCR_W - 40, OPT_H - 4, 14);
                int ps = kf && k == pick_sel;
    if (ps) { g_rrect(20, yy + 2, SCR_W - 40, OPT_H - 4, 14, C_SEL); g_rrect(22, yy + 9, 4, OPT_H - 18, 2, ui_sel_bar()); }
                u32 rc = ps ? (on ? ui_sel_ink() : ui_gray(90)) : (on ? C_ACCENT : ui_gray(90));
                g_ring(56 * 256, (yy + OPT_H / 2) * 256, 12 * 256, 2 * 256, rc); if (on) g_disc(56 * 256, (yy + OPT_H / 2) * 256, 6 * 256, rc);
                g_textb_fit(&F_ROW, 88, yy + OPT_H / 2 + 8, it->choices[k], ps ? ui_sel_ink() : on ? C_ACCENT : C_TEXT, 0, SCR_W - 140);
                if (k < n - 1) g_fill(88, yy + OPT_H, SCR_W - 120, 1, C_SEP); }
            g_noclip();
            ui_scrollbar(SCR_W - 20, top + 6, vis - 12, sc, vis, n * OPT_H, sh_fling != 0 || (tc.down && tc.mode == M_SHEET));
            if (n > 5) { char b[16], t[8]; b[0] = 0; fmt_int(t, pick_sel + 1); s_cat(b, t); s_cat(b, " / "); fmt_int(t, n); s_cat(b, t); g_textb_r(&F_SM, SCR_W - 190, y + 50, b, C_TEXT3, 0); }
        }
        if (pend) { int by = y + h - 84; g_fill(24, by - 6, SCR_W - 48, 1, C_SEP);
            ui_button(24, by + 8, 320, 60, "Cancel", 0, 0, pid == HT(T_CANCEL, 0)); ui_hit(16, by, 336, 84, HT(T_CANCEL, 0), 0);
            ui_button(SCR_W - 344, by + 8, 320, 60, "Apply", 1, kf, pid == HT(T_OK, 0)); ui_hit(SCR_W - 352, by, 336, 84, HT(T_OK, 0), 0); }
    } else if (confirm) {
    char t[64]; t[0] = 0; s_cat(t, tr(confirm->label)); s_cat(t, tr("?"));
        sheet_frame(y, h, t, 0);
        ui_wrap(&F_MD, tr(confirm->help ? confirm->help : "This cannot be undone."), 32, y + 86, SCR_W - 64, 26, C_TEXT2, 0, 2);
        int by = y + h - 92;
        ui_button(24, by + 12, 320, 64, "Cancel", 0, kf && !conf_focus, pid == HT(T_CANCEL, 0)); ui_hit(16, by, 336, 92, HT(T_CANCEL, 0), 0);
        ui_button(SCR_W - 344, by + 12, 320, 64, "Yes, go ahead", 1, kf && conf_focus, pid == HT(T_OK, 0)); ui_hit(SCR_W - 352, by, 336, 92, HT(T_OK, 0), 0);
    } else if (adj) {
        const item *it = adj; char b[40], r[40], t[12]; value_text(it, b);
        sheet_frame(y, h, it->label, 1);
        g_textb_c(&F_XL, 360, y + 128, b, C_ACCENT, 0);
        int cy = y + 178, v = it->val ? *it->val : 0, rr = it->max - it->min > 0 ? it->max - it->min : 1, k = clampi(rr < 500000 ? (v - it->min) * 4096 / rr : (v - it->min) / (rr >> 12), 0, 4096);
        int zero = it->min < 0 && it->max > 0 ? (rr < 500000 ? -it->min * 4096 / rr : -it->min / (rr >> 12)) : 0, st = it->step ? it->step : 1, ticks = (it->max - it->min) / st;
        ui_stepbtn(76, cy, 0, pid == HT(T_MINUS, 0), v > it->min); ui_hit(8, cy - 50, 136, 100, HT(T_MINUS, 0), HK_REPEAT);
        ui_stepbtn(SCR_W - 76, cy, 1, pid == HT(T_PLUS, 0), v < it->max); ui_hit(SCR_W - 144, cy - 50, 136, 100, HT(T_PLUS, 0), HK_REPEAT);
        ui_slider_big(ADJ_TRACK_X, ADJ_TRACK_W, cy, k, zero, ticks <= 20 ? ticks : 0, tc.down && tc.mode == M_SLIDER);
        ui_hit(ADJ_TRACK_X - 12, cy - 44, ADJ_TRACK_W + 24, 88, HT(T_SLIDE, 0), HK_SLIDER | HK_NOPRESS);
        r[0] = 0; fmt_int(t, it->min); s_cat(r, t); if (it->unit) s_cat(r, it->unit); g_textb(&F_SM, ADJ_TRACK_X, cy + 46, r, C_TEXT3, 0);
        r[0] = 0; fmt_int(t, it->max); s_cat(r, t); if (it->unit) s_cat(r, it->unit); g_textb_r(&F_SM, ADJ_TRACK_X + ADJ_TRACK_W, cy + 46, r, C_TEXT3, 0);
        if (!touch_mode) g_textb_c(&F_XS, 360, cy + 46, "<  >  STEP   ·   SET  DONE", C_TEXT3, 24);
    }
}
/* ---------------------------------------------------------------- test entry points (emu.py; tiny, always compiled)
 * Select a row of the current screen by its label (exact, case-insensitive, else the first containing it), so the test
 * presses SET / arrows on the row it means instead of counting rows. On the shelf: a film by look or stock name. */
static int s_eq(const char *a, const char *b) { while (*a && *b && (*a | 32) == (*b | 32)) a++, b++; return !*a && !*b; }
void menu_set_touch_mode(int on) { touch_mode = on; }
int menu_test_screen(void) { return g_open ? (stk[sp].scr | sp << 8 | compact << 12) : -1; }
int menu_test_sel(void) { return stk[sp].scr == SC_SHELF ? sh_target : L.sel; }
static const char *test_label(int i)
{
    switch (stk[sp].scr) {
    case SC_HOME: return sects[i].title;
    case SC_PAGE: return vr[i].it->type == IT_HEADER ? 0 : vr[i].it->label;
    case SC_LUT: if (lr_kind[i] == LR_OFF) return "Off"; if (lr_kind[i] == LR_STRENGTH) return "Opacity";
    if (lr_kind[i] == LR_IMPORT) return "Import card LUTs"; if (lr_kind[i] == LR_BASE) return "Card LUT input base"; if (lr_kind[i] == LR_DELETE) return "Delete card LUTs";
    if (lr_kind[i] == LR_LUT || lr_kind[i] == LR_LUT2) { int k = lut_cell_at(i, i == L.sel ? lut_col : 0); return k >= 0 ? feat_lut_display_name(k) : 0; } return 0;
    default: return 0;
    }
}
int menu_test_select(const char *w)
{
    int s = stk[sp].scr;
    if (!g_open) return -1;
    if (s == SC_SHELF) {
        for (int pass = 0; pass < 2; pass++) for (int g = 0; g < SH_COUNT; g++) { if (!shelf_visible(g) || g == SH_FAV) continue; shelf_fill(g, cfg.look);
            for (int i = 0; i < sh_n; i++) { int f = sh_list[i]; const char *n = f ? look_get(f)->name : "Camera style";
                if (pass ? (s_has(n, w) || s_has(film_name(f), w)) : (s_eq(n, w) || s_eq(film_name(f), w))) { sh_target = i; sh_pos.x = i << 16; sh_pos.v = 0; return i; } } }
        return -1;
    }
    if (s != SC_HOME && s != SC_PAGE && s != SC_LUT) return -1;
    for (int pass = 0; pass < 2; pass++) for (int i = 0; i < L.n; i++) { const char *l = test_label(i);
        if (l && (pass ? s_has(l, w) : s_eq(l, w))) { L.sel = i; list_show(i, 1); return i; } }
    return -1;
}
/* row i of the current list on screen: y of its top (for touch tests), -1 if not visible */
int menu_test_row_y(int i) { if (i < 0 || i >= L.n) return -1;
    if (stk[sp].scr == SC_HOME) { int x, y, w, h; if (i == 0) return HC_Y; tile_rect(i, &x, &y, &w, &h); return y; }   /* touch pass: home is a grid */ int y = row_y(i); return y + L.h[i] / 2 < L.top || y + L.h[i] / 2 >= L.top + L.vis ? -1 : y; }
/* ---------------------------------------------------------------- frame */
/* b92: edge_hint() removed -- the left-edge swipe still works, it just draws no follow-the-finger bubble */
static int m_last_sel, m_last_sp, m_last_n, m_last_scroll, m_last_home_ft, m_last_val, m_last_lut_pane, m_last_lut_col, m_last_lut_vsel, m_last_lut_msel, m_last_lut_shown;
static int m_last_sh_target;
static int m_last_group_on, m_last_group_sel, m_last_inl_on, m_last_inl_sel, m_last_inl_top, m_last_group_vals[16];   /* v4.29: right-panel group/inline state of the last frame */
static const item *m_last_item;
void menu_draw(void)
{
    g_noclip();
    lut_sync();                                  /* b228: one place where the shown LUT state catches up with cfg.lut */
    m_last_sel = L.sel; m_last_sp = sp; m_last_n = stk[sp].scr == SC_LUT ? nlr : nvr;   /* b31/b75: what the last frame showed, for menu_dirty_top */
    m_last_scroll = L.scroll.x >> 16; m_last_home_ft = home_ft;
    m_last_item = (stk[sp].scr == SC_PAGE && L.n) ? vr[L.sel].it : 0;
    m_last_val = (m_last_item && m_last_item->val) ? *m_last_item->val : 0;
    m_last_lut_pane = lut_pane; m_last_lut_col = lut_col; m_last_lut_vsel = lut_vsel; m_last_lut_msel = lut_msel; m_last_lut_shown = lut_shown;
    m_last_sh_target = sh_target;
    m_last_group_on = group_open != 0; m_last_group_sel = group_sel;
    m_last_inl_on = inline_pick != 0; m_last_inl_sel = inline_sel; m_last_inl_top = inline_top;
    for (int i = 0; i < 16; i++) { item *c = i < group_count() ? group_child(i) : 0; m_last_group_vals[i] = (c && c->val) ? *c->val : -1; }
    { int y0, y1;
      if (g_rows(&y0, &y1)) {
          if (y0 == 0) {
              ui_hits_begin(1);
              peek_cleared = (g_open && compact && !picker && !confirm && !adj && !ui_toast_active(now)) ? 1 : 0;
              m_dirty_top = 0;
          } else if (m_dirty_top > 0 && y0 <= m_dirty_top && m_dirty_top < y1) {
              if (compact && !picker && !confirm && !adj) ui_hits_begin(1);
              else ui_hits_relist();
          } else {
              ui_hits_begin(0);
          }
      } }
    if (!g_open && s9_is_open()) { s9_draw(); return; }                       /* S9: */
    if (!g_open) { g_clear(0); return; }
    if (compact && !picker && !confirm && !adj) { g_clear(0); draw_peek(); ui_toast_draw(now); return; }
    if (sheet_covers_band()) g_clear(ui_gray(4));   /* b87: nothing of the page shows here, stop composing it */
    else switch (stk[sp].scr) {
    case SC_HOME: draw_home(); break;
    case SC_PAGE: draw_page(); break;
    case SC_LUT: draw_lut(); break;
    case SC_SHELF: draw_shelf(); break;
    case SC_APP: draw_app(); break;
    }
    g_noclip();
    draw_sheets();
    ui_toast_draw(now);
    /* b72: no dim wipe on a page change, no iris wipe when the menu opens -- both were pure decoration */
}
/* v4.19: cursor-move band cap.  On a text preview card only the top of the card (icon/value/help) is dynamic;
 * the remainder is the same panel every frame, and the key-hint band only needs repainting if the selected row's
 * hint set changes.  Keeping the old full-height dirty range made every cursor step recompose nine of ten bands.
 * These helpers let the dirty range stop at 384 (short help) or 432 (medium help) when it is safe; long/paged help,
 * a different hint set, a graph preview or touch mode keep the old full range. */
static int dirty_hint_same(const item *a, const item *b)
{
    if (!a || !b) return 0;
    int ca = a->type == IT_TOGGLE || a->type == IT_CHOICE || a->type == IT_INT || a->type == IT_FOLD || a->type == IT_SUB;
    int cb = b->type == IT_TOGGLE || b->type == IT_CHOICE || b->type == IT_INT || b->type == IT_FOLD || b->type == IT_SUB;
    if (ca != cb) return 0;
    return s_eq(set_label(a), set_label(b));
}
static int dirty_help_lines(const item *it)
{
    if (!it || !it->help || !it->help[0]) return 0;
    int hy = PV_Y + 130; const char *why = 0; int dis = item_blocked(it, &why);
    if (dis && why && !(it->flags & FL_RESEARCH)) hy += 24;
    int ml = (PV_Y + PV_H - 24 - hy) / 20; if (ml > 7) ml = 7;
    int n = ui_help_lines(&F_SM, it->help, PV_W - 20);
    return (ml > 0 && n <= ml) ? n : 100;          /* paged help: return a sentinel that keeps the full range */
}
/* b31: while the list is gliding, the bands above it still hold the previous frame's pixels. Drawing them again is
 * pure work -- and every glyph they contain is looked up in the Chinese cache once more, which on a C4 card is what
 * actually stalls the frame. Returns the first row that may have changed (0 = the whole screen). Deliberately
 * conservative: anything that is not a bare list glide returns 0. */
int menu_dirty_top(void)
{
    int scr;
    m_dirty_bot = SCR_H;
    if (!g_open || picker || confirm || adj || s9_is_open()) { peek_cleared = 0; return (m_dirty_top = 0); }
    if (compact) {                                                /* b490: the left panel starts at PK_Y, not the old bottom strip */
        int ton = ui_toast_active(now);
        m_dirty_top = peek_cleared ? PK_Y : 0;
        /* v4.72: after the first (full clear) frame only the panel itself changes: do not compose/hash the three bands
         * below it (336..480) on every key step.  A toast (rare in preview) still needs the whole lower range, and the
         * first frame after it expires must also clear the toast bands once (pf_toast_on). */
        m_dirty_bot = (peek_cleared && !ton && !pf_toast_on) ? PK_Y + PK_H : SCR_H;
        pf_toast_on = ton;
        return m_dirty_top;
    }
    peek_cleared = 0; pf_toast_on = 0;
    scr = stk[sp].scr;
    if (sp != m_last_sp) return (m_dirty_top = 0);
    int toast_on = ui_toast_active(now);
    /* v4.29: the right-card group submenu / inline options change without moving vr[L.sel]; redraw just the right
     * panel and the fold row (whose summary follows the group values) instead of the whole screen. */
    if (scr == SC_PAGE && (group_open || inline_pick || m_last_group_on || m_last_inl_on)) {
        /* Opening/closing a submenu or inline picker changes the hint bar too (and the full top/help layout), so
         * those transitions stay full-screen.  Only in-place moves/value changes inside the already-open panel are
         * limited to the right panel + fold row. */
        if (((group_open != 0) != m_last_group_on) || ((inline_pick != 0) != m_last_inl_on)) return (m_dirty_top = 0);
        int ch = group_sel != m_last_group_sel || inline_sel != m_last_inl_sel || inline_top != m_last_inl_top;
        for (int i = 0; i < 16 && !ch; i++) { item *c = i < group_count() ? group_child(i) : 0; int v = (c && c->val) ? *c->val : -1; if (v != m_last_group_vals[i]) ch = 1; }
        if (ch) {
            int top = PV_Y - 4, bot = PV_Y + PV_H + 4;
            if (L.sel >= 0 && L.sel < L.n) { int fy = row_y(L.sel), fb = fy + L.h[L.sel]; if (fy < top) top = fy; if (fb > bot) bot = fb; }
            if (toast_on) { if (top > HINTS_Y - 60) top = HINTS_Y - 60; if (bot < HINTS_Y + 4) bot = HINTS_Y + 4; }
            if (top < 0) top = 0; if (bot > SCR_H) bot = SCR_H;
            if (top < bot) { m_dirty_top = top; m_dirty_bot = bot; return top; }
        }
    }
    if (toast_on) {
        /* Toast-only frame: if nothing behind it changed, repaint only its 3 bands.  v4.47: the same rule now applies
         * on every screen (a 1.2 s LUT toast used to force ten full bands per frame on SC_LUT).  A changed FL_LOCAL
         * value keeps its small row+preview range below (with the toast bands unioned); anything else is full. */
        int settled = L.sel == m_last_sel && (L.scroll.x >> 16) == m_last_scroll
                      && !L.fling && !L.scroll.v && L.scroll.x == (L.scroll_to << 16) && !knob[L.sel].v;
        if (scr == SC_PAGE && L.n && settled) {
            const item *cur = vr[L.sel].it;
            if (cur == m_last_item && !(cur->val && *cur->val != m_last_val)) {
                m_dirty_top = HINTS_Y - 60; m_dirty_bot = HINTS_Y + 4;
                return m_dirty_top;
            }
            if (cur == m_last_item && (cur->flags & FL_LOCAL) && cur->val && *cur->val != m_last_val) { /* fall through to the small range */ }
            else { peek_cleared = 0; return (m_dirty_top = 0); }
        } else if (scr == SC_LUT && settled && lut_col == m_last_lut_col && lut_pane == m_last_lut_pane
                   && lut_vsel == m_last_lut_vsel && lut_msel == m_last_lut_msel && lut_shown == m_last_lut_shown) {
            m_dirty_top = HINTS_Y - 60; m_dirty_bot = HINTS_Y + 4;
            return m_dirty_top;
        } else if (scr == SC_HOME && L.sel == m_last_sel && home_ft == m_last_home_ft) {
            m_dirty_top = HINTS_Y - 60; m_dirty_bot = HINTS_Y + 4;
            return m_dirty_top;
        } else if (scr == SC_SHELF && sh_target == m_last_sh_target && sh_pos.x == (sh_target << 16) && !sh_pos.v) {
            m_dirty_top = HINTS_Y - 60; m_dirty_bot = HINTS_Y + 4;
            return m_dirty_top;
        }
        peek_cleared = 0;
        return (m_dirty_top = 0);
    }
    if (scr == SC_HOME) {
        if (home_ft != m_last_home_ft || home_ft || L.sel == m_last_sel) return (m_dirty_top = 0);
        int top = SCR_H, bot = 0, ids[2] = { m_last_sel, L.sel };
        for (int k = 0; k < 2; k++) {
            int i = ids[k], x, y, w, h;
            if (i == 0) { x = HC_X; y = HC_Y; w = HC_W; h = HC_H; }
            else tile_rect(i, &x, &y, &w, &h);
            y -= 4; h += 8;
            if (y < 0) { h += y; y = 0; } if (y + h > SCR_H) h = SCR_H - y;
            if (y < top) top = y; if (y + h > bot) bot = y + h;
        }
        if (top < bot && top > 0) { m_dirty_top = top; m_dirty_bot = bot; return top; }
        return (m_dirty_top = 0);
    }
    if (scr != SC_PAGE && scr != SC_LUT) return (m_dirty_top = 0);
    if ((scr == SC_LUT ? nlr : nvr) != m_last_n) return (m_dirty_top = 0);
    if (scr == SC_LUT && (lut_pane != m_last_lut_pane || lut_vsel != m_last_lut_vsel || lut_msel != m_last_lut_msel || lut_shown != m_last_lut_shown))
        return (m_dirty_top = 0);                    /* right-pane V-Log / management focus or applied LUT changed */
    { int lut_col_changed = (scr == SC_LUT && lut_col != m_last_lut_col);
      if (L.sel != m_last_sel || lut_col_changed) {
        if (menu_animating() || (L.scroll.x >> 16) != m_last_scroll) return (m_dirty_top = 0);
        int oy = row_y(m_last_sel), ny = row_y(L.sel);
        int top = oy < ny ? oy : ny, bot = oy > ny ? oy + L.h[m_last_sel] : ny + L.h[L.sel];
        if (top < L.top) top = L.top; if (bot > L.top + L.vis) bot = L.top + L.vis;
        if (scr == SC_PAGE) {                                                    /* the right preview card follows the selection */
            int pb = PV_Y + PV_H;
            if (!touch_mode && L.sel < nvr && m_last_sel < nvr) {
                const vrow *ov = &vr[m_last_sel], *nv = &vr[L.sel];
                int textcard = (stk[sp].sect == SECT_FINETUNE)
                            || !((ov->pg && ov->pg->side) || (nv->pg && nv->pg->side));
                if (textcard && dirty_hint_same(ov->it, nv->it)) {
                    int la = dirty_help_lines(ov->it), lb = dirty_help_lines(nv->it);
                    if (la <= 100 && lb <= 100) {
                        pb = 432;                                /* hint band 432..480 can stay: hints unchanged */
                        if (la <= 4 && lb <= 4) pb = 384;         /* short help: the lower 2 bands are static */
                    }
                }
            }
            if (pb > bot) bot = pb;
        }
        else {
            /* v4.47: LUT cursor moves repaint the rows + top marks only; the hint band follows just when the row kind
             * (Off / Opacity / LUT) changed.  A column hop inside a two-cell row repaints that row + the x/n counter. */
            int hints_changed = lr_kind[L.sel] != lr_kind[m_last_sel];
            if (hints_changed) bot = SCR_H;
        }
        top = TOP_H;                                      /* x / n and the rest of the top marks */
        if (bot < TOP_H + 48) bot = TOP_H + 48;
        bot += 4; if (bot > SCR_H) bot = SCR_H;
        if (bot > top) { m_dirty_top = top; m_dirty_bot = bot; return top; }
        return (m_dirty_top = 0);
      } }
    if (scr == SC_PAGE && L.n) {
        const item *cur = vr[L.sel].it;
        if ((cur->flags & FL_LOCAL) && cur->val && cur == m_last_item
            && (!L.fling && !L.scroll.v && L.scroll.x == (L.scroll_to << 16))
            && (*cur->val != m_last_val || knob[L.sel].v)) {
            /* Same-row value change (or its short knob settle): redraw only this row and the preview's big value.
             * Theme/colour/global callbacks do not carry FL_LOCAL and still take the full-screen path. */
            int ry = row_y(L.sel); if (ry < L.top) ry = L.top;
            int rb = ry + L.h[L.sel]; if (rb > L.top + L.vis) rb = L.top + L.vis;
            int vt = PV_Y + 76, vb = PV_Y + 124;
            /* pages whose preview card is a live curve/mixer panel: the whole card tracks the value */
            if (stk[sp].sect != SECT_FINETUNE && vr[L.sel].pg && vr[L.sel].pg->side && vr[L.sel].idx >= 0) vb = PV_Y + PV_H;
            int top = ry < vt ? ry : vt, bot = rb > vb ? rb : vb;
            if (toast_on) { if (top > HINTS_Y - 60) top = HINTS_Y - 60; if (bot < HINTS_Y + 4) bot = HINTS_Y + 4; }
            top -= 4; bot += 4; if (top < 0) top = 0; if (bot > SCR_H) bot = SCR_H;
            if (top < bot) { m_dirty_top = top; m_dirty_bot = bot; return top; }
        }
    }
    if (!menu_animating()) return (m_dirty_top = 0);
    { int pos = L.scroll.x >> 16;
      if (mr_pos < -1) { mr_pos = pos; return (m_dirty_top = 0); }
      if (pos != mr_pos) {
          mr_pos = pos;
          /* While only the list glides, the preview and footer keep their previous pixels. Stop at the
           * list bottom (settings pages are 336 px high, so this drops the otherwise-redrawn last band). */
          int bot = L.top + L.vis + 4; if (bot > SCR_H) bot = SCR_H;
          m_dirty_bot = bot;
          return (m_dirty_top = L.top);
      } }
    return (m_dirty_top = 0);
}
int menu_dirty_bottom(void) { return m_dirty_bot; }
