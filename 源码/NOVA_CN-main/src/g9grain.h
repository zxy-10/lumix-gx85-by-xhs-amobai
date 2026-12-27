/* g9grain.h - G9G: Panasonic "Lumix" Grain + Authentic Film Grain + Date Watermark (streamed). */
#pragma once
#ifdef G9G_HOST
typedef unsigned int u32; typedef unsigned short u16; typedef unsigned char u8; typedef int i32; typedef short i16; typedef signed char i8;
#else
#include "plat.h"
typedef signed char i8;
#endif

enum { G9G_OFF = 0, G9G_LOW = 1, G9G_STD = 2, G9G_HIGH = 3 };
enum { G9G_ENG_FILM = 0, G9G_ENG_ROUGH = 1 };   /* b352: Classic G9 engine removed; 1 = Camera Rough (soft glow) */
enum { G9G_SZ_FINE = 0, G9G_SZ_MED = 1, G9G_SZ_COARSE = 2 };
enum { G9G_STAMP_OFF = 0, G9G_STAMP_7SEG = 1, G9G_STAMP_DOT = 2 };
enum { G9G_HAL_OFF = 0, G9G_HAL_ON = 1 };   /* b453: halation is on/off; amount/range/diffusion/colour are globals */

#define G9G_CFG_ON          0x80000000u
#define G9G_CFG_STAMP       0x40000000u
#define G9G_CFG_HAL         0x20000000u
#define G9G_CFG_ROUGH       0x00000040u   /* b433: soft-glow active; the level lives in G9G_CFG_GLOW_SHIFT */
#define G9G_CFG_STAMP_SHIFT 2u
#define G9G_CFG_HAL_SHIFT   4u
#define G9G_CFG_GLOW_SHIFT  10u          /* b444: bit 10 = Glow active (on/off); strength/range/diffusion/warmth are globals */
#define G9G_MAXW  4800u          /* widest band accepted (GX80 L = 4592) */
#define G9G_STRIP 2400u          /* strip width: ring = 3 x (G9G_STRIP + 4) bytes */

extern int g9g_cfg_engine;       /* deprecated (always 0); soft glow moved to g9g_cfg_glow in b433 */
extern int g9g_cfg_glow;         /* b444: Glow effect on/off (JPEG stills; reference b424 five-parameter Glow) */
extern int g9g_cfg_glow_amt;     /* b453: Glow amount 0..2 = Low/Standard/High */
extern int g9g_cfg_glow_range;   /* b453: Glow range 0..2 = Highlights/Standard/Midtones */
extern int g9g_cfg_glow_diff;    /* b453: Glow diffusion 0..2 = Tight/Standard/Wide */
extern int g9g_cfg_glow_warm;    /* b453: Glow warmth 0..2 = Cool/Neutral/Warm */
extern int g9g_cfg_size;         /* 0 = Fine, 1 = Medium, 2 = Coarse */
extern int g9g_cfg_chroma;       /* 0 = Off (luma only), 1 = Auto (subtle color negative dye clouds) */
extern int g9g_cfg_stamp;        /* 0 = Off, 1 = 7-segment, 2 = Dot matrix */
extern int g9g_cfg_hal;          /* b453: 0 = off, 1 = on (mutually exclusive with Glow) */
extern int g9g_cfg_hal_amt;      /* b453: Halation amount 0..2 = Low/Standard/High */
extern int g9g_cfg_hal_range;    /* b453: Halation range 0..2 = Highlights/Standard/Midtones */
extern int g9g_cfg_hal_diff;     /* b453: Halation diffusion 0..2 = Tight/Standard/Wide */
extern int g9g_cfg_hal_col;      /* b453: Halation colour 0..2 = Deep red/Red-orange/Amber */
extern int g9g_cfg_rough;        /* derived: soft glow active (g9g_cfg_glow > 0) */
extern int g9g_cfg_bw_hint;      /* 1 = known monochrome film/style */
extern volatile int nova_g9_progress;   /* 0 idle, 1..99 rendering, 100 done */
extern volatile u32 nova_g9_progress_seq; /* b419: increments on every worker progress update */
void nova_g9_reset_progress(void);      /* clear a stale/toggled bar immediately (seq++ so the HUD sees it) */

int  g9g_sigma(int level, int cls);
void g9g_kernel(int cls, int k[3]);
u32  g9g_work_bytes(void);
int  g9g_band(const u8 *src, u8 *dst, u32 w, u32 h, u32 stride, int level, int cls, u32 seed);
int  g9g_band_step(const u8 *src, u8 *dst, u32 w, u32 h, u32 stride, int level, int cls, u32 seed, u32 step);
u32  g9g_noise_index(u32 seed, u32 nx, u32 ny);
void g9g_gauss_table(int sigma, u8 *t1024);
void g9g_chroma_band(const u8 *src_y, const u8 *src_c, u8 *dst_c, u32 w, u32 h, u32 stride, int fmt, int level, int cls, u32 seed);
/* b370/b453: camera-side approximation of the soft LUT + three-scale halation specification.
 * A 160-wide mask grid uses LUT[Y] (Standard THR=170, HI=247), three box scales (Standard
 * radii 2/4/5, weights 115/84/56, 3 H+V passes each); the menu selects Gain 250/400/600
 * (Low/Standard/High), threshold (Highlights/Standard/Midtones), diffusion (Tight/Standard/
 * Wide) and colour (Deep red/Red-orange/Amber; Standard = R:G:B 1:0.34:0.18).  Halation
 * works independently of grain, is JPEG-stills only, and is mutually exclusive with Glow.
 * In nova_g9_blend the haloed source is produced first and grain is applied on top of it.
 * b372 keeps 16 future grid rows identical across the two grain bands; b373 runs grain in
 * place in D/Dc and leaves A/Ac untouched.  No full-frame source is used (full[5] is not
 * the decoded image on this firmware); the exact specification (~8 MB at 1920x1080) cannot
 * fit the camera. */
void g9g_halation_band(const u8 *src_y, const u8 *src_c, u8 *dst_y, u8 *dst_c,
                       u32 w, u32 h, u32 stride, int fmt, int level, int is_bw,
                       u32 row0, u32 H);
/* b432/b433: soft glow (independent level): the same multi-scale highlight grid, but a
 * milky-white bloom spreading from the brightest areas instead of the red film halation. */
void g9g_softglow_band(const u8 *src_y, const u8 *src_c, u8 *dst_y, u8 *dst_c,
                       u32 w, u32 h, u32 stride, int fmt, int level, int is_bw,
                       u32 row0, u32 H);
void g9g_stamp_band(u8 *dst_y, u8 *dst_c, u32 w, u32 h, u32 stride, int fmt, u32 W, u32 H, u32 row0, int style, int yr, int mon, int day);

#ifndef G9G_HOST
int  g9g_hook_set(int level);
int  g9g_hook_set2(int level, int stamp);
int  g9g_hook_set3(int level, int stamp, int hal);
void g9g_hook_off(void);
int  g9g_hook_on(void);
int  nova_g9_blend(u32 *rq);
extern volatile u32 nova_g9_cfg;
extern volatile u32 nova_g9_step;
extern volatile u32 nova_g9_stats[9];
#endif
