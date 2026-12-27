#pragma once
#include "plat.h"
#include "looks.h"
typedef struct {
    /* slim (phase 1): fields of removed features (intervalometer, bracketing, focus tools, WB shift, live analysis, info bar,
     * meters, zebra / peaking / keep-awake, Fn button for NOVA, grain size) and never-used fields are gone. emu.py reads
     * this struct's field order from this header. */
    int look, look_strength, look_sat, look_colour;                  /* looks */
    int t_contrast, t_shadows, t_highlights, t_black, t_white, t_mid;  /* tone tuner, -50..50 (black/white 0..30) */
    int hud, splash;
    int vq;                                                          /* video quality override index */
    int lut, live;                                                   /* Live LUT index+1, instant engine */
    int cam_accent, alc_off, rec_frame2, cinelike, touch;
    int cm_s0, cm_s1, cm_s2, cm_s3, cm_s4, cm_s5, cm_s6, cm_s7;      /* colour mixer: saturation % per band (red, orange, yellow, green, cyan, blue, violet, magenta) */
    int cm_h0, cm_h1, cm_h2, cm_h3, cm_h4, cm_h5, cm_h6, cm_h7;      /* colour mixer: hue shift per band */
    int rec_limit_off, open_gate;                                    /* video */
    int theme, theme_ver, opacity, open_combo;                       /* interface; theme_ver: old 8-theme index migration */
    int film_var, grain, grain_ver, texture, lmonod, nr_mode;         /* grain: 0 Off,1 Low,2 Standard,3 High; grain_ver=1 new four-choice layout */
    int video_nr;                                                    /* video NR level (0..3 -> NR index 0/4/8/12) */
    int still_sharp;                                                 /* Fine-tune sharpening (0 Weakest,1 Default,2 Low,3 Strong,4 Max) */
    int img_ver;                                                     /* 2 = five-level sharp / four-level NR encoding (migration marker) */
    int c24, sscan, sscan_hz, ecm;                                   /* 4K 24p mode, Synchro Scan on + frequency (Hz x 100), EC in M */
    int lang;                                                        /* phase 4: 0 = camera language, else a NOVA language */
    /* G9P: G9 feature ports (g9menu.c); NOVA.CFG keys g9_* (G9P_CFG_ITEMS) */
    int g9_minss, g9_minss_flash, g9_isolo, g9_isohi, g9_eo_multi, g9_eo_centre, g9_eo_spot;
    int g9_af_mag, g9_af_hold, g9_af_disp, g9_af_force;
    int g9_fna_btn, g9_fna_fn, g9_fnb_btn, g9_fnb_fn, g9_lock_cursor, g9_lock_dial, g9_lock_disp, g9_rec_wb;
    int g9_cs_slot, g9_cs_cslots, g9_boot, g9_cs_auto, g9_fn_ver;   /* g9_fn_ver: Fn index migration after night mode removal */
    int lcdc[15];                                                   /* b504a: persistent 15-axis screen calibration (-50..50), keys lcdc0..14 */
} config;
/* G9P: {name, min, max} of the G9 port settings, saved / loaded with CFG_ITEMS (feat.c) */
#define G9P_CFG_ITEMS(X) X(g9_minss,0,43) X(g9_minss_flash,0,1) X(g9_isolo,0,16) X(g9_isohi,0,22) X(g9_eo_multi,-6,6) X(g9_eo_centre,-6,6) X(g9_eo_spot,-6,6) \
    X(g9_af_mag,0,3) X(g9_af_hold,0,1) X(g9_af_disp,0,2) X(g9_af_force,0,1) \
    X(g9_fna_btn,0,9) X(g9_fna_fn,0,27) X(g9_fnb_btn,0,9) X(g9_fnb_fn,0,27) X(g9_lock_cursor,0,1) X(g9_lock_dial,0,1) X(g9_lock_disp,0,1) X(g9_rec_wb,0,1) \
    X(g9_cs_slot,1,10) X(g9_boot,0,1) X(g9_cs_auto,0,1) X(g9_fn_ver,0,1)
extern config cfg;
extern int wb_shift_ab, wb_shift_gm;   /* user A/B & G/M fine-tune; per-film characteristic WB shift is always ON */
void feat_init(void);
void feat_apply_look(void);          /* installs tone record(s) and colour for cfg.look */
void feat_look_defer(void);          /* b28: set from the menu, applied by NOVA's tick after the hand-back */
void feat_look_toggle(void);         /* b183: the peek pill -- first flip at once, the rest when they stop */
void feat_lut_toggle(int lut1);      /* b183: same for a Live LUT flip (0 = off, 1-based index to switch on) */
void feat_look_set(int f);           /* b194: switch films, keeping each film's own fine-tune (Strength / WB / tone / mixer / grain / texture) */
int  feat_video_guard(void);         /* b381: 1 while the camera is in the video position */
int  feat_look_defer_pending(void);
void feat_look_flush_now(void);
void feat_apply_rec_limit(void);
void feat_tick(u32 now_ms, int menu_open);         /* periodic work */
/* HUD elements (ovl.c places them; each draws into its own sprite, local coordinates) */
int  feat_chip_text(char *b);         /* 0 = nothing to show, 1 look status, 2 start-up message, 3 note */
void feat_draw_chip(int w, int h, const char *text, int kind);
/* v4.49: full-width note banner (same 640x48 surface ovl.c lends from the band buffer) so a note is never cut with an
 * ellipsis; one line at F_SMALL, else F_XS, else two wrapped F_XS lines. */
void feat_draw_note(int w, int h, const char *text);
void feat_note(const char *msg, u32 ms);      /* a message while the menu is closed (shown in the chip) */
int  feat_lut_table(int idx, u8 *dst);        /* 9x9x9 table of LUT idx (pack, built-in, .GX3, .cube); 1 = ok */
int  feat_vlog_companion(int look);           /* built-in LUT a V-Log film loads with it (-1 = none) */
/* Real Time LUT model: LUT + base + opacity (feat.c) */
void feat_lut_select(int lut1);               /* 1-based, 0 = off; applies the base rules */
int  feat_lut_base(int idx); int feat_lut_is_card(int idx); void feat_lut_set_base(int idx, int vlog);
int  feat_lut_hw_table(int idx, u8 *dst);     /* the table before opacity, base composed in */
int  feat_lut_preview(int idx, u8 *dst);      /* at the current opacity; returns the base (1 V-Log) or -1 */
int  feat_preview_warm_lut(int idx);          /* v4.72: idle preview prefetch; 2 cached, 1 fetched, 0 skipped/failed */
int  feat_preview_warm_film(int lk);          /* v4.72: idle preview prefetch of the film's table; same codes */
void feat_film_loading(void);
const u8 *feat_vlog_preview(void);           /* 256 entries: chart code -> V-Log record output (preview only) */                 /* the shelf is about to load a film */
void feat_screenshot(void);          /* NOVA_TEST build only */
void feat_apply_native(void);
void feat_apply_video(void); void feat_apply_assist(void);
void feat_apply_engine(void);
/* build 2 */
int  feat_film_is_lut(int lk); int feat_film_nvar(int lk); const char *feat_film_var_name(int lk, int var);
int  feat_film_lut_index(int lk, int var); int feat_film_table(int lk, int var, u8 *dst); int feat_film_curve_y(const u8 *tab, int s, int x14);
int  feat_hw_table(u8 *dst);
int  feat_grain_level(void); void feat_grain_changed(void);
void feat_apply_sscan(void); void feat_apply_ecm(void); int feat_sscan_text(char *b);
#define MAXLUT 176                /* b151: 192 -> 176. The Chinese pack (a:\NOVAZH*.BIN) loads its tables into the free RAM
                                   * above _end, up to the warm-restart journal: it needs 28,380 B and b150's LUT cache moved
                                   * _end to 0x903a00, which left 28,160 -- 220 B short, so cn_load() failed and the whole
                                   * UI fell back to English (nothing else broke). 176 puts _end back near 0x903100 and
                                   * the pack loads again. The list itself is 71 pack + 2 V-Log + 16 .GX3 + 64 .cube = 153,
                                   * so 176 still leaves 23 spare and returns ~1.5 KiB of BSS. Do not raise it again without
                                   * checking `need` in cn/src/cn.c against 0x90a800 - _end. */
int feat_lut_hidden(int idx);              /* b122: pack LUT the film shelf already offers -> left off the Live LUT list */
/* b460: in-camera one-click conversion of a:\LUTS\*.cube into their 9x9x9 .GXC cache */
int  feat_cube_count(void);
const char *feat_lut_display_name(int idx);
int  feat_cube_conv_limit(void);
int  feat_cube_batch_start(void);
int  feat_cube_pending_count(void);
int  feat_cube_first_fail(char *dst, int cap, int *rc);
const char *feat_cube_first_new(void);
int  feat_cube_take_rescan_pending(void);
int  feat_cube_batch_active(void);
void feat_cube_batch_poll(void);
void feat_cube_batch_progress(int *done, int *total, int *ok, int *skip, int *fail);
const char *feat_cube_batch_name(void);
int  feat_card_lut_count(void);
int  feat_card_lut_limit(void);
int  feat_card_lut_at(int n);
int  feat_card_lut_is_cube(int idx);
int  feat_card_lut_delete(int idx);
extern int n_luts; extern char lut_name[MAXLUT][20]; extern unsigned char lut_group[MAXLUT];
void feat_ip_edit(u8 *image, u32 type);
void feat_splash(u32 now_ms);
/* b184: favourites (the "recently used" shelf is gone). Stored in NOVA.CFG as fav0..fav3, four 30-bit maps. */
int  feat_fav(int f);                /* 1 = this film is saved */
void feat_fav_toggle(int f);         /* save / unsave; the autosave picks the change up from the cfg hash */
void feat_save(void); void feat_load(void); void feat_defaults(void);
int  feat_default_value(const int *ptr, int *found);   /* b475: built-in default for a settings pointer */
void feat_reset_all(void); const char *feat_cfg_state(void); const char *feat_boot_note(void); void feat_autosave_tick(u32 now, int open);   /* slim phase 2: automatic NOVA.CFG */
#define NOVA_SCRATCH 6144                                 /* build 3: one file scratch for NOVA.CFG save/load, s9 My Menu persist, camset verify (all in NOVA's task, never at once) */
extern char nova_scratch[NOVA_SCRATCH];
/* b346 (merged): one flag per task that can hold the file scratch. A single flag was wrong: the UI task (film-camera
 * save / apply) and NOVA's task (NOVA.CFG autosave) both raise it, and whichever finished first cleared it for the other,
 * so the repair could overwrite a buffer that was still in use (the camera-settings undo copy). */
extern volatile unsigned char nova_scratch_busy_cfg;   /* NOVA's task: cfg_serialize */
extern volatile unsigned char nova_scratch_busy_cam;   /* UI task: g9cs_save / g9cs_commit_job */
#define MAX_USER_LOOKS 12
extern int n_user_looks;
const look *look_get(int idx1);              /* 1-based: built-in library first, then looks read from the card */
int  look_count(void);
int  look_curve_y(int look, int x14);
int  tone_active(void); int mixer_active(void);
extern u32 nova_raw_keys(void);       /* output 0..16384 of the selected look for input 0..16384 (for the preview) */
const char *feat_status(void);
/* firmware facts (FW_DESC_TABLE/FW_FAMILY_TABLE are v1.2 values -- mkv13.py rewrites them +0x100 to the v1.3 values
 * 0x599f1c/0x59a354; see the note in pstyle.h. The rest are version-independent.) */
#define FW_DESC_TABLE   0x599e1c
#define FW_FAMILY_TABLE 0x59a254
#define FW_FAMILY_SIZE  0x13e
#define FW_SETTINGS     0x20709b8
#define FW_HOLDER       0x206ed64
int feat_vq_is_hidden(u32 id);

int  feat_cube_fail_count(void);
int  feat_cube_fail_at(int n, char *dst, int cap, int *rc);
