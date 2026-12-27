/* i18n.c -- built-in English only.
 *
 * NOVA used to load NOVALANG.BIN for the other translations. This firmware keeps only
 * Chinese and English: Chinese is provided by cn/ and every English literal stays in
 * the code below. Other languages are intentionally not loaded or offered.
 */
#include "i18n.h"

volatile u32 i18n_stats[6];
int i18n_last_error;

const char *tr(const char *en) { return en ? en : ""; }
const glyph *i18n_glyph(const font *f, unsigned cp, const u8 **blob) { (void)f; (void)cp; (void)blob; return 0; }
int i18n_adv16(const font *f, unsigned cp) { (void)f; (void)cp; return 0; }
void i18n_init(void) {}
void i18n_tick(void) {}
int i18n_lang(void) { return 1; }
int i18n_wanted(void) { return 1; }
u32 i18n_generation(void) { return 1; }
const char *i18n_lang_name(int i) { return i == 1 ? "English" : "?"; }
int i18n_nlangs(void) { return 1; }
