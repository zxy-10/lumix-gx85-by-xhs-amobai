/* b505: persistent rear-LCD colour calibration, inspired by NOVA GX9 "屏显校色"; values live in cfg.lcdc[] (NOVA.CFG).
 * Software values and 24-patch preview follow GX9's 15-axis model.  On GX85 the visible LCD
 * adjustment is written to the firmware's own per-output 16-segment tone stage (LCD variant only),
 * with the shared chroma gain used for the global saturation axis.  Nothing is written to camera flash/EEPROM;
 * only NOVA.CFG on the SD card remembers the 15 sliders. */
#pragma once
#include "plat.h"

#define LCDCAL_N    15
#define LCDCAL_LIM  50
int  lcdcal_get(int idx);
void lcdcal_set(int idx, int value);
void lcdcal_reset(void);
void lcdcal_apply(void);
void lcdcal_restore(void);
void lcdcal_load(const int *vals);
int  lcdcal_any(void);
void lcdcal_tick(void);
void lcdcal_set_original(int on);
int  lcdcal_original(void);
int  lcdcal_hw_ok(void);
u32  lcdcal_preview_rgb(int r, int g, int b);
