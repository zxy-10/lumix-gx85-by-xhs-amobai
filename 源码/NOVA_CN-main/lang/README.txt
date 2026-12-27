NOVA translations (Chinese + English only)
=========================================

This firmware keeps only Chinese and English.

- English: the literals in src/ are built in; lang/en.txt is retained as their generated string inventory.
- Chinese: cn/lang/zh.txt plus the glyph/translation card packs NOVAZH2.BIN / NOVAZH.BIN.
- The former per-language NOVALANG.BIN loader and the other lang/*.txt translations have been removed.

Language selection is automatic and uses no card setting:
- camera language byte 1 (English) -> built-in English;
- Chinese and every other/removed camera language -> Chinese (no English fallback).

Build: `python3 gen/mkstrings.py` refreshes lang/en.txt; `cn/tools/mkzh.py` and `mkzh3.py` build the Chinese packs.
