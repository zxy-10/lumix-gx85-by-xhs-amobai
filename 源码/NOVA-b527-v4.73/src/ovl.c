/* ovl.c: NOVA's live-view overlays as HUD elements (hud.c, map/native-overlays.md). Camera only (NOVA task).
 *
 * Every overlay is a small sprite that the HUD present hook composites into the firmware's frames, in areas that hold no
 * native pixels (ownership guard), so NOVA never fights the firmware's own drawing. Content is drawn with gfx.c into the
 * sprite (g_target, 0xAARRGGBB) and converted in place to the OSD word 0xRRGGBBAA (g_to_osd).
 *
 * Sprite memory (all 4-byte aligned, 64 for the large ones):
 *   chip            176 x 28   BSS   19.25 KiB   start-up message, notes while the menu is closed, look
 *   recording frame 18 segments (5 x 144x4 top, 5 bottom, 4 x 4x118 left, 4 right) sharing one 576-word red sprite
 * slim (phase 1): the info bar, the scope (histogram / waveform / clipping map) and the audio meters are gone; nothing
 * borrows the menu's band buffer any more (ovl_band_claim stays as a no-op entry point). */
#include "hud.h"
#include "feat.h"
#include "menu.h"
#include "gfx.h"
u32 *nova_band(u32 *len);                  /* fw.c: the raw band buffer (138 KiB) */
#define CHIP_W 176                           /* the HUD's CHIP slot (<= 176 wide: the scope's first place starts at x 384) */
#define CHIP_H 28
#define NREC 18
#define PROG_N 10                               /* b521: ten 10% blocks (was 11 blocks for 1%/5% readout) */
#define PROG_OUT_W 688
#define PROG_OUT_H 56
#define PROG_IN_W 680
#define PROG_IN_H 48
#define PROG_BLK_W 60                           /* b522: hud_add requires width multiple of HUD_ALIGN=4; 62 was silently rejected (no green blocks). 10*60+9*4=636 px, centred inside the same 680 px white track. */
#define PROG_BLK_H 36
#define PROG_BLK_GAP 4
#define PROG_TXT_W 80
#define PROG_TXT_H 24
static u32 spr_chip[CHIP_W * CHIP_H] __attribute__((aligned(64)));
static u32 spr_ptxt[PROG_TXT_W * PROG_TXT_H] __attribute__((aligned(64)));
static u32 spr_rec[576] __attribute__((aligned(64)));
/* v4.49: notes use a full-width banner instead of the 176 px chip.  The 720x48 band buffer is already lent to HUD
 * sprites while the menu is closed, so this costs no BSS; 640x48 of it is the banner surface. */
#define NOTE_X 72
#define NOTE_Y 120
#define NOTE_W 640
#define NOTE_H 48
static u32 *note_spr;
static hud_elem *e_chip, *e_rec[NREC], *e_note;
static char note_show[80]; static int note_on;
static hud_elem *e_pborder, *e_pbg, *e_pblk[PROG_N], *e_ptxt;
static int ready, refused;
static char chip_txt[80]; static int chip_kind, chip_fixed;
/* b19: the start-up chip (kinds 5/6) sits at TOP CENTRE, just below the camera's top icon row (P / STD / flash / MP4 /
 * 4:3 L / RAW / AFS / metering / battery, y 8..40): x (720-176)/2 = 272, y 48..76. Notes and the look go back to the
 * chip slot (hud_layout's free place) afterwards. */
#define CHIP_BOOT_X ((SCR_W - CHIP_W) / 2)
#define CHIP_BOOT_Y 48
int hud_layout(void);
volatile u32 ovl_counts[4];               /* for the PC tools / emulator: installs, band claims, guide rebuilds, redraws */

static void draw_begin(u32 *px, int w, int h) { g_target(px, 0, 0, w, h, w); g_noclip(); }
static void draw_end(u32 *px, int w, int h) { g_to_osd(px, w, h, w); ovl_counts[3]++; }
static void d_chip(hud_elem *e, u32 *px, int w, int h, void *u) { (void)e; (void)u; draw_begin(px, w, h); feat_draw_chip(w, h, chip_txt, chip_kind); draw_end(px, w, h); }
static void d_note(hud_elem *e, u32 *px, int w, int h, void *u) { (void)e; (void)u; draw_begin(px, w, h); feat_draw_note(w, h, note_show); draw_end(px, w, h); }
extern volatile int nova_g9_progress;
extern volatile u32 nova_g9_progress_seq;
void nova_g9_reset_progress(void);
static const u8 PIXD[11][7] = {
    { 0x0e,0x11,0x13,0x15,0x19,0x11,0x0e }, { 0x04,0x0c,0x04,0x04,0x04,0x04,0x0e },
    { 0x0e,0x11,0x01,0x02,0x04,0x08,0x1f }, { 0x1e,0x01,0x01,0x0e,0x01,0x01,0x1e },
    { 0x02,0x06,0x0a,0x12,0x1f,0x02,0x02 }, { 0x1f,0x10,0x10,0x1e,0x01,0x01,0x1e },
    { 0x0e,0x10,0x10,0x1e,0x11,0x11,0x0e }, { 0x1f,0x01,0x02,0x04,0x08,0x08,0x08 },
    { 0x0e,0x11,0x11,0x0e,0x11,0x11,0x0e }, { 0x0e,0x11,0x11,0x0f,0x01,0x01,0x0e },
    { 0x19,0x1a,0x02,0x04,0x08,0x0b,0x13 }
};
static void d_ptxt(hud_elem *e, u32 *px, int w, int h, void *u)
{
    (void)e; (void)u; draw_begin(px, w, h); g_clear(0);
    int p = nova_g9_progress; if (p < 0) p = 0; if (p > 100) p = 100;
    int pp = p;                                         /* b521: producer publishes only 10..90/100; never early 100 */
    char s[6]; int n = 0;
    if (pp >= 100) { s[n++] = '1'; s[n++] = '0'; s[n++] = '0'; }
    else { if (pp >= 10) s[n++] = (char)('0' + pp / 10); s[n++] = (char)('0' + pp % 10); }
    s[n++] = '%';
    int sc = 3, gw = 5 * sc, gh = 7 * sc, gap = 3;
    int tw = n * gw + (n - 1) * gap, x0 = (w - tw) / 2, y0 = (h - gh) / 2;
    for (int pass = 0; pass < 2; pass++) {
        u32 col = pass ? RGB(255,255,255) : RGB(0,0,0); int off = pass ? 0 : 2;
        for (int i = 0; i < n; i++) {
            int gi = (s[i] == '%') ? 10 : (s[i] - '0');
            for (int row = 0; row < 7; row++) for (int cb = 0; cb < 5; cb++)
                if (PIXD[gi][row] & (1u << (4 - cb)))
                    g_fill(x0 + off + i * (gw + gap) + cb * sc, y0 + off + row * sc, sc, sc, col);
        }
    }
    draw_end(px, w, h);
}
static u32 osd(u32 c) { u32 a = c >> 24; return a ? (c << 8) | a : 0; }

static void setup(void)
{
    e_chip = hud_add(1, HUD_SLOT_CHIP, CHIP_W, CHIP_H, spr_chip, 0, d_chip, 0);
    { u32 bl = 0; u32 *band = nova_band(&bl);
      if (band && bl >= (u32)NOTE_W * NOTE_H * 4) {
          note_spr = band;
          e_note = hud_add(2, HUD_SLOT_FIXED, NOTE_W, NOTE_H, note_spr, 0, d_note, 0);
          if (e_note) { hud_set_force(e_note, 1); hud_place(e_note, NOTE_X, NOTE_Y); }
      } }
    u32 red = osd(RGB(235, 40, 40)); for (int i = 0; i < 576; i++) spr_rec[i] = red;
    for (int i = 0; i < 5; i++) { e_rec[i] = hud_add(10, HUD_SLOT_FIXED, 144, 4, spr_rec, 0, 0, 0); hud_place(e_rec[i], i * 144, 0);
                                  e_rec[5 + i] = hud_add(10, HUD_SLOT_FIXED, 144, 4, spr_rec, 0, 0, 0); hud_place(e_rec[5 + i], i * 144, SCR_H - 4); }
    for (int i = 0; i < 4; i++) { e_rec[10 + i] = hud_add(10, HUD_SLOT_FIXED, 4, 118, spr_rec, 0, 0, 0); hud_place(e_rec[10 + i], 0, 4 + i * 118);
                                  e_rec[14 + i] = hud_add(10, HUD_SLOT_FIXED, 4, 118, spr_rec, 0, 0, 0); hud_place(e_rec[14 + i], SCR_W - 4, 4 + i * 118); }
    for (int i = 0; i < NREC; i++) if (e_rec[i]) { e_rec[i]->seq = 1; e_rec[i]->dirty = 0; hud_set_force(e_rec[i], 1); }   /* b310: on top of the picture */
    e_pborder = hud_add_solid(40, PROG_OUT_W, PROG_OUT_H, osd(RGB(0,70,150)));
    e_pbg = hud_add_solid(41, PROG_IN_W, PROG_IN_H, osd(RGB(245,245,245)));
    for (int i = 0; i < PROG_N; i++) e_pblk[i] = hud_add_solid(42 + i, PROG_BLK_W, PROG_BLK_H, osd(RGB(32,178,32)));
    e_ptxt = hud_add(60, HUD_SLOT_FIXED, PROG_TXT_W, PROG_TXT_H, spr_ptxt, 0, d_ptxt, 0);
    hud_set_always(e_pborder, 1); hud_set_always(e_pbg, 1);
    for (int i = 0; i < PROG_N; i++) hud_set_always(e_pblk[i], 1);
    hud_set_always(e_ptxt, 1);
    if (e_pborder) { hud_place(e_pborder, (SCR_W - PROG_OUT_W) / 2, (SCR_H - PROG_OUT_H) / 2); hud_set_force(e_pborder, 1); hud_show(e_pborder, 0); }
    if (e_pbg) { hud_place(e_pbg, (SCR_W - PROG_IN_W) / 2, (SCR_H - PROG_IN_H) / 2); hud_set_force(e_pbg, 1); hud_show(e_pbg, 0); }
    for (int i = 0; i < PROG_N; i++) if (e_pblk[i]) {
        hud_place(e_pblk[i], (SCR_W - (PROG_N * PROG_BLK_W + (PROG_N - 1) * PROG_BLK_GAP)) / 2 + i * (PROG_BLK_W + PROG_BLK_GAP),
                  (SCR_H - PROG_BLK_H) / 2); hud_set_force(e_pblk[i], 1); hud_show(e_pblk[i], 0);
    }
    if (e_ptxt) { hud_place(e_ptxt, (SCR_W - PROG_TXT_W) / 2, (SCR_H - PROG_TXT_H) / 2); hud_set_force(e_ptxt, 1); hud_show(e_ptxt, 0); }
}
int ovl_ready(void) { return ready; }
/* install the present hook (once) and register the elements; 0 = HUD not available (overlays stay off) */
int ovl_init(void)
{
    if (refused) return 0;
    if (!hud_installed()) { int r = hud_install(); if (r < 0) { refused = r; return 0; } ovl_counts[0]++; }
    if (!ready) { setup(); ready = 1; }
    return 1;
}
int ovl_refused(void) { return refused; }
void ovl_band_claim(void) {}                /* slim: no element borrows the band buffer any more */
static int prog_last = -1;
static void prog_update(int on, int p)
{
    if (p < 0) p = 0; if (p > 100) p = 100;
    int pp = p;                                         /* b521: 10% steps; pp=10..100 lights exactly 1..10 blocks */
    int lit = on ? (pp * PROG_N + 99) / 100 : 0;
    if (lit > PROG_N) lit = PROG_N;
    if (e_pborder && ((e_pborder->want != 0) != on)) hud_show(e_pborder, on);
    if (e_pbg && ((e_pbg->want != 0) != on)) hud_show(e_pbg, on);
    for (int i = 0; i < PROG_N; i++) if (e_pblk[i]) {
        int want = on && i < lit;
        if ((e_pblk[i]->want != 0) != want) hud_show(e_pblk[i], want);
    }
    if (e_ptxt) {
        if ((e_ptxt->want != 0) != on) hud_show(e_ptxt, on);
        if (on && pp != prog_last) { hud_invalidate(e_ptxt); prog_last = pp; }
        if (!on) prog_last = -1;
    }
}
/* b527: the camera suspends the NOVA task for the duration of the JPEG worker's capture hook, so the
 * normal ovl_tick()/hud_tick() path cannot show 10..90% while pixels are being rendered.  The worker
 * calls this on each real 10% change after publishing nova_g9_progress.  It only stages the existing
 * progress elements and runs the already-lock-protected HUD task path; no buffers or state added. */
void ovl_progress_pump(void)
{
    if (!ready) return;
    int p = nova_g9_progress;
    if (p <= 0) return;
    if (e_chip) hud_show(e_chip, 0);
    prog_update(1, p);
    hud_tick(p_ticks());
}
/* NOVA task, menu closed, every loop (~30 ms): decide what is visible, redraw what changed, let the HUD write it */
void ovl_tick(u32 now)
{
    char t[80]; int k = feat_chip_text(t);
    int feat_boot_chip_pending(void);
    int want_any = k || feat_boot_chip_pending() || cfg.rec_frame2;
    if (!ready || !hud_installed()) { if (!want_any || !ovl_init()) return; }
    /* v4.49: a note (kind 3) goes to the full-width banner; the 176 px chip could only show it with an ellipsis.
     * The banner sprite lives in the shared band buffer, so repaint it every tick while it is up (p_scratch users
     * may have reused the band in between); hud_tick() then writes it to the screen. */
    int is_note = (k & 0xff) == 3;
    if (e_note) {
        if (is_note) {
            int nsame = note_on; for (int i = 0; nsame && (t[i] || note_show[i]); i++) if (t[i] != note_show[i]) nsame = 0;
            if (!nsame) { for (int i = 0; i < 80; i++) { note_show[i] = t[i]; if (!t[i]) break; } }
            if (!note_on) { note_on = 1; hud_show(e_note, 1); }
            hud_invalidate(e_note);
        } else if (note_on) { note_on = 0; hud_show(e_note, 0); }
    }
    int note_banner = e_note && is_note;
    /* chip */
    int prog = (k & 0xff) == 7;
    int chip_show = (k != 0) && !prog && !note_banner;
    int same = k == chip_kind; for (int i = 0; same && (t[i] || chip_txt[i]); i++) if (t[i] != chip_txt[i]) same = 0;
    if (!same) { for (int i = 0; i < 80; i++) { chip_txt[i] = t[i]; if (!t[i]) break; } chip_kind = k; hud_invalidate(e_chip); }
    { int boot = (k & 0xff) == 5 || (k & 0xff) == 6;
      if (boot != chip_fixed) { u32 irq; hud_lock(&irq);
          if (boot) { e_chip->slot = HUD_SLOT_FIXED; hud_place(e_chip, CHIP_BOOT_X, CHIP_BOOT_Y); }
          else { e_chip->slot = HUD_SLOT_CHIP; e_chip->placed = 0; }
          hud_unlock(irq); chip_fixed = boot; if (!boot) hud_layout(); } }
    if ((e_chip->want != 0) != chip_show) hud_show(e_chip, chip_show);
    { static int last_p; static u32 last_t, last_seq;
      int p = nova_g9_progress;
      u32 seq = nova_g9_progress_seq;
      int hr = hud_hidden_reason();
      /* The progress elements are marked always-on-black (hud_set_always), so DISP mode 10's
       * black screen must not suppress them. Menu/message/app/TV reasons still hide the bar. */
      int allow = (hr == HUD_HIDE_NONE || hr == HUD_HIDE_SCREEN);
      if (!prog || !allow) {
          /* v4.31: never keep a progress value alive across a non-live screen (photo review/playback):
           * otherwise the bar can be re-shown or linger over the review frame and cut the review short. */
          if (p > 0) { nova_g9_reset_progress(); p = 0; seq = nova_g9_progress_seq; }
          prog_update(0, 0); last_p = p; last_seq = seq; last_t = now;
      } else if (p >= 100) {
          /* Completion was already drawn by the capture worker (ovl_progress_pump). Drop it at the first NOVA
           * tick instead of keeping the 100% bar for 600 ms over the review / live picture. */
          nova_g9_reset_progress(); prog_update(0, 0); last_p = 0; last_seq = 0; last_t = now;
      } else {
          if (seq != last_seq || p != last_p) { last_p = p; last_seq = seq; last_t = now; }
          else if (now - last_t > 3000u) {
              /* A partial progress value must be dropped, not merely hidden for
                 * one frame: otherwise the next tick sees the same stuck value
                 * and draws the bar again forever. */
              nova_g9_reset_progress();
              prog_update(0, 0);
              last_p = 0;
              last_seq = seq;
              last_t = now;
          }
          else prog_update(prog, p);
      }
    }
    /* recording frame: the camera's recording flag can drop for a scan while it starts or stops, so hold the frame for
     * 600 ms after the last time it read as recording (b310: it used to blink off for a frame or two) */
    { static u32 rf_t0; static int rf_on;
      int rec = cfg.rec_frame2 && p_recording();
      if (rec) { rf_t0 = now; if (!rf_on) rf_on = 1; }
      else if (rf_on && now - rf_t0 > 600u) rf_on = 0;
      int rf = rf_on;
      for (int i = 0; i < NREC; i++) if (e_rec[i] && (e_rec[i]->want != 0) != rf) e_rec[i]->want = rf; }
    hud_tick(now);
}
/* menu opens / closes (fw.c): elements hidden by the HUD's menu-frame mode; the band goes back to the menu */
void ovl_menu(int open)
{
    if (open) { ovl_band_claim(); if (!ready) ovl_init(); }
}
