/* i18n.h -- built-in English text and the two-language dispatcher in cn/. */
#pragma once
#include "plat.h"
#include "assets.h"
#define NOVA_LANG_MAX 19                 /* CN_LANG's internal slot, kept for source compatibility; no language menu */
const char *tr(const char *en);
const glyph *i18n_glyph(const font *f, unsigned cp, const u8 **blob);   /* a letter from the language's glyph pack, or 0 */
/* b34: the advance of cp in 1/16 px, for text that is only being measured. Non-zero only for packs whose advance is
 * constant (the Chinese one), so that laying out a screen does not pull glyphs from the card: measuring happens once
 * per band, i.e. ten times per frame, for the same characters. 0 = measure the normal way. */
int i18n_adv16(const font *f, unsigned cp);
void i18n_init(void);
void i18n_tick(void);                    /* NOVA's task: switch between English and Chinese */
int  i18n_lang(void);                    /* 1 = English, 19 = Chinese */
int  i18n_wanted(void);
u32  i18n_generation(void);              /* changes whenever the language changes (caches of drawn text) */
const char *i18n_lang_name(int i); int i18n_nlangs(void);
