# NOVA b527 Chinese Custom Firmware · Panasonic Lumix GX85 / GX80

> **✅ Real-hardware verification status**: v5.02 (2026-12-29) and v5.03 have been confirmed working on real GX85 / GX80 hardware; **current release v5.38 (2027-01-01) is written to the card (G: 58C1-0C1D) and the user confirmed on real hardware that rapid continuous switching no longer stutters; other features have not been individually re-verified on real hardware** — cumulative v5.14→v5.38: LUMIX category and 12 tone-only built-in looks removed, borderless lightweight UI, home page top bar removed, compact film / Live LUT preview fast-switch work (pure trailing debounce, 100 ms quiet window, base cache validation, translucent dark panel restored, signed elapsed / commit on held-arrow release, adaptive burst coalescing for human rapid taps) (after upgrading, verify per section 3 of `开发资料/v5.38-发布包/安装说明.txt`) Supports **DMC-GX80 / GX85 / GX7 Mark II**, camera firmware **v1.3 only** (no v1.2, no `NOVA12.BIN`). SD-card payload only: remove the card to return to stock firmware; nothing inside the camera is modified.
>
> **🚀 Install only: open `一键安装/` and double-click `一键开始.bat`, click "Yes" on the one-time User Account Control prompt, then follow the Chinese prompts.** That folder is self-contained and fully offline — no extra downloads, no menu numbers. The WinUSB driver is installed automatically (the helper selects `04DA:2370` and clicks Install Driver itself). Reverse-engineering sources, research reports and extra tools live in `开发资料/`.

This repository is a **Chinese custom and feature-extension branch** of the upstream English [NOVA](https://github.com/frxncyyy/nova) (**v1.0.0 / 2026-12-02**, referred to below as "upstream"). It is not a translation-only fork: on top of the shared loader API level 1 it rebuilds the Chinese UI and on-demand font pack, rewrites the grain/light-effect system, the high-bitrate video system, fine-tuning interaction and cache/prefetch pipeline, and fixes multiple stutters and state-machine edge cases present in rapid operation. **Current sole release: v5.38 (2027-01-01, 21 card-root files).**

**Comparison baseline**: upstream `NOVA-1.0.0.zip` (1,267,168 B, 9 card files, SHA-256 `844a89cff973cfb0728ef96784239b20aaf9ec9bffdf9740c5217d0f8461cc8c`, built 2026-12-02). Both share loader API level 1, but the card file set and memory layout differ — **never mix files from the two**.

---

## 1. Positioning & Compatibility

| Dimension | Upstream English NOVA v1.0.0 | This Chinese fork v5.38 |
|---|---|---|
| Nature | English community firmware, marked pre-release | Chinese custom + self-developed extension branch (b527 → v5.38) |
| Bodies / firmware | GX80 / GX85 / GX7 Mark II, camera 1.2 / 1.3 | Same bodies, camera **v1.3 only** (1.2 retired from v4.74) |
| Card files | 9 (`GX80LDR.BIN`, NOVA12/13, NOVALANG, THEME2UI, THEMEDCW, NOVALUTS, NOVA-MANIFEST.json, README) | **21** (adds `NOVAZH2.BIN`, `NOVALUTS.IDX`, `LUT01..11.GX3`, Chinese LUT name tables, checksum lists, shutter sound; removes language & S9 theme packs) |
| Main payload | `NOVA13.BIN` 637,020 B | `NOVA13.BIN` **577,872 B** (smaller, frees RAM for caches and Chinese) |
| Languages | English + full IT/DE/FR/ES, partial others | **Chinese / English**, on-demand font pack, safe English fallback |
| First install | Upstream cross-platform Installer + Remove NOVA | Bundled **Chinese GUI installer** (`EDTmagiclab/nova-zh-cn` v1.1.1) + one-click Chinese helper; pull card for stock |
| Source | Upstream repository | Full payload source, installer source, LUT tool, per-version research reports and full SHA manifest here |

---

## 2. Complete Numbered List of Upgrades vs Upstream NOVA

Grouped by **Grain & light effects → Video & playback limits → Fine-tuning & imaging → Smoothness → Chinese UI & LUT → Installation & verification**. Smoothness figures come from Unicorn ARM / PC debug simulators and host regressions on this fork's own v4.69/v4.70 baselines (upstream was not timed under the same scripts, so no invented "X% faster than upstream" claims); v5.02 / v5.03 are confirmed working on real hardware; v5.38 is written to the card (G: 58C1-0C1D) and the user confirmed rapid continuous switching no longer stutters on real hardware; other features have not been individually re-verified.

### A. Grain & film light-effect system (1–10)

1. **Explicit grain levels**: upstream `Film default / Off / Low / Standard / High`; this fork removes the ambiguous `Film default` for explicit **`Off / Low / Standard / High`** (`cfg.grain=0..3` + `grain_ver=1` migration).
2. **Collapsible grain-strength submenu**: the three flat rows become one `Grain strength >` row opening a 1/3 submenu (Strength / Grain tone / Colour grain); config keys unchanged.
3. **Real colour dye grain**: adds cyan/magenta/yellow dye-cloud **Colour grain** layered over luma grain, instead of monochrome fine grain or the camera's Rough grain.
4. **Positive / negative grain tone**: Positive puts grain in highlights with lighter midtones; Negative puts grain in shadows/midtones with cleaner highlights; pure black and white stay clean.
5. **HDF highlight diffusion (4 levels)**: `Off / Low / Standard / High`, decoupled from grain strength.
6. **Collapsible Halation group (JPEG photos only)**: toggle + Amount (3) + Range (3) + Diffusion (3) + Colour (3) for red-orange highlight halos.
7. **Date stamp system**: `Off / 7-segment / Dot matrix`, 3 colours (Amber / Orange-red / White), 2 formats (`'YY MM DD` / `YYYY年MM月DD日`), fixed bottom-right with live preview.
8. **Greyed-out rows & cursor skip**: when grain is Off, dependent rows grey out and ↑/↓ skip them.
9. **Thumb-2 assembly + single-pass fusion** (v4.70): hand-written Thumb-2 hot loops (3×3 convolution row, noise hash row) plus fused chroma+luma band pass and a bit-exact BT.601 algebraic simplification. Unicorn Cortex-A7 16 MP dynamic instruction estimate **1,381.0M → 1,131M (−18.1%; luma −18.7%, chroma −15.9%)**, byte-identical output on 18/18 + 24/24 tests. Instruction count, not camera milliseconds.
10. **Pause/resume grain inside full menus** (v4.65): no background grain computation or hook reinstall (historically 30–45 ms) while a full menu is open; resumes once on close or on entering Peek, where the live effect remains visible.

### B. Video system & playback limitations (11–19)

11. **True 4K30 125M** (v4.87): found the NTSC body's correct quality ID **`0x25`** (`0x24` gets written back as `0x28`, i.e. 4K24); 8 copies → QL_SET → br_apply → patch removal. Real recording: `3840×2160 / 29.97 fps / 114.42 Mbps / PANA QFH`. Hidden-quality menu order: Camera menu → 4K 30p 125M → FHD 60p/30p/24p 200M ALL-I → FHD 60p/30p/24p 100M → FHD 60p/30p/24p 50M.
12. **Upstream core video features retained & hardened**: Open gate 4:3 24p (3328×2496 24p), true 4K 24p (24.00p crop / 23.98p / 24.00p full width), Synchro Scan (0.1 Hz steps, live dial tuning in Peek), high-bitrate playback header fix (accepts both `1e 00 00 00` and `1e 00 03 00 <rate>`).
13. **Hidden-quality state machine hardening** (v4.88/v4.89): generation checks on queued jobs, recording guards, patch teardown only after restore setters, 500 ms retry on failed enqueue; removed the MP4 `S+0x15c==5` dependency; Chinese pack load retries every 500 ms.
14. **Fixed blank drive-mode icons at boot** (v4.99 → v5.00/v5.01): root cause was `pstyle_names_enable()`'s LK3 trampoline clobbering caller `r12` (`ip`). Rewrote `pstyle_tr2`/`pstyle_tr3` to save/restore r0–r4, r6, r12, lr; confirmed fixed on real hardware. v5.01 also removed v4.99's startup key guard, which caused 30 s dead keys when powering on in playback.
15. **Separate video / still NR & sharpness**: four `Enhance detail / sharpness` levels and four `Noise reduction strength` levels on the Video page, isolated from Photo via `video_guard`.
16. **Video playback limits (hard boundaries)**:
    - **4K150 / 4K200 banned** — stopped-recording hang (v4.80) and cold-boot hang at 4K200.
    - **No 4K24 125M**; **200M exists only as native FHD ALL-Intra** (60p/30p/24p).
    - **Wait a few seconds after recording before in-camera playback** of hidden-quality clips.
    - **Set Hidden quality back to Camera menu before power-off.**
    - **4K30 125M in-camera playback not separately confirmed**: files record correctly; verify playback on your own body.
17. **Synchro Scan chip limitation** (inherited): status chip hides the LUT name while Synchro Scan is active (known display boundary, not a fault).
18. **Reset NOVA settings blocked while recording** (v4.88).
19. **Smooth highlight & rapid value keys on Video page** (v5.02): settings pages glide; rapid Left/Right on NR or sharpness no longer triggers full-screen redraws.

### C. Fine-tuning & imaging controls (20–30)

20. **One-tap Fine-tune**: button on the home film card (or `FN1`) opens a 7-row pure-options view with no section bars or side curve card — grain, HDF, date stamp, halation, tone tuner and colour mixer.
21. **Fine-tune rapid Left/Right stutter fixed** (v5.02): previously the highlight spring finished visually in ~160–200 ms but `hl_moving()` waited 400–460 ms of invisible tail motion, so quick Left/Right triggered `hl_cancel()` → 10-band full redraw. Now ≤2 px from target counts as settled, and pure Left/Right on `FL_LOCAL` rows redraws only locally — **Date stamp 10 → 4 bands, Grain 4, HDF 3**; non-local theme options still redraw fully; Dial remains navigation.
22. **Unambiguous 4-level sharpness**: upstream `Default / Low / Medium / Max` was confusing ("Default" wasn't weakest, "Low" already added +3). Both Photo and Video now use **`Weakest (body -5, gain 52) / Default (camera, no register write) / Strong (+5, gain 228) / Max (beyond +5, gain 255)`**, `img_ver=2` migration preserving prior gain, new installs default to "Default". Affects JPEG/live view only — **RAW is untouched**. Use Weakest/Default for high ISO or astro.
23. **Dual 4-level noise reduction**: `NR 0 / NR 4 (Default) / NR 8 / NR 12` for both stills and video; `NR 0` is below the camera menu's -5 floor and experimental.
24. **15-axis rear-LCD colour calibration**: brightness/contrast/saturation/temperature/tint/midtone + RGB Gain/Offset/Saturation (−50..+50), 24-patch sRGB chart + 16-step grey ramp, saved as `lcdc0..lcdc14` in `NOVA.CFG`. Approximate implementation; hardware writes not calibrated axis by axis.
25. **Tone tuner / Colour mixer**: contrast, shadows, highlights, levels and saturation/hue for 8 colour bands on any style.
26. **M-mode exposure compensation on by default** (`cfg.ecm=1`), auto-migrated; only reclaims the capability bit NOVA itself set.
27. **Focus peaking boost** (boot-apply fix v4.68): 5 sensitivity levels + "Suppress ISO raise" + 6 custom hardware VOU highlight colours, zero CPU overhead.
28. **Level size** (boot-apply fix v4.68): Stock / Compact / Mini + optional black background removal.
29. **Custom shutter sound & shutdown splash**: `SHUTTER.WAV` or `SHUTTER1..5.WAV`, 4 volumes, instant audition; `SPLASH.BIN` (≤38,912 B) with adjustable hold time.
30. **Photo Style toggles always on** (v4.93): `Cinelike D/V in Photo Style` and `L.Monochrome D in Photo Style` removed from the Photo page (1/10 → 1/8); old `cinelike=0` / `lmonod=0` keys ignored as unknown.

### D. Smoothness & menu animation (31–42)

31. **Peek cache expanded 29 → 53 slots** (v4.69/v4.72): upstream re-reads the SD card on first pass (film tables 2,187 B each, `.GX3` for LUTs) and the 29-slot cache thrashed between films and LUTs. Moved 29 slots to `.far` (free main RAM 39.3 KB → 78.7 KB), then expanded to **53 slots** (FAR 29 + main RAM 24×1641 = 39,384 B) while preserving the full Chinese pack.
32. **±2 neighbour prefetch (80 ms)** around the current preview entry.
33. **Whole-page idle prewarm (150 ms)** (v4.73): 26-film sweep, 51 round trips — v4.70 baseline **26 full FC-MISS on first pass** → v4.72 1 initial miss → **v4.73 0 SD misses entering Peek**; LUT 13 / film 26 entries all CB-HIT.
34. **Prewarm on long-press Fn2 / PLAY direct-to-Peek** (v4.91): those paths skip the full page, so v4.72/v4.73 prewarm never ran. `open_peek()` now warms the active list and the overlaid table. Host A/B (20 rapid taps): LUT apply-frame SD misses **8/10 → 0/10**, film **4/4 → 0/4**, 0 misses across 18 timing combinations.
35. **No writes during compact preview + 2.5 s autosave quiet window** (v4.66/v4.72): upstream wrote `NOVA.NEW` after ~1 s of menu idle (write + readback verify = 3 SD ops), landing between taps. Now menu idle/debounce **1.0 s → 2.5 s**, and compact preview **never writes `NOVA.NEW`** (autosave events = 0); normal save happens on exit.
36. **Grain suspended inside full menus**: debug logs show `GRAIN_SET = 0` while opening/moving; menu grain edits are `suspended skip`; one apply on close.
37. **`FL_LOCAL` deferred coalescing + row-level redraw**: value shows immediately; expensive engine/LUT rebuild coalesces after **140 ms** idle (≤300 ms during hold), forced on release/exit; changed row + value strip only, independent toast strip, fewer dirty bands, full-pixel hash.
38. **Compact preview band clipping**: first frame full screen, then only bands 64..334 (3 fewer composites/hashes per step); byte-identical output.
39. **Spring-animated highlight on settings pages** (v5.02): 700/105 spring; only `SC_PAGE`, while home / Live LUT cursor / page switches / pickers / menu open-close stay instant; jumps directly on multi-row, scroll or overlay moves; any non-navigation input settles immediately with one full redraw.
40. **Removed dead `knob[]` spring** (v5.02): toggle changes show completely on the first frame, then only the 2 toast bands.
41. **Touch misfire fix & inertia tuning**: per-frame `ui_hits_relist` hit-region sync, removed redundant page-turn/bounce animation, inertia decay 330 → 230 ms, zero RAM increase.
42. **Real render progress pumping**: worker calls `ovl_progress_pump()` at every 10% step (10 cells × 60 px).

### E. Chinese UI, status display & LUT (43–50)

43. **On-demand Chinese font pack**: `NOVAZH2.BIN` (797 strings / 608 chars / 6 sizes; v5.12 adds the one menu label “Force MP4 at boot → 开机强制 MP4”, no new glyphs; unchanged from v5.14 through v5.38; 272,386 B / 797 strings / 608 chars) + `cn/src/cn.c`, safe English fallback, 500 ms reload retry.
44. **11 menu themes + 54 icons**: Cloud / Mint / Sky / Peach / Lavender / Teal / Black / Rose / Sand / Ocean / Plum, 54 2-bit 4-level 28×28 icons, circular icon bases, opaque cards; wallpaper and card-usage widgets removed.
45. **Status chip shows both film + Live LUT names** (v4.92/v4.98): upstream-derived 176×28 chip truncated the film name with an ellipsis; expanded to **304×24**, LUT names localised, **all film × 87 LUT combinations shown with 0 truncation** (measured at v4.98: 70 films × 87 LUTs = 6,090 combinations; since v5.15 removed 12 tone-only built-in looks there are 58 films; widest 277 px).
46. **6-line beginner "Import guide"** on the Live LUT page top bar (v4.94–v4.96), plus `.CUB` wording throughout the import dialog: 8.3 filename rules, `LUTS\NAMES.TXT` Chinese alias format, backup warning because import deletes source `.CUB`.
47. **11 preset card-root LUTs + Chinese name chart**: `LUT01..11.GX3`, with `LUT中文名-对照表.txt` and `LUT07-11-说明.txt`; removed Fuji FP-100C / Polaroid / X-T3 series from the Live LUT list; kept `V-Log to 709 / V-Log L V-Gamut / V-Log L lift`.
48. **Bundled LUT Importer v2** (`NOVA-LUT一键导入工具/`): Windows zero-dependency GUI, sniffs `.cube` / `.3dl` / `.spi3d` / `.csp` / `.mga` / `.m3d` / 1D / bare text by content, normalises to 8.3 uppercase 3D `.CUB`, lets you edit short name, Chinese display name and input base before writing, updates `LUTS\NAMES.TXT` and removes stale `.GXC` caches.
49. **"Update firmware & WiFi transfer" page** (v4.97/v4.99): QR removed, replaced with full-width `https://github.com/zxy-10/lumix-gx85-by-xhs-amobai`; companion Wi-Fi APK in `WiFi传图APP-影渡GX85/`.
50. **Removed the 4.5 s warning-style HUD note** on delayed look apply (v4.90); the normal themed status chip is unaffected.

### F. Installation, verification & openness (51–54)

51. **Unmodified upstream Chinese GUI installer + fully offline one-click flow (including automatic driver install)**: `EDTmagiclab/nova-zh-cn` v1.1.1 bundled verbatim (source in `开发资料/安装器源码/`; the upstream zip is unchanged and keeps its SHA-256 — before launch the helper only patches the extracted copy for per-model card naming: China-market DMC-GX85 writes `GX85_V13.bin`, DMC-GX80 writes `GX80_V13.bin`, Japanese GX7MK2 writes `GX7M2V13.bin`, no manual rename needed; card-root handling keeps upstream's single layout for `GX85_` — everything except `DCIM` is moved to `DCIM/NOVAHOLD/<time>/` (with a `.hold` suffix) and only the update file stays in the root; the installer and the helper write the NOVA files back afterwards, nothing is lost), plus Zadig 2.9 and Panasonic's official v1.3 firmware. Double-click `一键安装/一键开始.bat`: it requests administrator rights once (click Yes on the UAC prompt — Windows requires it to install a driver), then verifies all files → waits for the SD card → polls the camera's USB service interface `04DA:2370` every 2 seconds; when WinUSB is missing it **drives the bundled Zadig 2.9 automatically** (lists all devices, checks each entry's USB ID to select `04DA 2370`, clicks Install Driver, and confirms through the Windows device service that WinUSB is bound; only if that fails does it open Zadig for manual fallback) → **calls the installer engine's read-only `check` to see whether the regional video restrictions are already lifted: unlocked passes straight through; otherwise the window lists the 1–6 key steps and waits until the camera reports unlocked before flashing** (one-time prerequisite, never modifies camera data) → launches the Chinese GUI installer (if the read-only check shows the project firmware is already installed, the installer is skipped and the card is written directly; type `I` at the prompt to force the installer for a reflash/uninstall) → waits for the window to close and verifies this run's result (when the installer reaches its final-restart screen the helper prints a cold-start checklist in the console) → detects the re-inserted SD card, writes all 21 v5.38 card files, verifies each hash and ejects safely (before launch the helper swaps the installer's bundled old release `NOVA-1.1.1.zip` in the extracted copy for a NOVA 5.38.0 release built from `卡内文件/`, so the installer's final card step already writes this v5.38 release; step 6 then adds the 3 non-8.3 readme files and verifies all 21 files). No internet, no menu numbers, no manual clicking in Zadig, and no Enter key needed after installing the driver.
52. **Strict v1.3-only gates**: `verify_v13.py` rejects FW=12; v5.38 `_end 0x9019fc`, free 36,356 B, gcap 9,536 B (floor 8,192, 1,344 B margin), far_free 960, CN prefetch pool 15,360 B; `mkv13` 627/0; host animation 22/22, regressions 22/22 ×2 deterministic, CN probe PASS, keyboard fuzz 120 seeds 0 stale.
53. **Full byte-exact checksums**: 190 package SHA-256 entries, 10 card SHA-1 + 10 card SHA-256 entries, repository-wide `MANIFEST-GITHUB-SHA256.txt`.
54. **Fully open source**: complete card source (`src/`, `cn/`, `gen/`, `host/`, `tools/`, `test/`), installer source, LUT tool, per-version reports and previews; `.gitattributes * -text` prevents line-ending corruption.

### G. v5.03–v5.38 updates (55–63)

55. **Viewfinder chip / temporary note banner fade in & out** (v5.05): the normal status chip (304×24) and the temporary note banner shown when a menu closes (640×48) now fade in/out in 32 steps (~220–230 ms), reusing the existing sprite and `chip_alpha()` with no new frame buffers or heap allocations (~92 B static state); the boot chip keeps its 0.5 s fade, and menu / TV / system-UI pre-emption stays hard-cut.
56. **"clip marked playable" success note now green** (v5.05): after recording high-bitrate video the repair-success note used the warning orange-red; v5.05 routes it through `feat_note_ok()` (`T.ok`, RGB 95,211,141), while the failure note stays orange-red `T.warn`. Still shown for 4 s with fade.
57. **v5.04 six-department audit fixes**: recording guard now also covers the window where the shutter is pressed but recording is not yet flagged (menu / video actions / Open Gate / 4K 24p); deleting a card film snapshot while recording is blocked; dial input during highlight glide settles/cancels locally; config writeback double-failure protection (truncated `NOVA.NEW` cleanup, old `NOVA.CFG` kept); Grain size fix; selecting Hidden quality / 4K 24p while Open Gate is on now shows a cleared notice; 5 Chinese strings added.
58. **v5.03 Open Gate conflicts & bitrate audit**: Open Gate conflicts with Hidden quality / 4K 24p are no longer cleared silently but reported and deferred; newly recorded 4K30 125M, FHD 60p 200M and FHD 30p 200M were audited as normal VBR/QP-floor results (encoder/bitrate tables unchanged).
59. **v5.05 verification & gates**: clean main `4180c8f` builds; `verify_v13.py` PASS; host animation 15/15, existing regressions 22/22 ×2 PASS; `mkv13` 626/0; `_end 0x901f04`, free 35,068 B, gcap 8,320 B (128 B margin), far_free 960.
60. **v5.10 reverts the firmware to the v5.05 baseline and adds two home-page hints**: at the user's request the firmware code goes back to v5.05 (main `4180c8f`); the `-Os` build, 21 KB prefetch pool and v5.08 preview warm-up / QBATCH removal from v5.06–v5.09 are **not** in this release. Only `cn/lang/zh.txt`, `cn/src/cn.c` and `src/menu.c` change (+12/−2, final main `69753da`): below the 484×160 Live LUT block on the home page two F_XS lines are added — “长按相册进入胶片预览 / 长按 Fn2 进入 LUT 预览” (English source strings Hold PLAY for film preview / Hold Fn2 for Live LUT preview). Two translations and the character “册” are added, `NOVAZH2.BIN` is rebuilt at 272,364 B (796 strings / 608 chars), and the Chinese prefetch pool shrinks 16,384 → 15,872 B to keep gcap. Gates: `mkv13` 626/0, `verify_v13.py` PASS, host animation 15/15, regressions 22/22 ×2; `_end 0x901dc4`, free 35,388 B, gcap 8,576 B (384 B margin), far_free 960; written to G: 3F66-CBCA, not yet verified on real hardware.
61. **v5.11 fixes bi-directional dial switching in compact film / Live LUT live preview**: in v5.10, `fw.c` `key_after()` mapped the dial in all compact previews to `K_RIGHT`/`K_LEFT`, while in the film strip / Live LUT `key_peek()` `K_RIGHT` means “fine-tune” and exits the compact preview — so dialling down fell into fine-tune and only dialling up selected the previous item. v5.11 adds `menu_compact_list()` (true only for the compact film strip / Live LUT) and `menu_dial_key(d)`: for those two lists `d>0→K_DOWN` (next item) and `d<0→K_UP` (previous item); other compact settings pages keep `K_RIGHT`/`K_LEFT` (value change); non-compact pages and physical arrow keys are unchanged (Right still fine-tunes). Relative to v5.10 (main `69753da`) it is one commit `091ec97` touching only `src/fw.c`, `src/menu.c`, `src/menu.h` (+15/−4), final main `091ec97`; home hints, font pack and prefetch pool/build options are untouched. New host case `test_preview_dial_steps_both_ways`; animation tests 16/16 PASS. `NOVA13.BIN` 578,644 → 578,708 B (+64), `NOVAZH2.BIN` 272,364 B unchanged; `_end 0x901e04`, free 35,324 B, gcap 8,512 B (320 B margin), far_free 960; **written to the card, not yet verified on real hardware**.
62. **v5.12 forces Rec Format=MP4 at boot**: about 1 second after the shooting screen is ready, if the camera Rec Format is AVCHD (`S+0x15c=0`) it calls the camera's own quality setter `0x36c134` (rewritten to `0x36c214` on v1.3) with a stock MP4 qid — the setter derives Rec Format from the qid and runs the camera's own apply chain instead of writing `S+0x15c` directly; already-MP4 or other camera modes (1/6/7) are left alone. Quality prefers the camera-saved MP4 qid (`S+0x1db`, must be in the stock MP4 list `0x1d2100c`), else `0x25` (4K 30p), else the first list entry. Guards: never while the NOVA menu is open or recording; at most 3 attempts, 2 seconds apart; failure falls back to the old path. If Open Gate / 4K 24p / Hidden quality restores were deferred at boot they run after MP4 is applied. New toggle at the end of the Video page **Force MP4 at boot / 开机强制 MP4** (`IT_TOGGLE`, default On, new `NOVA.CFG` key `mp4boot`, default/invalid = 1); Off keeps the camera's own Rec Format; manually selecting AVCHD again is not reverted during the same boot. Relative to v5.11 (main `091ec97`) it is one commit `f326a59` (final main `f326a59`) touching `src/feat.c`, `src/feat.h`, `src/pages.c`, `cn/lang/zh.txt`, `cn/src/cn.c` (+99/−4). `NOVA13.BIN` 578,708 → 579,916 B (+1,208), `NOVAZH2.BIN` 272,364 → 272,386 B (796→797 strings, 608 chars unchanged); `CN_POOLB` 15,872 → 14,528 B (−1,344); `_end 0x901dc4`, free 35,388 B, gcap 8,512 B (320 B margin), far_free 960. New host case `test_boot_forces_mp4`; animation tests 17/17 PASS, regressions 22/22 ×2 PASS; Video page t2 baseline updated (264 px on the right pager/scrollbar area); new screenshots `预览/v512-mp4boot-zh.png` and `v512-mp4boot-en.png`; **written to the card (G: DD20-814C), not yet verified on real hardware**.
63. **v5.13 boot force-MP4 guard + hidden-quality persistence fix**: v5.12 read `S+0x15c` only once early in `feat_boot_apply`, so a camera that loads AVCHD later was missed; success was never re-checked; and on failure `feat_apply_video` ran while the format was still AVCHD, clearing `cfg.vq`, which was then auto-saved as `vq=0`, resetting hidden quality on every boot. Fix: whenever `mp4boot` is On and not recording, every boot arms a guard; after the shooting screen is ready (`0x01d6dbd4=1`), NOVA menu closed and not recording, it waits 1 s then retries AVCHD→MP4 through the camera quality setter every 1.5 s inside a 12 s window; after success it keeps watching for 4 s and re-forces if the format reverts to AVCHD; only format 0 is handled (modes 1/6/7 untouched). If the window expires before MP4 is reached it preserves the `cfg.vq` / Open Gate / 4K 24p intent and restores the video features once MP4 is reached later, instead of the `vq`-clearing failure fallback. Saving: `cfg.vq` changes bypass the 250/500 ms serialization throttle; while the menu is open the `NOVA.NEW` quiet window is shortened from 2.5 s to 250 ms, and closing the menu triggers an immediate full save; other settings stay at 2.5 s (a hard power cut within 250 ms can still lose the last change). Behaviour change: with the switch On, manually selecting AVCHD within the 12 s window after boot is reverted to MP4 (v5.12 did it once); after the window AVCHD sticks until the next boot. Relative to v5.12 (main `f326a59`) it is one commit `6d227f8` (final main `6d227f8` clean), touching only `src/feat.c`, `src/feat.h` (+103/−57); `NOVA13.BIN` 579,916 → 579,940 B (+24); `NOVAZH2.BIN` 272,386 B unchanged; `_end 0x901dc4`, free 35,388 B, gcap 8,512 B (320 B margin), far_free 960, `CN_POOLB` 14,528 B; UI unchanged, no new strings/glyphs, v5.12 baseline reused; `test_boot_forces_mp4` extended with `late_avchd`/`revert`/`fail_keeps_vq`/`quick_save`, animation 17/17 PASS, regressions 22/22 ×2 PASS; **written to the card (G: 58C1-0C1D), not yet verified on real hardware**; the pre-upgrade `NOVA.CFG` had `vq=0`, so re-select hidden quality once after upgrading.

### H. v5.14–v5.38 updates (64–71)

64. **v5.15 removes the LUMIX category and 12 tone-only built-in looks**: the NOVA film library goes 70 → **58 films / 58 looks** (NOVALUTS / LUT / NOVAZH2 untouched); old `NOVA.CFG` auto-migrates: old LUMIX look IDs 59..70 fall back to 0 (no film / camera style), their favourites are cleared, old custom LOOK IDs 71..82 move to 59..70; camera-native Photo Style / L.Monochrome D / Live LUT / V-Log are kept; `cfgreg` rises to 7.
65. **v5.16–v5.24 preview prewarm and UI exploration**: preview prewarm restored (DISP / Try live entries prewarm too) and freed RAM reallocated to the Chinese glyph pool and table caches (`CN_POOLB` 15,360 B); v5.17 editorial panels were tried, v5.18 heavy visual refresh was reported badly slow on real hardware, reverted in v5.19; v5.20 line-only cleanup, v5.22 full square corners (`g_rrect` forwards to `g_fill`), v5.23 idle prefetch of the six home blocks; v5.24 preview-cache changes stuttered on real hardware and were rolled back to the v5.23 baseline in v5.25.
66. **v5.25–v5.32 borderless lightweight UI / home top bar removed**: borderless lightweight UI (decorative frames removed); compact preview becomes a line frame with gradient text, cyan-blue / warm-sand palette and a single-line footer, panel PK_W 236 → 208 px; the NOVA home page drops the whole top strip (NOVA wordmark, battery percentage, clock, film/LUT names) so the six blocks fill the height (`HOME_TOP 56→8`, `HOME_BOT→440`); stills grain pauses while compact preview is open.
67. **v5.33 pure trailing debounce + film shelf MENU without toast**: compact film / LUT preview drops leading / settle / burst and uses pure trailing `LOOK_QUIET_MS` (140 ms in v5.33 → 100 ms in v5.35), commits on the next tick after leaving compact; loading/unloading a film roll on the shelf no longer pops a toast, idle branch uses 4-band dirty regions (6 MENU presses: toast 24→0 frames, stale 6→0).
68. **v5.34 audit and fix of similar stale / delayed applies**: compact↔full page / picker / confirm / adj / touch↔keyboard fully repaint; toast-only branch now covers line count / LUT opacity / cfg.look / lut_shown / touch / pressed; val-less actions (IT_ACTION / COMPARE / help / theme) force full repaint; boot/video guard no longer drops a pending LUT; film / LUT pending saved separately; look_leave sticks for one tick; keyboard fuzz 420 seeds and touch fuzz 200 seeds both 0 stale.
69. **v5.36–v5.37 first-step base cache and quiet-window underflow fix**: Photo Style base cache is kept and validated with `pstyle_nova_base_intact()` over 24 row pointers (falls back to full restore if camera-native Photo Style changed), removing the full base install on the first preview step; compact film / LUT panel restores the translucent dark background `RGBA(8,12,20,196)` (`g_fill_empty` writes premultiplied words directly); `look_t0 / now` comparison becomes signed `int`, fixing uint underflow that made the quiet window expire on the same tick as the press; new `nova_held_arrows()` holds off submission while an arrow is held and commits once on release.
70. **v5.38 adaptive burst coalescing for human rapid taps** (current release): intervals ≤400 ms since the last press enter burst; quiet window = previous interval +60 ms (clamped 160–400 ms), so the next rapid tap always lands inside the window and one final commit happens after the hand stops; isolated single presses >400 ms apart keep 100 ms. Host 10-tap probe: 132–363 ms drops from 10 applies to 2 (first + final), 66/99 ms 1, 429 ms 10 (single-step); the user confirmed rapid continuous switching no longer stutters. Build: main `c62db57` (HEAD `2990304` docs-only 1-line change), `NOVA13.BIN` 577,872 B (SHA-1 `b51b7644…` / SHA-256 `876e2813…`), `_end 0x9019fc`, free 36,356 B, gcap 9,536 B (1,344 B margin), far_free 960, CN pool 15,360 B; `mkv13` 627/0, verify PASS, host animation 22/22, regressions 22/22 ×2, CN probe PASS.
71. **Known boundaries (stated by the release, non-blocking)**: after the hand stops the final frame catches up in ~160–400 ms (following the last rhythm); slow taps >400 ms are not coalesced; the first tap keeps the 100 ms single-press response (132–396 ms taps usually take 2 applies); the audit left 3 Medium items (M1 the table-only first branch of film-less Live LUT is not blocked by a failed base check, M2 small jitter margin at 363–400 ms, M3 look_last_arm / look_burst leaking across preview / full menu) plus L2 (base check covers only PS_A pointers); real hardware confirmed only that v5.38 rapid taps no longer stutter.

### Features intentionally NOT included (honest boundaries)

This is **not** a strict superset of upstream: no S9 full settings menu (145 items + My Menu), no camera native menu themes (`THEME2UI.BIN` / `THEMEDCW.BIN`), no multi-language pack (`NOVALANG.BIN`), no upstream Installer / Remove NOVA, no 1080p USB Webcam app. Known leftovers: same-page non-value state changes not redrawn while a toast is visible (P1), QBATCH rapid presses, some P2/Low items and test gaps (see `开发资料/v5.38-发布包/发布说明.txt` and `研究报告/v538-department-audit.md` inside the full release archive). `.cube` LUTs are not prewarmed and may read the card once on first switch.

---

## 3. Support the Developer

This firmware takes real work: reverse-engineering native trampolines, hand-writing Thumb-2 grain assembly, and chasing menu stutters through both simulators and real hardware. **If NOVA got you a few good shots, consider buying the developer a coffee** — your support funds the next build and testing.

**Where to find the support / donation menu**:

1. Boot into NOVA and switch to the last tab, **`System` (系统)** (ⓘ icon);
2. Scroll to the very last item, **`★ Support the developer` (赞赏, star icon)** — directly **below "Update firmware & WiFi transfer" (更新固件及WiFi传图)**;
3. Press `SET` / Right or tap it: a full-screen page shows the **412×412 radial (sunburst) reward code** on the left (not a standard QR grid — scan with the matching app), with "If NOVA got you a few good shots, buy the developer a coffee. Support funds the next build." and `by xhs: A墨白` on the right;
4. Press `Fn2` or tap "Back" to return.

Support is **completely voluntary and changes no firmware behaviour**. A GitHub Star or sharing the guide with other GX85 users helps just as much.

---

## 4. Repository Layout

The repo is split in three: **`一键安装/` holds only what installation needs (36 self-contained files)**, **`开发资料/` holds reverse-engineering sources, research reports and extra tools**, and **`WiFi传图APP-影渡GX85/` is the standalone phone-side Wi-Fi transfer APK**. Installing never requires touching the last two.

| Path | Purpose |
|---|---|
| `一键安装/` | **Sole install entry, 36 self-contained files** |
| `一键安装/一键开始.bat` | **Double-click for the full offline one-click flow**: one-time admin prompt → check files → wait for card → automatic WinUSB install → read-only region-unlock check with one-time guided unlock (prerequisite for flashing) → upstream installer → verify result → write & verify v5.38 |
| `一键安装/一键更新固件.bat` | **One-click upgrade from an older NOVA to v5.38**: replaces only the SD-card firmware files — no body reflash, no camera connection, no admin; detects the old version, lists files to update, backs up old files to `NOVA-旧版备份\` on the card, keeps `NOVA.CFG`/photos/your own LUTs; reports "already latest" when nothing to do (= `一键开始.bat --update`) |
| `一键安装/小白操作指南.md` | Beginner guide, four red lines, installer 5-stage walkthrough, troubleshooting |
| `一键安装/NOVA-Installer-1.1.1-windows-x64.zip` | Unmodified upstream `EDTmagiclab/nova-zh-cn` v1.1.1 Chinese GUI installer (bundled Python 3.12 + libusb) |
| `一键安装/Zadig/`, `一键安装/松下官方固件/` | Zadig 2.9 + GPLv3 licences; Panasonic official v1.3 archive + checksums |
| `一键安装/卡内文件/`, `一键安装/校验/` | 21 v5.38 card-root files + package SHA-256 list (also used for manual card writes) |
| `WiFi传图APP-影渡GX85/` | **Standalone phone-side tool**: GX85/GX80 Wi-Fi photo-transfer Android APK + third-party licences |
| `开发资料/NOVA-b527-v5.38-发布包-20270101.zip` | Original full release archive (191 files: 106 research reports + 57 previews) |
| `开发资料/v5.38-发布包/` | Extracted release mirror: full source zip (main `c62db57`), changelogs, card & checksum lists (reports/previews are in the full zip) |
| `开发资料/安装器源码/` | Complete source of the upstream Chinese installer |
| `开发资料/NOVA-LUT一键导入工具/` | Any common text LUT → standard `.CUB` with custom Chinese display name |
| `MANIFEST-GITHUB-SHA256.txt` | Byte-exact SHA-256 manifest of every repo file except the manifest itself |

---

## 5. Install (SD-card payload, no flashing tool)

1. Back up existing `NOVA13.BIN`, `NOVAZH2.BIN`, `SHA1SUMS.TXT`, `SHA256SUMS.txt` (full card backup including `LUTS/` recommended).
2. Copy all **21 files** from `一键安装/卡内文件/` to the SD card root, overwriting same names.
   - **From v5.14–v5.37**: only overwrite `NOVA13.BIN` + both checksum lists (the 18 card files whose entries are in the 10-item lists — `NOVAZH2`, `NOVALUTS.*`, `LUT07..11`, `GX80LDR.BIN`, readmes — are byte-identical since v5.14).
   - **From v5.13 or earlier**: overwrite `NOVA13.BIN`, `NOVAZH2.BIN` and both checksum lists (`NOVA13` carries all cumulative v5.14–v5.38 changes; `NOVAZH2` is the font pack introduced in v5.12 and must be updated too); copy all 21 if the card is incomplete.
   - **From anything older than v5.15**: old settings auto-migrate — old LUMIX look IDs 59..70 become 0 (no film / camera style), their favourites are cleared, old custom LOOK IDs 71..82 move to 59..70; camera-native Photo Style / L.Monochrome D / Live LUT / V-Log are kept.
3. Verify 10 card-root files against `一键安装/卡内文件/SHA256SUMS.txt` (10/10).
4. Safely eject the card, insert into the camera, power on.

**Leave untouched**: `NOVA.CFG`, `NOVA.RUN`, `NOVA.NEW`, `LUTS/`, photos and videos. This package **does not include `NOVA12.BIN`**; move any leftover `NOVA12.BIN` off the card — it is for v1.2 only.

### First-time install from stock (requires a one-time loader write)

**Easiest path: open `一键安装/`, double-click `一键开始.bat`, click "Yes" on the one-time User Account Control prompt, then follow the Chinese prompts — fully offline.** Zadig 2.9 and Panasonic's official v1.3 firmware are bundled in the same folder. The helper requests administrator rights once (Windows requires it for driver installation), then in the elevated window verifies SHA-256 hashes, stages the official firmware in Downloads, waits for the SD card, and polls the camera interface `04DA:2370` every 2 seconds. When the WinUSB driver is missing it **drives the bundled Zadig automatically**: presets `List All Devices` and default `WinUSB`, checks each entry's USB ID to select `04DA 2370`, clicks Install Driver, and confirms through the Windows device service that WinUSB is bound before continuing (Zadig may show the device as `DMC-GX85` on China-market bodies, or `Lumix` / `GX80` on other versions; the helper matches by USB ID `04DA 2370`, not by name; the automated phase runs hidden in the background and never pops up repeatedly; only if it fails does the helper reveal that same Zadig window for a manual fallback instead of closing and relaunching it). It then **calls the installer engine's read-only `check` to confirm the one-time region unlock (service mode) — a prerequisite for flashing: unlocked passes straight through; otherwise the window lists the 1–6 key steps (AF/AE LOCK + PLAYBACK + WB at power-on → PLAYBACK → AF/AE LOCK + ISO to power off until the yellow exclamation mark → normal power-on) and only continues once the camera reports unlocked**. It then launches the unmodified upstream 1.1.1 Chinese GUI installer, waits for its window to close and verifies this run's result, then detects the re-inserted SD card and writes + verifies all 21 v5.38 card files (the helper swaps the installer's bundled old `NOVA-1.1.1.zip` for a NOVA 5.38.0 release in the extracted copy, so the installer's final step already writes v5.38; because the upstream manifest only accepts 8.3 names, 3 readme files are still added and all 21 files verified in step 6, so that final card write **cannot be skipped**). If the installer is cancelled or fails, the helper does not touch the card. In the installer, pick the card that is actually in the camera, and wait 2–3 seconds after it says the card is ready/ejected before pulling it out (pulling too early may lose the write and end with `SD loader test FAILED`). When NOVA is already installed the helper skips the installer and writes the card directly (with NOVA's real 2040-byte `GX80LDR.BIN` on the card, the installer's `SD loader test FAILED` is a false alarm); at the installer's final-restart screen follow the cold-start checklist printed by the helper (unplug USB → card into camera → power on for 5–10 s → reconnect USB → then click continue; clicking too early makes the camera read stale results). Already on an older NOVA and only want to upgrade: open `一键安装/` and double-click `一键更新固件.bat` — it replaces only the SD-card firmware files (no body reflash, no camera, no admin), detects the old version, backs up the old files to `NOVA-旧版备份\` on the card, keeps `NOVA.CFG`/photos/your own LUTs, and reports "already latest" when there is nothing to do. Full beginner guide: `一键安装/小白操作指南.md`. Card-write only: `一键开始.bat --card-only` (no admin needed); region unlock only: `一键开始.bat --unlock`; advanced menu: `--menu`; logs: `--logs`.

---

## 6. Checksums & Verification

| Item | Value |
|---|---|
| Package | `NOVA-b527-v5.38-发布包-20270101.zip`, 11,781,909 B, SHA-256 `4ff528cdfeefb909ee60e4e4f27a283db29e117689467878e97e50365adbc33b` (191 files, 190 entries in `发布包-SHA256.txt`) |
| Main payload | `NOVA13.BIN` 577,872 B, SHA-1 `b51b7644cdccf5bed24324f64e4af04cc6964c89`, SHA-256 `876e2813bc14f5fd4ddc65f44a3718086ad4ec15934dc94ac76594dd1ad81061`; `NOVAZH2.BIN` 272,386 B, SHA-1 `b4b8bb7aacc1759c608e2901b219d6241ff1cc45`, SHA-256 `9968af0cdebf2fd29dcc5e32b0e3070f8d88aded69665f4c834dfbfcbf566078` (unchanged since v5.14) |
| Gates | `verify` PASS; `mkv13` 627/0; host animation 22/22, regressions 22/22 ×2, CN probe PASS; `_end 0x9019fc`, free 36,356 B, gcap 9,536 B (floor 8,192, 1,344 B margin), far_free 960, CN prefetch pool 15,360 B |
| Hardware | **v5.02 / v5.03 confirmed working on a real camera**; v5.38 written to the card (G: 58C1-0C1D), user confirmed rapid continuous switching no longer stutters (2027-01-01); other features not individually re-verified |

```bash
sha256sum -c MANIFEST-GITHUB-SHA256.txt          # whole repository
sha256sum -c 校验/发布包-SHA256.txt              # run at the root of the full extracted package (the mirror omits reports/previews)
sha1sum -c SHA1SUMS.TXT && sha256sum -c SHA256SUMS.txt   # card root or 卡内文件/
```

---

## 7. Red Lines, Boundaries & Rollback

- **Do not try 4K150 / 4K200** (hangs). No 4K24 125M; 200M only in native FHD ALL-Intra; 4K30 125M in-camera playback not separately confirmed.
- **Wait a few seconds after recording before playback** of hidden-quality clips; **set Hidden quality back to Camera menu before power-off**.
- Camera firmware **v1.3 only**; `NOVA12.BIN` retired — never mix 1.2 files.
- Whole-page prewarm needs ~0.5–1 s on the LUT / film page; `.cube` and V-Log-base card LUTs are not prewarmed; powering off inside a preview may lose the last preview selection (normal exit saves).
- LCD calibration is approximate; `NR 0` is experimental; use Weakest/Default sharpness for high ISO or astro.
- Temporary stock UI: rename/remove card-root `GX80LDR.BIN`; reset defaults: `System → Reset NOVA settings` or delete `NOVA.CFG`.
- **Rollback**: if v5.38 feels wrong follow "四、回退" in `开发资料/v5.38-发布包/安装说明.txt` — roll back to v5.37 (`NOVA13.BIN` 577,568 B / SHA-1 `176ec10d…` + both checksum lists 531/771 B; `NOVAZH2`/`NOVALUTS`/LUT unchanged) or to the previous release package v5.14 (`NOVA13.BIN` 579,972 B / SHA-1 `4fb99637…` + both lists 541/781 B; `NOVAZH2`/`NOVALUTS`/LUT same as current); v5.13 and earlier are no longer shipped in this repo — get them from your own backup or an older package. **Do not use retired v4.99 / v5.00**. Keep your `NOVA.CFG`, `LUTS/` and media.

---

## 8. Open Source Scope & Licence

This repository opens the complete payload source (main `c62db57`), the Chinese installer source (integrated from [`EDTmagiclab/nova-zh-cn`](https://github.com/EDTmagiclab/nova-zh-cn) v1.1.1), the one-click helper, the LUT tool, per-version research reports and checksum lists. Firmware inherits upstream [NOVA](https://github.com/frxncyyy/nova) **MIT + Commons Clause** (no sales); third-party fonts, film sources and LUTs retain their own licences.

`WiFi传图APP-影渡GX85/` is a **third-party binary APK with no App source**; its embedded LumaLink Apache-2.0 licence and Panasonic / LUMIX trademark notice are in that folder's `第三方许可/`. `一键安装/Zadig/` redistributes the GPLv3 third-party tool verbatim (see `来源与许可.txt`); `一键安装/松下官方固件/` is Panasonic's unmodified official v1.3 upgrade archive, copyright Panasonic, included only to upgrade/restore stock firmware (see `来源与校验.txt`). Decrypted Panasonic firmware images and the 1080p USB Webcam app are not included. Community firmware — flashing and card writes are at your own risk, and are unrelated to Panasonic.
