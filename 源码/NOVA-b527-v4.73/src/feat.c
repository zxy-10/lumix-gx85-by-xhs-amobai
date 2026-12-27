/* NOVA features. Everything here changes RAM only (firmware image in RAM, never flash or EEPROM) and can be undone. */
#include "s9menu.h"                                 /* S9: */
#include "feat.h"
#include "hud.h"                                   /* b19: start-up chip only while the HUD composes */
#include "lcdcal.h"
#include "gfx.h"
#include "menu.h"
#include "lut3d.h"
#include "lutc.h"
#include "grain.h"
#include "monograin.h"
#include "g9grain.h"                                                  /* G9G */
#include "lutgroups.h"
#include "g9menu.h"   /* G9P */
#include "boot.h"
#include "i18n.h"
#include "shutsnd.h"
#include "peaking.h"
#include "level.h"
#include "preset_cfg.h"                                                   /* b218: the configuration that ships with
                                                                         * the firmware, used when the card has none */
#include "preset_lut.h"                                                   /* b218: the six card LUT tables, seeded on the
                                                                         * first start of a body that has never seen them */
#ifdef CUBE_HOST
#define NOVA_DMB() ((void)0)
#else
#define NOVA_DMB() __asm volatile("dmb ish" ::: "memory")
#endif
config cfg;
const int nova_look_size = sizeof(look);       /* for the PC tools / emu.py */
static char status[80], status_short[22];
const char *feat_status(void) { return status; }
static void set_status(const char *s) { int i = 0; while (s[i] && i < 78) { status[i] = s[i]; i++; } status[i] = 0; status_short[0] = 0; }
/* b125: the HUD chip is 176 px wide (F_SMALL, about 16 characters) while the menu toast has the whole screen width.
 * A status message therefore has two forms: the full sentence for the toast, and a short one for the chip. Without it the
 * chip ended every longer message in an ellipsis and the useful part was the part that got cut. */
static void set_status2(const char *full, const char *shortv)
{ set_status(full); int i = 0; while (shortv[i] && i < 19) { status_short[i] = shortv[i]; i++; } status_short[i] = 0; }
static char *st_num(char *d, int v) { char t[12]; int n = 0; if (v < 0) { *d++ = '-'; v = -v; } do { t[n++] = (char)('0' + v % 10); v /= 10; } while (v); while (n) *d++ = t[--n]; *d = 0; return d; }
static char *st_txt(char *d, const char *s) { while (*s) *d++ = *s++; *d = 0; return d; }

/* ---------- tone curves ---------- */
static const u8 LAYOUT[28] = {6,6,7,7,7,7,7,7,7,7,7,7,7,7,8,8,8,8,8,8,9,9,9,9,10,11,12,12};
typedef struct { int x[29], y[29]; } knots;
static void rec_decode(const u8 *r, knots *k)
{
    k->x[0] = 0; k->y[0] = 0;
    for (int i = 0; i < 28; i++) { int n = (r[i / 2] >> (4 * (i & 1))) & 15; k->x[i + 1] = k->x[i] + (1 << n); k->y[i + 1] = k->y[i] + 32 * r[14 + i]; }
}
static int knots_at(const knots *k, int x)
{
    if (x <= 0) return 0;
    for (int i = 0; i < 28; i++) if (x <= k->x[i + 1]) return k->y[i] + (k->y[i + 1] - k->y[i]) * (x - k->x[i]) / (k->x[i + 1] - k->x[i]);
    return k->y[28];
}
static int g_tune; static int tune(int y);
static void rec_blend(const u8 *a, const u8 *b, int pct, u8 *out)      /* out = a*(100-pct) + b*pct, in the standard layout */
{
    if (!g_tune && (pct >= 100 || pct <= 0)) { const u8 *src = pct >= 100 ? b : a; for (int i = 0; i < 42; i++) out[i] = src[i]; return; }   /* pass the record through byte-exact:
                                                     re-encoding evaluated the last segment at x = 16384 although the layout ends at 16512 (one step lost at white) */
    knots ka, kb; rec_decode(a, &ka); rec_decode(b, &kb);
    for (int i = 0; i < 14; i++) out[i] = (u8)(LAYOUT[2 * i] | (LAYOUT[2 * i + 1] << 4));
    int x = 0, acc = 0;
    for (int i = 0; i < 28; i++) {
        x += 1 << LAYOUT[i]; int xe = x > 16384 ? 16384 : x;
        int y = (knots_at(&ka, xe) * (100 - pct) + knots_at(&kb, xe) * pct) / 100;
        if (g_tune) y = tune(y);
        int t = (y + 16) / 32, d = t - acc; if (d < 0) d = 0; if (d > 255) d = 255;
        out[14 + i] = (u8)d; acc += d;
    }
}
/* looks from the card: a:\LOOK01.GXL .. LOOK12.GXL made with tools/mklook.py ('GXL1', name[16], record[42], s16 saturation %) */
int n_user_looks; static look user_looks[MAX_USER_LOOKS]; static char user_names[MAX_USER_LOOKS][17]; static short user_sat[MAX_USER_LOOKS];
const look *look_get(int i) { return i <= n_looks ? &looks[i - 1] : &user_looks[i - 1 - n_looks]; }
int look_count(void) { return n_looks + n_user_looks; }
static int video_guard;                 /* b381: in the video position film/LUT stay, fine-tune is off */
/* No film and no Live LUT: every image-side fine-tune is treated as off. */
static int fine_active(void) { return !video_guard && ((cfg.look > 0 && cfg.look <= n_looks) || (cfg.lut > 0 && cfg.lut <= n_luts)); }
static void user_looks_scan(void)
{
    static char path[] = "a:\\LOOK00.GXL"; u8 b[64]; n_user_looks = 0;
    for (int i = 1; i <= MAX_USER_LOOKS; i++) {
        path[7] = (char)('0' + i / 10); path[8] = (char)('0' + i % 10);
        if (p_file_read(path, b, 64) != 64 || b[0] != 'G' || b[1] != 'X' || b[2] != 'L' || b[3] != '1') continue;
        look *L = &user_looks[n_user_looks]; char *nm = user_names[n_user_looks];
        for (int k = 0; k < 16; k++) nm[k] = (char)b[4 + k]; nm[16] = 0; if (!nm[0]) { nm[0] = 'L'; nm[1] = 'o'; nm[2] = 'o'; nm[3] = 'k'; nm[4] = 0; }
        L->name = nm; L->desc = "Look file from the card"; for (int k = 0; k < 42; k++) L->rec[k] = b[20 + k];
        L->has_fam = 0; L->family_src = -1; L->group = 255; L->mono = 0; user_sat[n_user_looks] = (short)(b[62] | b[63] << 8); n_user_looks++;
    }
}
int mixer_active(void) { const int *p = &cfg.cm_s0; for (int i = 0; i < 16; i++) if (p[i]) return 1; return 0; }
int tone_active(void) { return cfg.t_contrast || cfg.t_shadows || cfg.t_highlights || cfg.t_black || cfg.t_white || cfg.t_mid; }
/* output-referred grade in Q14 (16384 = white); every term keeps black and white anchored except the two level controls */
static int tune(int y)
{
    /* Q14 throughout; every product below stays inside 32 bits (no 64-bit division: there is no runtime library) */
    if (y < 0) y = 0; if (y > 16384) y = 16384;
    int n = 16384 - y;
    if (cfg.t_mid) y += ((y * n) >> 14) * cfg.t_mid * 6 / 250;                                   /* brightness: bends the middle */
    if (y < 0) y = 0; if (y > 16384) y = 16384; n = 16384 - y;
    if (cfg.t_contrast) { int s = ((((y - 7373) * y) >> 14) * n) >> 14; y += s * cfg.t_contrast * 2 / 50; }   /* pivot 0.45 */
    if (y < 0) y = 0; if (y > 16384) y = 16384; n = 16384 - y;
    if (cfg.t_shadows) { int s = ((((((y * n) >> 14) * n) >> 14) * n) >> 14); y += s * cfg.t_shadows * 3 / 50; }
    if (y < 0) y = 0; if (y > 16384) y = 16384; n = 16384 - y;
    if (cfg.t_highlights) { int s = ((((((y * y) >> 14) * y) >> 14) * n) >> 14); y += s * cfg.t_highlights * 3 / 50; }
    if (y < 0) y = 0; if (y > 16384) y = 16384;
    int lo = cfg.t_black * 164, hi = 16384 - cfg.t_white * 164;                                 /* each step = 1 % */
    return lo + (((hi - lo) * y) >> 14);
}
static int lutfilm_active(void); int feat_film_curve_y(const u8 *tab, int s, int x); static u8 film_tab[2187] FAR;
int look_curve_y(int look, int x)
{
    knots k; u8 tmp[42];
    if (look < 0) { rec_decode(rec_standard, &k); return knots_at(&k, x); }           /* -1: untouched camera curve */
    if (look > 0 && look == cfg.look && lutfilm_active()) return feat_film_curve_y(film_tab, cfg.look_strength, x);   /* LUT film: from its table */
    g_tune = tone_active();
    if (look == 0) rec_blend(rec_standard, rec_standard, 0, tmp); else rec_blend(rec_standard, look_get(look)->rec, cfg.look_strength, tmp);
    g_tune = 0; rec_decode(tmp, &k);
    return knots_at(&k, x);
}
/* Looks through pstyle.c (map/photo-style-apply.md): every tone row of every listed style gets the look (so the look
 * does not depend on the selected Photo Style), colour goes into every style's family record, the firmware is asked to
 * recompute at the next live frame, and switching off restores the factory tables compiled into pstyle.c. */
#include "pstyle.h"
static int look_on;
static int base_lutfilm;                    /* b191/b197: the installed base is a LUT film's base (feat_apply_look) */
static int pstyle_nova_dirty;               /* v4.42: NOVA has edited the camera's Photo Style rows/families this session;
                                             * leave the native rows alone at boot when no film/tone edit is wanted */
static int fams_owned;                      /* v4.47: the colour families currently hold fam_from_look's own bytes, so the
                                             * next Colour-ON film install can skip the 1431-read factory restore */
static int base_sig[24], base_sig_ok;       /* b197: the base-bending inputs at the last install: tone 6 + sat 1 +
                                             * mixer 16 + colour 1. A film->film switch changes none of them, so the base
                                             * can stay put even when it is bent -- b196 gave Gold 200 a default
                                             * tone+mixer, which made the old "base is neutral" test always false and
                                             * knocked out the b191 fast path. */
static void companion_lut(void);
#include "vlogluts.h"
static int lut_vbase(void);               /* 1 = the active Live LUT has the V-Log L base (Real Time LUT model) */
static int has_vlog(const char *t);       /* card LUT base hint, defined with the LUT model below */
static void base_store(const char *n, int v);
static void base_prune(void);             /* drop base records whose LUT is no longer on the card */
#define LOOK_STYLES 7                                    /* Standard .. Portrait (Custom resolves to one of them) */
static void family_edit_all(int nfam, void (*fn)(u32 base, void *ctx), void *ctx) { for (int f = 0; f < nfam; f++) fn(FW_FAMILY_TABLE + (u32)f * FW_FAMILY_SIZE, ctx); }
static void fam_from_look(u32 base, void *ctx)
{
    const look *L = (const look *)ctx; int idx = cfg.look;
    if (L->family_src >= 0 && L->family_src < PS_FAMILIES) { const u8 *src = pstyle_rom_family(L->family_src); for (int i = 0; i < FW_FAMILY_SIZE; i++) p_poke8(base + i, src[i]); }
    else if (idx > n_looks) { const u8 *src = pstyle_rom_family(0); int s = user_sat[idx - 1 - n_looks];
        for (int i = 0; i < FW_FAMILY_SIZE; i++) p_poke8(base + i, src[i]);
        for (int i = 0; i < 8; i++) { u32 a2 = base + 0x10 + 2 * i; int v = (src[0x10 + 2 * i] | src[0x11 + 2 * i] << 8) * s / 100; if (v > 255) v = 255; p_poke16(a2, (u16)v); } }
    else if (L->has_fam) { const u8 *src = pstyle_rom_family(0); for (int i = 0; i < FW_FAMILY_SIZE; i++) p_poke8(base + i, src[i]);
        for (int i = 0; i < 16; i++) p_poke8(base + 0x10 + i, L->fam[i]); for (int i = 0; i < 128; i++) p_poke8(base + 0x40 + i, L->fam[16 + i]); }
}
static void fam_sat(u32 base, void *ctx)
{
    (void)ctx; for (int i = 0; i < 8; i++) { u32 a2 = base + 0x10 + 2 * i; int v = p_peek16(a2) * (100 + cfg.look_sat) / 100; if (v > 255) v = 255; p_poke16(a2, (u16)v); }
}
static void fam_mixer(u32 base, void *ctx)
{
    static const signed char BAND[16] = {5, 6, 7, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 5};   /* sector -> band */
    const int *ms = &cfg.cm_s0, *mh = &cfg.cm_h0; (void)ctx;
    for (int i = 0; i < 16; i++) { int b = BAND[i];
        for (int k = 0; k < 2; k++) {
            for (int t = 0; t < 2; t++) { u32 a2 = base + (t ? 0x60 : 0x40) + 2 * i + k; int v = p_peek8(a2) * (100 + ms[b]) / 100; if (v > 255) v = 255; if (v < 0) v = 0; p_poke8(a2, (u8)v); }
            for (int t = 0; t < 2; t++) { u32 a2 = base + (t ? 0xa0 : 0x80) + 2 * i + k; int v = (signed char)p_peek8(a2) + mh[b]; if (v > 127) v = 127; if (v < -128) v = -128; p_poke8(a2, (u8)v); }
        } }
}
static void grain_apply(void); static int film_load(int lk, int var); static int grain_dirty;
static void feat_progress_reset(void);
static int lut_load_note;                 /* engine's "could not read LUT" status must survive feat_apply_look's look_status */
/* the HUD chip is 176 px wide (F_SMALL, about 16 characters) while the menu toast has the whole screen, so every
 * message has two forms: the full sentence for the toast, a short one for the chip. A film names itself in both. */
static void look_status(int film_missing, int lutfilm, const look *LK, int vb)
{
    char sb[80], *q = sb;
    const char *shortv;
    if (film_missing) { q = st_txt(q, "No film table: copy NOVALUTS.BIN to the card"); shortv = "no film table"; }
    else if (vb) { q = st_txt(q, "V-Log L base: the Live LUT is off for a film"); shortv = "vlog base"; }
    else if (lutfilm) {
        q = st_txt(q, LK->name); q = st_txt(q, " loaded");
        if (cfg.film_var > 0) { q = st_txt(q, " (variation "); q = st_num(q, cfg.film_var); q = st_txt(q, ")"); }
        shortv = LK->name;                                          /* set_status2 cuts it to the 19 the chip holds */
    }
    else { int tone_on = fine_active() && tone_active();
           q = st_txt(q, look_on ? "Film loaded" : (tone_on ? "Tone tuner applied" : "Camera style restored"));
           shortv = look_on ? "film loaded" : (tone_on ? "tone applied" : "style restored"); }
    set_status2(sb, shortv);
}
/* b197: the inputs that bend the base (Photo Style rows + families). Rebuilding the base is only needed when one of
 * them changes; a film->film switch changes none (tone / saturation / mixer / colour are the current film's working
 * copy, constant across the switch), so the base stays put even when it is not neutral. */
static void base_sig_fill(int *s)
{
    s[0] = cfg.t_contrast; s[1] = cfg.t_shadows; s[2] = cfg.t_highlights;
    s[3] = cfg.t_mid; s[4] = cfg.t_black; s[5] = cfg.t_white;
    s[6] = (cfg.look_sat && !cfg.live) ? cfg.look_sat : 0;
    const int *m = &cfg.cm_s0;
    for (int i = 0; i < 16; i++) s[7 + i] = m[i];
    s[23] = cfg.look_colour;
}
static int base_sig_same(void)
{
    if (!base_sig_ok) return 0;
    int s[24]; base_sig_fill(s);
    for (int i = 0; i < 24; i++) if (s[i] != base_sig[i]) return 0;
    return 1;
}
void feat_apply_look(void)
{
    int have_look = cfg.look > 0 && cfg.look <= look_count();
    int vb = lut_vbase();
    if (vb) have_look = 0;
    const look *LK = have_look ? look_get(cfg.look) : 0;
    int lutfilm = LK && cfg.look <= n_looks && LK->lut >= 0;               /* build 2: base + LUT film */
    /* b191/b197: film -> film with the base already in place. The only things a LUT-film switch actually changes are
     * the 9x9x9 table and the stock grain; every Photo Style row, colour family and curve comes out byte-identical
     * (rec_standard + the Standard family) for every LUT film. b110 gave the Live LUT list this same shortcut and it
     * removed the flick-stutter there, but the shelf still paid the whole base install on every step -- 45 rows restored
     * and then re-written, 1400+ family reads, the curve and the family re-edited. b191 only took the shortcut when the
     * base was neutral; b196 gave Gold 200 a default tone+mixer, so that test was always false and the shelf stalled
     * again. The base also stays byte-identical when the tone tuner / saturation / colour mixer are merely *unchanged*
     * across the switch (they belong to the working copy, not to a film), so b197 compares their signature instead of
     * demanding neutrality. */
    if (lutfilm && !vb && base_lutfilm && base_sig_same()) {
        look_on = 1;
        if (cfg.film_var < 0 || cfg.film_var > LK->nvar) cfg.film_var = 0;
        int film_missing = !film_load(cfg.look, cfg.film_var);
        companion_lut();
        feat_apply_engine();
        if (menu_compact()) grain_dirty = 1;
        else { grain_dirty = 0; grain_apply(); }
        /* v4.47: no pstyle_refresh() here -- the b191 premise is byte-identical rows/families, so the firmware rebuild
         * would recompute the same output the engine just re-published */
        if (!lut_load_note) look_status(film_missing, lutfilm, LK, vb);
        return;
    }
    base_lutfilm = lutfilm && !vb;
    base_sig_fill(base_sig); base_sig_ok = 1;
    const u8 *lrec = vb ? vlog_rec : have_look ? LK->rec : 0;
    /* v4.42: only reset/edit the camera's Photo Style rows and colour families when this apply really needs them,
     * or when NOVA edited them earlier in this session.  With a Live LUT and no film/tone/mixer the boot path used to
     * restore all rows/families to factory on every start -- wiping the owner's native Photo Style adjustments.
     * Now those native rows/families are left untouched. */
    int want_rows = lrec || (fine_active() && tone_active()) || (fine_active() && cfg.lmonod);
    int want_fams = (have_look && cfg.look_colour) || (fine_active() && cfg.look_sat && !cfg.live)
                    || (fine_active() && mixer_active());
    int fam_cover = have_look && cfg.look_colour;                        /* fam_from_look rewrites every family byte */
    if (pstyle_nova_dirty || want_rows || want_fams) {
        pstyle_restore_all_rows();
        if (!fams_owned || !(want_fams && fam_cover)) pstyle_restore_all_families();   /* v4.47: skip the 1431 family reads when the next install overwrites them anyway */
        pstyle_nova_dirty = 0;
    }
    fams_owned = want_fams && fam_cover;
    if (want_rows || want_fams) pstyle_nova_dirty = 1;
    look_on = 0;
    int lstr = vb || lutfilm ? 100 : cfg.look_strength;                     /* a V-Log-base LUT brings its own curve; a LUT film's base is exact, Strength goes to its LUT */
    if (lrec || (fine_active() && tone_active())) {                 /* tone: look blended over each row's own curve, then the tuner */
        g_tune = fine_active() && tone_active();
        for (int s = 0; s < LOOK_STYLES; s++) {
            int rows[8], n = pstyle_rows_of_style(s, rows, 8);
            for (int i = 0; i < n; i++) {
                u32 ptr[4]; u8 orig[42], out[42]; pstyle_row_ptrs(rows[i], ptr);
                if (!pstyle_row_is_rom(rows[i])) continue;               /* shared row already done for another style */
                for (int j = 0; j < 42; j++) orig[j] = p_peek8(ptr[0] + j);
                rec_blend(orig, lrec ? lrec : orig, lrec ? lstr : 0, out);
                /* b136: PS_A only. A is the slot the live view / movie builder reads (monograin.c has always done it
                 * this way, and says so). Every ROM row except the ISO variants has B/C/D = 0 -- they are variant
                 * slots, not spare copies. Writing all four put our 42-byte buffer address into three slots that the
                 * factory leaves empty, so every builder that probes those slots saw a "custom variant" that was not
                 * one. That is the one place this path disagreed with the known-good L.Monochrome D code. */
                pstyle_install_curve(rows[i], out, PS_A);
            }
        }
        g_tune = 0;
    }
    if (!lrec && fine_active() && cfg.lmonod) mg_lmonod_install();       /* camera's L.Monochrome rows -> Panasonic L.Monochrome D (G9 record) */
    /* b135: `Colour` on the film page now also gates the colour-family write for LUT films (it used to write the
     * families unconditionally for them). Turning it OFF therefore leaves the camera's own families untouched and the
     * film reaches the picture through the 3D table alone -- which is exactly what a Live LUT does, and a Live LUT has
     * never come out grey. That makes it a one-key A/B on the camera: if the picture turns coloured with Colour OFF,
     * the family write is what kills the colour. */
    if (have_look) { if (cfg.look_colour) family_edit_all(5, fam_from_look, (void *)LK); look_on = 1; }
    if (fine_active() && cfg.look_sat && !cfg.live) family_edit_all(5, fam_sat, 0);
    if (fine_active() && mixer_active()) family_edit_all(5, fam_mixer, 0);
    int film_missing = 0;
    if (lutfilm) { if (cfg.film_var < 0 || cfg.film_var > LK->nvar) cfg.film_var = 0; film_missing = !film_load(cfg.look, cfg.film_var); }
    companion_lut();
    feat_apply_engine();
    if (menu_compact()) grain_dirty = 1;
    else { grain_dirty = 0; grain_apply(); }
    pstyle_refresh();                                                    /* the firmware recomputes the style at the next live frame */
    if (!lut_load_note) look_status(film_missing, lutfilm, LK, vb);
}
/* ---------- stills grain (firmware's Rough-Monochrome grain stage, grain.c / map/grain-stage.md) ----------
 * Effective level: the explicit Grain setting only (Off / Low / Standard / High); there is no film-default choice.
 * Code patches in the still path: installed only after the user loaded a
 * film or touched Grain in this session (never at start-up from NOVA.CFG), removed when the level becomes Off. */
static int grain_session;
static int look_pending, boot_look;                                 /* b28, b159: film restored from NOVA.CFG at start-up */
static int boot_stale_rows;                                         /* v4.48d: warm restart left NOVA row pointers in the camera table:
                                                                     * restore them on the first feat_tick (same safe timing as a film),
                                                                     * NOT inside feat_boot_apply (doing it there reset the camera) */
/* b182: peek_film_step() calls load_film() on every arrow / dial step, so a flick of the dial ran a whole
 * feat_apply_look() -- film table from the card, engine install, pstyle_refresh -- once per frame, and every one of
 * them re-armed the 4.5 s toast. ui_toast_active() feeds menu_animating() (bit 0x1000), so the toast also forced a
 * ten-band repaint for as long as the user kept scrolling. That pair is the stutter.
 * The fix keeps the first step instant (leading edge: one apply when the burst starts) and then holds the picture
 * still until the selection has been quiet for LOOK_SETTLE_MS, which collapses a fast scroll into two applies. */
#define LOOK_SETTLE_MS 60                                              /* b188: was 350. That window was wider than the gap
                                                                        * between two repeats of a held key (the camera repeats
                                                                        * every ~90 ms), and every step refreshed look_t0, so
                                                                        * the window never expired while the hand was down: the
                                                                        * whole scroll applied once, at the very end. 60 ms is
                                                                        * just long enough that one repeat cannot cut an apply
                                                                        * in half, and short enough that the picture follows
                                                                        * every step -- the Live LUT page's behaviour. */
#define LOOK_SETTLE_MAX 350                                            /* b188: the window opens up to this when an apply
                                                                        * turns out to be expensive: see look_window() */
#define LOOK_BURST_MS 220                                              /* isolated step vs rapid click/dial burst threshold */
#define LOOK_BURST_GAP_MIN 100                                         /* b512: during a fast run refresh the picture periodically instead of waiting for the hand to stop; v4.47: above the ~90 ms key repeat so a held arrow applies every other step, not every step */
#define LOOK_BURST_GAP_MAX 180
static u32 look_t0, look_last_flush;                        /* timestamps for leading/trailing debounce */
static u32 look_settle;                                                /* dynamic settle window from last apply cost */
static u32 look_cost;                                                  /* ms the last apply took (measured in feat_tick) */
static int look_burst;                                                 /* 1 when the latest step arrived inside LOOK_BURST_MS */
static u32 look_window(void)
{
    u32 c = look_cost;
    return c < 40u ? LOOK_SETTLE_MS : c < 100u ? 180u : LOOK_SETTLE_MAX;
}
static int lut_want, lut_kind;                                         /* the pending action is a Live LUT flip and which LUT */
static int last_flush_look = -1, last_flush_var = -1, last_flush_sig;  /* v4.47: skip re-applying the film state that is already installed */
static void look_arm(int kind, int want)
{
    u32 t = p_ticks();
    look_burst = (look_t0 != 0u && (u32)(t - look_t0) < LOOK_BURST_MS);
    look_t0 = t ? t : 1u;
    look_settle = look_window();
    lut_kind = kind;
    if (kind) lut_want = want;
    look_pending = 1;
}
void feat_look_defer(void) { look_arm(0, 0); }
void feat_look_toggle(void) { look_arm(0, 0); }
void feat_lut_toggle(int lut1) { look_arm(1, lut1); }
/* run whatever the pending flag stands for, then clear it. Kept apart from the decision below so the three cases
 * (menu closed, leading edge, trailing edge) cannot drift apart. */
static void look_flush(int peek)
{
    look_pending = 0;
    if (lut_kind) {
        int l = lut_want; lut_kind = 0;
        if (l == cfg.lut) return;      /* b512: rapid ON->OFF->ON (or A->B->A) ended where it started: skip the redundant rebuild */
        feat_lut_select(l); return;
    }
    if (cfg.look == last_flush_look && cfg.film_var == last_flush_var && base_sig_ok && last_flush_sig) return;   /* v4.47: same film state is already on screen */
    last_flush_look = cfg.look; last_flush_var = cfg.film_var; last_flush_sig = base_sig_ok;
    feat_apply_look();
    if (!peek) menu_toast(feat_status(), 4500);
}
int feat_look_defer_pending(void) { return look_pending; }
void feat_look_flush_now(void) { if (look_pending) look_flush(0); }
int feat_grain_level(void)
{
    if (video_guard) return 0;
    /* b193: grain is *film* grain -- it rides on a loaded film. The Grain dial (Low/Std/High) only picks the strength,
     * it must not create grain on its own: with no film loaded (cfg.look is 0, or a Lumix style beyond n_looks, or the
     * Live LUT which zeroes cfg.look) the level is 0 and the stills path gets no grain.
     * b227: except under a Live LUT. There too the explicit Low/Standard/High applies to the LUT picture. */
    if (cfg.look <= 0 || cfg.look > n_looks) {
        if (cfg.lut > 0 && cfg.lut <= n_luts) return cfg.grain;
        return 0;
    }
    return cfg.grain;
}
static int grain_inst_lv = -1;                /* b195: the grain state last installed; -1 = nothing yet.
                                                                      * grain_set() and g9g_hook_set() both verify the firmware
                                                                      * bytes and re-write the patch every call, and feat_apply_look()
                                                                      * calls grain_apply() on every film step -- so a fast flick
                                                                      * paid the whole grain re-install once per film even when the
                                                                      * level and the type had not changed. Remember what is already
                                                                      * in place and skip the re-install when it is unchanged: the
                                                                      * bytes written are identical, so the picture is too. */
/* v4.65: while the full NOVA menu (not the compact peek) is open and grain is active, pause the grain stubs
 * (grain_cfg = 0 -> pass-through) and hold every grain_apply.  The patches stay installed, so closing the menu or
 * entering peek only restores grain_cfg; a re-install happens only if a grain setting really changed in the menu.
 * This removes the per-frame grain work from the camera's live pipeline behind the menu and the 800 ms re-install
 * during menu navigation. */
static int grain_menu_susp, grain_menu_full;
static void grain_menu_suspend(void)
{
    if (grain_menu_susp) return;
    grain_menu_susp = 1;
    grain_pause();
    grain_dirty = 0;
}
static void grain_menu_resume(void)
{
    if (!grain_menu_susp) return;
    grain_menu_susp = 0;
    u32 prev = grain_resume();
    if (feat_grain_level() > 0 && !(prev & 0x80000000u)) grain_inst_lv = -1;   /* cfg was lost while paused: reinstall */
    grain_apply();
}
static void grain_menu_tick(int open)
{
    grain_menu_full = open && !menu_compact();
    if (grain_menu_full) { if (!grain_menu_susp && feat_grain_level() > 0) grain_menu_suspend(); }
    else if (grain_menu_susp) grain_menu_resume();
}
static void grain_apply(void)
{
    g9g_cfg_bw_hint = (cfg.lmonod || !cfg.look_colour) ? 1 : 0;
    int lv = feat_grain_level();
    if (grain_menu_susp) return;                                      /* v4.65: menu open -> deferred until close/peek */
    if (grain_menu_full && lv > 0) { grain_menu_suspend(); return; }  /* v4.65: covers a grain_apply before the next tick */
    /* v4.9: luma grain is the original GitHub G9 3x3 pass for Low/Standard/High; there is no
     * user size/clump selection any more (g9g_cfg_size only feeds the unused legacy path and
     * the colour-dye table key). Colour dye clouds remain optional via grain_chroma. */
    g9g_cfg_size = 0;
    int fine = fine_active();
    /* b457: halation and HDF are JPEG-still effects, usable in camera style
     * (no film / Live LUT required), and off in video.  Date stamp keeps its old
     * film/LUT gate. */
    int sp = fine ? g9g_cfg_stamp : 0;
    int hl = video_guard ? 0 : g9g_cfg_hal;
    int hdf = video_guard ? 0 : g9g_cfg_hdf;
    if (!grain_session && (lv || sp || hl || hdf)) return;
    if (lv <= 0 && sp <= 0 && hl <= 0 && hdf <= 0) { g9g_hook_off(); if (grain_state() & 0x100) grain_off(); grain_inst_lv = -1; return; }
    int key = lv | (sp << 4) | (hl << 6) | (hdf << 8) | (g9g_cfg_size << 10) | (g9g_cfg_chroma << 12)
            | (g9g_cfg_amp_neg << 14);
    if (grain_inst_lv == key) return;
    int old = grain_inst_lv;
    int old_lv = old & 0xf, old_sp = (old >> 4) & 3, old_hl = (old >> 6) & 3;
    /* v4.21: changing only colour grain / grain tone / HDF changes runtime config fields in g9g_cfg_* --
     * no code hook has to be re-installed.  Changing only the luma strength re-uses the same G9 hook. */
    int need_grain = old < 0 || old_lv != lv;
    int need_hook = need_grain || old_sp != sp || old_hl != hl;
    int sz = GRAIN_SIZE_NATIVE;
    int host_lv = lv > 0 ? lv : 1;
    if (need_grain && grain_set(host_lv, sz) < 0) { cfg.grain = 0; g9g_cfg_stamp = 0; g9g_cfg_hal = 0; g9g_cfg_hdf = 0; g9g_hook_off(); grain_off(); grain_inst_lv = -1; set_status("Grain: firmware bytes differ, left off"); return; }
    if (need_hook && g9g_hook_set3(lv, sp, hl) < 0 && lv > 0) set_status("Lumix grain: firmware bytes differ, Rough grain used");
    grain_inst_lv = key;
}
void feat_grain_changed(void) { grain_dirty = 0; grain_session = 1; feat_progress_reset(); grain_apply(); }
/* ---------- video ---------- */
/* 29:59: the predicate 0xbe23e is `push {r4,lr}; bl 0xbe22e; ...`. The patch replaces the bl at 0xbe240 with
 * `movs r0,#0; pop {r4,pc}` — four bytes inside one cache line (0xbe23e itself straddles two lines, so the function
 * start is not touched). */
static const u8 LIMIT_ORIG[4] = {0xff, 0xf7, 0xf5, 0xff}, LIMIT_OFF[4] = {0x00, 0x20, 0x10, 0xbd};
void feat_apply_rec_limit(void)
{
    u32 cur = p_peek32(0xbe240);
    if (cfg.rec_limit_off) { if (cur == 0xfff5f7ffu && p_peek16(0xbe23e) == 0xb510) p_code_patch(0xbe240, LIMIT_OFF, 4); else if (cur != 0xbd102000u) { cfg.rec_limit_off = 0; set_status("Limit check not as expected: left alone"); return; } }
    else if (cur == 0xbd102000u) p_code_patch(0xbe240, LIMIT_ORIG, 4);
    /* b181: deliberately silent -- no confirmation line here. The switch is a visible toggle in the menu, and
     * this function also runs on every boot, so the line was on screen far more often than the user wanted.
     * The mismatch case above still speaks: that one is a failure, not a confirmation. */
}
/* The limit for MP4 below 50 Mbps is a separate check in the recording engine (postboot2 0xd32988) — only its RAM caps are touched here. */
/* video quality override: the UI's quality id for MP4 lives in the settings mirror; ids outside the menu select encoder
 * entries the firmware carries but does not list. The original id is put back when the override is switched off. */
#define S_BASE 0x01f600c8u
static const u8 VQ_ID[] = { 0, 0x2a, 0x2d, 0x34, 0x2b, 0x2e, 0x35, 0x2c, 0x2f };   /* C4K and 24.00p ids are left out: no matching sensor readout.
   b28: "HD 720 60p" (0x14) removed: the camera's setter derives the Rec Format from the id (0x36c0c8: 0x14 -> format 0,
   AVCHD), so selecting it through the setter would switch the camera to AVCHD. Every remaining id maps to format 5 (MP4). */
/* b27 (E.29): hidden qualities selected the way the camera menu selects a quality.
 * Why b21..b25 failed on the camera: the only writer of the quality is the camera's setter 0x36c134 (menu id S+0x1db,
 * saved-settings copy U 0x400f3, recording selection S2+0x8f5, then the apply chain: badge, encoder set-up, display).
 * The camera checks the quality against the MP4 value list at .data 0x1d2100c ({u16 id, u8, u8 type, u32} rows, 0xffff
 * end) and puts a listed value back through that setter when the current one is not in the list -- so every reader
 * followed 4K again, and NOVA's one-reader hook (b25) made the recording abort after 2 s.
 * Now: (1) a copy of that list with the hidden ids added (and their 0x80 variants, as the list carries both) is built
 * in NOVA memory and the camera's references to the list are pointed at it (6 literal-pool words in program code,
 * journalled code patches, and 5 .data words, re-initialised by the firmware at boot) -- the technique of Cinelike D/V;
 * (2) the hidden id is selected by calling the setter 0x36c134 in the UI task, exactly like a menu choice;
 * (3) "Camera menu" selects the previous quality through the same setter and points the references back.
 * Like any camera-menu choice the hidden quality is saved at power-off (owner accepted). Without NOVA the list does not
 * contain it, so the camera puts a listed quality back itself; if not: Setup > Reset (recording settings). */
#define QL_ORIG   0x01d2100cu
#define QL_SET    0x0036c134u
static const u32 QL_REF_CODE[6] = { 0x209fa0, 0x20a3a8, 0x20a7e8, 0x232db4, 0x3a1404, 0x3bc074 };
static const u32 QL_REF_DATA[5] = { 0x1d24320, 0x1d24440, 0x1d24538, 0x1d245b0, 0x1d28440 };
#define QL_MAX 48
static u8 ql_list[8 * QL_MAX] __attribute__((aligned(4)));
static int vq_saved = -1, ql_on;
volatile int vq_dbg[8];                                                 /* list rows copied, hidden rows added, refs moved, setter tickets, refusals, restores */
static int ql_refs_ok(u32 want)
{
    for (int i = 0; i < 6; i++) if (p_peek32(QL_REF_CODE[i]) != want) return 0;
    for (int i = 0; i < 5; i++) if (p_peek32(QL_REF_DATA[i]) != want) return 0;
    return 1;
}
static void ql_point(u32 to)
{
    for (int i = 0; i < 6; i++) { u32 v = to; p_code_patch(QL_REF_CODE[i], (const u8 *)&v, 4); }
    for (int i = 0; i < 5; i++) p_poke32(QL_REF_DATA[i], to);
}
static int ql_install(void)                                             /* 0 ok, <0 refused (nothing changed) */
{
    if (ql_on) return 0;
    for (int i = 0; i < 6; i++) { u32 v = p_peek32(QL_REF_CODE[i]); if (v >= 0x7d0000u && v < 0x920000u) { u32 o = QL_ORIG; p_code_patch(QL_REF_CODE[i], (const u8 *)&o, 4); } }   /* leftovers */
    for (int i = 0; i < 5; i++) { u32 v = p_peek32(QL_REF_DATA[i]); if (v >= 0x7d0000u && v < 0x920000u) p_poke32(QL_REF_DATA[i], QL_ORIG); }
    if (!ql_refs_ok(QL_ORIG)) { vq_dbg[4]++; return -1; }
    int n = 0;                                                          /* copy the stock rows */
    for (; n < QL_MAX - 1; n++) { u32 e = QL_ORIG + 8u * (u32)n; if (p_peek16(e) == 0xffff) break; for (int b = 0; b < 8; b++) ql_list[8 * n + b] = p_peek8(e + (u32)b); }
    if (n == 0 || n >= QL_MAX - 1 || p_peek8(QL_ORIG + 3) != 1) { vq_dbg[4]++; return -2; }   /* not the list we expect */
    vq_dbg[0] = n; int added = 0;
    for (u32 k = 1; k < sizeof VQ_ID; k++) for (int v = 0; v < 2; v++) {
        u16 id = (u16)(VQ_ID[k] | (v ? 0x80 : 0)); int have = 0;
        for (int i = 0; i < n; i++) if ((ql_list[8 * i] | ql_list[8 * i + 1] << 8) == id) have = 1;
        if (have || n >= QL_MAX - 1) continue;
        u8 *d = &ql_list[8 * n]; for (int b = 0; b < 8; b++) d[b] = ql_list[b];   /* same row shape as the first stock row */
        d[0] = (u8)id; d[1] = (u8)(id >> 8); n++; added++;
    }
    u8 *t = &ql_list[8 * n]; for (int b = 0; b < 8; b++) t[b] = 0; t[0] = 0xff; t[1] = 0xff;
    vq_dbg[1] = added;
    NOVA_DMB();
    ql_point((u32)ql_list); vq_dbg[2]++; ql_on = 1;
    return 0;
}
static int vq_is_hidden(u32 id) { for (u32 k = 1; k < sizeof VQ_ID; k++) if ((id & 0x7f) == VQ_ID[k]) return 1; return 0; }
int feat_vq_is_hidden(u32 id) { return vq_is_hidden(id); }   /* b337: expo.c checks the same table instead of a second copy */
static u32 vq_stock_fallback(void) { u32 v = p_peek16(QL_ORIG); return v == 0xffff ? 0x28 : v; }   /* first row of the camera's own list */
/* b30: hidden id = direct writes of the 8 copies + a UI redraw (b29 trace: the setter's apply chain rewrote S+0x1db,
 * S2+0x8f5 and S+0x777 to 0x28 inside the job); the setter is used only to go back to a listed quality.
 * Auto re-apply: while the option is set and not recording, a drift of S+0x1db (mode change, Rec Quality page) makes
 * NOVA write the 8 copies again (vq_trace[7] counts it).
 * b29 (E.29): the quality lives in 8 places (camera RAM diff, Creative Video and P mode, 4K24p -> 4K30p through the
 * Panasonic menu): the saved copy U 0x400f3 and 7 RAM copies -- S+0x1db (menu value, badge), S2+0x8f5 (recording
 * selection), S+0x4e3 and S+0x777 (two mirrors of the saved-settings block), live mode copy 0x1f56a58+0xabd, and the S2
 * state bytes S2-0x32cd / S2-0x2fc5. b28's setter call wrote only three of them and the apply chain re-derived the rest
 * from the stale copies (back to 0x28). Now the UI-task job writes all 8 first, then calls the camera's setter 0x36c134
 * so its apply chain (badge, encoder set-up, display) works from copies that all agree. "Camera menu" writes the 8
 * original bytes back and calls the setter with the original id. Addresses are offsets from S, S2 and the live mode copy
 * (the v1.3 rewrite moves them with those bases). Three Creative-Video heap bytes (menu/UI cache) are not touched. */
#define VQ_S2 0x01f5d0c8u
#define VQ_LM 0x01f56a58u
static u32 vq_addr(int i)
{
    switch (i) { case 0: return S_BASE + 0x1db; case 1: return VQ_S2 + 0x8f5; case 2: return S_BASE + 0x4e3; case 3: return S_BASE + 0x777;
                 case 4: return VQ_LM + 0xabd; case 5: return VQ_S2 - 0x32cd; case 6: return VQ_S2 - 0x2fc5; default: return 0x000400f3u; }
}
static u8 vq_orig8[8]; static int vq_orig_ok;
/* vq_trace = {id asked, jobs run, restores, 8 bytes right after the job (packed), 8 bytes 2 s later (packed)} */
volatile u32 vq_trace[8]; static u32 vq_job_t;
static u32 vq_pack(int hi) { u32 v = 0; for (int i = 0; i < 4; i++) v |= (u32)p_peek8(vq_addr(i + 4 * hi)) << (8 * i); return v; }
int vq_set_job(u32 id, u32 restore, u32 b, u32 c)
{
    (void)b; (void)c;
    if (!restore && !vq_orig_ok) { for (int i = 0; i < 8; i++) vq_orig8[i] = p_peek8(vq_addr(i));
        if (vq_is_hidden(vq_orig8[0])) for (int i = 0; i < 8; i++) vq_orig8[i] = (u8)vq_stock_fallback();   /* a hidden id saved before the restart */
        vq_orig_ok = 1; }
    if (restore) { if (!vq_orig_ok) return -1; for (int i = 0; i < 8; i++) p_poke8(vq_addr(i), vq_orig8[i]); id = vq_orig8[0]; vq_orig_ok = 0; vq_trace[2]++;
                   ((void (*)(u32))(QL_SET | 1))(id); }                  /* a listed quality: the setter's apply chain re-syncs everything */
    else { for (int i = 0; i < 8; i++) p_poke8(vq_addr(i), (u8)id);    /* b30: no setter (its apply chain put 0x28 back on the camera) */
           ((void (*)(void))(0x002bd114u | 1))(); }                    /* UI redraw request: the badge repaints */
    vq_trace[0] = id; vq_trace[1]++; vq_trace[3] = vq_pack(0); vq_trace[4] = vq_pack(1);
    vq_job_t = p_ticks(); if (!vq_job_t) vq_job_t = 1;
    return 0;
}
static int vq_want;                                                    /* hidden id while the option is set, 0 otherwise */
static void vq_trace_tick(u32 now)
{
    static u32 last, pend;
    if (vq_job_t && now - vq_job_t >= 2000u) { vq_trace[5] = vq_pack(0); vq_trace[6] = vq_pack(1); vq_job_t = 0; }
    if (!vq_want || now - last < 500u) return;
    last = now;
    if (p_recording() || p_peek8(S_BASE + 0x15c) != 5) return;                 /* never while recording; MP4 only */
    if (p_peek8(S_BASE + 0x1db) == (u8)vq_want && p_peek8(VQ_S2 + 0x8f5) == (u8)vq_want) { pend = 0; return; }
    if (!pend) { pend = now ? now : 1; return; }                               /* drifted: re-apply after it stayed so 1 s */
    if (now - pend < 1000u) return;
    pend = 0; if (p_ui_call((u32)&vq_set_job | 1, (u32)vq_want, 0, 0, 0) >= 0) vq_trace[7]++;
}
static int qv_on; static void qv_restore_stock(void);
void feat_vq_boot_check(void)                    /* b27: a hidden id saved by the camera while NOVA's override is off -> a listed one */
{
    if (!qv_on) qv_restore_stock();                                    /* b31: validator patches left by an earlier instance */
    u32 cur = p_peek8(S_BASE + 0x1db);
    if (!cfg.vq && vq_is_hidden(cur) && p_peek8(S_BASE + 0x15c) == 5) { p_ui_call(QL_SET | 1, vq_stock_fallback(), 0, 0, 0); vq_dbg[5]++; }
}
/* b31: the camera's quality validator 0x3677b0 (asked by the getter 0x211d04 at REC start and mode entry; a "no" makes
 * 0x3678be substitute a listed quality and the copies are rewritten -> 4K) rejects the hidden ids twice:
 *   (1) MP4 + quality record type 2 (record table 0x1d79084+0x60, +0x1c; every hidden id is type 2, listed ones 1):
 *       "cmp r0,#2; beq reject" at 0x3677f0 -> the beq at 0x3677f2 (3e d0) becomes a nop (00 bf);
 *   (2) the id must be in the allowed u16 list 0x61fa04 / 0x61fa2a (picked by 0x2b9152; third list 0x61fa50 untouched):
 *       the literal words 0x367b78 / 0x367b7c are pointed at NOVA copies with the hidden ids (and 0x80 variants) added.
 * Installed only while a hidden quality is selected, removed on "Camera menu"; journalled code patches, original bytes
 * and literal values checked first (v1.3: addresses through the rewrite; a mismatch refuses, vq_dbg[6] bit flags). */
#define QV_CMP   0x003677f0u                      /* cmp r0,#2 (02 28) + beq (3e d0): one aligned word */
#define QV_LIT0  0x00367b78u
#define QV_LIT1  0x00367b7cu
#define QV_TAB0  0x0061fa04u
#define QV_TAB1  0x0061fa2au
#define QV_PRO      0x002d7340u                   /* is_pro_key: cmp r0,#0x9b (9b 28) + beq +0x48 (24 d0) */
#define QV_PRO_ORIG 0xd024289bu
#define QV_PRO_OFF  0x47702000u                   /* old NOVA patched this to force AAC; b502 removes the patch */
static u16 qv_tab[2][48]; static int qv_on;
static int qv_copy(u32 src, u16 *d)
{
    int n = 0; while (n < 30) { u16 v = p_peek16(src + 2u * (u32)n); if (v == 0xffff) break; d[n++] = v; }
    if (n == 0 || n >= 30) return -1;
    for (u32 k = 1; k < sizeof VQ_ID; k++) for (int f = 0; f < 2; f++) { u16 id = (u16)(VQ_ID[k] | (f ? 0x80 : 0)); int have = 0; for (int i = 0; i < n; i++) if (d[i] == id) have = 1; if (!have && n < 46) d[n++] = id; }
    d[n] = 0xffff; return n;
}
static int qv_install(void)
{
    if (qv_on) return 0;
    if (p_peek32(QV_CMP) != 0xd03e2802u) { vq_dbg[6] |= 0x100; return -1; }
    if (p_peek32(QV_LIT0) != QV_TAB0 || p_peek32(QV_LIT1) != QV_TAB1) { vq_dbg[6] |= 0x200; return -1; }
    if (qv_copy(QV_TAB0, qv_tab[0]) < 0 || qv_copy(QV_TAB1, qv_tab[1]) < 0) { vq_dbg[6] |= 0x400; return -1; }
    /* b502: keep the camera's stock is_pro_key classification.  Hidden high-bitrate qualities are
     * "pro" on this body, so the native recorder writes uncompressed LPCM audio (twos) instead of
     * encoding AAC while the video encoder is already at 100/200 Mbps.  The forced-AAC shortcut
     * produced valid-looking MP4/AAC but the sound was intermittently chopped on the high-bitrate
     * modes.  c24_fix_extra is still set below; expo.c repairs the native pro muxer's audio stbl
     * and rewrites PANA to the consumer form after stop. */
    if (p_peek32(QV_PRO) == QV_PRO_OFF) { u32 p0 = QV_PRO_ORIG; p_code_patch(QV_PRO, (const u8 *)&p0, 4); }
    if (p_peek32(QV_PRO) != QV_PRO_ORIG) { vq_dbg[6] |= 0x800; return -1; }
    NOVA_DMB();
    u32 a = (u32)qv_tab[0], b = (u32)qv_tab[1], w = 0xbf002802u;
    p_code_patch(QV_LIT0, (const u8 *)&a, 4); p_code_patch(QV_LIT1, (const u8 *)&b, 4);
    p_code_patch(QV_CMP, (const u8 *)&w, 4);                           /* cmp r0,#2 ; nop */
    qv_on = 1; vq_dbg[6] |= 1; return 0;
}
static void qv_restore_stock(void)                /* also used at start: leftovers of an earlier NOVA instance */
{
    u32 a = QV_TAB0, b = QV_TAB1, w = 0xd03e2802u, p0 = QV_PRO_ORIG, v;
    if (p_peek32(QV_CMP) == 0xbf002802u) p_code_patch(QV_CMP, (const u8 *)&w, 4);
    if (p_peek32(QV_PRO) == QV_PRO_OFF)  p_code_patch(QV_PRO, (const u8 *)&p0, 4);
    v = p_peek32(QV_LIT0); if (v != QV_TAB0 && v >= 0x7d0000u && v < 0x920000u) p_code_patch(QV_LIT0, (const u8 *)&a, 4);
    v = p_peek32(QV_LIT1); if (v != QV_TAB1 && v >= 0x7d0000u && v < 0x920000u) p_code_patch(QV_LIT1, (const u8 *)&b, 4);
}
static void qv_remove(void) { if (!qv_on) return; qv_restore_stock(); qv_on = 0; vq_dbg[6] &= ~1; }
static void ql_remove(void)
{
    if (!ql_on) return;
    for (int i = 0; i < 6; i++) if (p_peek32(QL_REF_CODE[i]) == (u32)ql_list) { u32 o = QL_ORIG; p_code_patch(QL_REF_CODE[i], (const u8 *)&o, 4); }
    for (int i = 0; i < 5; i++) if (p_peek32(QL_REF_DATA[i]) == (u32)ql_list) p_poke32(QL_REF_DATA[i], QL_ORIG);
    ql_on = 0;
}
/* open gate and full-width 4K (opengate.c, map/open-gate.md): readout row of 4K Photo, engine key, "normal movie" file
 * marking, 4:3 aspect. The sensor window follows the camera's own Aspect Ratio setting, which must match. */
int og_state(void); int og_set(int mode); int og_is24(void); int og_drive_4kphoto(void); void og_refresh(int re_qid);
int c24_set(int mode); int c24_state_get(void); void c24_poll(void); int c24_reason_get(void); int c24_fix_poll(void); int c24_fix_sweep(void);   /* expo.c (map/expo-timing.md, map/video-fix.md) */
int sscan_set(u32 hz_x100); void sscan_off(void); void sscan_poll(void);
void ecm_set(int on, int autoiso_only); void ecm_poll(void);
int p_recording_ext(void);
int g9cs_set_aspect(int value);
static int og_suspended; static u8 og_resume_cnt;
static u32 og_auto_t, og_ok_t;
#define OG_QID_SET 0x0036c134u
/* b435: the camera's quality setter must never run once recording has started.  Re-check
 * both recording predicates in the UI task immediately before the firmware setter. */
static int og_qid_job(u32 val, u32 a1, u32 a2, u32 a3)
{
    (void)a1; (void)a2; (void)a3;
    if (!cfg.open_gate || p_recording() || p_recording_ext()) return -1;
    if (p_peek32(OG_QID_SET) != 0x41f0e92du) return -1;
    return ((int (*)(u32))(OG_QID_SET | 1u))(val);
}
/* b435: Open gate owns its compatible camera settings.  Queue the camera's own setters
 * (never raw field writes) and let feat_tick retry until the requested state is visible;
 * the physical Creative Video / 4K Photo positions stay manual.  This is the b428 path
 * (no recording hook, recording guards, 600 ms settle before patching). */
static void og_auto_prepare(void)
{
    u32 now = p_ticks();
    if (p_recording() || p_recording_ext()) return;
    if (og_auto_t && (u32)(now - og_auto_t) < 1000u) return;
    og_auto_t = now ? now : 1;
    if ((p_peek16(0x01f5d0c8u + 0x34eu) & 0xf00u) != 0x100u) g9cs_set_aspect(1);
    if (p_peek8(S_BASE + 0x15cu) != 5 || (p_peek8(S_BASE + 0x1dbu) & 0x7fu) != 0x28u)
        p_ui_call((u32)&og_qid_job | 1u, 0x28u, 0, 0, 0);
}
/* b438: 0x01f5d410 / S2+0x348 is the *exposure* mode inside the current mode (P 0x0b, A 0x10, S 0x11,
 * M 0x12), not the physical mode dial: in Creative Video-P it reads 0x0b, which is why b29's 0x11
 * check failed for P (Open Gate suspended and video_guard stayed off).  The real Creative Video flag
 * is byte 2 of the live capability record at 0x01f56a58 (expo.c SS_CAP; records 0x1010b..0x10112
 * carry byte 2 = 1).  Keep the old 0x0d mode code as a secondary check. */
#define OG_VIDEO_CAP 0x01f56a58u
static int og_in_video(void)
{
    return p_peek8(OG_VIDEO_CAP + 2u) == 1u || p_peek8(0x01f5d410u) == 0x0du;
}
static void gate_apply(void)
{
    /* [video-fix 23] one choice: 4:3 24p from the full-height sensor readout, 4128x3096 window (opengate.c) */
    static const char *const ERR[] = {"", "firmware bytes differ: not applied", "not while recording", "needs Rec Format MP4", "leave 4K Photo drive mode first",
        "", "set the camera's Aspect Ratio to 4:3 first", "set Rec Quality 4K 24p first", "", "switch 4K 24p off first", "disabled (og24_allow)", "window values invalid (og_fh_* / og_win_*)"};
    static char msg[80];
    int want = cfg.open_gate ? 1 : 0, cur = og_state();
    if (!want) { og_suspended = 0; og_resume_cnt = 0; og_auto_t = 0; og_ok_t = 0; }
    if (cur == want) { if (!want) set_status("Open gate off"); return; }
    int r = og_set(want);
    if (r < 0) {
        /* b434: a failed switch-on keeps the user's intent and auto-resumes once the camera
         * preconditions are met (the same path feat_tick already uses after a mode sweep).
         * Refusals that can never resolve on their own still drop back to the current state. */
        int retry = want && (r == -2 || r == -3 || r == -4 || r == -6 || r == -7 || r == -9);
        og_suspended = retry ? 1 : 0; og_resume_cnt = 0; og_auto_t = 0; og_ok_t = 0;
        if (retry) set_status(r == -4 ? "Open gate: leave 4K Photo / use Creative Video" : "Open gate: forcing MP4 4K 24p 4:3");
        else { msg[0] = 0; char *q = s_cat(msg, tr("Open gate: ")); s_cat(q, ERR[-r <= 11 && ERR[-r][0] ? -r : 1]); set_status(msg); }
        if (!retry) cfg.open_gate = cur;
        return;
    }
    og_suspended = 0; og_resume_cnt = 0; og_auto_t = 0; og_ok_t = 0;
    og_refresh(want);
    extern int og_is24c(void);
    set_status(!cfg.open_gate ? "Open gate off" : og_is24c() ? "Open gate 4:3 24.00p on" : "Open gate 4:3 23.98p on");
}
/* 4K 24p (expo.c): 1 = 24.00p stock crop, 2 = 23.98p full width, 3 = 24.00p full width. Mutually exclusive with open gate
 * (the full-width modes re-point the same readout row id 0x0d) and with the hidden-quality override (both select qids). */
static void c24_apply(void)
{
    static const char *const OK[] = {"4K 24p off: camera quality back to 4K 23.98p", "4K 24.00p set: re-enter movie mode", "4K 23.98p full width set: re-enter movie mode", "4K 24.00p full width set: re-enter movie mode"};
    int cur = c24_state_get(); if (cur == cfg.c24) return;
    if (cfg.c24) {
        const char *why = og_state() > 0 ? "4K 24p: switch Open gate off first" : cfg.vq ? "4K 24p: set Hidden quality back to Camera menu first"
                        : p_peek8(S_BASE + 0x15c) != 5 ? "4K 24p needs Rec Format MP4" : p_recording() ? "4K 24p: not while recording" : 0;
        if (why) { cfg.c24 = cur; set_status(why); return; }
    }
    /* [video-fix] every refusal names its reason (c24_set codes in expo.c) */
    static const char *const ERR[] = {"", "4K 24p: not while recording", "4K 24p: engine key row 0x1037af4 (key 0x79) not stock: not applied",
        "4K 24p: mode-8 timing record not stock (0x6ba41e..): not applied", "4K 24p full width: readout tables not stock (0x280a00 / 0x6b5a28 / LVM 35 / 0x6ba8d0): not applied",
        "4K 24p: timing table end (0x6ba8dc) not stock: not applied", "4K 24p: camera UI task not reachable, quality not set: nothing applied",
        "4K 24p full width: set the camera's Aspect Ratio to 16:9 first", "4K 24p: set Rec Quality to 4K 24p in the camera menu first"};
    int r = c24_set(cfg.c24);
    if (r < 0) { cfg.c24 = c24_state_get(); set_status(ERR[-r <= 8 ? -r : 1]); return; }
    set_status(OK[cfg.c24 & 3]);
}
void feat_apply_video(void)
{
    u32 q = S_BASE + 0x1db;
    /* b434: Open gate cannot run with NOVA's own Hidden quality or 4K 24p switches.  Clear
     * those two NOVA-side conflicts instead of silently refusing, so selecting Open gate
     * from a hidden-quality session converges on 4:3 once the camera quality is restored. */
    if (cfg.open_gate && !p_recording()) {
        if (cfg.vq) cfg.vq = 0;
        if (cfg.c24) cfg.c24 = 0;
    }
    gate_apply();
    c24_apply();
    if (cfg.vq > 0 && c24_state_get()) { cfg.vq = 0; set_status("Hidden quality: switch 4K 24p off first"); }
    if (cfg.vq > 0 && cfg.vq < (int)sizeof VQ_ID) {
        if (p_peek8(S_BASE + 0x15c) != 5) { set_status("Quality override needs Rec Format = MP4"); cfg.vq = 0; }
        else if (ql_install() < 0 || qv_install() < 0) { cfg.vq = 0; set_status("Hidden quality: camera quality checks not as expected, not applied"); }
        else { if (vq_saved < 0) { vq_saved = p_peek8(q); if (vq_is_hidden((u32)vq_saved)) vq_saved = (int)vq_stock_fallback(); }   /* persisted hidden id after a restart */
               int t = p_ui_call((u32)&vq_set_job | 1, VQ_ID[cfg.vq], 0, 0, 0); if (t >= 0) vq_dbg[3]++; vq_want = VQ_ID[cfg.vq];
               { extern int c24_fix_extra; c24_fix_extra = VQ_ID[cfg.vq]; } /* b32: repair the LPCM clips after recording (b34: the id picks the tag) */   /* the camera's own setter, in the UI task (instrumented) */
               set_status(t >= 0 ? "Hidden quality selected (camera setter)" : "Hidden quality: camera UI task not reachable"); }
    }
    if (cfg.vq == 0) { vq_want = 0; extern int c24_fix_extra; c24_fix_extra = 0; }
    if (cfg.vq == 0 && vq_saved >= 0) { if (vq_orig_ok) p_ui_call((u32)&vq_set_job | 1, 0, 1, 0, 0); else p_ui_call(QL_SET | 1, (u32)vq_saved, 0, 0, 0); vq_saved = -1; vq_dbg[5]++; set_status("Camera quality restored"); }
    if (cfg.vq == 0 && vq_saved < 0) { ql_remove(); qv_remove(); }     /* after the setter put a listed quality back */
}

/* Synchro Scan (expo.c): exposure 1/(hz) s in Creative Video mode while the camera's Tv stays at the value it had when
 * switched on (the camera keeps showing that standard Tv; NOVA's chip shows the frequency) */
void feat_apply_ecm(void) { ecm_set(cfg.ecm, 0); set_status(cfg.ecm ? "Exposure compensation in M: on (dial click as in P/A/S)" : "Exposure compensation in M: off"); }
void feat_apply_sscan(void)
{
    if (!cfg.sscan) { sscan_off(); set_status("Synchro Scan off"); return; }
    int r = sscan_set((u32)cfg.sscan_hz);
    if (r == -2) { cfg.sscan = 0; set_status("Synchro Scan works in Creative Video mode (M or S): switch the mode dial first"); return; }
    if (r == -3) { cfg.sscan = 0; set_status("Synchro Scan: set the Creative Video exposure mode to S or M"); return; }
    if (r < 0) { cfg.sscan = 0; set_status("Synchro Scan: frequency out of range"); return; }
    set_status("Synchro Scan on (Creative Video)");
}
int feat_sscan_text(char *b)                     /* "SS 50.00 Hz"; 0 = off */
{
    if (!cfg.sscan) { b[0] = 0; return 0; }
    b[0] = 0;                                    /* s_cat appends: the caller's buffer may hold an old string */
    char *p = s_cat(b, "SS "); p += fmt_int(p, cfg.sscan_hz / 100); *p++ = '.'; *p++ = (char)('0' + cfg.sscan_hz / 10 % 10); *p++ = (char)('0' + cfg.sscan_hz % 10); s_cat(p, " Hz");
    return 1;
}
/* ---------- audio: automatic level control (applies at record start) ---------- */
void feat_apply_assist(void)
{
    /* b217: switched off, this writes nothing at all. Before, the off state poked 1 back into the camera's level-control
     * byte, so a body whose owner had turned it off came back with it on after the firmware was flashed -- NOVA's
     * default overriding the camera's own menu. Now the camera keeps whatever its owner set. */
    if (!cfg.alc_off) return;
    u8 alc = p_peek8(0x1d6fd78 + 0x1c); if (alc <= 1) p_poke8(0x1d6fd78 + 0x1c, 0);
    set_status("Auto level control off");
}
void feat_note(const char *m, u32 ms);
/* ---------- live image engine: edits applied to every register image right before the hardware gets it ----------
 * The hook runs in the firmware's two image-processing tasks, possibly at the same time on two cores, once per job.
 * It only reads a "plan": an immutable block published through one pointer. A new plan is built in the other block. */
typedef struct { u32 serial; u8 lut_on, lut_flags, tone_on, sat_on, texture, still_sharp, nr_idx, video_nr, wb_on; int sat; short wb_r, wb_g, wb_b; u8 rec[42]; u16 packed[LUT3D_PACKED_U16] __attribute__((aligned(4))); } plan;   /* packed is copied with word loads: keep it 4-byte aligned */
#define NPLAN 4                              /* two old readers + current plan + one slot for the writer */
static plan plans[NPLAN]; static plan *volatile cur_plan; static int plan_idx; static u32 lut_serial = 0x4e560000u;
static volatile u32 plan_readers[NPLAN];
static void plan_ref(int i, int add)
{
#ifdef CUBE_HOST
    plan_readers[i] = (u32)((int)plan_readers[i] + add);
#else
    u32 old, fail;
    do { __asm volatile("ldrex %0, [%1]" : "=&r"(old) : "r"(&plan_readers[i]) : "memory");
         __asm volatile("strex %0, %2, [%1]" : "=&r"(fail) : "r"(&plan_readers[i]), "r"(old + (u32)add) : "memory"); } while (fail);
#endif
}
static int plan_acquire(const plan **out)
{
    for (int tries = 0; tries < 8; tries++) {
        const plan *p = cur_plan;
        NOVA_DMB();
        if (!p) { *out = 0; return -1; }
        int i = (int)(p - plans);
        plan_ref(i, 1); NOVA_DMB();
        if (cur_plan == p) { *out = p; return i; }
        plan_ref(i, -1); NOVA_DMB();
    }
    *out = 0; return -1;
}
static void plan_release(int i) { NOVA_DMB(); plan_ref(i, -1); NOVA_DMB(); }
void feat_plan_warm_reset(void) { for (int i = 0; i < NPLAN; i++) plan_readers[i] = 0; plan_idx = 0; NOVA_DMB(); }
static plan *plan_alloc(void)
{
    const plan *cur = cur_plan; NOVA_DMB();
    for (int n = 1; n <= NPLAN; n++) { int i = (plan_idx + n) % NPLAN;
        if (&plans[i] != cur && !plan_readers[i]) { plan_idx = i; return &plans[i]; } }
    return 0;                                /* unreachable with two readers and four slots: retain the old plan */
}
int wb_shift_ab = 0, wb_shift_gm = 0;   /* manual A/B & G/M WB shift; per-film characteristic WB shift is always ON */
/* b194: per-film fine-tune. Every film remembers its own Strength, variant, colour, warmth + tint, tone tuner,
 * colour mixer, grain (level + type) and texture. The cfg fields above stay the *working copy* of the film currently
 * loaded (cfg.look); on a switch the outgoing film's tune is stored in ltune[] and the incoming film's is loaded back.
 * ltune[0] is the "no film" state (defaults, never persisted). A look_tune is serialised as one comma line (looktune.<idx>). */
typedef struct {
    int strength, var, colour;          /* look_strength, film_var, look_colour */
    int wb_on, wb_ab, wb_gm;            /* wb_on kept for record layout (always 1: Film WB is fixed ON), wb_shift_ab, wb_shift_gm */
    int tc, ts, th, tm, tb, tw;         /* tone tuner: contrast / shadows / highlights / midtones / black / white */
    int cs[8], ch[8];                   /* colour mixer: saturation + hue per band */
    int grain, tex;                     /* stills grain level, video texture */
} look_tune;
#define MAX_TUNE 96                     /* n_looks (70) + card looks (12) + margin */
static look_tune ltune[MAX_TUNE];
static const look_tune LTUNE_DEF = {
    100, 0, 1,                          /* strength 100, variant 0, colour on */
    1, 0, 0,                            /* film WB on, warmth 0, tint 0 */
    0, 0, 0, 0, 0, 0,                   /* tone all 0 */
    {0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 0, 0},   /* mixer all 0 */
    0, 0,                                /* grain Off (four-level encoding 0..3), texture Off */
};
static int ltune_eq(const look_tune *a, const look_tune *b)
{
    const int *x = (const int *)a, *y = (const int *)b;
    for (int i = 0; i < (int)(sizeof(look_tune) / sizeof(int)); i++) if (x[i] != y[i]) return 0;
    return 1;
}
static void ltune_from_cfg(look_tune *t)
{
    t->strength = cfg.look_strength; t->var = cfg.film_var; t->colour = cfg.look_colour;
    t->wb_on = 1; t->wb_ab = wb_shift_ab; t->wb_gm = wb_shift_gm;   /* Film WB is fixed ON */
    t->tc = cfg.t_contrast; t->ts = cfg.t_shadows; t->th = cfg.t_highlights;
    t->tm = cfg.t_mid; t->tb = cfg.t_black; t->tw = cfg.t_white;
    const int *ms = &cfg.cm_s0, *mh = &cfg.cm_h0;
    for (int i = 0; i < 8; i++) { t->cs[i] = ms[i]; t->ch[i] = mh[i]; }
    t->grain = cfg.grain; t->tex = cfg.texture;
}
static void ltune_to_cfg(const look_tune *t)
{
    cfg.look_strength = t->strength; cfg.film_var = t->var; cfg.look_colour = t->colour;
    wb_shift_ab = t->wb_ab; wb_shift_gm = t->wb_gm;   /* t->wb_on ignored: Film WB is fixed ON */
    cfg.t_contrast = t->tc; cfg.t_shadows = t->ts; cfg.t_highlights = t->th;
    cfg.t_mid = t->tm; cfg.t_black = t->tb; cfg.t_white = t->tw;
    int *ms = &cfg.cm_s0, *mh = &cfg.cm_h0;
    for (int i = 0; i < 8; i++) { ms[i] = t->cs[i]; mh[i] = t->ch[i]; }
    cfg.grain = t->grain < 0 ? 0 : t->grain > 3 ? 3 : t->grain;   /* clamp old/malformed looktune records */
    /* b442: texture is a global Video setting now, not per-film */
}
static void ltune_save(int lk) { if (lk > 0 && lk < MAX_TUNE) ltune_from_cfg(&ltune[lk]); }
static void ltune_load(int lk) { if (lk > 0 && lk < MAX_TUNE) ltune_to_cfg(&ltune[lk]); }
/* Per-film WB shift (ab: +amber/-blue, gm: +green/-magenta; 1 unit = +2% R/-2% B or +1% G/-1% R&B, pre-LUT linear WB).
 * Only stocks whose LUT is neutral-anchored or drifts cool on neutral whites get a shift; stocks whose LUT already
 * bakes a strong cast (Classic Neg, Vision3 250D/500T, Fuji 160C/400H/800Z, Redscale, X-Pro, Instant) stay (0,0). */
static void film_wb_of(int lk, int *ab, int *gm)
{
    static const struct { u8 id; signed char ab, gm; } T[] = {
        { 2, +3,  0},   /* Portrait 160 NC */
        { 4, +4, -1},   /* Portrait 400 */
        { 8, +4,  0},   /* Portrait 800 */
        { 9, +3, -1},   /* Fine Neg 100 (Ektar) */
        {10, +7, +1},   /* Golden 200 (Kodak Gold 200) */
        {11, +6,  0},   /* Max 400 (Kodak UltraMax 400) */
        {12, +4,  0},   /* Consumer 200 (Elite Color 200) */
        {13, +3,  0},   /* Consumer 400 (Elite Color 400) */
        {18, +1, +2},   /* Super 100 (Fuji Superia 100) */
        {19, +1, +2},   /* Super 200 (Fuji Superia 200) */
        {20, +1, +2},   /* Super 400 (Fuji Superia 400) */
        {24, +4, -1},   /* Street 200 (Agfa Vista 200) */
        {34, +3,  0},   /* Doc Chrome (Classic Chrome) */
        {35, +5,  0},   /* Chrome 25 (Kodachrome 25) */
        {36, +4, +1},   /* Chrome 64 (Kodachrome 64) */
        {37, +2,  0},   /* Chrome 200 (Kodachrome 200) */
        {38, +5,  0},   /* E-Slide (Kodak E100GX warm) */
        /* b146: ids below are cfg.look, i.e. 1-based positions in looks[] (look_get does looks[i-1]).
         * These two kept the numbers of the pre-dedup shelf (326 -> 71 records), so 800T's tungsten
         * shift never reached 800T and fell on V-709 (not a LUT film, skipped) instead. */
        {44, -3, +1},   /* Tungsten 800 (CineStill 800T) - b146: -7 was the pre-dedup value; against the new
                         * 3200K curve it turned the whole grey ramp blue and killed the warm highlights, so a
                         * narrow -3 (R 93%, B 107%) keeps the cyan shadows without touching the cream highlights */
        {45, +3,  0},   /* Daylight 50 (CineStill 50D) */
    };
    *ab = 0; *gm = 0;
    for (int i = 0; i < (int)(sizeof T / sizeof T[0]); i++) if (T[i].id == lk) { *ab = T[i].ab; *gm = T[i].gm; return; }
}
static int name19(const char *a, const char *b) { for (int i = 0; i < 19; i++) { if (a[i] != b[i]) return 0; if (!a[i]) return 1; } return 1; }
static int name_pref(const char *a, const char *p) { while (*p) { if (*a++ != *p++) return 0; } return 1; }
int n_luts; char lut_name[MAXLUT][20]; unsigned char lut_group[MAXLUT];
static u8 lut_tab[2187] FAR; static int lut_loaded = -1;            /* FAR: outside NOVA's image (plat.h) */
#include "cube.h"
#define MAXCUBE 80                           /* b465: merged cap with 16 GX3 slots = 80 card LUTs; was 64 */
#define CARD_LUT_MAX 80                      /* b465: 16 LUTxx.GX3 + 64 cube shared pool */
static char cube_names[MAXCUBE][CUBE_NAME_LEN]; static int n_cubes, first_cube;   /* standard .cube files in a:\\LUTS (8.3 names) */
static int first_gx3;                                       /* index of the first .GX3 file (= n_pack_luts + N_VLOG_LUTS) */
static int cube_batch_active;               /* b460/b461: explicit batch; cancelled by any card rescan */
#define LUT_ALIAS 32
static char cube_alias[MAXCUBE][LUT_ALIAS];  /* b463: display names from a:\\LUTS\\NAMES.TXT; identifiers stay 8.3 */
static char gx3_alias[16][LUT_ALIAS];        /* b464: same mapping for LUTxx.GX3 by its header name */
/* b462: the conversion menu accepts only NAME.CUB where NAME is 1..8 ASCII letters/digits. */
static int cube_name_ok(const char *n)
{
    int i = 0;
    while (n[i] && n[i] != '.') {
        char c = n[i];
        if (i >= 8 || !((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))) return 0;
        i++;
    }
    if (i < 1) return 0;
    return n[i] == '.' && (n[i + 1] == 'C' || n[i + 1] == 'c') && (n[i + 2] == 'U' || n[i + 2] == 'u')
        && (n[i + 3] == 'B' || n[i + 3] == 'b') && n[i + 4] == 0;
}
static char *alias_trim(char *s)
{
    while (*s == ' ' || *s == '\t') s++;
    char *e = s; while (*e) e++;
    while (e > s && (e[-1] == ' ' || e[-1] == '\t')) *--e = 0;
    return s;
}
static int alias_key_eq(const char *key, const char *name)
{
    int i = 0;
    for (; key[i] && key[i] != '.' && name[i] && name[i] != '.'; i++) {
        char a = key[i], b = name[i];
        if (a >= 'a' && a <= 'z') a -= 32;
        if (b >= 'a' && b <= 'z') b -= 32;
        if (a != b) return 0;
    }
    if (!((key[i] == 0 || key[i] == '.') && (name[i] == 0 || name[i] == '.'))) return 0;
    return i > 0;
}
static void cube_alias_parse(char *line)
{
    if ((unsigned char)line[0] == 0xEF && (unsigned char)line[1] == 0xBB && (unsigned char)line[2] == 0xBF) line += 3;
    char *k = alias_trim(line);
    if (!*k || *k == '#' || *k == ';') return;
    char *eq = 0;
    for (char *q = k; *q; q++) if (*q == '=') { eq = q; break; }
    if (!eq) return;
    *eq = 0; k = alias_trim(k); char *v = alias_trim(eq + 1);
    if (!*k || !*v) return;
    int vl = 0; while (v[vl]) vl++;
    if (vl >= LUT_ALIAS) return;
    for (int c = 0; c < n_cubes; c++) if (alias_key_eq(k, cube_names[c])) {
        for (int j = 0; j <= vl; j++) cube_alias[c][j] = v[j];
        return;
    }
    for (int g = 0; g < 16 && first_gx3 + g < first_cube; g++) if (alias_key_eq(k, lut_name[first_gx3 + g])) {
        for (int j = 0; j <= vl; j++) gx3_alias[g][j] = v[j];
        return;
    }
}
static void cube_alias_load(void)
{
    for (int i = 0; i < MAXCUBE; i++) cube_alias[i][0] = 0;
    for (int i = 0; i < 16; i++) gx3_alias[i][0] = 0;
    if (p_fopen("a:\\LUTS\\NAMES.TXT")) return;
    char line[128], in[64]; int n = 0, r;
    while ((r = p_fread(in, sizeof in)) > 0) {
        for (int i = 0; i < r; i++) {
            char ch = in[i];
            if (ch == '\r') continue;
            if (ch == '\n') { line[n] = 0; cube_alias_parse(line); n = 0; }
            else if (n < (int)sizeof line - 1) line[n++] = ch;
        }
    }
    if (n) { line[n] = 0; cube_alias_parse(line); }
    p_fclose();
}
static int n_pack_luts; static u8 user_lut_no[16];         /* LUTs after the pack: the built-in V-Log tables, then a:\\LUTnn.GX3 (tools/cube2gx3.py) */
void feat_ip_edit(u8 *image, u32 type)
{
    const plan *p; int pi = plan_acquire(&p); (void)type;
    if (pi < 0) return;
    if (p->wb_on) wb_scale3(image, p->wb_r, p->wb_g, p->wb_b);
    if (p->tone_on) tone_install(image, p->rec);
    if (p->sat_on) chroma_install(image, p->sat);
    if (p->lut_on) { lut3d_apply_packed(image, p->packed, p->serial); if (p->lut_flags != 5) lut3d_set_flags(image, p->lut_flags); }
    if (video_guard) {                                                    /* the Video-section controls are video-only */
        if (p->texture) mg_sharp_edit(image, p->texture);                /* video sharpening only, NR untouched */
        if (p->video_nr != 0xffu) mg_nr_edit(image, p->video_nr);
    } else {                                                              /* Fine-tune controls apply to stills/live view, not video */
        if (p->still_sharp) mg_sharp_edit(image, p->still_sharp);
        if (p->nr_idx != 0xffu) mg_nr_edit(image, p->nr_idx);
    }
    plan_release(pi);
}
#define LUT_REC 2212
static const char LUT_PATH[] = "a:\\NOVALUTS.BIN";
static u8 lut_rec[LUT_REC] FAR;             /* shared by scan/read, both only run in NOVA's task */
static int luts_scan_card(int force); static void cube_cache_reset(void);
/* b29: the pack is 326 records of 2212 bytes (721 KB) and only the first 20 bytes of each are used as a name/group, so
 * reading it takes 2.9 s of the 3.3 s bring-up. The same names are therefore cached in a small side file (a:/NOVALUTS.IDX,
 * 8 + 20*n bytes, ~6.5 KB): written once after a full scan, validated against the pack header (magic, count, record size)
 * on every later start. If the side file is missing or does not match, the pack is read as before and the side file is
 * rewritten - so a regenerated pack is picked up automatically as long as its header changes; if only the names changed
 * (same count), delete NOVALUTS.IDX from the card once. A damaged side file never breaks the start (fallback = old path). */
#define LUT_IDX_PATH   "a:\\NOVALUTS.IDX"
#define LUT_IDX_MAGIC0 'N'
static int write_verified(const char *path, const char *buf, int n);
/* b29b: fs_read returns short at a cluster boundary (the theme loader at fw.c loops for the same reason), so a 6.8 KB
 * read must be repeated. 2048-byte steps: 4 calls instead of 326, and no single call can come back short. */
static int rd_full(u8 *p, int n)
{
    int off = 0;
    while (off < n) { u32 want = (u32)((n - off) > 2048 ? 2048 : (n - off)); p_fr_site = 4u; int r = p_fread(p + off, want); if (r <= 0) break; off += r; }
    return off == n;
}
/* b121: one entry point per LUT. A pack record that a shelf film already offers - as its main table or as one of
 * its variants - is flagged here and the Live LUT list skips flagged records (menu.c build_lut). The record itself
 * stays in the pack: the shelf's lut/var fields are pack indices, so deleting it would leave the shelf with no
 * table. Two records no shelf film uses are flagged by name too - same print-film technology as Print 2383 /
 * Print 3513 - because they only made the Live LUT list longer.
 * b122: the flag lives in its own bitmap, NOT in the lut_group[] byte - lut_group is the pack's own data and is
 * read back into the side file, so it must stay exactly what the pack says. */
static unsigned char lut_hide[(MAXLUT + 7) / 8];
int feat_lut_hidden(int idx) { return idx >= 0 && idx < MAXLUT && ((lut_hide[idx >> 3] >> (idx & 7)) & 1); }
static int lut_hidden_by_name(int i)
{
    /* b430: 卡内 LUT 列表精简：隐藏 Fuji FP、Polaroid 和 X-T3 系列内置条目。
     * 记录仍留在 NOVALUTS.BIN 里，胶片架和其它内部索引不受影响。 */
    return name19(lut_name[i], "Fuji 3510") || name19(lut_name[i], "Kodak 2393")
        || name_pref(lut_name[i], "Fuji FP") || name_pref(lut_name[i], "Polaroid ")
        || name_pref(lut_name[i], "X-T3 ");
}
static void lut_mark_hidden(void)
{
    for (int i = 0; i < n_pack_luts; i++) {
        int hid = lut_hidden_by_name(i);
        for (int f = 1; f <= n_looks && !hid; f++) {
            const look *L = &looks[f - 1];
            if (L->lut == i) hid = 1;
            for (int v = 0; v < L->nvar && !hid; v++) if (L->var[v] == i) hid = 1;
        }
        if (hid) lut_hide[i >> 3] |= (unsigned char)(1u << (i & 7));
    }
}
static void luts_scan(void)                       /* names and groups of every LUT in the pack */
{
    u8 *rec = lut_rec; u8 hd[8]; n_luts = 0;
    static u8 ib[8 + MAXLUT * 20];                                     /* the side file: header + n x (19 name + group);
                                                                      * plain BSS: the FAR region is full (theme2 pool) */
    int ok_pack = 0;
    if (p_fopen(LUT_PATH) == 0) {                                     /* b21: card LUTs are listed also without the pack */
        if (p_fread(hd, 8) == 8 && hd[0] == 'N' && hd[1] == 'L' && hd[2] == 'U' && hd[3] == 'T' && (hd[6] | hd[7] << 8) == LUT_REC) ok_pack = 1;
        p_fclose();
    }
    if (ok_pack) {
        int n = hd[4] | hd[5] << 8; if (n > MAXLUT) n = MAXLUT;
        if (n > 0 && p_fopen(LUT_IDX_PATH) == 0) {                     /* 1. the side file first */
            int got = rd_full(ib, 8 + n * 20);                          /* b29b: one p_fread never fills 6.8 KB */
            p_fclose();
            if (got && ib[0] == LUT_IDX_MAGIC0 && ib[1] == 'L' && ib[2] == 'I' && ib[3] == '1' &&
                ib[4] == hd[4] && ib[5] == hd[5] && ib[6] == hd[6] && ib[7] == hd[7]) {
                for (int i = 0; i < n; i++) {
                    const u8 *e = &ib[8 + i * 20];
                    for (int k = 0; k < 19; k++) lut_name[i][k] = (char)e[k];
                    lut_name[i][19] = 0; lut_group[i] = e[19]; n_luts++;
                }
                nova_boot_stamp(11);                                   /* b29b: the index was used */
            }
        }
        if (n_luts == 0 && p_fopen(LUT_PATH) == 0) {                   /* 2. no usable side file: read the pack once */
            nova_boot_stamp(12);                                       /* b29b: miss - the pack is read in full */
            if (p_fread(hd, 8) == 8) {
                for (int i = 0; i < n; i++) { if (p_fread(rec, LUT_REC) != LUT_REC) break;
                    for (int k = 0; k < 19; k++) lut_name[i][k] = (char)rec[k]; lut_name[i][19] = 0; lut_group[i] = rec[20]; n_luts++; }
            }
            p_fclose();
            if (n_luts > 0) {                                          /* 3. cache what was just read, verified */
                ib[0] = LUT_IDX_MAGIC0; ib[1] = 'L'; ib[2] = 'I'; ib[3] = '1';
                ib[4] = hd[4]; ib[5] = hd[5]; ib[6] = hd[6]; ib[7] = hd[7];
                for (int i = 0; i < n_luts; i++) { u8 *e = &ib[8 + i * 20];
                    for (int k = 0; k < 19; k++) e[k] = (u8)lut_name[i][k]; e[19] = lut_group[i]; }
                write_verified(LUT_IDX_PATH, (const char *)ib, 8 + n_luts * 20);
            }
        }
    }
    nova_boot_stamp(10);                                              /* b29: pack read vs card scan, over USB */
    n_pack_luts = n_luts;
    lut_mark_hidden();                                                /* b120: shelf-owned and duplicate records leave the Live LUT list */
    for (int i = 0; i < N_VLOG_LUTS && n_luts < MAXLUT; i++) { const char *q = vlog_lut_name[i]; int k = 0; for (; q[k] && k < 19; k++) lut_name[n_luts][k] = q[k]; lut_name[n_luts][k] = 0; lut_group[n_luts] = 0; n_luts++; }
    luts_scan_card(1);
}
/* b21 (D.24): only the card part (.GX3 files and \LUTS\*.cube) again: cheap (16 opens + one directory listing); run at
 * start, when the card comes back and when NOVA's menu opens. Keeps the selected card LUT only if its name is unchanged. */
/* v4.47: fingerprint of the card-owned LUT list (names, groups, .cube names, file numbers and counts).  The card-event
 * rescan after every shot compares this first: an identical list keeps the converted .cube cache and lut_loaded, so the
 * next LUT flip does not pay a cold 2187-byte table read. */
static u32 lut_card_hash(void)
{
    u32 h = 0x811c9dc5u;
    int a = first_gx3 < n_luts ? first_gx3 : 0;
    for (int i = a; i < n_luts; i++) {
        for (const char *s = lut_name[i]; *s; s++) h = (h ^ (u8)*s) * 0x01000193u;
        h = (h ^ (u32)lut_group[i]) * 0x01000193u;
    }
    for (int i = 0; i < n_cubes; i++) for (const char *s = cube_names[i]; *s; s++) h = (h ^ (u8)*s) * 0x01000193u;
    int gx3n = n_luts - first_gx3; if (gx3n < 0) gx3n = 0; if (gx3n > 16) gx3n = 16;
    for (int i = 0; i < gx3n; i++) h = (h ^ (u32)user_lut_no[i]) * 0x01000193u;
    h ^= (u32)first_gx3; h ^= ((u32)first_cube << 8); h ^= ((u32)n_luts << 16); h ^= ((u32)n_cubes << 24);
    return h;
}
static u32 lut_card_h;
static int luts_scan_card(int force)
{
    cube_batch_active = 0;                                               /* b461: a rescan invalidates the batch index */
    u32 h0 = lut_card_h;
    n_luts = n_pack_luts + N_VLOG_LUTS; if (n_luts > MAXLUT) n_luts = MAXLUT;
    first_gx3 = n_luts;
    static char path[] = "a:\\LUT00.GX3"; static u8 hd2[16];
    for (int i = 1; i <= 16 && n_luts < MAXLUT; i++) {
        path[6] = (char)('0' + i / 10); path[7] = (char)('0' + i % 10);
        if (p_fopen(path)) continue;
        if (p_fread(hd2, 16) == 16 && hd2[0] == 'G' && hd2[1] == 'X' && hd2[2] == '3' && hd2[3] == 'L') {
            for (int k = 0; k < 10; k++) lut_name[n_luts][k] = (char)hd2[6 + k]; lut_name[n_luts][10] = 0; if (!lut_name[n_luts][0]) { lut_name[n_luts][0] = 'L'; lut_name[n_luts][1] = 'U'; lut_name[n_luts][2] = 'T'; lut_name[n_luts][3] = 0; }
            lut_group[n_luts] = LUT_GROUP_CARD; user_lut_no[n_luts - first_gx3] = (u8)i; n_luts++; }
        p_fclose();
    }
    u32 wl; void *cube_work = p_scratch(&wl);                           /* the renderer's band buffer: free between frames */
    first_cube = n_luts; n_cubes = cube_list(cube_names, MAXCUBE, cube_work, wl); if (n_cubes < 0) n_cubes = 0;
    { int w = 0; for (int i = 0; i < n_cubes; i++) if (cube_name_ok(cube_names[i])) {
          if (w != i) for (int k = 0; k <= CUBE_NAME_LEN - 1 && (cube_names[w][k] = cube_names[i][k]); k++) ;
          w++;
      } n_cubes = w; }
    { int room = CARD_LUT_MAX - (n_luts - first_gx3); if (room < 0) room = 0; if (n_cubes > room) n_cubes = room; }
    u32 h1 = lut_card_hash();
    int changed = force || h0 != h1;
    if (changed) cube_cache_reset();                                     /* b24: converted again in the background -- v4.47: only when the list actually changed */
    if (changed) cube_alias_load();
    for (int i = 0; i < n_cubes && n_luts < MAXLUT; i++) { cube_display_name(lut_name[n_luts], cube_names[i]); lut_group[n_luts] = LUT_GROUP_CARD; n_luts++; }
    if (changed) base_prune();
    lut_card_h = h1;
    return changed;
}
static int alias_ascii(const char *s) { while (*s) { if ((u8)*s >= 0x80) return 0; s++; } return 1; }
const char *feat_lut_display_name(int idx)
{
    if (idx < 0 || idx >= n_luts) return "";
    /* NAMES.TXT may hold Chinese aliases (e.g. FUJICC=富士CC). The English UI has no CJK glyphs, so using such an alias
     * there printed "??CC"; keep the ASCII alias in every language, but only use a non-ASCII alias while Chinese is
     * selected. The raw LUT name / built-in zh.txt translation is the correct English fallback. */
    int cn = i18n_lang() != 1;
    if (idx >= first_cube) { int c = idx - first_cube; if (c >= 0 && c < n_cubes && cube_alias[c][0] && (cn || alias_ascii(cube_alias[c]))) return cube_alias[c]; }
    if (idx >= first_gx3 && idx < first_cube) { int g = idx - first_gx3; if (g >= 0 && g < 16 && gx3_alias[g][0] && (cn || alias_ascii(gx3_alias[g]))) return gx3_alias[g]; }
    return lut_name[idx];
}
static int luts_rescan_card(int reapply)          /* keeps a selected card LUT only if the same name is still there */
{
    feat_look_flush_now();                        /* a queued LUT index refers to the old list; commit it before renumbering */
    char keep[20]; int sel = cfg.lut > first_gx3 && cfg.lut <= n_luts; keep[0] = 0;
    if (sel) for (int k = 0; k < 20; k++) keep[k] = lut_name[cfg.lut - 1][k];
    int changed = luts_scan_card(reapply);
    if (changed || reapply) lut_loaded = -1;      /* a same-named file may have been replaced/converted: re-read its table */
    if (sel) { int f = 0; for (int i = first_gx3; i < n_luts && !f; i++) { int k = 0; while (k < 20 && lut_name[i][k] == keep[k] && keep[k]) k++; if (k < 20 && !keep[k] && !lut_name[i][k]) { f = i + 1; } }
        /* Even when the index is unchanged, the file content may have been replaced (same name, new table): re-apply
         * the active card LUT so the loaded table matches the new bytes -- but ONLY on an explicit delete/import/
         * batch rescan.  The card-event rescan runs after EVERY SHOT (a new file appears on the card); re-applying
         * the active LUT there added a full engine rebuild to every photo's post-shot time. */
        if (f != cfg.lut || (reapply && f)) feat_lut_select(f); }
    return changed;
}
/* b24: card .cube tables converted ONCE (per card scan) to 9x9x9 by a background step in NOVA's task (file gate, one file
 * per step, only while the menu is closed or the cursor has rested 300 ms), so scrolling the Custom list never parses a
 * file. cube_rc[] = the last cube_convert result per file (USB: symbol cube_rc; 0 ok, <0 CUBE_E_*). */
#define CUBE_CACHE_FAR 29                         /* v4.69: all 29 slots in the FAR tail (was 24 BSS + 5 FAR) */
#define CUBE_CACHE_RAM 24                         /* v4.72: 24 more packed-table slots in the freed main RAM; the */
                                                  /* preview keeps the film shelf, the Live LUT list and the film+LUT */
                                                  /* compositions resident instead of re-reading the card every switch */
#define CUBE_CACHE (CUBE_CACHE_FAR + CUBE_CACHE_RAM)
                                                  /* b513: 24; the 30-slot experiment used ~10 KB more of the glyph/stack
                                                   * arena and was not confirmed smoother on the camera. Match the
                                                   * known-smooth b527 pack. */
                                                   /* glyph arena; with only ~21 KB left the Chinese pack could not
                                                   * load and the UI fell back to English.  Keep the memory for CN;
                                                   * b149: 6 -> 12. The old six were the first six FILES by index: a 7th cube
                                                   * and beyond could never be cached, so every switch to one parsed ~1 MB
                                                   * of text again -- the lag with more than six cubes on the card. The slots
                                                   * are now an LRU pool keyed (LUT index, base) that any LUT can take (card
                                                   * .cube, card .GX3, pack entry), and a converted .cube is kept on the card
                                                   * (a:\LUTS\NAME.GXC) so it is never parsed twice across start-ups.
                                                   * b223: 12 -> 24 now that the free RAM is there. The shipping LUT list is
                                                   * 71 pack entries + 6 card .GX3, so 12 slots covered a sixth of it and a sweep
                                                   * up and down the list read NOVALUTS.BIN again every other step. 24 x 1,641 B
                                                   * (packed) = 39,384 B of BSS, which the b222 image left room for. */
static u8 cube_title_vlog[MAXCUBE];               /* 1 = TITLE mentions V-Log (set by the background converter) */
static int has_vlog(const char *t);
/* v4.69: the former 24 x 1,641 B BSS array (39,384 B) moves into the unused FAR tail. All 29 slots (47,589 B) now live
 * there: __far_end goes from 0x7f6240 to 0x7ffc40 (960 B left before 0x800000), and the array disappears from BSS:
 * free RAM below the journal goes 39,292 -> 78,652 B in the v13 build (39,384 B minus 24 B of code growth). FAR is
 * NOLOAD, so a slot may hold garbage at boot: it is only read after cb_put() filled it, and cb_ok[] (BSS, reset by
 * cube_cache_reset) is the guard.  v4.72 keeps these 29 FAR slots and adds 24 more in the main-RAM BSS (cube_cache_ram). */
static u8 cube_cache[CUBE_CACHE_FAR][1641] FAR;
static u8 cube_cache_ram[CUBE_CACHE_RAM][1641];   /* v4.72: BSS, filled only through cb_put()/validated by cb_ok[] */
static u8 *cb_tab(int s) { return s < CUBE_CACHE_FAR ? cube_cache[s] : cube_cache_ram[s - CUBE_CACHE_FAR]; }
static void pk6(u8 *d, const u8 *t) { u32 acc = 0; int nb = 0, o = 0; for (int i = 0; i < 2187; i++) { acc |= (u32)(t[i] & 63) << nb; nb += 6; while (nb >= 8) { d[o++] = (u8)acc; acc >>= 8; nb -= 8; } } if (nb) d[o] = (u8)acc; }
static void up6(u8 *t, const u8 *d) { u32 acc = 0; int nb = 0, o = 0; for (int i = 0; i < 2187; i++) { while (nb < 6) { acc |= (u32)d[o++] << nb; nb += 8; } t[i] = (u8)(acc & 63); acc >>= 6; nb -= 6; } }
/* b149: one LRU pool for every 9x9x9 table NOVA shows. A slot holds (LUT index, base): the same cube can be cached
 * twice, once as the camera-style table and once as the V-Log one -- they are different conversions, and before this the
 * V-Log path parsed the cube on every single switch, cached or not. */
static signed char cb_ok[CUBE_CACHE];             /* 1 = filled, 0 = free */
static short cb_idx[CUBE_CACHE];                  /* LUT index in that slot, -1 = free */
static signed char cb_base[CUBE_CACHE];           /* the base its table was built for: 0 camera style, 1 V-Log L */
static unsigned cb_rr;                            /* round-robin victim */
static u8 cb_fail[MAXCUBE];                       /* a .cube that failed to convert: not retried until the card is rescanned
                                                   * (without this the background step would pay a second of parsing per scan
                                                   * forever on one broken file) */
static int cb_find(int idx, int base)
{ for (int s = 0; s < CUBE_CACHE; s++) if (cb_ok[s] == 1 && cb_idx[s] == (short)idx && cb_base[s] == (signed char)base) return s; return -1; }
static void cb_put(int idx, int base, const u8 *tab)
{
    int s = -1;
    for (int i = 0; i < CUBE_CACHE && s < 0; i++) if (!cb_ok[i] || cb_idx[i] < 0) s = i;
    if (s < 0) { s = (int)cb_rr; cb_rr = (unsigned)((cb_rr + 1u) % CUBE_CACHE); }
    pk6(cb_tab(s), tab); cb_idx[s] = (short)idx; cb_base[s] = (signed char)base; cb_ok[s] = 1;
}
/* b149: the card keeps the converted table next to its .cube (a:\LUTS\NAME.GXC, same 8.3 name). Header: "NVGX3",
 * version 1, the base it was built for, the .cube size it came from (a replaced file misses it and is converted again),
 * then the 2187 table bytes. Reading that takes milliseconds where parsing the text takes about a second, and it
 * survives a power cycle -- so a cube is converted once in its life, not once per start-up and not per switch. */
#define GXC_HDR 16
static void cb_path(char *dst, const char *name)
{
    char t[CUBE_NAME_LEN + 4]; int n = 0;
    for (; name[n] && n < CUBE_NAME_LEN - 1; n++) t[n] = name[n];
    t[n] = 0;
    int d = n - 1; while (d > 0 && t[d] != '.') d--;
    if (d > 0 && n - d == 4) { t[d + 1] = 'G'; t[d + 2] = 'X'; t[d + 3] = 'C'; }
    else { t[n] = '.'; t[n + 1] = 'G'; t[n + 2] = 'X'; t[n + 3] = 'C'; t[n + 4] = 0; }
    cube_path(dst, t);
}
static int cb_last_vlog;                 /* hd[7] of the last cb_load: TITLE mentioned V-Log when the .GXC was written */
static int cb_load(const char *name, int base, int src_size, u8 *dst)
{
    char p[24]; u8 hd[GXC_HDR];
    if (src_size < 0) return 0;
    cb_path(p, name);
    if (p_fopen(p)) return 0;
    int ok = p_fread(hd, GXC_HDR) == GXC_HDR;
    if (ok) ok = hd[0] == 'N' && hd[1] == 'V' && hd[2] == 'G' && hd[3] == 'X' && hd[4] == '3' && hd[5] == 1 && hd[6] == (u8)base;
    if (ok) ok = hd[12] == 1;               /* metadata version: old caches are rebuilt once so the TITLE hint is kept */
    if (ok) ok = ((u32)hd[8] | (u32)hd[9] << 8 | (u32)hd[10] << 16 | (u32)hd[11] << 24) == (u32)src_size;
    if (ok) ok = p_fread(dst, 2187) == 2187;
    p_fclose();
    if (ok) cb_last_vlog = hd[7] & 1;
    return ok;
}
static void cb_store(const char *name, int base, int src_size, const u8 *tab, int vlog)
{
    char p[24]; u32 wl; u8 *w = (u8 *)p_scratch(&wl);
    if (src_size < 0 || wl < GXC_HDR + 2187u) return;
    for (int i = 0; i < GXC_HDR; i++) w[i] = 0;
    w[0] = 'N'; w[1] = 'V'; w[2] = 'G'; w[3] = 'X'; w[4] = '3'; w[5] = 1; w[6] = (u8)base;
    w[7] = (u8)(vlog ? 1 : 0); w[12] = 1;   /* bit0: TITLE mentioned V-Log; hd[12]=1: metadata format with this flag */
    w[8] = (u8)(u32)src_size; w[9] = (u8)((u32)src_size >> 8); w[10] = (u8)((u32)src_size >> 16); w[11] = (u8)((u32)src_size >> 24);
    for (int i = 0; i < 2187; i++) w[GXC_HDR + i] = tab[i];
    cb_path(p, name);
    p_file_write_all(p, w, GXC_HDR + 2187u);
}
volatile int cube_rc[MAXCUBE]; static int cube_preview_only;
/* b114: no card .cube is ever parsed during the bring-up (that is what left the camera black with NOVA.RUN stuck at
 * "starting"; the background stepper in the main loop does the same conversion on a path that has never crashed). */
static int boot_phase;
static void cube_cache_reset(void) { for (int i = 0; i < CUBE_CACHE; i++) { cb_ok[i] = 0; cb_idx[i] = -1; cb_base[i] = 0; } cb_rr = 0; for (int i = 0; i < MAXCUBE; i++) { cube_title_vlog[i] = 0; cb_fail[i] = 0; } }
/* b149: fills at most one slot per call, and it covers EVERY cube on the card (the old loop stopped at the first six).
 * A slot is filled from the card's .GXC when the file has been converted before -- a 2 KB read, not a parse -- and only
 * a cube that has never been converted pays for the text, then writes its .GXC so it never pays again. */
static void cube_cache_step(void)
{
    extern int nova_fs_ok(void);
    static u32 last; u32 t = p_ticks();                                     /* b149: one cube per 1.5 s at most. Without the
                                                                             * gap the loop below ran back to back on every frame
                                                                             * and a card with eight cubes stalled eight times in a
                                                                             * row right after start-up. */
    if (last && (u32)(t - last) < 1500u) return;
    if (!nova_fs_ok()) return;
    last = t ? t : 1;
    for (int c = 0; c < n_cubes; c++) {
        int idx = first_cube + c;
        if (cb_fail[c] || cb_find(idx, 0) >= 0) continue;
        { char path[24], title[64]; u32 wl; void *w = p_scratch(&wl); int sz = -1, rc;
          if (wl < 2560u + GXC_HDR + 2187u) return;                        /* the band buffer must hold the work area, the
                                                                            * table at its tail AND cb_store's 2.2 KB header
                                                                            * block at its head without them overlapping */
          cube_path(path, cube_names[c]); title[0] = 0;
          if (!p_fopen(path)) { sz = p_fsize(); p_fclose(); }
          u8 *tab = (u8 *)w + (wl - 2560u);                                /* table in the band buffer's tail (no BSS) */
          if (cb_load(cube_names[c], 0, sz, tab)) { rc = CUBE_OK; if (cb_last_vlog) cube_title_vlog[c] = 1; }
          else {
              rc = cube_convert(path, tab, 0, w, wl - 2560u, title);
              if (rc == CUBE_OK) { title[63] = 0; int tv = has_vlog(title); if (tv) cube_title_vlog[c] = 1; cb_store(cube_names[c], 0, sz, tab, tv); }
          }
          cube_rc[c] = rc;
          if (rc == CUBE_OK) cb_put(idx, 0, tab); else cb_fail[c] = 1;
          return; }
    }
}
/* b460: one-click pre-conversion of the card's a:\LUTS\*.cube files to their 9x9x9
 * .GXC sidecar cache.  The conversion itself is the existing fixed-point cube_convert();
 * this only adds a batch state machine, progress for a small app screen, a verification
 * read-back (cb_load), and skip of an already-valid cache.  Files already converted are
 * counted as skipped/OK.  Polling is driven from feat_tick(), paused while recording or
 * while the card is busy; all work still uses the renderer's scratch buffer. */
static int cube_batch_total, cube_batch_done, cube_batch_ok, cube_batch_skip, cube_batch_fail;
static char cube_batch_name[CUBE_NAME_LEN];
static char cube_batch_fail_names[4][CUBE_NAME_LEN];
static int cube_batch_fail_rcs[4];
static int cube_batch_fail_n;
static char cube_batch_first_new[CUBE_NAME_LEN];
static u32 cube_batch_last;
static unsigned short cube_batch_used;
static int cube_batch_changed;
static int cube_batch_rescan_pending;
int feat_cube_count(void) { return n_cubes; }
int feat_cube_pending_count(void) { return n_cubes; }
int feat_cube_first_fail(char *dst, int cap, int *rc)
{
    if (cube_batch_fail_n <= 0) return 0;
    int i = 0; if (dst && cap > 0) { while (i < cap - 1 && cube_batch_fail_names[0][i]) { dst[i] = cube_batch_fail_names[0][i]; i++; } dst[i] = 0; }
    if (rc) *rc = cube_batch_fail_rcs[0];
    return 1;
}
const char *feat_cube_first_new(void) { return cube_batch_first_new; }
int feat_cube_fail_count(void) { return cube_batch_fail_n; }
int feat_cube_fail_at(int n, char *dst, int cap, int *rc)
{
    if (n < 0 || n >= cube_batch_fail_n) return 0;
    int i = 0; if (dst && cap > 0) { while (i < cap - 1 && cube_batch_fail_names[n][i]) { dst[i] = cube_batch_fail_names[n][i]; i++; } dst[i] = 0; }
    if (rc) *rc = cube_batch_fail_rcs[n];
    return 1;
}
static void cube_batch_fail_note(int rc)
{
    if (cube_batch_fail_n >= 4) return;
    int k = 0; while (k < CUBE_NAME_LEN - 1 && cube_batch_name[k]) { cube_batch_fail_names[cube_batch_fail_n][k] = cube_batch_name[k]; k++; }
    cube_batch_fail_names[cube_batch_fail_n][k] = 0; cube_batch_fail_rcs[cube_batch_fail_n] = rc; cube_batch_fail_n++;
}
int feat_cube_take_rescan_pending(void)
{
    if (!cube_batch_rescan_pending) return 0;
    cube_batch_rescan_pending = 0;
    luts_rescan_card(1);
    return 1;
}
int feat_cube_batch_active(void) { return cube_batch_active; }
const char *feat_cube_batch_name(void) { return cube_batch_name; }
void feat_cube_batch_progress(int *done, int *total, int *ok, int *skip, int *fail)
{
    if (done) *done = cube_batch_done;
    if (total) *total = cube_batch_total;
    if (ok) *ok = cube_batch_ok;
    if (skip) *skip = cube_batch_skip;
    if (fail) *fail = cube_batch_fail;
}
/* write one 9x9x9 table as LUTnn.GX3 and read it back */
static int gx3_store(int no, const char *name, const u8 *tab, u8 *w)
{
    char p[] = "a:\\LUT00.GX3";
    p[6] = (char)('0' + no / 10); p[7] = (char)('0' + no % 10);
    for (int i = 0; i < 16; i++) w[i] = 0;
    w[0] = 'G'; w[1] = 'X'; w[2] = '3'; w[3] = 'L'; w[4] = 1; w[5] = 0;
    for (int i = 0; i < 10 && name[i]; i++) w[6 + i] = (u8)name[i];
    for (int i = 0; i < 2187; i++) w[16 + i] = tab[i];
    if (p_file_write_all(p, w, 2203) != 2203) { p_file_remove(p); return 0; }
    if (p_fopen(p)) { p_file_remove(p); return 0; }
    int ok = p_fsize() == 2203;
    u8 hd[16];
    if (ok) { if (p_fread(hd, 16) != 16) ok = 0; else if (hd[0] != 'G' || hd[1] != 'X' || hd[2] != '3' || hd[3] != 'L') ok = 0; }
    if (ok) { if (p_fread(w + 16, 2187) != 2187) ok = 0; else for (int i = 0; i < 2187; i++) if (w[16 + i] != tab[i]) { ok = 0; break; } }
    p_fclose();
    if (!ok) p_file_remove(p);
    return ok;
}
int feat_cube_batch_start(void)
{
    if (cube_batch_active) return 0;
    if (n_cubes <= 0) return 0;
    feat_look_flush_now();                         /* commit a queued LUT choice before conversion renumbers the list */
    cube_batch_active = 1;
    cube_batch_total = n_cubes;                 /* merged pool: try GX3, overflow stays .cube */
    cube_batch_done = cube_batch_ok = cube_batch_skip = cube_batch_fail = 0;
    cube_batch_name[0] = 0; cube_batch_last = 0; cube_batch_used = 0; cube_batch_changed = 0; cube_batch_rescan_pending = 0;
    cube_batch_fail_names[0][0] = 0; cube_batch_fail_n = 0;
    cube_batch_first_new[0] = 0;
    for (int g = 0; g < 16 && first_gx3 + g < first_cube; g++) {
        int no = user_lut_no[g]; if (no >= 1 && no <= 16) cube_batch_used |= (unsigned short)(1u << (no - 1));
    }
    return 1;
}
void feat_cube_batch_poll(void)
{
    extern int nova_fs_ok(void);
    if (!cube_batch_active) return;
    u32 t = p_ticks();
    /* Import pacing: the old fixed 300 ms gap added 24 s for 80 files on top of conversion itself.
     * 60 ms still yields to rendering/card service between files, but no longer makes a batch feel stuck. */
    if (cube_batch_last && (u32)(t - cube_batch_last) < 60u) return;
    if (p_recording() || !nova_fs_ok()) return;
    cube_batch_last = t ? t : 1;
    if (cube_batch_done >= cube_batch_total || cube_batch_done >= n_cubes) { cube_batch_active = 0; return; }
    int c = cube_batch_done;
    { char name[CUBE_NAME_LEN]; int k = 0; while (k < CUBE_NAME_LEN - 1 && cube_names[c][k]) { name[k] = cube_names[c][k]; k++; } name[k] = 0;
      k = 0; while (k < CUBE_NAME_LEN - 1 && name[k]) { cube_batch_name[k] = name[k]; k++; } cube_batch_name[k] = 0;
      /* The GX3 header has room for ten characters; the old code wrote the full 8.3 name ("FUJIBLUE.CUB"), so the
       * converted file was called "FUJIBLUE.C". That broke the before/after name match used to keep the running LUT
       * and made the importer unable to focus its own new entry. Use the 8-character basename, exactly what the cube
       * list showed before conversion. */
      char base[CUBE_NAME_LEN]; int bn = 0; while (bn < 8 && name[bn] && name[bn] != '.') { base[bn] = name[bn]; bn++; } base[bn] = 0;
      char path[24], title[64]; u32 wl; void *w = p_scratch(&wl);
      if (wl < 2560u + GXC_HDR + 2187u) { cube_batch_fail++; cube_batch_done++;
          cube_batch_fail_note(CUBE_E_WORK);
          return; }
      cube_path(path, name); title[0] = 0;
      int sz = -1;
      if (!p_fopen(path)) { sz = p_fsize(); p_fclose(); }
      u8 *tab = (u8 *)w + (wl - 2560u);
      int had_cache = sz >= 0 && cb_load(name, 0, sz, tab);
      if (had_cache && cb_last_vlog) cube_title_vlog[c] = 1;
      int rc = CUBE_OK;
      if (sz < 0) rc = CUBE_E_OPEN;
      else if (!had_cache) {
          rc = cube_convert(path, tab, 0, w, wl - 2560u, title);
          if (rc == CUBE_OK) { title[63] = 0; if (has_vlog(title)) cube_title_vlog[c] = 1; }
      }
      if (rc != CUBE_OK) {
          cube_batch_fail++; cube_rc[c] = rc; cb_fail[c] = 1;
          cube_batch_fail_note(rc);
      } else {
          int slot = 0;
          for (int no = 1; no <= 16; no++) if (!(cube_batch_used & (1u << (no - 1)))) { slot = no; break; }
          if (slot) {
              int ok = gx3_store(slot, base, tab, (u8 *)w);
              int rem = ok ? p_file_remove(path) : -1;
              if (ok && rem == 0) {
                  cube_batch_used |= (unsigned short)(1u << (slot - 1)); cube_batch_changed = 1; cube_batch_ok++;
                  if (!cube_batch_first_new[0]) { int k2 = 0; while (k2 < 10 && base[k2]) { cube_batch_first_new[k2] = base[k2]; k2++; } cube_batch_first_new[k2] = 0; }
                  /* The V-Log input hint used to live only in the .cube filename/TITLE and vanished with the source file.
                   * Store it explicitly for the new LUTnn.GX3 so the default base survives the rescan and a reboot. */
                  { char gk[] = "LUT00.GX3"; gk[3] = (char)('0' + slot / 10); gk[4] = (char)('0' + slot % 10);
                    /* Always write the new file's base; an old V-Log flag in a reused slot must not stick to a
                     * camera-style import.  (V-Log hint comes from the name, the cached TITLE bit, or the fresh TITLE.) */
                    base_store(gk, (has_vlog(name) || has_vlog(title) || cube_title_vlog[c]) ? 1 : 0); }
                  cb_path(path, name); p_file_remove(path);                 /* source converted: drop its old .GXC */
                  cube_rc[c] = CUBE_OK; cb_fail[c] = 0;
              } else {
                  if (ok) { char gp[] = "a:\\LUT00.GX3"; gp[6] = (char)('0' + slot / 10); gp[7] = (char)('0' + slot % 10); p_file_remove(gp); }
                  cube_batch_fail++; cube_rc[c] = CUBE_E_READ; cb_fail[c] = 1;
                  cube_batch_fail_note(CUBE_E_READ);
              }
          } else {
              if (!had_cache) cb_store(name, 0, sz, tab, has_vlog(name) || has_vlog(title) || cube_title_vlog[c]);
              if (had_cache || cb_load(name, 0, sz, tab)) { cube_batch_skip++; cube_rc[c] = CUBE_OK; cb_fail[c] = 0; }
              else { cube_batch_fail++; cube_rc[c] = CUBE_E_READ; cb_fail[c] = 1;
                  cube_batch_fail_note(CUBE_E_READ); }
          }
      }
      cube_batch_done++;
      if (cube_batch_done >= cube_batch_total) {
          cube_batch_active = 0;
          if (cube_batch_changed) { cube_batch_changed = 0; cube_batch_rescan_pending = 1; }
      }
    }
}
/* b461/b464: free LUTxx.GX3 slots.  The batch now merges the GX3 and .cube
 * pools: it fills free GX3 slots first, then leaves the rest as .cube. */
int feat_cube_conv_limit(void)
{
    int gx3 = first_cube - first_gx3;
    int lim = 16 - (gx3 > 0 ? gx3 : 0);
    return lim > 0 ? lim : 0;
}
/* Card LUT management (LUTxx.GX3 and \LUTS\*.cube); used by the Live LUT
 * "manage card LUTs" app.  Deleting rescans and preserves the active LUT
 * when another file with its name still exists. */
int feat_card_lut_count(void) { int n = n_luts - first_gx3; return n > 0 ? n : 0; }
int feat_card_lut_limit(void) { return CARD_LUT_MAX; }
int feat_card_lut_at(int n) { int i = first_gx3 + n; return i >= 0 && i < n_luts ? i : -1; }
int feat_card_lut_is_cube(int idx) { return idx >= first_cube && idx - first_cube < n_cubes; }
int feat_card_lut_delete(int idx)
{
    if (idx < first_gx3 || idx >= n_luts) return -1;
    feat_look_flush_now();                         /* make cfg.lut authoritative before this index disappears */
    if (cfg.lut == idx + 1) feat_lut_select(0);
    int rc = -1;
    if (idx >= first_cube && idx - first_cube < n_cubes) {
        char p[24]; const char *name = cube_names[idx - first_cube];
        cube_path(p, name); rc = p_file_remove(p);
        cb_path(p, name); p_file_remove(p);                            /* its .GXC sidecar */
    } else if (idx - first_gx3 < 16) {
        int no = user_lut_no[idx - first_gx3];
        char p[] = "a:\\LUT00.GX3";
        p[6] = (char)('0' + no / 10); p[7] = (char)('0' + no % 10);
        rc = p_file_remove(p);
    }
    luts_rescan_card(1);
    return rc == 0 ? 0 : -1;
}
/* any LUT as a 9x9x9 table: pack, built-in, .GX3 file or .cube file (also used by the menu's preview) */
int feat_lut_table(int idx, u8 *dst)
{
    u8 *rec = lut_rec; u8 hd[8]; int ok = 0;
    if (idx < 0 || idx >= n_luts) return 0;
    { int s = cb_find(idx, 0); if (s >= 0) { up6(dst, cb_tab(s)); return 1; } }   /* b149: any LUT, any index -- card
                                                                    * .cube, card .GX3 or pack entry, all from one pool */
    if (idx >= first_cube && idx - first_cube < n_cubes) {              /* a .cube file: from the cache, else converted once */
        int c = idx - first_cube, sz = -1, rc;
        if (boot_phase) return 0;                                        /* b114: never parse during the bring-up */
        if (cube_preview_only) return 0;                                 /* the menu preview never parses (lag on the camera) */
        if (cb_fail[c]) return 0;                                        /* b149: a broken file fails fast, not once per switch */
        char path[24], title[64]; title[0] = 0; u32 wl; void *cube_work = p_scratch(&wl); cube_path(path, cube_names[c]);
        if (!p_fopen(path)) { sz = p_fsize(); p_fclose(); }
        if (cb_load(cube_names[c], 0, sz, dst)) { rc = CUBE_OK; if (cb_last_vlog && c < MAXCUBE) cube_title_vlog[c] = 1; }
        else { title[63] = 0; rc = cube_convert(path, dst, 0, cube_work, wl, title);
               if (rc == CUBE_OK) { title[63] = 0; int tv = has_vlog(title); if (tv && c < MAXCUBE) cube_title_vlog[c] = 1; cb_store(cube_names[c], 0, sz, dst, tv); } }
        if (c < MAXCUBE) cube_rc[c] = rc;
        if (rc == CUBE_OK) cb_put(idx, 0, dst);                          /* b113: keep what was just parsed */
        else if (c < MAXCUBE) cb_fail[c] = 1;
        return rc == CUBE_OK;
    }
    if (idx >= n_pack_luts && idx < first_gx3) { const u8 *t = vlog_lut[idx - n_pack_luts]; for (int i = 0; i < 2187; i++) dst[i] = t[i]; return 1; }
    if (idx >= first_gx3) {                                              /* a single .GX3 file */
        static char path[] = "a:\\LUT00.GX3"; int no = user_lut_no[idx - first_gx3]; path[6] = (char)('0' + no / 10); path[7] = (char)('0' + no % 10);
        if (p_fopen(path)) return 0;
        ok = p_fread(hd, 8) == 8 && p_fread(hd, 8) == 8 && p_fread(dst, 2187) == 2187; p_fclose();
        if (ok) cb_put(idx, 0, dst);
        return ok;
    }
    if (p_fopen(LUT_PATH)) return 0;
    if (!p_fseek(8u + (u32)idx * LUT_REC + 24u)) { p_fr_site = 5u; ok = p_fread(dst, 2187) == 2187; p_fclose(); if (ok) cb_put(idx, 0, dst); return ok; }   /* build 2: one seek, one read */
    if (p_fread(hd, 8) == 8) { ok = 1; for (int i = 0; i <= idx; i++) if (p_fread(rec, LUT_REC) != LUT_REC) { ok = 0; break; }
        if (ok) for (int i = 0; i < 2187; i++) dst[i] = rec[24 + i]; }
    p_fclose();
    if (ok) cb_put(idx, 0, dst);
    return ok;
}
/* ---- LUT films (build 2): a shelf film = Standard-derived neutral base (Standard tone record on every style row,
 * Standard colour family) + a film-emulation 3D LUT from NOVALUTS.BIN (Rec.709 in, the camera's own processed output),
 * blended toward the identity by Strength. The camera has ONE 3D LUT, so a film and a user Live LUT with base "Camera
 * style" are composed into one table at load time: T = userLUT(film(x)) (the film is the look, the Real Time LUT goes
 * on top, as a Lumix user expects); a V-Log-base Live LUT replaces the film (unchanged). The pack index in looks.c is
 * checked against the record name; a different NOVALUTS.BIN is searched by name. */
static u8 film_tab[2187] FAR, comp_tab[2187] FAR;
static int film_key = -1, film_ok;                    /* film_key = look * 8 + variant of film_tab */
int feat_film_lut_index(int lk, int var)              /* pack index of film lk (variant var, 0 = canonical); -1 none, -2 missing */
{
    if (lk <= 0 || lk > n_looks) return -1;
    const look *L = &looks[lk - 1]; if (L->lut < 0) return -1;
    int idx = L->lut, shift = 0;
    if (!(idx < n_pack_luts && L->lutname && name19(lut_name[idx], L->lutname))) {
        idx = -2; for (int i = 0; L->lutname && i < n_pack_luts; i++) if (name19(lut_name[i], L->lutname)) { idx = i; break; }
        if (idx < 0) return -2;
        shift = 1;                                     /* another pack: variants unreliable */
    }
    if (var > 0 && var <= L->nvar && !shift && L->var[var - 1] >= 0 && L->var[var - 1] < n_pack_luts) idx = L->var[var - 1];
    return idx;
}
int feat_film_is_lut(int lk) { return lk > 0 && lk <= n_looks && looks[lk - 1].lut >= 0; }
int feat_film_nvar(int lk) { return lk > 0 && lk <= n_looks ? looks[lk - 1].nvar : 0; }
const char *feat_film_var_name(int lk, int var) { int i = feat_film_lut_index(lk, var); return i >= 0 ? lut_name[i] : "-"; }
/* the film's table (variant var) at 100 %: for the detail screen's previews too; 1 = ok */
int feat_film_table(int lk, int var, u8 *dst) { int i = feat_film_lut_index(lk, var); return i >= 0 && feat_lut_table(i, dst); }
/* b223: four of the film tables are kept whole, so flicking the shelf between films that were already shown does not
 * read the card again. film_tab alone was one slot: a step A -> B -> A re-fetched A, and once the 12-entry .cube pool
 * happened to be filled with Live LUT tables (browsing the LUT list evicts everything else) that fetch was a card read:
 * open NOVALUTS.BIN, seek to the record, 2,187 bytes, ~20-40 ms in the middle of a dial sweep. 4 x 2,187 B live in the
 * unused tail of the FAR segment (NOLOAD, so it costs nothing in the image and nothing in BSS); the keys stay in BSS and
 * start at 0, which no key can be (key = look * 8 + variant >= 8). */
#define FILM_CACHE 18                             /* v4.5: 16 -> 18; two extra entries use the FAR tail */
static u8 film_cache[FILM_CACHE][1641] FAR;
static short fc_key[FILM_CACHE];                           /* look * 8 + variant, 0 = free */
static unsigned fc_rr;
static int film_load(int lk, int var)
{
    int key = lk * 8 + var; if (key == film_key) return film_ok;
    for (int s = 0; s < FILM_CACHE; s++) if (fc_key[s] == (short)key) {
        up6(film_tab, film_cache[s]); film_key = key; film_ok = 1; return 1; }
    film_key = key; film_ok = feat_film_table(lk, var, film_tab);
    if (film_ok) {
        int s = -1;
        for (int i = 0; i < FILM_CACHE && s < 0; i++) if (!fc_key[i]) s = i;
        if (s < 0) { s = (int)fc_rr; fc_rr = (fc_rr + 1u) % FILM_CACHE; }
        pk6(film_cache[s], film_tab); fc_key[s] = (short)key;
    }
    return film_ok;
}
static int lutfilm_active(void) { return cfg.look > 0 && cfg.look <= n_looks && looks[cfg.look - 1].lut >= 0 && film_ok && film_key == cfg.look * 8 + cfg.film_var; }
/* tone of a LUT film for the curve previews: LUT( tune( Standard(x) ) ), Q14 in and out; tab = the film's table, s = strength */
int feat_film_curve_y(const u8 *tab, int s, int x)
{
    knots k; rec_decode(rec_standard, &k); int y = knots_at(&k, x);
    if (tone_active()) y = tune(y);
    if (y < 0) y = 0; if (y > 16384) y = 16384;
    int c16 = y * 255 / 1024;                          /* 8-bit code in Q4 */
    int a = c16 >> 4, f = c16 & 15, l0 = lut9_luma_q4(tab, a), l1 = lut9_luma_q4(tab, a < 255 ? a + 1 : 255);
    int out16 = (l0 * (16 - f) + l1 * f) >> 4;         /* Q4 code */
    out16 = c16 + (out16 - c16) * s / 100;
    return out16 * 1024 / 255;
}
/* ---- Real Time LUT model (Lumix S5 II / S9): a Live LUT = LUT + BASE + OPACITY ----
 * Base "Camera style" (pack and built-in LUTs are Rec.709 LUTs): the table goes on top of whatever Photo Style or film is
 * selected. Base "V-Log L" (default for card LUTs, a:\LUTS\*.CUB and LUTnn.GX3, as on Lumix cameras; per file in
 * NOVA.CFG): NOVA installs the V-Log L record on every style row (pstyle) and sends the composition T(node) =
 * userLUT(lift(node)) to the hardware, because the record outputs V-Log without its 12.5 % black lift while the user's
 * LUT expects real V-Log code: lift = Y' = 32 + 0.875 Y, Cb/Cr' = 128 + 0.875 (Cb/Cr - 128) (8-bit units). Opacity
 * (ui_lut_strength) blends the composed table towards "base only": the plain lift table for V-Log, identity otherwise.
 * Loading a film while a V-Log-base LUT is on replaces the base (the LUT goes off, as on Lumix when the Photo Style
 * changes); switching the LUT off puts the previous film back. */
#define MAXBASE 32
static char base_name[MAXBASE][CUBE_NAME_LEN]; static u8 base_val[MAXBASE]; static int n_base;
/* v4: an ordinary film and a camera-style Live LUT can run together (feat_apply_engine composes film -> LUT into the
 * single hardware table); V-Log films keep their companion LUT and a V-Log-base LUT still replaces a normal film. */
static int auto_look, auto_lut;                             /* b334: set while a V-Log film's companion LUT runs */
static int lut_before;                                      /* the user's LUT before a V-Log film took over */
int feat_lut_is_card(int idx) { return idx >= first_gx3 && idx < n_luts; }
static void card_name(int idx, char *d)          /* file name as stored in NOVA.CFG */
{
    if (idx >= first_cube && idx - first_cube < n_cubes) { const char *q = cube_names[idx - first_cube]; int k = 0; for (; q[k] && k < CUBE_NAME_LEN - 1; k++) d[k] = q[k]; d[k] = 0; return; }
    int no = user_lut_no[idx - first_gx3]; d[0] = 'L'; d[1] = 'U'; d[2] = 'T'; d[3] = (char)('0' + no / 10); d[4] = (char)('0' + no % 10); d[5] = '.'; d[6] = 'G'; d[7] = 'X'; d[8] = '3'; d[9] = 0;
}
static int name_eq(const char *a, const char *b) { while (*a && (*a | 32) == (*b | 32)) a++, b++; return !*a && !*b; }
/* b24 (D.24): on the camera a Rec.709 creative .cube (SUPERIA, TEALORNG) looked flat: card LUTs defaulted to base V-Log,
 * i.e. the cube was sampled at the V-Log-lifted points although the camera feeds it its normal (Photo Style) picture.
 * Default now: camera style, unless the file name contains VLOG / V-LOG / V709 / VLG, or its TITLE line mentions V-Log
 * (known after its first conversion). The per-LUT base switch is unchanged and still stored in NOVA.CFG. */
static int has_vlog(const char *t)
{
    for (int i = 0; t[i]; i++) {
        char a = (char)(t[i] | 0x20), b = (char)(t[i + 1] | 0x20);
        if (a == 'v' && (b == 'l' || ((t[i + 1] == '-' || t[i + 1] == ' ' || t[i + 1] == '_') && (t[i + 2] | 0x20) == 'l')) && t[i + 1]) {
            const char *q = t + i + (b == 'l' ? 1 : 2);
            if (((q[1] | 0x20) == 'o' && (q[2] | 0x20) == 'g') || (q[1] | 0x20) == 'g') return 1; }
        if (a == 'v' && t[i + 1] == '7' && t[i + 2] == '0' && t[i + 3] == '9') return 1;
    }
    return 0;
}
static int card_vlog_hint(int idx, const char *name)
{
    if (has_vlog(name)) return 1;
    if (idx >= first_gx3 && idx < first_cube && has_vlog(lut_name[idx])) return 1;   /* converted GX3 header */
    if (idx >= first_cube && idx - first_cube < n_cubes && cube_title_vlog[idx - first_cube]) return 1;
    return 0;
}
int feat_lut_base(int idx)                       /* 1 = V-Log L, 0 = camera style */
{
    if (!feat_lut_is_card(idx)) return 0;
    char n[CUBE_NAME_LEN]; card_name(idx, n);
    for (int i = 0; i < n_base; i++) if (name_eq(base_name[i], n)) return base_val[i];
    return card_vlog_hint(idx, n);                /* b24: default = camera style unless the name / TITLE says V-Log */
}
static void base_store(const char *n, int v)
{
    int i = 0; while (i < n_base && !name_eq(base_name[i], n)) i++;
    if (i == n_base) { if (n_base >= MAXBASE) return; n_base++; }
    int k = 0; for (; n[k] && k < CUBE_NAME_LEN - 1; k++) base_name[i][k] = n[k]; base_name[i][k] = 0; base_val[i] = (u8)(v ? 1 : 0);
}
static void base_prune(void)
{
    /* Base overrides are keyed by file name (LUTnn.GX3 / NAME.CUB).  A delete, or replacing a GX3 slot with another
     * cube, must not leave the old V-Log flag to be applied to the new table.  Drop records for absent files; an import
     * that reuses a slot overwrites the entry explicitly.  This also keeps MAXBASE from filling with dead names. */
    for (int i = n_base - 1; i >= 0; i--) {
        int found = 0;
        for (int k = 0; k < n_luts && !found; k++) if (feat_lut_is_card(k)) {
            char nm[CUBE_NAME_LEN]; card_name(k, nm);
            if (name_eq(base_name[i], nm)) found = 1;
        }
        if (!found) {
            for (int j = i; j + 1 < n_base; j++) {
                for (int k = 0; k < CUBE_NAME_LEN; k++) base_name[j][k] = base_name[j + 1][k];
                base_val[j] = base_val[j + 1];
            }
            n_base--;
        }
    }
}
static int lut_vbase(void) { return cfg.lut > 0 && cfg.lut <= n_luts && feat_lut_base(cfg.lut - 1); }
/* bilinear-in-each-axis (trilinear) sample of a 9x9x9 table at 8-bit YCbCr (y, cb, cr) given in Q8 */
static int lat(int v8q, int *f)                  /* lattice cell of a Q8 8-bit value: nodes at 0,32,..,224,255 */
{
    if (v8q >= 224 << 8) { *f = ((v8q - (224 << 8)) * 256 / 31) >> 8; if (*f > 256) *f = 256; return 7; }
    if (v8q < 0) { *f = 0; return 0; }
    *f = (v8q & ((32 << 8) - 1)) >> 5; return v8q >> 13;
}
static void resample_lift(const u8 *src, u8 *dst)   /* dst(node) = src(lift(node)), integer trilinear */
{
    for (int iy = 0, i = 0; iy < 9; iy++) for (int ib = 0; ib < 9; ib++) for (int ir = 0; ir < 9; ir++, i += 3) {
        int y = iy * 32 > 255 ? 255 : iy * 32, cb = ib * 32 > 255 ? 255 : ib * 32, cr = ir * 32 > 255 ? 255 : ir * 32;
        int fy, fb, fr, ky = lat((32 << 8) + y * 224, &fy), kb = lat((128 << 8) + (cb - 128) * 224, &fb), kr = lat((128 << 8) + (cr - 128) * 224, &fr);
        for (int c = 0; c < 3; c++) { int acc = 0;
            for (int a = 0; a < 2; a++) for (int b = 0; b < 2; b++) for (int d = 0; d < 2; d++) {
                int w = (a ? fy : 256 - fy) * (b ? fb : 256 - fb) * (d ? fr : 256 - fr);                /* <= 2^24 */
                if (w) acc += w * src[(((ky + a) * 9 + kb + b) * 9 + kr + d) * 3 + c]; }                 /* <= 63 * 2^24 < 2^31 */
            dst[i + c] = (u8)((acc + (1 << 23)) >> 24); }
    }
}
/* the table that goes to the hardware for LUT idx before opacity: base applied (V-Log: composed with the lift) */
int feat_lut_hw_table(int idx, u8 *dst)
{
    int vb = feat_lut_base(idx);
    if (vb && idx >= first_cube && idx - first_cube < n_cubes && !cube_preview_only) {   /* .cube: sampled at the lifted points directly (not in the preview) */
        int c = idx - first_cube, s = cb_find(idx, 1), sz = -1, rc;
        if (s >= 0) { up6(dst, cb_tab(s)); return 1; }               /* b149: a V-Log table has its own slot -- before
                                                                          * this every switch to a V-Log cube (and any
                                                                          * whose name says VLOG) re-parsed the file */
        if (boot_phase) return 0;                                        /* b114: same rule as feat_lut_table */
        if (cb_fail[c]) return 0;                                        /* b149: a broken file fails fast */
        char path[24], title[64]; title[0] = 0; u32 wl; void *cube_work = p_scratch(&wl); cube_path(path, cube_names[c]);
        if (!p_fopen(path)) { sz = p_fsize(); p_fclose(); }
        if (cb_load(cube_names[c], 1, sz, dst)) { rc = CUBE_OK; if (cb_last_vlog && c < MAXCUBE) cube_title_vlog[c] = 1; }
        else { title[63] = 0; rc = cube_convert(path, dst, CUBE_VLOG_LIFT, cube_work, wl, title);
               if (rc == CUBE_OK) { title[63] = 0; int tv = has_vlog(title); if (tv && c < MAXCUBE) cube_title_vlog[c] = 1; cb_store(cube_names[c], 1, sz, dst, tv); } }
        cube_rc[c] = rc;
        if (rc == CUBE_OK) cb_put(idx, 1, dst); else cb_fail[c] = 1;
        return rc == CUBE_OK;
    }
    if (!vb) return feat_lut_table(idx, dst);
    { int s = cb_find(idx, 1); if (s >= 0) { up6(dst, cb_tab(s)); return 1; } }
    u32 wl; u8 *raw = (u8 *)p_scratch(&wl);                              /* the band buffer: free between menu frames */
    if (!feat_lut_table(idx, raw)) return 0;
    resample_lift(raw, dst);
    cb_put(idx, 1, dst);
    return 1;
}
static int lut_loaded_base = -1;
static int lut_load(int idx)
{
    int vb = feat_lut_base(idx);
    if (idx == lut_loaded && vb == lut_loaded_base) return 1;
    int ok = feat_lut_hw_table(idx, lut_tab); lut_loaded = ok ? idx : -1; lut_loaded_base = vb; return ok;
}
/* Live LUT opacity (ui_lut_strength, 0..100, menu.h): blend the table towards "base only" before packing. With the flags
 * byte 0x07 the hardware outputs node values absolutely, so "camera style" is the absolute identity: node (iy, icb, icr)
 * = {8*iy, 8*icb, 8*icr} clipped to 63 (lut3d.h); "V-Log" is the plain lift table. Integer maths only. */
static u8 lut_mix[2187] FAR;
static void lut_blend(const u8 *src, u8 *dst, int s, int vbase)
{
    if (s < 0) s = 0; if (s > 100) s = 100;
    const u8 *lift = vlog_lut[VLOG_LIFT];
    for (int iy = 0, i = 0; iy < 9; iy++) for (int ib = 0; ib < 9; ib++) for (int ir = 0; ir < 9; ir++, i += 3) {
        int id[3] = { iy * 8 > 63 ? 63 : iy * 8, ib * 8 > 63 ? 63 : ib * 8, ir * 8 > 63 ? 63 : ir * 8 };
        for (int c = 0; c < 3; c++) { int t = vbase ? lift[i + c] : id[c], v = t + ((int)src[i + c] - t) * s / 100; dst[i + c] = (u8)(v < 0 ? 0 : v > 63 ? 63 : v); }
    }
}
/* the menu's preview: composed table at the current opacity (returns the base: the menu then feeds the chart through
 * the V-Log curve first) */
int feat_lut_preview(int idx, u8 *dst)
{
    cube_preview_only = 1; int ok = feat_lut_hw_table(idx, dst); cube_preview_only = 0;
    if (!ok) return -1;
    int vb = feat_lut_base(idx); lut_blend(dst, dst, ui_lut_strength, vb); return vb;   /* element-wise: in place is fine */
}
/* v4.72: preview lookahead.  The compact film/LUT preview steps read one table from the card the first time each item
 * is reached (NOVALUTS.BIN record / LUTnn.GX3, ~7-40 ms on the camera) -- the visible hitch while flicking.  menu.c
 * calls these from an idle frame (a short delay after the last cursor step, no look apply pending) for the next/previous rows, so the
 * table is already in the enlarged cb pool when the key arrives.  Return: 2 = was already cached, 1 = fetched now,
 * 0 = skipped/failed.  Never parse a .cube or build a V-Log base here (that belongs to the real switch). */
int feat_preview_warm_lut(int idx)
{
    if (idx < 0 || idx >= n_luts) return 0;
    if (cb_find(idx, 0) >= 0) return 2;
    if (idx >= n_pack_luts && idx < first_gx3) return 2;   /* built-in V-Log tables: in the image, no card read */
    if (feat_card_lut_is_cube(idx) || feat_lut_base(idx)) return 0;
    if (!feat_lut_table(idx, lut_rec)) return 0;
    return cb_find(idx, 0) >= 0 ? 1 : 2;      /* built-in V-Log tables are copied in RAM, no card read */
}
int feat_preview_warm_film(int lk)
{
    if (lk <= 0 || lk > look_count()) return 0;
    int var = lk < MAX_TUNE ? ltune[lk].var : 0;
    int idx = feat_film_lut_index(lk, var);
    if (idx < 0) return 0;
    if (cb_find(idx, 0) >= 0) return 2;
    if (!feat_lut_table(idx, lut_rec)) return 0;
    return cb_find(idx, 0) >= 0 ? 1 : 2;
}
/* select a Live LUT (1-based, 0 = off) with the base rules above; also used for the base switch of a card LUT */
void feat_lut_select(int lut1)
{
    int was = lut_vbase(), old = cfg.lut;
    int want = lut1 < 0 || lut1 > n_luts ? 0 : lut1;
    /* Turning the companion of a running V-Log film off must not leave the film displaying flat log without its
     * correction table.  Save the film's tune, unload it to camera style and put back the user's previous LUT (if it
     * still exists) or plain camera style -- the same picture the user had before loading the V-Log film. */
    if (auto_look && auto_look == cfg.look && old && old == auto_lut && want == 0) {
        int back = lut_before; lut_before = 0;
        ltune_save(cfg.look);
        feat_film_loading();                          /* clears cfg.lut, resets film_var */
        cfg.look = 0; auto_look = 0; auto_lut = 0;
        ltune_to_cfg(&ltune[0]);
        cfg.lut = (back > 0 && back <= n_luts) ? back : 0;
        feat_apply_look();
        return;
    }
    cfg.lut = want;
    int now = lut_vbase();
    /* b110: one Live LUT straight to another whose V-Log base is the same -- the one thing a LUT switch actually changes
     * is the 9x9x9 table. Every Photo Style row, every colour family and the film state come out of feat_apply_look()
     * exactly as they already were, after 45 rows restored (180 register writes) and all 9 family records re-read
     * (1400+ register reads) -- that is the stall felt while flicking through the list. lut_load() first, so a broken
     * file still takes the long path and gets its proper "could not read that LUT" handling. */
    /* The fast table swap is only valid for two independent Live LUTs. With a V-Log film its companion is a pack LUT
     * (base 0), so picking any camera-style LUT used to take this path and leave the film and the new LUT stacked,
     * violating the b334 film/LUT exclusion; the film must be unloaded first. */
    /* v4.5: the same table-only swap is valid while a non-V-Log film is loaded and both old and new LUTs are
     * camera-style (base 0).  A film change re-installs tone/family/base state; a LUT change does not, so the
     * expensive 45-row + 9-family restore in feat_apply_look() is pure overhead for film + Live LUT stacking. */
    int film_fast = base_sig_ok && film_ok && film_key == cfg.look * 8 + cfg.film_var &&
                    cfg.look > 0 && cfg.look <= look_count() && !auto_look && was == 0 && now == 0 &&
                    feat_vlog_companion(cfg.look) < 0;
    int table_only = old > 0 && cfg.lut > 0 && ((!cfg.look && !auto_look && was == now) || (film_fast && was == 0 && now == 0));
    if (table_only && lut_load(cfg.lut - 1)) { feat_apply_engine(); return; }   /* v4.47: rows/families are byte-identical on this path; the engine plan alone re-colours the next frame */
    /* v4 stacking: an ordinary film + a camera-style Live LUT compose (film first, LUT on top) in feat_apply_engine.
     * Only two combinations still unload the film:
     *   - a V-Log film whose companion is being replaced by another LUT (the companion is the film's log correction);
     *   - a V-Log-base LUT selected while an ordinary film runs (it needs log input, so it replaces the film). */
    if (cfg.lut > 0 && cfg.look > 0) {
        int comp = feat_vlog_companion(cfg.look);
        int conflict = comp >= 0 ? !(cfg.lut == n_pack_luts + comp + 1) : (lut_vbase() != 0);
        if (conflict) {
            /* The outgoing film's tune must be saved before clearing cfg.look, and the LUT/no-film working copy must
             * be restored so the LUT does not silently inherit the film's grain/tone/mixer edits. */
            ltune_save(cfg.look); ltune_to_cfg(&ltune[0]);
            cfg.look = 0; auto_look = 0; auto_lut = 0; lut_before = 0;
        }
    }
    feat_apply_look();                                                                /* curve + colour, then the engine plan */
}
void feat_lut_set_base(int idx, int vlog)
{
    if (!feat_lut_is_card(idx)) return;
    int active = cfg.lut == idx + 1; char n[CUBE_NAME_LEN]; card_name(idx, n);
    if (active) feat_lut_select(0);
    base_store(n, vlog);
    if (active) feat_lut_select(idx + 1);
}
/* feat_film_loading() clears the working cfg.lut (and resets film_var / grain_session).  v4's feat_look_set() saves
 * the user's camera-style LUT in keep_lut and restores it after this call, so an ordinary film + LUT compose instead
 * of clearing each other; V-Log films keep their companion logic. */
const u8 *feat_vlog_preview(void) { return vlog_preview; }
void feat_film_loading(void) { if (cfg.lut) cfg.lut = 0; grain_session = 1; cfg.film_var = 0; }
/* b194: switch the loaded film, keeping each film's own fine-tune. The outgoing film's tune is stored first (so the
 * variant feat_film_loading() resets belongs to the outgoing film and is not lost), then the incoming film's is installed.
 * A V-Log LUT keeps the film stashed with its tune still in the working copy: save it back to its own slot, not ltune[0]. */
void feat_look_set(int f)
{
    if (f == cfg.look) return;
    int out = cfg.look;
    /* v4: a normal film can now carry the user's camera-style Live LUT on top (composed into the single hardware
     * table).  Keep that user LUT across film switches and when the film is unloaded; V-Log films keep their
     * companion-LUT logic, and a V-Log-base LUT still replaces a normal film (it needs log input). */
    int keep_lut = (!auto_look && (f == 0 || feat_vlog_companion(f) < 0) && !lut_vbase()) ? cfg.lut : 0;
    /* Save the outgoing film's tune (including V-Log films -- auto_look is only their companion LUT, not an excuse to
     * drop the film's edits).  When no film is loaded, the working copy is the LUT/no-film tune: keep it in ltune[0]
     * so it can come back when a film is later unloaded or replaced by a Live LUT. */
    if (out > 0) ltune_save(out);
    else ltune_from_cfg(&ltune[0]);
    if (f > 0 && feat_vlog_companion(f) >= 0) {
        if (!auto_look) lut_before = cfg.lut;         /* keep the user's LUT across V-Log films */
    } else if (f == 0 && auto_look) {
        /* Unloading a running V-Log film returns to camera style; keep lut_before so companion_lut() can put the
         * user's previous LUT back, just like turning the companion off from the LUT page. */
    } else {
        lut_before = 0;                              /* ordinary films keep a camera-style LUT via keep_lut; clear only the companion bookkeeping */
    }
    feat_film_loading();                                          /* Live LUT off, film_var reset (installed back below) */
    cfg.look = f;
    if (keep_lut) cfg.lut = keep_lut;                             /* restore the user's camera-style LUT for stacking */
    if (f > 0) ltune_load(f); else ltune_to_cfg(&ltune[0]);
}
/* V-Log L films load their companion LUT automatically (built-in tables, vlogluts.h): "V-Log L" -> V-Gamut,
 * "V-Log L (709 colour)" -> black lift; look files from the card whose name starts with "VLogL" -> lift (V-Gamut if the
 * name contains "VG"). The user's own LUT choice is put back when a film without a companion is loaded. */
static int pfx(const char *s, const char *w) { while (*w) if (*s++ != *w++) return 0; return 1; }
static int has_sub(const char *s, const char *w) { for (; *s; s++) if (pfx(s, w)) return 1; return 0; }
int feat_vlog_companion(int lk)
{
    if (lk <= 0 || lk > look_count()) return -1;
    const char *n = look_get(lk)->name;
    if (lk <= n_looks) { if (pfx(n, "V-Log L (709")) return VLOG_LIFT; if (pfx(n, "V-Log L") && !n[7]) return VLOG_VGO; return -1; }
    if (pfx(n, "VLogL")) return has_sub(n, "VG") ? VLOG_VGO : VLOG_LIFT;
    return -1;
}
static void companion_lut(void)
{
    int comp = feat_vlog_companion(cfg.look);
    if (comp >= 0) {
        if (auto_look != cfg.look) {                                     /* a V-Log film was just loaded */
            if (!auto_look && cfg.lut > 0 && cfg.lut != n_pack_luts + comp + 1) lut_before = cfg.lut;   /* not the companion itself */
            cfg.lut = n_pack_luts + comp + 1; auto_lut = cfg.lut; auto_look = cfg.look;
        }                                                                /* same film again (tuning): leave the LUT as it is */
    } else if (auto_look) {
        /* feat_film_loading() has already cleared cfg.lut, so do not gate the restore on cfg.lut == auto_lut.  When a
         * V-Log film is unloaded to camera style, lut_before still holds the user's previous LUT; when another film
         * replaced it, feat_look_set() set lut_before = 0, so this is a no-op. */
        cfg.lut = (lut_before > 0 && lut_before <= n_luts) ? lut_before : 0; auto_look = 0; auto_lut = 0;
    }
}
/* ---------- image-processing engine (Live LUT / film / tone / WB / texture) ---------- */
static const u8 NR_LEVELS[4] = { 0, 4, 8, 12 };   /* four explicit NR indices: below menu, menu -2 / +2, menu maximum */
void feat_apply_engine(void)
{
    lut_load_note = 0;
    int want_lut = cfg.lut > 0 && cfg.lut <= n_luts;
    int have_look = cfg.look > 0 && cfg.look <= look_count();
    int fine = fine_active();
    int want_tone = fine && cfg.live && (have_look || tone_active()), want_sat = fine && cfg.live && cfg.look_sat;
    /* b443: Enhance detail/sharpness is a Video-section setting and only takes effect in the
     * Creative Video position (video_guard, which holds across an open menu); it works without
     * a film/Live LUT and while the fine-tune effects are off. */
    /* Four-level sharpening: 0 Weakest (-5), 1 Default (body untouched, no engine override),
     * 2 Strong (+5), 3 Max (beyond menu). Plan stores cfg+1 so 0 stays "no override". */
    int want_tex = video_guard && cfg.texture >= 0 && cfg.texture <= 3 && cfg.texture != 1;
    int want_ssharp = !video_guard && cfg.still_sharp >= 0 && cfg.still_sharp <= 3 && cfg.still_sharp != 1;
    /* Index 1 (NR 4) is the camera's own default. The four-level UI may show it as an explicit choice, but the live
     * pipeline must leave the camera alone then, exactly like the smooth b527 pack: overriding NR on every preview
     * apply added needless register work and was one of the differences from that build. */
    int want_nr = !video_guard && cfg.nr_mode >= 0 && cfg.nr_mode <= 3 && cfg.nr_mode != 1;
    int want_vnr = video_guard && cfg.video_nr >= 0 && cfg.video_nr <= 3 && cfg.video_nr != 1;
    if (video_guard && want_lut && (lut_loaded != cfg.lut - 1 || lut_loaded_base != feat_lut_base(cfg.lut - 1))) {
        /* A LUT picked from Off / after a base change in the Creative Video position used to be silently skipped here
         * while cfg.lut and the UI stayed ON.  Load the selected table now (as the same-base fast path already does);
         * only a real load failure turns it off and reports it. */
        if (!lut_load(cfg.lut - 1)) { want_lut = 0; cfg.lut = 0; lut_load_note = 1; set_status("Could not read that LUT (file missing or not a 3D .cube)"); }
    }
    if (want_lut && !lut_load(cfg.lut - 1)) { want_lut = 0; cfg.lut = 0; lut_load_note = 1; set_status("Could not read that LUT (file missing or not a 3D .cube)"); }
    fine = fine_active();
    if (!fine) { want_tone = 0; want_sat = 0; }
    int want_film = lutfilm_active() && !lut_vbase();
    /* v4: a shelf film and the user's camera-style Live LUT can run together.  The camera has one 3D LUT stage, so
     * compose them into one table: film at its Strength first, then the user's LUT at its opacity (identity base) on
     * top -- the same order the upstream build documented as T = userLUT(film(x)).  V-Log-base LUTs never reach this
     * branch (want_film requires !lut_vbase()); they still replace the film.  The old b334 "film wins" rule made
     * film + LUT impossible and is superseded by the user's request. */
    /* b128: the tone flag is the only field where a shelf film and a Live LUT differ in the plan, and the camera renders
     * a loaded film in pure grey (every film at its own grey level, so the curves do reach the picture) while a Live LUT
     * with the same kind of table stays in colour. The film's curve is already installed into every Photo Style row by
     * feat_apply_look, so the engine does not need the tone stage to carry it: leave it off for a film. */
    if (want_film) want_tone = 0;
    int fab = 0, fgm = 0;
    if (want_film && cfg.look <= n_looks) {
        film_wb_of(cfg.look, &fab, &fgm);
        fab = (fab * cfg.look_strength + (fab >= 0 ? 50 : -50)) / 100;
        fgm = (fgm * cfg.look_strength + (fgm >= 0 ? 50 : -50)) / 100;
    }
    int ab = fab + wb_shift_ab; if (ab < -15) ab = -15; if (ab > 15) ab = 15;
    int gm = fgm + wb_shift_gm; if (gm < -15) gm = -15; if (gm > 15) gm = 15;
    int want_wb = fine && (ab != 0 || gm != 0);
    if (!want_lut && !want_film && !want_tone && !want_sat && !want_tex && !want_ssharp && !want_wb && !want_nr && !want_vnr) { NOVA_DMB(); cur_plan = 0; p_ip_hook(0); return; }
    plan *p = plan_alloc(); if (!p) return;
    /* b135: back to 0x05, the value every ROM mode uses. 7 was tried because it should be the "absolute Y/Cb/Cr"
     * setting, and with it the shelf films came out pure grey -- Y clearly taken from the film table (each film a
     * different grey) while the chroma never arrived. 5 is what the camera itself puts in this byte for its own
     * tables, and it is what the build before the LUT dedup used (b117 = colour on hardware). Test 5 first. */
    p->lut_on = (u8)(want_lut || want_film); p->lut_flags = 5; p->tone_on = (u8)want_tone; p->sat_on = (u8)want_sat;
    p->texture = (u8)(want_tex ? cfg.texture + 1 : 0);
    p->still_sharp = (u8)(want_ssharp ? cfg.still_sharp + 1 : 0);
    p->nr_idx = (u8)(want_nr ? NR_LEVELS[cfg.nr_mode] : 0xff);
    p->video_nr = (u8)(want_vnr ? NR_LEVELS[cfg.video_nr] : 0xff);
    p->wb_on = (u8)want_wb; p->wb_r = (short)(100 + 2 * ab - gm); p->wb_g = (short)(100 + gm); p->wb_b = (short)(100 - 2 * ab - gm);
    p->sat = 100 + cfg.look_sat;
    if (want_tone) { g_tune = tone_active(); rec_blend(rec_standard, have_look ? look_get(cfg.look)->rec : rec_standard, have_look ? cfg.look_strength : 0, p->rec); g_tune = 0; }
    if (want_film) {                                                      /* film at its strength, then the camera-style LUT on top */
        lut9_strength(film_tab, comp_tab, cfg.look_strength);
        if (want_lut) { lut_blend(lut_tab, lut_mix, ui_lut_strength, 0); lut9_compose(comp_tab, lut_mix, comp_tab); }
        lut3d_pack(p->packed, comp_tab); p->serial = ++lut_serial;
    } else if (want_lut) { lut_blend(lut_tab, lut_mix, ui_lut_strength, lut_vbase()); lut3d_pack(p->packed, lut_mix); p->serial = ++lut_serial; }
    NOVA_DMB(); cur_plan = p;                /* publish only after the whole plan is complete */
    if (!p_ip_hook(1)) { NOVA_DMB(); cur_plan = 0; set_status("Image-engine hook site not as expected: live features off"); }
}
/* the table the camera gets now (film + Live LUT composed), for previews and the tests; 1 = a table is active */
int feat_hw_table(u8 *dst)
{
    const plan *p = cur_plan; if (!p || !p->lut_on) return 0;
    if (lutfilm_active() && !lut_vbase()) { for (int i = 0; i < 2187; i++) dst[i] = comp_tab[i]; return 1; }
    for (int i = 0; i < 2187; i++) dst[i] = lut_mix[i]; return 1;
}
/* ---------- camera UI theme (theme.c): recolours the camera's own menus through its palette copies and re-points button
 * plates and tab icons to flat versions read from the card (THEME_UI.BIN). Data only, restored exactly when switched off. ---------- */
/* ---------- native integration ---------- */
void feat_apply_native(void)
{
    int r = p_cinelike(cfg.cinelike);
    if (cfg.cinelike && r < 0) { static char m[64] = "Could not add Cinelike to the camera menu (code -0)"; m[49] = (char)('0' + (-r) % 10); cfg.cinelike = 0; set_status(m); }   /* b20: code shown (native.c cinelike_enable) */
    else { int nm = pstyle_names_enable(cfg.cinelike);                 /* the firmware's own "Cinelike D" / "Cinelike V" strings and icons */
        set_status(cfg.cinelike ? (nm < 0 ? "Cinelike D / V added to Photo Style (names not available)" : "Cinelike D / V added to Photo Style") : "Photo Style menu back to stock"); }
    if (p_touch_enable(cfg.touch) < 0) { cfg.touch = 0; set_status("Touch hook site not as expected"); }
}
/* ---------- HUD elements ----------
 * Every live-view overlay is a HUD element (hud.c, wired up in ovl.c): a small sprite that the present hook composites
 * into the firmware's frames in free areas only. The functions below draw one element's content with the gfx renderer
 * into the current target (g_target on the element's sprite), in LOCAL coordinates (0,0 = top left of the sprite);
 * ovl.c converts the result to the OSD word format. Also used by host/sim.c for previews. */
static char note_txt[80]; static u32 note_until;
static u32 prog_done_t;
static u32 prog_seen_seq, prog_seen_t;
/* Called when the grain configuration changes: cancel any progress value
 * left by an interrupted or superseded shot so the centre bar cannot stay on screen. */
static void feat_progress_reset(void)
{
    nova_g9_reset_progress();
    prog_done_t = 0;
    prog_seen_seq = 0;
    prog_seen_t = 0;
}
void feat_note(const char *m, u32 ms) { int i = 0; if (m == status && status_short[0]) m = status_short;   /* b125: the chip gets the short form */
    while (m[i] && i < 78) { note_txt[i] = m[i]; i++; } note_txt[i] = 0; note_until = p_ticks() + (ms < 1200 ? 1200 : ms); if (!note_until) note_until = 1; }
/* ---------- start-up indicator (phase 3): cfg.splash 0 Off, 1 LED, 2 Screen, 3 LED + Screen (default) ----------
 * Screen: the HUD chip (the only way NOVA draws while the firmware owns the screen) shows "NOVA" with three progress dots
 * while NOVA brings itself up (HUD, settings, hooks, features), then a check mark "NOVA ready" for 2.5 s, then it fades out
 * (0.5 s) and is gone. LED: indicator_set 0x243c2e id 1 = the top status lamp (b18, verified on the camera): short blinks
 * while NOVA initialises, on for 0.6 s when it is done, then the previous state is put back. Nothing is shown while NOVA
 * waits for the camera (its settings are not read yet, so "Off" could not be honoured) and nothing in a skipped start. */
#define BC_READY_MS 2500
#define BC_FADE_MS 500
static int bc_state, bc_steps; static u32 bc_t0;          /* 0 none, 1 progress, 2 ready (+ fade) */
/* b19: on the camera the HUD composes nothing until its hook is live (bring-up, ~5 s after power-on), and the b18 chip
 * window (600..3700 ms after INIT) was over before the first composed frame. The chip now waits for the compositor:
 * "starting" only while presents are being composed; "ready" timed from the first composed present after RUNNING
 * (at most BC_WAIT_MS of waiting: a HUD that never composes, e.g. a start in playback, shows no chip at all). */
#define BC_WAIT_MS 3000
static u32 bc_p0, bc_run;
static int bc_hud_live(void) { return hud_installed() && hud_get_stats()->presents != bc_p0; }
static int led_on, led_prev = -1, led_phase; static u32 led_t0, led_until;
volatile u32 led_log[4];                                   /* calls, last state, restores, (emu) */
static void led_set(int on)
{
    /* b18: the TOP status lamp is indicator id 1 (verified on the camera, 21 Nov 2026); id 0 gives no visible light while
     * id 1 has priority, id 2 is not driven (front lamp candidate). 0x243bd0 state array 0x1d7ce21: [0..3] lamp states,
     * [4] saved id-0 state, [5] id-1 override flag; id 1 non-zero saves and clears id 0, id 1 = 0 restores it. */
    if (led_prev < 0) { int pv = p_peek8(0x1d7ce21 + 1); led_prev = pv <= 5 ? pv : 0; }   /* the firmware's cached state of id 1 */
    p_call(0x243c2eu | 1, 1, on ? 1u : (u32)led_prev, 0, 0); led_on = on; led_log[0]++; led_log[1] = (u32)on;
}
static void led_restore(void) { if (led_prev >= 0) { p_call(0x243c2eu | 1, 1, (u32)led_prev, 0, 0); led_log[2]++; } led_on = 0; led_prev = -1; led_phase = 0; }
static int ind_led(void) { return cfg.splash == 1 || cfg.splash == 3; }
static int ind_screen(void) { return cfg.splash >= 2; }
void boot_led(int stage)
{
    u32 now = p_ticks();
    if (stage == NB_INIT) { bc_state = 1; bc_steps = 0; bc_t0 = now; bc_p0 = hud_get_stats()->presents; return; }        /* settings are not loaded yet: the mode is decided at the first step */
    if (stage == NB_RUNNING) {
        bc_steps = 3; bc_state = 2; bc_t0 = 0; bc_run = now;
        if (ind_led()) { led_set(1); led_phase = 3; led_t0 = now; }   /* b18: 3 blinks + 0.8 s on, timed from NOVA's main loop */
        return;
    }
}
void boot_progress(int step)                               /* fw.c nova_bringup: 1 HUD + settings, 2 hooks, 3 features */
{
    bc_steps = step;
    if (step == 1 && ind_led()) { led_phase = 1; led_t0 = p_ticks(); }
}
void boot_led_tick(u32 now)
{
    if (led_phase == 1) { int on = ((now - led_t0) % 500) < 120; if (on != led_on) led_set(on); }   /* blink while initialising */
    else if (led_phase == 2 && (int)(now - led_until) >= 0) led_restore();
    else if (led_phase == 3) {            /* b18: on hardware the bring-up blinks never showed: boot_led_tick only runs in the
                                             90 ms boot_pump windows while the bring-up works for seconds. The visible
                                             sequence is now played after it, from the main loop (ticks every 16-30 ms):
                                             3 x (150 ms on, 150 ms off), then on for 800 ms, then the previous state. */
        u32 t = now - led_t0; int on = t < 900 ? (t % 300) < 150 : 1;
        if (t >= 1700) led_restore(); else if (on != led_on) led_set(on);
    }
}
void feat_splash(u32 now) { (void)now; }                     /* the start-up chip is the indicator now (boot_led) */
int feat_boot_chip_pending(void) { return bc_state && ind_screen(); }   /* b19: keeps the HUD installed while the chip waits for it */
int feat_boot_chip(int *kind, int *alpha)                  /* 0 = nothing; kind 5 progress (alpha = animation phase), 6 ready */
{
    if (!bc_state || !ind_screen()) return 0;
    u32 now = p_ticks();
    if (bc_state == 1) { if (!bc_hud_live()) return 0; *kind = 5; *alpha = (int)((now / 120) % 6); return 1; }
    if (!bc_t0) {                                          /* ready: wait for a composing HUD, at most BC_WAIT_MS */
        if (bc_hud_live()) bc_t0 = now ? now : 1;
        else { if (now - bc_run >= BC_WAIT_MS) bc_state = 0; return 0; }
    }
    u32 el = now - bc_t0;
    if (el >= BC_READY_MS + BC_FADE_MS) { bc_state = 0; return 0; }
    *kind = 6; *alpha = el <= BC_READY_MS ? 255 : 255 - (int)((el - BC_READY_MS) * 255 / BC_FADE_MS);
    *alpha &= ~15; return 1;                               /* 16 fade steps: each one redraws the chip once */
}
/* chip text: start-up message, then messages while the menu is closed, then the active look */
int feat_sscan_text(char *b);
int feat_chip_text(char *b)
{
    u32 now = p_ticks(); b[0] = 0;
    { int k, a; if (feat_boot_chip(&k, &a)) {
        if (k == 5) { s_cat(b, tr("NOVA")); b[4] = (char)('0' + bc_steps); b[5] = (char)('a' + a); b[6] = 0; return 5; }   /* hidden chars: redraw per step / frame */
        s_cat(b, tr("NOVA ready"));                        /* the HUD chip slot is 176 px wide: no room for a hint */
        return 6 | (a << 8); } }
    if (nova_g9_progress > 0) {
        /* If a render was interrupted (half-press, playback, shot change), the
         * worker stops updating progress before reaching 100.  Do not let that
         * partial value own the HUD forever: clear it after a stale interval. */
        if (nova_g9_progress_seq != prog_seen_seq) {
            prog_seen_seq = nova_g9_progress_seq;
            prog_seen_t = now ? now : 1;
        } else if (nova_g9_progress < 100 && now - prog_seen_t >= 2500u) {
            nova_g9_reset_progress();                       /* also invalidates an in-flight worker */
            prog_seen_seq = 0;
            prog_seen_t = 0;
            prog_done_t = 0;
        }
        if (nova_g9_progress >= 100) {
            if (!prog_done_t) prog_done_t = now ? now : 1;
            else if (now - prog_done_t >= 600u) { nova_g9_reset_progress(); prog_done_t = 0; }
        } else if (nova_g9_progress > 0) {
            prog_done_t = 0;
        }
        if (nova_g9_progress > 0) {
            int pp = nova_g9_progress; if (pp > 100) pp = 100;   /* b521: already quantised to 10% by the worker */
            fmt_int(b, pp); s_cat(b, "%"); return 7;
        }
    } else {
        prog_done_t = 0;
        prog_seen_seq = 0;
        prog_seen_t = 0;
    }
    if (note_until && (int)(now - note_until) < 0) { s_cat(b, note_txt); return 3; }
    note_until = 0;
    if (cfg.hud && cfg.sscan) { feat_sscan_text(b); if (cfg.look) { s_cat(b, " · "); s_cat(b, look_get(cfg.look)->name); } return 1; }   /* Synchro Scan first: the camera shows the standard Tv */
    int show_look = cfg.look != 0;
    int show_lut = cfg.lut > 0 && cfg.lut <= n_luts;
    if (cfg.hud && (show_look || show_lut || (fine_active() && tone_active()))) {
        s_cat(b, show_look ? look_get(cfg.look)->name : ((fine_active() && tone_active()) ? "Tone" : "")); if (show_look && fine_active() && tone_active()) s_cat(b, tr(" +tone"));
    if (show_lut) { if (b[0]) s_cat(b, " · "); s_cat(b, tr("LUT ")); s_cat(b, feat_lut_display_name(cfg.lut - 1)); }
        /* b180: the 29:59 switch used to append "  ·  no limit" here. Once switched on it stayed for ever, so a
         * photo screen carried a video-only state -- and it pushed the LUT name out of the 176 px chip.
         * limit_changed() still confirms the switch for a few seconds when it is toggled. */
        return 1;
    }
    return 0;
}
static void chip_alpha(int w, int h, int a)               /* fade: scale the alpha of every pixel of the chip sprite */
{
    int y0, y1; g_clip(0, 0, w, h); if (!g_rows(&y0, &y1)) return;
    for (int y = y0; y < y1; y++) { u32 *r = g_row(y); for (int x = 0; x < w; x++) { u32 c = r[x], al = (c >> 24) * (u32)a / 255; r[x] = (c & 0xffffff) | al << 24; } }
}
/* b179: the tail of a status message after its next " · " separator, 0 if there is none left.
 * The chip holds 144 px of text: "LUT Kodak Portra 160 NC" is 172 px in F_SMALL and 141 in F_XS, while
 * "film  ·  LUT name" is 347 px -- so the informative end (the LUT name) is what has to survive. */
static const char *chip_after_sep(const char *s)
{
    static const char SEP[] = " · ";   /* compact: Tungsten 800 + LUT 5207 fits the 144 px chip with both names */
    for (; *s; s++) { int i = 0; while (SEP[i] && s[i] == SEP[i]) i++; if (!SEP[i]) return s + i; }
    return 0;
}
void feat_draw_chip(int w, int h, const char *b, int kind)
{
    g_clear(0); g_clip(0, 0, w, h);
    int y = (h - 24) / 2, k = kind & 0xff;
    if (k == 5) {                                          /* NOVA  ● ● ○  starting */
        int steps = b[4] - '0', ph = b[5] - 'a', tx = 12;
        const char *st = tr("starting"); int sw = g_text_w(&F_XS, st), tw = 12 + g_textb_w(&F_SM, "NOVA", 48) + 10 + 3 * 13 + 6 + sw + 12;
        if (tw > w) { tw -= sw + 6; st = ""; }                 /* a long translation: the dots alone */
        int ox = (w - tw) / 2; tx += ox;                      /* b19: centred in the slot (the slot is at top centre) */
        g_rrect(ox, y, tw, 24, 12, RGBA(16,16,19,235)); g_rframe(ox, y, tw, 24, 12, 1, ALPHA(T.accent, 110));
    tx += g_textb(&F_SM, tx, y + 17, "NOVA", RGB(255,255,255), 48) + 10;
        for (int i = 0; i < 3; i++) { int cx = (tx + 4 + i * 13) << 8, cy = (y + 12) << 8;
            if (i < steps) g_disc(cx, cy, 4 << 8, T.accent);
            else if (i == steps) { int pulse = ph < 3 ? ph : 6 - ph; g_disc(cx, cy, (3 << 8) + pulse * 48, ALPHA(T.accent, 110 + pulse * 45)); }
            else g_ring(cx, cy, 4 << 8, 1 << 8, T.dim); }
    tx += 3 * 13 + 6; g_text(&F_XS, tx, y + 4, st, RGB(255,255,255));
        g_noclip(); return;
    }
    if (k == 6) {                                          /* ✓ NOVA ready · hold MENU, then fading out */
        int a = (kind >> 8) & 0xff, tw = 34 + g_text_w(&F_SMALL, b) + 12; if (tw > w) tw = w;
        int ox = (w - tw) / 2;                                /* b19: centred in the slot */
        g_rrect(ox, y, tw, 24, 12, RGBA(16,16,19,235));
        g_disc((ox + 14) << 8, (y + 12) << 8, 8 << 8, T.ok);
        g_line8((ox + 10) << 8, (y + 12) << 8, (ox + 13) << 8, (y + 15) << 8, 2 << 8, RGB(10,30,16)); g_line8((ox + 13) << 8, (y + 15) << 8, (ox + 18) << 8, (y + 9) << 8, 2 << 8, RGB(10,30,16));
    g_textb_fit(&F_SMALL, ox + 30, y + 18, b, RGB(255,255,255), 0, w - ox - 30 - 8);
        if (a < 255) chip_alpha(w, h, a);
        g_noclip(); return;
    }
    if (k == 7) {                                          /* progress is drawn only by ovl.c's single center bar */
        g_noclip(); return;
        int p = nova_g9_progress; if (p < 0) p = 0; else if (p > 100) p = 100;
        int ox = 1, ow = w - 2, oh = 24;
        g_rrect(ox, y, ow, oh, 2, RGB(236,236,236));
        g_rframe(ox, y, ow, oh, 2, 1, RGB(120,120,120));
        int bx = ox + 3, by = y + 4, bw = ow - 6, bh = 16;
        g_rrect(bx, by, bw, bh, 1, RGB(250,250,250));
        int n = 14, gap = 2, blockw = (bw - (n - 1) * gap) / n;
        if (blockw < 2) blockw = 2;
        int lit = (p * n + 99) / 100; if (lit > n) lit = n;
        for (int i = 0; i < lit; i++) {
            int x = bx + i * (blockw + gap);
            g_rrect(x, by + 1, blockw, bh - 2, 1, RGB(0,96,0));
            g_rrect(x + 1, by + 2, blockw - 2, bh - 4, 1, RGB(32,178,32));
            g_rrect(x + 1, by + 2, blockw - 2, 4, 1, RGB(130,235,130));
        }
        g_noclip(); return;
    }
    int tx = 24, avail = w - tx - 8;
    const char *s = b; const font *f = &F_SMALL;
    /* b179: keep the whole name when it fits at all. F_SMALL first (no change for short text), then F_XS
     * (one size down), then the longest trailing part after a separator. Only if even "LUT name" does not
     * fit does g_textb_fit cut it with an ellipsis. */
    if (g_textb_w(&F_SMALL, s, 0) > avail) {
        f = &F_XS;
        while (g_textb_w(f, s, 0) > avail) { const char *q = chip_after_sep(s); if (!q) break; s = q; }
    }
    int tw = g_textb_w(f, s, 0) + 36; if (tw > w) tw = w;
    g_rrect(0, y, tw, 24, 12, RGBA(16,16,19,kind == 2 ? 235 : 215));
    g_rrect(8, y + 8, 8, 8, 4, kind == 3 ? T.warn : T.accent);
    g_textb_fit(f, tx, y + 18, s, RGB(255,255,255), 0, avail);
    g_noclip();
}
/* v4.49: the note on the live-view ("home") screen used to go through the 176 px CHIP, so every longer message ended
 * in an ellipsis.  ovl.c lends the 720x48 band buffer to HUD sprites while the menu is closed; the note gets a
 * 640x48 banner there (fixed x=72, y=120, forced so native OSD cannot suppress it).  Show the WHOLE text:
 *   F_SMALL one line -> F_XS one line -> F_XS two wrapped lines -> (only if even that cannot hold it) the old fit.
 * Wrapping is UTF-8 aware and prefers a space; it also handles Chinese text without spaces. */
void feat_draw_note(int w, int h, const char *text)
{
    const char *s = tr(text);
    g_clear(0); g_clip(0, 0, w, h);
    int x0 = 22, avail = w - 44;
    g_rrect(0, 2, w, h - 4, 14, RGBA(16,16,19,232));
    g_rframe(0, 2, w, h - 4, 14, 1, ALPHA(T.accent, 110));
    g_rrect(10, h / 2 - 4, 8, 8, 4, T.warn);
    if (g_textb_w(&F_SMALL, s, 0) <= avail) { g_textb(&F_SMALL, x0, (h - 20) / 2 + 16, s, RGB(255,255,255), 0); g_noclip(); return; }
    if (g_textb_w(&F_XS, s, 0) <= avail) { g_textb(&F_XS, x0, (h - 16) / 2 + 13, s, RGB(255,255,255), 0); g_noclip(); return; }
    int n = 0; while (s[n] && n < 78) n++;
    int best = -1;
    for (int i = 1; i < n; i++) {
        if (((u8)s[i] & 0xC0) == 0x80) continue;             /* only split before a UTF-8 lead byte */
        char b[80]; int m = i; while (m > 0 && s[m - 1] == ' ') m--;
        if (m <= 0 || m > 78) continue;
        for (int j = 0; j < m; j++) b[j] = s[j]; b[m] = 0;
        if (g_textb_w(&F_XS, b, 0) > avail) break;
        int q = i; while (s[q] == ' ') q++;
        char c[80]; int k = 0; while (s[q + k] && k < 78) { c[k] = s[q + k]; k++; } c[k] = 0;
        if (g_textb_w(&F_XS, c, 0) <= avail) best = i;
    }
    if (best > 0) {
        char b[80], c[80]; int m = best; while (m > 0 && s[m - 1] == ' ') m--;
        for (int j = 0; j < m; j++) b[j] = s[j]; b[m] = 0;
        int q = best; while (s[q] == ' ') q++;
        int k = 0; while (s[q + k] && k < 78) { c[k] = s[q + k]; k++; } c[k] = 0;
        g_textb(&F_XS, x0, 21, b, RGB(255,255,255), 0);
        g_textb(&F_XS, x0, 37, c, RGB(255,255,255), 0);
    } else {
        g_textb_fit(&F_XS, x0, (h - 16) / 2 + 13, s, RGB(255,255,255), 0, avail);   /* > 2 lines of 78 chars: fallback */
    }
    g_noclip();
}
/* ---------- tools ---------- */
#ifdef NOVA_TEST
void feat_screenshot(void)
{
    /* 24-bit BMP of the camera's OSD plane as currently shown (written by the platform layer on the camera) */
    extern int p_screenshot(void);
    int n = p_screenshot();
    static char b[40]; b[0] = 0; s_cat(b, n >= 0 ? "Saved NOVA" : "Screenshot failed"); if (n >= 0) { fmt_int(b + 10, n); s_cat(b, ".BMP"); }
    menu_toast(b, 1500);
}
#endif

/* ---------- settings: NOVA.CFG, saved automatically (slim phase 2) ----------
 * Every user setting of both menus is one "key=value" line (human readable; unknown keys are ignored; a value outside the
 * key's range falls back to that key's default; a damaged file means defaults). Written by NOVA's task only:
 *   - 2 s after the last change has settled (the serialised text is hashed every 500 ms; equal hash = no write),
 *   - never while a NOVA / S9 menu is open or a firmware screen is handed over, never while recording, never within 4 s
 *     of a half / full shutter press (the camera may still be writing the picture), only on the shooting screen (app 1),
 *     never in a skipped or safe start;
 *   - safely: the text goes to NOVA.NEW first and is read back, then NOVA.CFG is rewritten and read back, then NOVA.NEW is
 *     removed. A v2 file must end with the line "end": a cut-off file is rejected and NOVA.NEW (if valid) is used instead.
 * What is re-applied at start-up: feat_boot_apply() below. */
#define CFG_ITEMS(X) X(look,0,400) X(look_strength,0,100) X(look_sat,-100,60) X(theme,0,10) X(theme_ver,0,9) X(opacity,60,100) \
    X(t_contrast,-50,50) X(t_shadows,-50,50) X(t_highlights,-50,50) X(t_black,0,30) X(t_white,0,30) X(t_mid,-50,50) \
    X(cm_s0,-100,100) X(cm_s1,-100,100) X(cm_s2,-100,100) X(cm_s3,-100,100) X(cm_s4,-100,100) X(cm_s5,-100,100) X(cm_s6,-100,100) X(cm_s7,-100,100) \
    X(film_var,0,4) X(grain,0,4) X(grain_ver,0,1) X(lmonod,0,1) X(sscan_hz,2400,100000) X(cm_h0,-24,24) X(cm_h1,-24,24) X(cm_h2,-24,24) X(cm_h3,-24,24) X(cm_h4,-24,24) X(cm_h5,-24,24) X(cm_h6,-24,24) X(cm_h7,-24,24) \
    X(lut,0,MAXLUT) X(texture,0,3) X(still_sharp,0,3) X(nr_mode,0,3) X(video_nr,0,3) X(img_ver,0,2) X(cinelike,0,1) X(cam_accent,0,5) \
    X(vq,0,8) X(open_gate,0,1) X(c24,0,3) X(sscan,0,1) X(alc_off,0,1) X(ecm,0,1)
/* settings that are not fields of cfg: {key, variable, min, max, default} */
#define EXTRA_ITEMS(X) X(lut_strength, ui_lut_strength, 0, 100, 100) X(wb_ab, wb_shift_ab, -12, 12, 0) X(wb_gm, wb_shift_gm, -12, 12, 0) \
    X(shutter_snd, shutsnd_cfg_on, 0, 1, 0) X(shutter_slot, shutsnd_cfg_slot, 0, 4, 0) X(shutter_vol, shutsnd_cfg_vol, 0, 3, 1) \
    X(grain_chroma, g9g_cfg_chroma, 0, 1, 0) \
    X(grain_neg, g9g_cfg_amp_neg, 0, 1, 0) \
    X(hdf, g9g_cfg_hdf, 0, 3, 0) \
    X(date_stamp, g9g_cfg_stamp, 0, 2, 0) X(date_col, g9g_cfg_stamp_col, 0, 2, 0) X(date_fmt, g9g_cfg_stamp_fmt, 0, 1, 0) \
    X(hal_a3, g9g_cfg_hal_amt, 0, 2, 1) X(hal_r3, g9g_cfg_hal_range, 0, 2, 1) \
    X(hal_d3, g9g_cfg_hal_diff, 0, 2, 1) X(hal_c3, g9g_cfg_hal_col, 0, 2, 1) \
    X(halation, g9g_cfg_hal, 0, 1, 0) \
    X(peak_sens, peak_cfg_sens, 0, 5, 0) X(peak_noiso, peak_cfg_noiso, 0, 1, 1) X(peak_col, peak_cfg_color, 0, 6, 0) \
    X(level_size, level_cfg_size, 0, 2, 0) \
    X(lcdc0, cfg.lcdc[0], -50, 50, 0) X(lcdc1, cfg.lcdc[1], -50, 50, 0) X(lcdc2, cfg.lcdc[2], -50, 50, 0) \
    X(lcdc3, cfg.lcdc[3], -50, 50, 0) X(lcdc4, cfg.lcdc[4], -50, 50, 0) X(lcdc5, cfg.lcdc[5], -50, 50, 0) \
    X(lcdc6, cfg.lcdc[6], -50, 50, 0) X(lcdc7, cfg.lcdc[7], -50, 50, 0) X(lcdc8, cfg.lcdc[8], -50, 50, 0) \
    X(lcdc9, cfg.lcdc[9], -50, 50, 0) X(lcdc10, cfg.lcdc[10], -50, 50, 0) X(lcdc11, cfg.lcdc[11], -50, 50, 0) \
    X(lcdc12, cfg.lcdc[12], -50, 50, 0) X(lcdc13, cfg.lcdc[13], -50, 50, 0) X(lcdc14, cfg.lcdc[14], -50, 50, 0)
static int lcd_boot_pending; static u32 lcd_tick_t;
static int boot_ui_pending;                 /* v4.68: saved level size / peaking boost not yet applied on the shooting screen */
/* b184: favourites. Four maps of 30 bits = 120 films (the shelf carries 82 at most); a bit is never written
 * above 2^30 so the value stays a positive int in NOVA.CFG. Cleared by feat_defaults(). */
#define FAV_PER 30
#define FAV_MAX (FAV_PER * 4)
static int fav_bits[4];
int feat_fav(int f) { return f >= 1 && f <= FAV_MAX && ((fav_bits[(f - 1) / FAV_PER] >> ((f - 1) % FAV_PER)) & 1); }
void feat_fav_toggle(int f) { if (f >= 1 && f <= FAV_MAX) fav_bits[(f - 1) / FAV_PER] ^= 1 << ((f - 1) % FAV_PER); }
static config cfg_def;                                    /* the defaults, for out-of-range values */
/* b475: the menu's modified-dot asks for the built-in default of any page setting.
 * Config fields come from cfg_def (filled in feat_defaults before the EXTRA defaults
 * are written); the non-config settings are the EXTRA_ITEMS defaults. */
int feat_default_value(const int *ptr, int *found)
{
    if (found) *found = 0;
    if (!ptr) return 0;
    const char *p = (const char *)ptr, *a = (const char *)&cfg, *b = a + sizeof cfg;
    if (p >= a && p < b && ((p - a) % (int)sizeof(int)) == 0) {
        if (found) *found = 1;
        return ((const int *)&cfg_def)[(p - a) / (int)sizeof(int)];
    }
#define X(k, var, lo, hi, def) if (ptr == &var) { if (found) *found = 1; return def; }
    EXTRA_ITEMS(X)
#undef X
    return 0;
}
void feat_defaults(void)
{
    p_memset(&cfg, 0, sizeof cfg);
    p_memset(fav_bits, 0, sizeof fav_bits);
    for (int i = 0; i < MAX_TUNE; i++) p_memcpy(&ltune[i], &LTUNE_DEF, sizeof LTUNE_DEF);      /* b194: per-film fine-tune */
    cfg.look_strength = 100; cfg.look_colour = 1; cfg.live = 1; auto_look = auto_lut = 0; cfg.opacity = 100; cfg.sscan_hz = 5000;
    cfg.grain = 0; cfg.grain_ver = 1;   /* explicit four-choice layout: 0 Off (default), 1 Low, 2 Standard, 3 High */
    cfg.nr_mode = 1;   /* stills NR level 1 = NR index 4 (levels 0..3 -> index 0/4/8/12) */
    cfg.video_nr = 1;  /* video NR level 1 = NR index 4; value 4 is reserved as "no override" during boot only */
    cfg.texture = 1; cfg.still_sharp = 1;   /* 1 = Default: camera's own sharpness untouched */
    cfg.img_ver = 2;   /* explicit-weakest sharp (0 Weakest .. 3 Max) + four-level NR encoding */
    cfg.touch = 1;    /* touch pass (night 4): the touch hook is installed by default (not stored in NOVA.CFG). The old
                       * Interface > Touch control switch is gone (b199): touch is always on, menu_touch_on stays 1 and
                       * the hook stays so nothing leaks to the camera */
    cfg.rec_frame2 = 1;   /* b205: Interface > "Red frame while recording" switch gone; the frame is always on (not stored
                           * in NOVA.CFG, like cfg.touch above) so a card that once saved rec_frame2=0 cannot turn it off */
    cfg.rec_limit_off = 1;   /* b206: Video > "Remove 29:59 limit" switch gone (its toggle also mis-toasted a stale film
                              * line); the limit is always patched. Not stored in NOVA.CFG, so an old rec_limit_off=0 is
                              * ignored. feat_apply_rec_limit() still reverts on a patch mismatch. */
    cfg.alc_off = 0;   /* b226: OFF for the published build -- this one pokes the camera's own setting block, and a build
                        * handed to other people must not touch their native menu (b217's rule). feat_apply_assist()
                        * returns immediately when this is 0, so not one byte is written. The author's own card keeps
                        * alc_off=1 in its NOVA.CFG, so that body is unaffected. */
    cfg.ecm = 1;       /* M exposure compensation is ON by default (dial click as in P/A/S). An explicit Off can
                        * still be saved by new-format configs (cfgreg>=4); legacy files are migrated below. */
    cfg.lang = 0;      /* b209: no language switch in the menu. cn_wanted() uses the camera
                        * language: English body -> built-in English; Chinese and every
                        * removed language -> Chinese. Not stored in NOVA.CFG. */
    cfg.open_combo = 0;   /* b213: Interface > "Open NOVA with" switch gone; NOVA always opens on a long MENU press
                           * (0 = Hold MENU). Not stored in NOVA.CFG any more, so a card that once saved 1 (Hold DISP.)
                           * or 2 (Hold Fn1) cannot move the combo. fw.c clamps the index, so the key lookup stays in range. */
    cfg.hud = 1;       /* b210: Interface > "Status chip in live view" switch gone; the look chip is always on. Not stored
                        * in NOVA.CFG any more, so a card that once saved hud=0 cannot hide it. */
    cfg.splash = 3;    /* b211: Interface > "Start-up indicator" switch gone; both the screen chip and the camera's lamp
                        * are always used (3 = LED + Screen). Not stored in NOVA.CFG any more, so a card that once saved
                        * splash=0 (or 1/2) cannot silence the start-up indicator. */
    g9p_defaults();   /* G9P */
    p_memcpy(&cfg_def, &cfg, sizeof cfg);
#define X(k, var, lo, hi, def) var = def;
    EXTRA_ITEMS(X)
#undef X
}
char nova_scratch[NOVA_SCRATCH] __attribute__((aligned(4)));
static const char CFG_PATH[] = "a:\\NOVA.CFG", NEW_PATH[] = "a:\\NOVA.NEW";
static const char CFG_HEAD[] = "# NOVA settings v2: written by NOVA automatically. One key per line; unknown keys are ignored; delete the file for the author preset; use Reset NOVA settings for defaults.\n";
static u32 fnv(const char *b, int n) { u32 h = 0x811c9dc5u; for (int i = 0; i < n; i++) h = (h ^ (u8)b[i]) * 0x01000193u; return h; }
static char *put_kv(char *p, const char *k, int v) { p = s_cat(p, k); *p++ = '='; p += fmt_int(p, v); *p++ = '\n'; *p = 0; return p; }
volatile unsigned char nova_scratch_busy_cfg, nova_scratch_busy_cam;
static int cfg_serialize(char *buf)
{
    nova_scratch_busy_cfg = 1;
    char *p = buf; *p = 0; p = s_cat(p, CFG_HEAD);
    p = s_cat(p, "cfgreg=4\n");                           /* cfgreg>=4: keep explicit ecm choice; cfgreg<4 enables M-EC */
    int lut_saved = cfg.lut; if (auto_look) cfg.lut = 0;   /* b28: the V-Log companion LUT is not a user choice */
#define X(n, lo, hi) p = put_kv(p, #n, cfg.n);
    CFG_ITEMS(X)
    G9P_CFG_ITEMS(X)   /* G9P */
#undef X
#define X(k, var, lo, hi, def) p = put_kv(p, #k, var);
    EXTRA_ITEMS(X)
#undef X
    if (cfg.lut > 0 && cfg.lut <= n_luts) { p = s_cat(p, "lutname="); p = s_cat(p, lut_name[cfg.lut - 1]); *p++ = '\n'; *p = 0; }   /* the LUT list depends on the card: found again by name */
    /* b343: the tail budget was wrong. A looktune line is up to ~162 B (30 ints of 4 chars + separators), the four
     * fav maps up to 18 B each, s9_cfg_save up to 256 B, "end\n" 4 B. The old -300 guard let a looktune line start at
     * 5843 and then wrote ~490 B more, i.e. it ran past the 6144-byte nova_scratch and into whatever .bss followed.
     * Every block now keeps room for everything that comes after it. */
    for (int i = 0; i < n_base && p < buf + NOVA_SCRATCH - 700; i++) { p = s_cat(p, "lutbase."); p = s_cat(p, base_name[i]); *p++ = '='; *p++ = (char)('0' + base_val[i]); *p++ = '\n'; *p = 0; }   /* card LUT bases */
    for (int i = 0; i < 4 && p < buf + NOVA_SCRATCH - 560; i++) if (fav_bits[i]) {   /* b184: only the maps that hold something */
        char kn[6]; kn[0] = 'f'; kn[1] = 'a'; kn[2] = 'v'; kn[3] = (char)('0' + i); kn[4] = 0; p = put_kv(p, kn, fav_bits[i]); }
    { look_tune t;                                                       /* b194: per-film fine-tune; only films whose tune differs
                                                                          * from the defaults get a line, and the current film is taken
                                                                          * from the working copy (its edits may not be in ltune[] yet) */
      for (int i = 1; i < MAX_TUNE && p < buf + NOVA_SCRATCH - 500; i++) {
          if (i == cfg.look) ltune_from_cfg(&t); else p_memcpy(&t, &ltune[i], sizeof t);
          if (ltune_eq(&t, &LTUNE_DEF)) continue;
          p = s_cat(p, "looktune."); p += fmt_int(p, i); *p++ = '=';
          const int *v = (const int *)&t;
          for (int j = 0; j < (int)(sizeof t / sizeof(int)); j++) { if (j) *p++ = ','; p += fmt_int(p, v[j]); }
          *p++ = '\n'; *p = 0;
      } }
    if (p < buf + NOVA_SCRATCH - 300) p = s9_cfg_save(p);                /* S9: options + My Menu (< 256 bytes) */
    if (p < buf + NOVA_SCRATCH - 8) p = s_cat(p, "end\n");
    cfg.lut = lut_saved;                                                /* b28 */
    nova_scratch_busy_cfg = 0;
    return (int)(p - buf);
}
static int file_hash(const char *path, u32 *h, int *len)                /* streamed: no second buffer */
{
    char b[128]; if (p_fopen(path)) return -1; u32 x = 0x811c9dc5u; int n = 0, k;
    while ((k = p_fread(b, sizeof b)) > 0) { for (int i = 0; i < k; i++) x = (x ^ (u8)b[i]) * 0x01000193u; n += k; if (k < (int)sizeof b) break; }
    p_fclose(); *h = x; *len = n; return 0;
}
static int write_verified(const char *path, const char *buf, int n)
{
    if (p_file_write_all(path, buf, (u32)n) != n) return -1;
    u32 h; int len; return file_hash(path, &h, &len) == 0 && len == n && h == fnv(buf, n) ? 0 : -2;
}
volatile u32 cfg_stats[6];                                              /* writes, write failures, skipped (equal), deferred (unsafe), loads ok, loads rejected */
extern int cfg_load_result;                                            /* defined below; read by the autosave (b161) */
static u32 as_seen, as_written, as_change_t, as_dirty_t, as_check_t, as_key_t, as_new_h; static int as_init, as_force, cfg_cut, as_new_set;
static int cfg_write_now(void)
{
    char *buf = nova_scratch; int n = cfg_serialize(buf); u32 h = fnv(buf, n);
    int bak = write_verified(NEW_PATH, buf, n);                          /* 1. the new text next to the old file */
    /* b161: the file is REMOVED and created fresh on every write. Writing into the copy that is already there ended
     * up short on the card before (NOVA.CFG without its closing "end", which the next boot then refused), so the
     * length is never trusted again. NOVA.NEW keeps a readable copy if the create then fails. */
    p_file_remove(CFG_PATH);
    int r = write_verified(CFG_PATH, buf, n);                            /* 2. the file itself */
    if (r == 0) { p_file_remove(NEW_PATH); as_new_h = 0; as_new_set = 0; as_written = h; cfg_cut = 0; cfg_stats[0]++; return 0; }   /* 3. */
    if (bak) p_file_remove(NEW_PATH);                                   /* a copy nobody will read */
    cfg_stats[1]++; return r;
}
/* b169: the write a change inside a NOVA menu gets. Only the small copy next to the old file -- creating it is one
 * operation, while cfg_write_now() has to remove and re-create NOVA.CFG (two card operations, the one that froze the
 * camera's own menu in b25). feat_load() reads NOVA.NEW first, so this copy is enough to survive a power-off; the
 * real NOVA.CFG is rewritten as soon as the menu closes or the camera sits idle with it shut. */
static int cfg_write_new(const char *buf, int n, u32 h)
{
    p_file_remove(NEW_PATH);                                            /* b161: never write into the file that is already there */
    if (write_verified(NEW_PATH, buf, n) != 0) { cfg_stats[1]++; return -1; }
    as_new_h = h; as_new_set = 1; cfg_stats[0]++; return 0;
}
static u32 as_any_t;
static int cfg_write_safe_now(int open)                                 /* the conditions of the comment above */
{
    /* b23 (F.43): the owner switched settings on and powered off with NOVA's menu still open -> nothing was saved
     * (e.g. "Remove 29:59 limit" off again after the restart). Now also written while the menu is open once no key
     * has been pressed for 4 s, and at once when the menu closes. */
    /* b162: the b26 line here was `if (open) return 0;`, and that is how a value changed inside a NOVA menu came
     * back after a power cycle: the camera is switched off with the menu still on screen, so no tick ever runs with
     * the menu closed. A menu-open write is allowed again, but only after 4 s with no key at all (the camera is idle
     * then -- what b25's freeze needed) and never while recording. */
    if (as_any_t && p_ticks() - as_any_t < (open ? 2500u : 4000u)) return 0;   /* v4.66: menu-open 1.0 -> 2.5 s idle; b169: a menu-open write only has to wait for the
                                                                              * dial hand to stop, not for four idle seconds -- that is
                                                                              * why "changed it and switched off" lost the value again */
    if (open && (nova_raw_keys() & (K_UP | K_DOWN | K_LEFT | K_RIGHT | K_DIAL))) return 0;   /* v4.23: no SD write in the middle of a hold (v4.47: the dial too) */
    if (p_recording() || p_recording_ext()) return 0;
    if (open) return 1;
    if (s9_native_active() || p_peek32(0x01d6dbd4) != 1) return 0;
    if (as_key_t && p_ticks() - as_key_t < 4000) return 0;
    return 1;
}
void feat_autosave_tick(u32 now, int open)
{
    { static u32 kv; u32 k = nova_raw_keys() & 0x03;                      /* half / full press: the camera may write a file now.
                                                                          * b161: only on the edge -- a stuck bit in the raw mask
                                                                          * used to push the 4 s window forward on every single pass,
                                                                          * so nothing was ever written */
      if (k && !kv) as_key_t = now ? now : 1; kv = k; }
    { static int was_open; static u32 ak; u32 k = nova_raw_keys();
      if ((k && !ak) || (open && !was_open)) as_any_t = now ? now : 1; ak = k;   /* b162: edge only -- a stuck raw bit
                                                                                 * pushed the idle window on forever */
      /* v4.66: opening the menu must not flush an old dirty config on the first tick (that was the hitch when the
       * grain strength had been changed earlier).  Start the quiet window now; it only writes after 2.5 s of no keys. */
      if (open && !was_open) as_change_t = now ? now : 1;
      if (was_open && !open) { as_force = 1; as_change_t = 0; } was_open = open; }   /* b23: menu closed -> save now if anything changed */
    if (!nova_running() || now - as_check_t < (open ? 250u : 500u)) return;   /* smooth b527 timing: do not serialize/hash the
                                                                                * whole config every 100 ms while previewing */
    if (nova_scratch_busy_cam) return;   /* the UI task's camera-settings restore owns nova_scratch during boot */
    as_check_t = now;
    int n = cfg_serialize(nova_scratch); u32 h = fnv(nova_scratch, n);
    if (!as_init) {                                                     /* the state right after start-up counts as saved --
                                                                         * unless the file was short or refused: then it is
                                                                         * written back once, as soon as that is safe (b161) */
        as_init = 1; as_seen = h; as_written = (cfg_cut || cfg_load_result < 0 || cfg_load_result == 2) ? (h ^ 1u) : h; if (as_written != h) as_change_t = as_dirty_t = 0;
        return; }
    if (h != as_seen) { as_seen = h; as_change_t = now; as_any_t = 0; as_key_t = 0; }   /* b169: a value that just changed is
                                                                         * not a busy camera -- clear the idle windows, otherwise
                                                                         * the dial key that changed it started a fresh 4 s wait and
                                                                         * switching off right after lost the change (b162's rule) */
    if (h == as_written) {
        as_dirty_t = 0;
        /* The current value is already in NOVA.CFG; any NOVA.NEW copy of an intermediate value is stale. Remove it
         * immediately, not only when a later safe-write moment happens -- a power-off before that restored the
         * intermediate value again. */
        if (as_new_set) { p_file_remove(NEW_PATH); as_new_set = 0; as_new_h = 0; }
        as_force = 0; return;
    }
    if (!as_dirty_t) as_dirty_t = now ? now : 1;
    /* b535's early NOVA.NEW copy is useful for quick power-off after a setting change, but it must never run during the
     * compact film/LUT preview: there cfg.look / cfg.lut change on every step while the menu is still open, and writing
     * the save file between preview applies caused the stutter. Keep it for ordinary open pages only, after the change
     * has been quiet for 300 ms, and never while a look apply is pending. The preview path still uses the original
     * debounce / key-idle window below. */
    { extern int nova_fs_ok(void);
      /* Only while an ordinary page is open and quiet.  On menu close the normal path below writes the complete
       * NOVA.CFG once; an extra NOVA.NEW right then used to double the SD writes just before the user could shoot. */
      /* v4.25: 300 ms quiet was shorter than a rapid-tap interval, so NOVA.NEW was written to the SD card between
       * taps (which stalled the next tap).  Keep the early copy for ordinary open pages, but only after 1 s quiet;
       * menu close still writes the full CFG immediately. */
      /* v4.66: 1000 -> 2500 ms quiet, and also require 2.5 s since the last key edge.  Rapid Left/Right switching on
       * Grain tone / Colour grain used to hit the 1 s NOVA.NEW write between taps (the "old" grain adjustment lag). */
      int safe = open && !menu_compact() && !feat_look_defer_pending()
                  && (u32)(now - as_change_t) >= 2500u
                  && (!as_any_t || (u32)(now - as_any_t) >= 2500u)
                  && !(nova_raw_keys() & (K_UP | K_DOWN | K_LEFT | K_RIGHT | K_DIAL));
      if (safe && (!as_new_set || as_new_h != h) && !p_recording() && nova_fs_ok()
          && (as_force || (u32)(now - as_change_t) >= 200u)
          && (open || !as_key_t || p_ticks() - as_key_t >= 4000u))
          cfg_write_new(nova_scratch, n, h); }
    /* v4.72: the compact Peek preview is a transient "try live" mode: every step changes cfg, and after a short pause
     * the 2.5 s debounce still wrote NOVA.NEW (remove + write + read-back) on the camera -- one more hitch right after
     * the user stopped flicking, which v4.66 only hid for ordinary pages.  Do not write while the compact preview is
     * open; leaving it (or closing the menu) goes through this function again with the normal windows / full save. */
    if (menu_compact() && !as_force) return;
    u32 deb = open ? 2500u : 2000u;                                     /* v4.66: 2.5 s inside a menu (was 1.0 s; rapid grain taps hit the save between taps) */
    if (!as_force && now - as_change_t < deb && (!as_dirty_t || now - as_dirty_t < 30000u)) return;   /* debounce; b161: and never
                                                                         * more than 30 s in a row when a value keeps moving (that
                                                                         * livelock meant nothing was ever written at all) */
    if (!cfg_write_safe_now(open)) { cfg_stats[3]++; return; }
    if (open && !as_force) {                                             /* b169: menu open: the small copy only */
        if (!as_new_set || as_new_h != h) cfg_write_new(nova_scratch, n, h);
        return; }
    as_force = 0; cfg_write_now();
}
/* b21 (F.43): camera settings (NOVACSnn.BIN, G9 port 4) saved automatically and reloaded at NOVA start, switch
 * "Auto save + reload" (default on). Reload: at start-up, only when the file is valid and differs from the camera's current
 * settings (firmware apply chain in the UI task, g9cs_restore). Save: when the settings differ from the file for 10 s,
 * at most once a minute, with the NOVA.CFG rules (no menu, no recording, shooting screen, 4 s after a shutter press) and
 * the file gate (nova_fs_ok). Never in the first 20 s after NOVA came up (a reload may still be running). */
int g9cs_init(void); int g9cs_current_crc(int with_slots, u32 *crc); u32 g9cs_file_crc(int slot); int g9cs_save(int slot, int with_slots); int g9cs_restore(int slot, int with_slots); int g9cs_restore_poll(void); int g9cs_set_aspect(int value); 
volatile int cs_auto_dbg[4];                                            /* reloads, saves, last result, last crc */
static u32 cs_file, cs_t0, cs_diff_t, cs_save_t; static int cs_ok = -1;
static u32 cs_slot_seen, cs_cslots_seen; static int cs_block_save, cs_restore_check;
void feat_cs_boot(void)
{
    /* v4.42: native camera settings first.  NOVA no longer auto-saves or auto-reloads the body's camera-settings
     * snapshot.  Changing a setting in the camera's own menu and rebooting must keep it; NOVACSnn.BIN is only
     * written now by the explicit "Save to card" action.  cs_ok = -1 also keeps cs_auto_tick() idle. */
    cs_t0 = 1; cs_ok = -1; cs_block_save = 1; cs_restore_check = 0;
    cfg.g9_cs_auto = 0; cfg.g9_boot = 0;
}
static void cs_auto_tick(u32 now, int open)
{
    extern int nova_fs_ok(void); static u32 last;
    if (cs_ok != 0 || !cs_t0) return;
    if (cs_restore_check) {
        int st = g9cs_restore_poll();
        if (st == -1) return;               /* UI job still pending; do not touch filebuf or write NOVA.CFG */
        cs_restore_check = 0; cs_diff_t = 0; cs_save_t = 0; cs_block_save = st ? 1 : 0;
        return;
    }
    /* A slot change starts a new snapshot identity.  Never auto-overwrite an existing slot file that this session has
     * not read; the next boot's auto-reload handles it (manual Save is still an explicit choice). */
    if (cfg.g9_cs_slot != cs_slot_seen || cfg.g9_cs_cslots != cs_cslots_seen) {
        cs_slot_seen = cfg.g9_cs_slot; cs_cslots_seen = cfg.g9_cs_cslots;
        cs_file = g9cs_file_crc(cfg.g9_cs_slot); cs_diff_t = 0; cs_save_t = 0; cs_restore_check = 0;
        cs_block_save = cs_file ? 1 : 0;
        return;
    }
    if (!cfg.g9_cs_auto || cs_block_save || now - cs_t0 < 20000u || now - last < 1000u) return;
    last = now;
    u32 cur = 0; if (g9cs_current_crc(cfg.g9_cs_cslots, &cur)) return;
    cs_auto_dbg[3] = (int)cur;
    if (cur == cs_file) { cs_diff_t = 0; return; }
    if (!cs_diff_t) { cs_diff_t = now; return; }
    if (now - cs_diff_t < 10000u || (cs_save_t && now - cs_save_t < 60000u)) return;
    if (!cfg_write_safe_now(open) || !nova_fs_ok()) return;
    int r = g9cs_save(cfg.g9_cs_slot, cfg.g9_cs_cslots); cs_auto_dbg[2] = r; cs_save_t = now ? now : 1;
    if (r > 0) { cs_file = cur; cs_diff_t = 0; cs_auto_dbg[1]++; }
}
void feat_save(void)                                                    /* "Save now": at the next safe moment, no debounce */
{
    as_force = 1; as_change_t = 0;
    menu_toast(tr("Settings will be saved when the menu closes"), 1500);
}
const char *feat_cfg_state(void)
{
    if (!as_init) return tr("Not loaded yet");
    /* b161: the counts are on screen. "Saved" alone hid a write path that never ran -- L = how the file was read
     * (1 NOVA.CFG, 2 NOVA.NEW, 0 none, -1 refused), W = writes this session, F = failed writes, D = deferred (unsafe
     * moment), p = a change is still pending. */
    static char b[44]; char *p = b;
    *p++ = 'L'; p += fmt_int(p, cfg_load_result);
    *p++ = ' '; *p++ = 'W'; p += fmt_int(p, (int)cfg_stats[0]);
    *p++ = ' '; *p++ = 'F'; p += fmt_int(p, (int)cfg_stats[1]);
    *p++ = ' '; *p++ = 'D'; p += fmt_int(p, (int)cfg_stats[3]);
    *p++ = ' '; *p++ = (as_seen != as_written) ? 'p' : '=';
    *p = 0; return b;
}
static int keyeq(const char *a, const char *b, int n) { for (int i = 0; i < n; i++) if (a[i] != b[i]) return 0; return b[n] == 0; }
static int cfg_valid(const char *buf, int n)                            /* v2: header and the closing "end" line; older files: accepted as they are */
{
    int v2 = n > 18 && buf[0] == '#' && buf[2] == 'N' && buf[3] == 'O' && buf[4] == 'V' && buf[5] == 'A' && buf[16] == 'v' && buf[17] == '2';
    if (!v2) return n > 0 && buf[0] != '#';
    if (n >= 4 && buf[n - 4] == 'e' && buf[n - 3] == 'n' && buf[n - 2] == 'd' && buf[n - 1] == '\n' && (n == 4 || buf[n - 5] == '\n')) return 1;
    cfg_cut = 1; return 1;                     /* b161: no closing "end" = the file was written short. Every complete line in
                                                * it is still the user's last choice, so it is used and the file is rewritten
                                                * on the first safe moment instead of the whole card falling back to defaults */
}
static const struct { short lo, hi, def; } LTUNE_LIM[30] = {
    {0, 100, 100}, {0, 4, 0}, {0, 1, 1},
    {0, 1, 1}, {-12, 12, 0}, {-12, 12, 0},
    {-50, 50, 0}, {-50, 50, 0}, {-50, 50, 0}, {-50, 50, 0}, {0, 30, 0}, {0, 30, 0},
    {-100, 100, 0}, {-100, 100, 0}, {-100, 100, 0}, {-100, 100, 0}, {-100, 100, 0}, {-100, 100, 0}, {-100, 100, 0}, {-100, 100, 0},
    {-24, 24, 0}, {-24, 24, 0}, {-24, 24, 0}, {-24, 24, 0}, {-24, 24, 0}, {-24, 24, 0}, {-24, 24, 0}, {-24, 24, 0},
    {0, 4, 0}, {0, 3, 0},
};
static void cfg_parse(char *buf)
{
    char lutname[24]; lutname[0] = 0;
    int lut_strength_key = 0, grain_ver_key = 0, still_sharp_key = 0, img_ver_key = 0;
    int cfgreg = 0;
    /* b453: 3-level Halation keys; old halation 0..3 migrates. */
    int hal_new = 0;
    int ohal_s = 0, ohal = 0;
    for (char *l = buf; *l;) {
        char *e = l; while (*e && *e != '=' && *e != '\n') e++;
        if (*e == '=' && *l != '#') { int v = 0, neg = 0, digits = 0, ovf = 0; char *q = e + 1; if (*q == '-') { neg = 1; q++; }
            /* b344: a hand-edited NOVA.CFG could carry a 12-digit number; the old loop multiplied past INT_MAX (signed
             * overflow, UB under -O3) and a wrapped value could land inside a legal range and be adopted. Stop at 9
             * digits and treat anything longer as damaged, so the field falls back to its default. */
            while (*q >= '0' && *q <= '9') { if (digits >= 9) ovf = 1; else v = v * 10 + (*q - '0'); q++; digits++; }
            if (neg) v = -v;
            int kl = (int)(e - l), bad = !digits || ovf || (*q && *q != '\n' && *q != '\r');
            s9_cfg_line(l, kl, e + 1);                                   /* S9: */
#define X(nm, lo, hi) if (keyeq(l, #nm, kl)) cfg.nm = (bad || v < (lo) || v > (hi)) ? cfg_def.nm : v;
            CFG_ITEMS(X)
            G9P_CFG_ITEMS(X)   /* G9P */
#undef X
#define X(k, var, lo, hi, def) if (keyeq(l, #k, kl)) var = (bad || v < (lo) || v > (hi)) ? (def) : v;
            EXTRA_ITEMS(X)
#undef X
            if (keyeq(l, "lut_strength", kl)) lut_strength_key = 1;
            if (keyeq(l, "grain_ver", kl)) grain_ver_key = 1;
            if (keyeq(l, "still_sharp", kl)) still_sharp_key = 1;
            if (keyeq(l, "img_ver", kl)) img_ver_key = 1;
            if (keyeq(l, "cfgreg", kl) && !bad) cfgreg = v;
            if (keyeq(l, "hal_a3", kl) || keyeq(l, "hal_r3", kl) || keyeq(l, "hal_d3", kl) || keyeq(l, "hal_c3", kl)) hal_new = 1;
            if (keyeq(l, "halation", kl) && !bad) { ohal_s = 1; ohal = v < 0 ? 0 : (v > 3 ? 3 : v); }
            for (int i = 0; i < 4; i++) { char kn[6]; kn[0] = 'f'; kn[1] = 'a'; kn[2] = 'v'; kn[3] = (char)('0' + i); kn[4] = 0;
                if (keyeq(l, kn, kl)) fav_bits[i] = (bad || v < 0) ? 0 : v; }   /* b184: favourites */
            if (kl > 9 && keyeq(l, "looktune.", 9)) {                  /* b194: per-film fine-tune, "looktune.<idx>=v0,v1,..." */
                int idx = 0; const char *d = l + 9;
                while (d < e && *d >= '0' && *d <= '9' && idx < 1000) idx = idx * 10 + (*d++ - '0');   /* b344: bounded like the value parser */
                if (idx > 0 && idx < MAX_TUNE && d == e) {
                    look_tune t; p_memcpy(&t, &LTUNE_DEF, sizeof t); int j = 0; const char *r = e + 1;
                    while (j < (int)(sizeof t / sizeof(int)) && *r && *r != '\n' && *r != '\r') {
                        int sv = 0, sg = 0, dig = 0; if (*r == '-') { sg = 1; r++; }
                        while (*r >= '0' && *r <= '9') { if (dig < 8) sv = sv * 10 + (*r - '0'); r++; dig++; }
                        if (sg) sv = -sv;
                        if (!dig || dig >= 8 || sv < LTUNE_LIM[j].lo || sv > LTUNE_LIM[j].hi) sv = LTUNE_LIM[j].def;
                        ((int *)&t)[j++] = sv;
                        if (*r == ',') r++; else break;
                    }
                    p_memcpy(&ltune[idx], &t, sizeof t);
                }
            }
            if (keyeq(l, "lutname", kl)) { int k = 0; for (const char *r = e + 1; *r && *r != '\n' && *r != '\r' && k < 19; r++) lutname[k++] = *r; lutname[k] = 0; }
            if (kl > 8 && kl < 8 + CUBE_NAME_LEN && l[0] == 'l' && l[1] == 'u' && l[2] == 't' && l[3] == 'b' && l[4] == 'a' && l[5] == 's' && l[6] == 'e' && l[7] == '.') {
                char nm[CUBE_NAME_LEN]; int k = 0; for (const char *r = l + 8; r < e; r++) nm[k++] = *r; nm[k] = 0; base_store(nm, v); }
        }
        while (*l && *l != '\n') l++; if (*l) l++;
    }
    if (cfg.look > look_count()) cfg.look = 0;
    /* Grain now has four explicit choices only (Off/Low/Standard/High). Files without grain_ver used the old
     * five-value layout: 0=Film default,1=Off,2=Low,3=Standard,4=High. Migrate once; old Film default becomes Off. */
    if (!grain_ver_key) {
        /* Old five-value grain layout: 0=Film default, 1=Off, 2=Low, 3=Standard, 4=High. The per-film looktune records
         * carry the same old grain value at index 28, so migrate them together with the flat key. */
        cfg.grain = cfg.grain > 0 ? cfg.grain - 1 : 0; cfg.grain_ver = 1;
        for (int i = 1; i < MAX_TUNE; i++) { int g = ltune[i].grain; ltune[i].grain = g > 0 ? g - 1 : 0; if (ltune[i].grain > 3) ltune[i].grain = 3; }
    }
    if (cfg.grain > 3) cfg.grain = 3;
    if (cfg.grain < 0) cfg.grain = 0;
    /* Four-level NR/sharp migration. Pre-four-level files have neither still_sharp nor img_ver.
     * Old three-level selectors: NR 0/1(default)/2(max) -> new 0/1(NR4)/3(NR12); old video texture
     * 0 Default/1 Medium(228)/2 Max(255) -> new 0/2/3. Files written by the four-level build already
     * contain still_sharp (and current ones img_ver), so their values are left untouched. */
    if (!img_ver_key && !still_sharp_key) {
        if (cfg.nr_mode == 2) cfg.nr_mode = 3;
        if (cfg.video_nr == 2) cfg.video_nr = 3;
        if (cfg.texture == 1) cfg.texture = 2; else if (cfg.texture == 2) cfg.texture = 3;
    }
    /* img_ver 1 -> 2: sharpening gained a Weakest (-5) choice and dropped the old Low (+3) step.
     * Old 0 Default / 1 Low -> new 1 Default (no forced sharpening); old 2 Medium (+5) -> new 2
     * Strong (+5); old 3 Max (255) -> new 3 Max (255). Effective strength is preserved where the
     * gain exists, and never exceeds the new 0..3 range. */
    if (!img_ver_key || cfg.img_ver < 2) {
        if (cfg.texture <= 1) cfg.texture = 1;
        if (cfg.still_sharp <= 1) cfg.still_sharp = 1;
    }
    if (cfg.texture > 3) cfg.texture = 3;
    if (cfg.still_sharp > 3) cfg.still_sharp = 3;
    cfg.img_ver = 2;
    /* M exposure compensation became ON by default. Legacy configs (cfgreg<4) may contain the old forced ecm=0;
     * migrate those to ON once. New files write cfgreg=4 and can preserve a deliberate Off. */
    if (cfgreg < 4 && cfg.ecm == 0) cfg.ecm = 1;
    /* b453/b457: 3-level Halation.  Legacy halation=1..3 is mapped only when the file has no new-format hal_a3/r3/d3/c3
     * keys.  A new-format file owns its halation key (0/1, out-of-range -> default 0); an old
     * value like halation=2 must not turn a new-format (e.g. hand-edited) file back on. */
    if (ohal_s && !hal_new) {
        g9g_cfg_hal = ohal > 0;
        if (ohal > 0) g9g_cfg_hal_amt = ohal >= 3 ? 2 : (ohal - 1);
    }
    /* b435: Look colour and Apply instantly are fixed to their best (ON) values; the rows are
     * gone and old NOVA.CFG keys are ignored. */
    cfg.look_colour = 1; cfg.live = 1;
    /* b194: reconcile the working copy with this film's stored tune. A file that carries a looktune.<look> record is
     * complete for that film, and the record wins over its flat keys (which are only that film's working copy). A file
     * that does not (pre-b194) only has the flat keys, which are adopted as the film's first tune. */
    if (cfg.look > 0 && cfg.look < MAX_TUNE) {
        if (!ltune_eq(&ltune[cfg.look], &LTUNE_DEF)) ltune_to_cfg(&ltune[cfg.look]);
        else ltune_from_cfg(&ltune[cfg.look]);
    }
    if (cfg.lut > 0 && lutname[0]) {                                     /* same LUT as before, wherever it is in today's list */
        if (cfg.lut > n_luts || !name19(lut_name[cfg.lut - 1], lutname)) { int f = 0; for (int i = 0; i < n_luts && !f; i++) if (name19(lut_name[i], lutname)) f = i + 1; cfg.lut = f; }
    }
    if (cfg.lut > n_luts) cfg.lut = 0;
    /* v4: a normal film + a camera-style Live LUT are allowed to coexist (composed in the engine).  Keep the old
     * exclusivity only where it is technically required: a V-Log film only pairs with its companion, and a
     * V-Log-base LUT replaces a normal film (it needs log input).  Runs after lutname re-resolution. */
    if (cfg.look > 0 && cfg.lut > 0) {
        int comp = feat_vlog_companion(cfg.look);
        if (comp >= 0) { if (cfg.lut != n_pack_luts + comp + 1) cfg.look = 0; }
        else if (feat_lut_base(cfg.lut - 1) != 0) cfg.look = 0;
    }
    /* With no film loaded, the flat tune keys are the LUT/no-film working copy. Keep them in ltune[0] so a film load
     * followed by a return to a LUT restores this tune instead of inheriting the film's grain/tone/mixer edits. */
    if (!cfg.look) ltune_from_cfg(&ltune[0]);
    /* Upgrading from a build without lut_strength: the Fine-tune Strength row already
     * persisted the live LUT opacity in look_strength while no film was loaded. */
    if (!lut_strength_key && !cfg.look && cfg.lut > 0) ui_lut_strength = cfg.look_strength;
    cfg.cam_accent = 0;                    /* b157: Interface > "Camera menu theme" is gone -- the card may still carry
                                            * cam_accent=1..5, and a stale value would keep restyling the camera's own
                                            * menus with no way to switch it back. The theme lives in RAM only, so
                                            * not applying it at start-up is the same as Stock. */
    cfg.look_sat = 0;                      /* hidden legacy key: its UI row is gone, a stale value must not keep applying */
    base_prune();
}
int cfg_load_result;                                                     /* 1 NOVA.CFG, 2 NOVA.NEW, 0 no file, -1 damaged (defaults) */
void feat_load(void)
{
    char *buf = nova_scratch; cfg_load_result = 0;
    for (int k = 1; k >= 0; k--) {                                      /* b169: NOVA.NEW first -- a change made inside a menu
                                                                         * leaves only that copy, and it is always the newer of
                                                                         * the two files (a complete cfg_write_now() removes it) */
        int n = p_file_read(k ? NEW_PATH : CFG_PATH, buf, NOVA_SCRATCH - 1);
        if (n <= 0) continue;
        if (n >= NOVA_SCRATCH - 1 || !cfg_valid(buf, n)) { cfg_load_result = -1; cfg_stats[5]++; continue; }
        buf[n] = 0; cfg_parse(buf); cfg_load_result = k + 1; cfg_stats[4]++; return;
    }
    /* b218: nothing on the card (a body NOVA has never run on). The author's published configuration stands in for the
     * missing file, so a fresh body comes up with the same film, the same fine-tune (including Tungsten 800's own record
     * looktune.44), the same favourites and the same switches. Copied into the scratch buffer: cfg_parse walks the text
     * as char *, and PRESET_CFG lives in .rodata. */
    { int i = 0; while (PRESET_CFG[i] && i < NOVA_SCRATCH - 1) { buf[i] = PRESET_CFG[i]; i++; } buf[i] = 0; cfg_parse(buf); }
}
/* "Reset NOVA settings": everything back to the defaults and switched off, a defaults NOVA.CFG is written so the next
 * boot does not fall back to the author's PRESET_CFG.  Clear every piece of runtime state that would otherwise survive
 * the reset (tunes, LUT bases, pending applies, caches). */
void feat_reset_all(void)
{
    p_file_remove(CFG_PATH); p_file_remove(NEW_PATH);
    feat_defaults(); s9_cfg_defaults();
    look_pending = 0; boot_look = 0; boot_stale_rows = 0; auto_look = 0; auto_lut = 0; lut_before = 0;
    base_lutfilm = 0; base_sig_ok = 0; lut_loaded = -1; lut_loaded_base = -1;
    film_key = -1; film_ok = 0; n_base = 0; grain_session = 1; grain_inst_lv = -1; grain_dirty = 0; boot_ui_pending = 0;
    ui_lut_strength = 100;                         /* EXTRA_ITEMS lut_strength; defaults must clear a running LUT opacity */
    for (int i = 0; i < MAX_TUNE; i++) p_memcpy(&ltune[i], &LTUNE_DEF, sizeof LTUNE_DEF);
    feat_apply_look(); feat_apply_rec_limit(); feat_apply_video(); feat_apply_sscan(); feat_apply_assist(); feat_apply_native();
    feat_grain_changed(); shutsnd_apply(); peaking_apply(); level_remove();
    lcdcal_reset(); lcdcal_restore();
    int n = cfg_serialize(nova_scratch); u32 h = fnv(nova_scratch, n);
    p_file_remove(CFG_PATH); p_file_remove(NEW_PATH);
    int wr = write_verified(CFG_PATH, nova_scratch, n);
    as_init = 1; as_seen = as_written = h; as_force = 0; as_new_set = 0; as_new_h = 0; as_dirty_t = 0; as_change_t = 0; cfg_cut = 0;
    if (wr == 0) { cfg_load_result = 1; cfg_stats[0]++; set_status("NOVA settings reset"); }
    else set_status("NOVA settings reset; could not write defaults");
}
/* Start-up: settings from NOVA.CFG are applied ONCE, in NOVA's task, after the camera is ready (fw.c), never in a start the
 * crash-loop breaker skipped. Through the same functions (and the same precondition checks) as a change in the menu:
 *   applied:  29:59 limit, overlays and interface options, S9 menu options and My Menu, Cinelike D / V in Photo Style,
 *             ALC off, EC in M, G9 ports only if "Apply at start-up" is on (as before);
 *   remembered image-side settings (film, Live LUT, instant mode, Strength, Colour, variant, texture, tone tuner,
 *             colour mixer, L.Monochrome D, grain) are NOT applied in this function: b160 keeps them across a power
 *             cycle but applies them from feat_tick(), after the camera is up on its shooting screen (b115: running the
 *             image engine inside the bring-up has taken the camera down);
 *   video modes (open gate, 4K 24p, hidden quality, Synchro Scan): applied only if their own
 *             preconditions hold at that moment (Rec Format MP4, Rec Quality, Aspect Ratio, not recording, 4K Photo off,
 *             Creative Video mode for Synchro Scan); otherwise left off and a note says which ones;
 *   not applied: USB webcam (not a setting). */
static char boot_note[80];
const char *feat_boot_note(void) { return boot_note; }
/* b160: is anything image-side set? Only then does feat_tick() have to run the apply (and print its status chip). */
static int img_effect_set(void)
{
    /* Real non-default image-side state only. The old leading `1 |` (and the always-1 cfg.live) made this true on
     * every boot, so even an untouched card ran a full feat_apply_look() and "Camera style restored" toast at start. */
    return cfg.look | cfg.lut | cfg.film_var | (cfg.look_strength != 100) | (cfg.look_colour != 1)
         | (cfg.texture >= 0 && cfg.texture <= 3 && cfg.texture != 1)
         | (cfg.still_sharp >= 0 && cfg.still_sharp <= 3 && cfg.still_sharp != 1)
         | (cfg.nr_mode >= 0 && cfg.nr_mode <= 3 && cfg.nr_mode != 1)
         | (cfg.video_nr >= 0 && cfg.video_nr <= 3 && cfg.video_nr != 1)
         | cfg.lmonod | (cfg.grain > 0)
         | g9g_cfg_stamp | g9g_cfg_hal | g9g_cfg_hdf
         | cfg.t_contrast | cfg.t_shadows | cfg.t_highlights | cfg.t_black | cfg.t_white | cfg.t_mid
         | cfg.cm_s0 | cfg.cm_s1 | cfg.cm_s2 | cfg.cm_s3 | cfg.cm_s4 | cfg.cm_s5 | cfg.cm_s6 | cfg.cm_s7
         | cfg.cm_h0 | cfg.cm_h1 | cfg.cm_h2 | cfg.cm_h3 | cfg.cm_h4 | cfg.cm_h5 | cfg.cm_h6 | cfg.cm_h7
         | wb_shift_ab | wb_shift_gm;
}
static void feat_seed_luts(void);                                         /* b218: defined below, called at the end of
                                                                         * feat_boot_apply() */
void feat_boot_apply(void)
{
    /* b115 forbade any image effect inside the bring-up: they go through feat_apply_engine(), and a remembered card
     * .cube asked for a ~1 MB parse inside the bring-up, which brought the camera down. b160 keeps that rule and still
     * restores everything -- the bring-up only clears, feat_tick() applies (next paragraph). Everything that is not an
     * image effect (overlays, HUD, theme, language, touch, Open Gate, 4K 24p, bitrate) is restored here as before. */
    /* b160: EVERY image-side setting is remembered now -- film, Live LUT, Strength, Colour, variant, tone tuner, colour
     * mixer, texture, L.Monochrome D and grain. b115 gave that up because a card .cube remembered in NOVA.CFG was
     * parsed inside the bring-up and took the camera down. The answer is not "remember less", it is "apply later": the
     * whole image-side set is copied to w_cfg, the bring-up runs with it cleared (so the camera starts on its factory
     * style, exactly as before), the values are put back at the end of this function with nothing applied here, and
     * feat_tick() applies them on the first pass that has the camera on its shooting screen. That is the same code
     * path, and the same timing, a film or a LUT picked from the menu gets. */
    /* v4.42: native camera first.  The body's own NR / sharpness / texture choices must survive a reboot, so NOVA's
     * own detail offsets are not auto-applied at start-up (they remain available from the Photo/Video pages for the
     * current session, where changing the row applies them). */
    cfg.nr_mode = 1; cfg.video_nr = 1; cfg.texture = 1; cfg.still_sharp = 1;
    int w_stamp = g9g_cfg_stamp, w_hal = g9g_cfg_hal, w_hdf = g9g_cfg_hdf;
    /* v4.48c: on a power-switch (warm) restart the camera's Photo Style table still holds the rows the previous
     * NOVA installed for its film / tone look.  Those records live in NOVA's own RAM (cbuf / monochrome record),
     * which the reload just overwrote.  A card whose config has no film (look=0: Live LUT, date stamp only, or
     * all defaults) would never reach the want_rows/want_fams restore below -- the camera would then build its
     * live view from a stale row pointer and freeze on the first frame after a card swap.  Treat the stale table
     * as NOVA-dirty so the existing cleared-config feat_apply_look() restores rows and families first.  Native
     * camera records never point into the NOVA RAM range, so v4.42's "native camera first" is unaffected. */
    int stale_rows = pstyle_nova_rows_stale();                         /* only remember it here; restored in feat_tick (v4.48d) */
    config w_cfg = cfg;
    cfg.look = 0; cfg.look_strength = 100; cfg.look_sat = 0; cfg.look_colour = 1;
    cfg.live = 0; cfg.lut = 0; auto_look = auto_lut = 0;
    cfg.film_var = 0; cfg.grain = 0; cfg.lmonod = 0; cfg.texture = 1; cfg.still_sharp = 1; cfg.nr_mode = 4; cfg.video_nr = 4;
    g9g_cfg_stamp = 0; g9g_cfg_hal = G9G_HAL_OFF; g9g_cfg_hdf = 0;
    cfg.t_contrast = cfg.t_shadows = cfg.t_highlights = cfg.t_black = cfg.t_white = cfg.t_mid = 0;
    cfg.cm_s0 = cfg.cm_s1 = cfg.cm_s2 = cfg.cm_s3 = cfg.cm_s4 = cfg.cm_s5 = cfg.cm_s6 = cfg.cm_s7 = 0;
    cfg.cm_h0 = cfg.cm_h1 = cfg.cm_h2 = cfg.cm_h3 = cfg.cm_h4 = cfg.cm_h5 = cfg.cm_h6 = cfg.cm_h7 = 0;
    boot_phase = 1;                                                    /* b114: and no card .cube may be parsed here */
    feat_apply_look(); feat_apply_rec_limit();
    boot_phase = 0;
    cfg.look = (w_cfg.look > 0 && w_cfg.look <= look_count()) ? w_cfg.look : 0;   /* b160: put back, applied by feat_tick() */
    cfg.look_strength = w_cfg.look_strength; cfg.look_sat = w_cfg.look_sat; cfg.look_colour = w_cfg.look_colour;
    cfg.film_var = w_cfg.film_var; cfg.grain = w_cfg.grain;
    g9g_cfg_stamp = w_stamp; g9g_cfg_hal = w_hal; g9g_cfg_hdf = w_hdf;
    cfg.lmonod = w_cfg.lmonod; cfg.texture = w_cfg.texture; cfg.still_sharp = w_cfg.still_sharp; cfg.nr_mode = w_cfg.nr_mode; cfg.video_nr = w_cfg.video_nr; cfg.lut = w_cfg.lut; cfg.live = w_cfg.live;
    cfg.t_contrast = w_cfg.t_contrast; cfg.t_shadows = w_cfg.t_shadows; cfg.t_highlights = w_cfg.t_highlights;
    cfg.t_black = w_cfg.t_black; cfg.t_white = w_cfg.t_white; cfg.t_mid = w_cfg.t_mid;
    cfg.cm_s0 = w_cfg.cm_s0; cfg.cm_s1 = w_cfg.cm_s1; cfg.cm_s2 = w_cfg.cm_s2; cfg.cm_s3 = w_cfg.cm_s3;
    cfg.cm_s4 = w_cfg.cm_s4; cfg.cm_s5 = w_cfg.cm_s5; cfg.cm_s6 = w_cfg.cm_s6; cfg.cm_s7 = w_cfg.cm_s7;
    cfg.cm_h0 = w_cfg.cm_h0; cfg.cm_h1 = w_cfg.cm_h1; cfg.cm_h2 = w_cfg.cm_h2; cfg.cm_h3 = w_cfg.cm_h3;
    cfg.cm_h4 = w_cfg.cm_h4; cfg.cm_h5 = w_cfg.cm_h5; cfg.cm_h6 = w_cfg.cm_h6; cfg.cm_h7 = w_cfg.cm_h7;
    grain_session = 1;                                                 /* a remembered grain level must really be installed
                                                                        * into the still path, not just shown in the menu */
    if (img_effect_set()) boot_look = 1;                               /* b160: one feat_apply_look() covers all of it */
    if (stale_rows) { boot_stale_rows = 1; boot_look = 1; }            /* v4.48d: even a look=0 config must run the late restore */
    if (cfg.touch) p_touch_enable(1);
    if (cfg.cinelike) feat_apply_native();
    if (cfg.alc_off) feat_apply_assist();
    int w_og = cfg.open_gate, w_c24 = cfg.c24, w_vq = cfg.vq, w_ss = cfg.sscan; boot_note[0] = 0;
    if ((w_og || w_c24 || w_vq ) && !p_recording()) feat_apply_video();
    else if (w_og || w_c24 || w_vq) cfg.open_gate = cfg.c24 = cfg.vq = 0;
    if (w_ss) feat_apply_sscan();
    { void feat_cs_boot(void); feat_cs_boot(); void feat_vq_boot_check(void); feat_vq_boot_check(); }                        /* b21 (F.43): camera settings reloaded if they differ from the file */
    if (shutsnd_cfg_on && shutsnd_apply() < 0) shutsnd_cfg_on = 0;
    /* v4.42: do NOT auto-apply ECM / camera-settings / G9P overrides at boot: those override native camera settings.
     * v4.68 exception: NOVA's own opt-in level size and focus-peaking boost are restored from NOVA.CFG in feat_tick()
     * once the shooting screen is ready (boot_ui_pending); defaults are Stock/Off so an untouched body is unchanged. */
    { char *p = boot_note; int n = 0;
      if (w_og && !cfg.open_gate) { p = s_cat(p, tr("Open gate")); n++; }
      if (w_c24 && !cfg.c24) { if (n++) p = s_cat(p, ", "); p = s_cat(p, tr("4K 24p")); }
      if (w_vq && !cfg.vq) { if (n++) p = s_cat(p, ", "); p = s_cat(p, tr("Hidden quality")); }
      if (w_ss && !cfg.sscan) { if (n++) p = s_cat(p, ", "); p = s_cat(p, tr("Synchro Scan")); }
      if (n) { s_cat(p, tr(": not restored (camera not set for it)")); feat_note(boot_note, 5000); } }
    if (cfg_load_result < 0) feat_note(tr("NOVA.CFG damaged: defaults used"), 4000);
    feat_seed_luts();
    lcd_boot_pending = 1;              /* b504a: restore remembered LCD calibration once the shooting screen is up */
    boot_ui_pending = 1;               /* v4.68: restore saved level size / peaking boost once the shooting screen is up */
}
/* b218: the six card LUT tables travel inside the firmware. A body that has never had them (or whose card was formatted)
 * gets a://LUT01..06.GX3 written on the first start after the flash. An existing file is never touched, so a card that
 * already carries the author's tables -- or someone else's -- keeps exactly what is on it. 6 x 2,203 bytes. */
static void feat_seed_luts(void)
{
    for (int i = 0; i < LUT_SEED_N; i++) {
        if (p_fopen(LUT_SEED_NAME[i]) == 0) { p_fclose(); continue; }
        p_file_write_all(LUT_SEED_NAME[i], LUT_SEED[i], LUT_SEED_SZ);
    }
}
/* b28: the five start-up steps are stamped separately (nova_boot_stamp, read over USB) so the bring-up cost can be
 * attributed: ids 1..5 in fw.c's stamp table. Step 2 (luts_scan) reads the whole LUT pack, step 3 twelve look files. */
void feat_init(void)
{
    feat_defaults();          nova_boot_stamp(1);
    luts_scan();              nova_boot_stamp(2);
    user_looks_scan();        nova_boot_stamp(3);
    feat_load();              nova_boot_stamp(4);
    i18n_init(); nova_boot_stamp(5);
}
/* b26: menu freezes on the camera (b25). Longest time each step of NOVA's loop took, with the menu open / closed, for USB
 * reads: nova_step_max[id] (ms), nova_step_open[id] = same while a menu was open. ids: 0 render (fw.c), 1 NOVA.CFG
 * autosave, 2 camera-settings auto-save, 3 .cube conversion, 4 card LUT rescan, 5 24p fixer, 6 webcam poll (fw.c),
 * 7 whole feat_tick. */
volatile u32 nova_step_max[8], nova_step_open[8];
void step_max(int id, u32 t0) { extern int menu_is_open(void); u32 d = p_ticks() - t0; if (d > nova_step_max[id]) nova_step_max[id] = d; if (menu_is_open() && d > nova_step_open[id]) nova_step_open[id] = d; }
static void video_guard_tick(int open)
{
    extern int nova_fs_ok(void);
    static int pending;
    if (!nova_running()) return;
    int rec = p_recording();
    if (!rec && p_peek32(0x01d6dbd4u) != 1) return;
    /* b437: while NOVA's menu is open the camera's mode byte can lag/change; hold the current
     * decision and re-read it once the menu is closed. */
    int ov = og_in_video();
    int want = open ? video_guard : ov;
    /* v4.7: if the menu is open but the camera already reports a stills position and the file
     * system is quiet, release a stale guard instead of holding it for the whole menu session.
     * Previously a quick video->photo switch followed by opening the menu could leave
     * fine-tune hidden until the menu was closed and reopened (nova_fs_ok() gates that path). */
    if (open && video_guard && !ov && nova_fs_ok()) want = 0;
    if (want) {
        if (!video_guard) {
            video_guard = 1; pending = 1;
        }
    } else if (video_guard) {
        video_guard = 0; pending = 1;
    }
    if (pending && !open && (video_guard || nova_fs_ok())) {
        pending = 0;
        look_pending = 0;
        feat_apply_look();
    }
}
int feat_video_guard(void) { return video_guard; }
void feat_tick(u32 now, int open)
{
    /* b504a: NOVA.CFG remembers all 15 LCD calibration axes.  Apply after bring-up on the shooting screen and
     * periodically keep the temporary LCD output stage installed across wake / display re-init. */
    if (lcd_boot_pending && p_peek32(0x01d6dbd4u) == 1) { lcd_boot_pending = 0; lcdcal_load(cfg.lcdc); lcd_tick_t = now; }
    if (!lcd_boot_pending && (u32)(now - lcd_tick_t) >= 1500u) { lcd_tick_t = now; lcdcal_tick(); }
    /* v4.68: restore the saved level-gauge size and focus-peaking boost once the shooting screen is up (the same
     * timing as the LCD calibration above).  v4.42 left peaking/level to "this session only" to avoid overriding
     * native camera settings, but these are NOVA's own opt-in settings (defaults: level_size=0 Stock,
     * peak_sens/peak_col=0 Off), so a user who selected them expects them after a reboot.  level_apply() only
     * patches LEVEL_SITE when size>0; peaking_apply() is called only when the boost is active, so the inactive
     * path (which pushes the cached stock state) can never override the camera's native peaking settings.
     * ECM / camera-settings snapshot remain under the v4.42 rule. */
    if (boot_ui_pending && !open && p_peek32(0x01d6dbd4u) == 1) {
        boot_ui_pending = 0;
        if (level_cfg_size > 0) level_apply();
        if (peak_cfg_sens || peak_cfg_color) peaking_apply();
    }
    g9p_tick(now, open);   /* G9P */
    video_guard_tick(open);
    grain_menu_tick(open); /* v4.65: pause grain work while the full menu is open, restore on close / peek */
    if (!open) { base_lutfilm = 0; base_sig_ok = 0; }                   /* b191/b197: while the menu is closed the camera's own UI owns the Photo
                                                        * Style (the user can change it, or a dial sweep re-initialises it),
                                                        * so the next peek entry must re-install the film's base before the
                                                        * film->film fast path is allowed to skip that. */
    /* b28: a film loaded or unloaded from the menu is applied HERE, after the menu let go of the screen; running the
     * apply inside the key handler killed the menu and the key hook on the GX85. In peek mode (menu_compact) the shelf
     * promises "LOADS LIVE": the film must apply right away so the live preview follows, so consume the pending look
     * here too (this is the main loop, not a key handler, so it is the same safe timing as the !open branch). */
    /* b126: report what the film apply just read. Nothing announced it before (the menu's own "Loaded" toast comes
     * from the key handler, where the apply has not run yet), so the diagnostic in feat_status() was never seen. */
    /* b160: the image-side settings remembered in NOVA.CFG (feat_boot_apply): film, LUT, tone tuner, mixer, texture,
     * grain. Held back until the camera is really on its shooting screen, so the Photo Style install and any card
     * .cube parse never land on a screen that is still coming up. */
    if (boot_look && !open && p_peek32(0x01d6dbd4u) == 1) { boot_look = 0; look_pending = 0;
        if (boot_stale_rows) { pstyle_nova_dirty = 1; boot_stale_rows = 0; }   /* v4.48d: stale NOVA rows -> same late restore a film does */
        feat_apply_look(); menu_toast(feat_status(), 4500); }
    /* b182/b183: deferred film or LUT flip, see the note at look_t0. No toast in peek: the strip and the chips
     * already name what is loaded, and a toast would re-arm the ten-band repaint this change exists to get rid of. */
    if (look_pending && (!open || menu_compact())) {
        int peek = menu_compact(), go = 0;
        if (!peek) go = 1;                                                   /* menu closed: at once, and say what loaded */
        else if (look_burst) {
            /* b512/b513 smooth-b527 scheduler: LUT tables are heavier than pooled films and need more breathing room
             * between intermediate rebuilds; the final choice still goes in as soon as the keys are quiet. The six-tab
             * rebuild had accidentally reverted this block to the older flat 75..180 ms gap. */
            u32 gap = look_cost + 55u;
            if (lut_kind) {
                /* v4.5: table swaps are cheaper now (FAR LUT/film caches + film+LUT fast path); follow the measured
                 * cost more closely instead of leaving a fixed 180 ms hole while the user flicks the LUT list. */
                gap = look_cost * 2u + 70u;                             /* v4.47: follow the measured cost a little tighter */
                if (gap < 100u) gap = 100u;
                if (gap > 380u) gap = 380u;
            } else {
                if (gap < LOOK_BURST_GAP_MIN) gap = LOOK_BURST_GAP_MIN;
                if (gap > LOOK_BURST_GAP_MAX) gap = LOOK_BURST_GAP_MAX;
            }
            if (lut_kind && (u32)(now - look_t0) >= look_settle) go = 1;   /* final choice wins as soon as keys are quiet */
            if (!look_last_flush || (u32)(now - look_last_flush) >= gap) go = 1;
        }
        else if (!look_last_flush || (u32)(now - look_last_flush) >= LOOK_BURST_MS) go = 1;
        else if ((u32)(now - look_t0) >= look_settle) go = 1;                /* isolated step settled */
        if (go) { u32 t0 = p_ticks(); look_flush(peek); look_last_flush = p_ticks(); if (peek) look_cost = look_last_flush - t0; }
    }
    if (grain_dirty && ((!open || !menu_compact()) || (!look_pending && (u32)(now - look_t0) >= 600u))
        && !(nova_raw_keys() & (K_UP | K_DOWN | K_LEFT | K_RIGHT | K_DIAL))) {   /* v4.47: never re-install grain hooks mid-hold */
        grain_dirty = 0;
        grain_apply();
    }
    { u32 t0 = p_ticks(); feat_autosave_tick(now, open); step_max(1, t0); t0 = p_ticks(); cs_auto_tick(now, open); step_max(2, t0); } vq_trace_tick(now);
    if (cube_batch_active) feat_cube_batch_poll();                      /* b460: explicit one-click batch may run while its app is open */
    if (!open && cube_batch_rescan_pending) { cube_batch_rescan_pending = 0; luts_rescan_card(1); }
    { static u32 key_t; if (nova_raw_keys()) key_t = now ? now : 1;      /* b24: card LUT tables built in the background */
      if (!open && !cube_batch_active && (!key_t || (u32)(now - key_t) >= 2000u)) { u32 t0 = p_ticks(); cube_cache_step(); step_max(3, t0); } }   /* b26: never while a
                                                                          * menu is open, and b149: not while the camera is in
                                                                          * use either -- converting one cube is half a second of
                                                                          * CPU that would land in the middle of a shot */
    { static u32 lt; if (nova_running() && now - lt >= 500) { lt = now; i18n_tick(); } }
    static u32 slow; if (now - slow >= 150) { slow = now; c24_poll();
        if (!c24_state_get() && cfg.c24) {             /* [video-fix] say why it was undone */
            int why = c24_reason_get(); cfg.c24 = 0;
            set_status(why == 1 ? "4K 24p off: Rec Quality was changed" : why == 2 ? "4K 24p off: the camera did not keep Rec Quality 4K 24p (qid 0x28)"
                     : why == 3 ? "4K 24p off: the camera UI did not run the quality change (close the menu and retry)" : "4K 24p off");
            menu_toast(feat_status(), 2500);
        }
        /* Keep user intent across mode-dial sweeps: temporarily remove Open Gate patches while preconditions
         * don't match (dial away from Video / 4K Photo / non-4K24p / non-4:3) and auto-resume once ready again. */
        if (!open && !p_recording_ext()) {
            int ov = og_in_video();
            /* b29: in a stills mode the Rec Format / Rec Quality values are only archived settings, so they still read
             * MP4 / 4K 24p and the 4128-wide readout kept cropping the still preview - the dial has to be part of it. */
            if (cfg.open_gate && ov) {
                if (!og_is24()) og_auto_prepare();
            }
            int pre_ok = ov && !c24_state_get() && p_peek8(S_BASE + 0x15c) == 5 && !og_drive_4kphoto()
                && (p_peek16(0x01f5d0c8u + 0x34e) & 0xf00) == 0x100u && p_peek8(S_BASE + 0x1db) == 0x28u;
            if (!cfg.open_gate) {
                if (og_is24()) { og_set(0); if (ov) og_refresh(0); }
                og_suspended = 0; og_resume_cnt = 0; og_ok_t = 0;
            } else if (og_is24() && !pre_ok) {
                og_set(0); og_suspended = 1; og_resume_cnt = 0; og_ok_t = 0;
                if (ov) { og_refresh(0); set_status("Open gate paused (needs MP4 4K 24p & 4:3)"); menu_toast(feat_status(), 2000); }
            } else if (!og_is24() && og_suspended) {
                if (ov && pre_ok) {
                    /* b427: let the camera finish its own mode/aspect reload before the open-gate
                     * patches are applied (applying one tick after a queued setter could hang). */
                    if (!og_ok_t) og_ok_t = now ? now : 1;
                    if ((u32)(now - og_ok_t) >= 600u && ++og_resume_cnt >= 2) {
                        og_resume_cnt = 0;
                        og_ok_t = 0;
                        if (og_set(1) == 0) { og_suspended = 0; og_refresh(1); set_status("Open gate 4:3 active"); menu_toast(feat_status(), 2000); }
                    }
                } else { og_resume_cnt = 0; og_ok_t = 0; }
            } else if (c24_state_get()) { og_suspended = 0; cfg.open_gate = 0; }
        }
        { extern volatile u32 nova_card_events; extern int nova_fs_ok(void); static u32 ce_seen;   /* b20 (D.24): card back in: rescan its LUTs */
          extern void pages_luts_changed(void);
          if (nova_card_events != ce_seen && !open && nova_fs_ok() && p_peek8(0x01d78682u)) { u32 t0 = p_ticks(); ce_seen = nova_card_events; if (luts_rescan_card(0)) pages_luts_changed(); step_max(4, t0); }
          /* b26: no rescan when the menu opens any more (16 opens + a directory listing on the menu's task); the card part is
           * rescanned when the card comes back (menu closed) */
        }
        { u32 tf = p_ticks(); int fx = open ? 0 : c24_fix_poll(); if (!fx && !open) fx = c24_fix_sweep(); step_max(5, tf);           /* [video-fix 7] make our 24.00p file playable in camera; b338: no card IO while the NOVA menu is open; v4.48e: once-per-boot sweep repairs clips whose post-record fix was missed */
          if (fx) { extern char c24_fix_path[], c24_fixed[]; const char *pp = fx > 0 ? c24_fixed : c24_fix_path; static char m[80]; m[0] = 0;
                    /* b338: the same repair serves 4K 24.00p and the eight hidden FHD qualities, so the toast no
                     * longer claims "24.00p" for an FHD clip. */
                    /* v4.49b: translate the composed video-repair toast too -- the zh pack already has both prefixes
                     * ("片段已标记为可播放："/"片段播放标记失败："), but tr() on the whole composed sentence never matched
                     * because of the file name appended after them. */
                    char *q = s_cat(m, fx > 0 ? tr("clip marked playable: ") : tr("clip playback mark FAILED: "));
                    s_cat(q, pp + (pp[0] ? 8 : 0)); set_status(m); menu_toast(feat_status(), 4000); } }
        sscan_poll(); ecm_poll(); }
}
