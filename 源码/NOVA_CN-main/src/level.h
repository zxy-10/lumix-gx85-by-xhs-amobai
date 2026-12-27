#pragma once

extern int level_cfg_size;   /* 0=Stock, 1=Compact, 2=Mini */
extern int level_cfg_nobg;   /* always 1 (backdrop hidden; menu option removed in b358) */

int level_apply(void);
void level_remove(void);
const char *level_status(void);
