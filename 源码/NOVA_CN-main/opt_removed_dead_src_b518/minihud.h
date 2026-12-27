/* b503: compact live-view HUD for the 4:3 photo monitor.
 * The concept follows NOVA GX9's minimalist HUD: own the UI plane on the plain shooting screen and
 * redraw the useful information in the two pillarboxes.  GX85's LCD is 720x480, so each bar is
 * 40 px wide.  Hardware overlay planes (AF/level/etc.) are not touched. */
#pragma once
#include "plat.h"

int  minihud_want(void);              /* 1 = safe plain 4:3 photo live view with info style on */
void minihud_render(u32 fb);          /* GUI task, EGL back buffer idle, called under the HUD lock */
