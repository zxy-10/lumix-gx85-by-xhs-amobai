# NOVA Chinese Custom Firmware · Panasonic Lumix GX85 / GX80

This repository is the **Chinese custom fork** of the open-source project **[NOVA](https://github.com/frxncyyy/nova)** (**the original English release**, latest **v1.0.0 / 2026-12-02**, referred to below as "upstream original"). It is neither the upstream firmware itself nor a plain translation: on top of the upstream SD-card payload it rebuilds the Chinese/English UI, drops the S9 menu and camera-menu theming, replaces the built-in LUT library and card-root LUT slots, and adds self-developed features such as authentic film grain/halation, Thumb-2 acceleration, a 53-slot table cache with whole-page warm-up, 15-axis LCD calibration, and separate four-level NR/sharpness for stills and video. **Only release: v4.93 (2026-12-28, b527 line, camera firmware v1.3 only)**; older release packages have been removed; the b527 baseline source and tools remain.

> **v4.93 key change**: both Photo Style toggles (Cinelike D/V, L.Monochrome D) are now always on and removed from the Photo menu (1/10 → 1/8). Accumulates v4.74–v4.93, **camera firmware v1.3 only, no `NOVA12.BIN`**, 21 card files. See `v4.93-发布包/` and `NOVA-b527-v4.93-发布包-20261228.zip`. The detailed upstream comparison, smoothness benchmarks and UI previews below use **v4.73** as the historical comparison baseline (`源码/NOVA-b527-v4.73/` is retained; v4.93 builds on top, see "Latest release (v4.93)").

> All comparisons below refer to upstream `frxncyyy/nova` **`NOVA 1.0.0`** SD-card package `NOVA-1.0.0.zip` (1,267,168 B, SHA-256 `844a89cff973cfb0728ef96784239b20aaf9ec9bffdf9740c5217d0f8461cc8c`, build date 2026-12-02T14:54:23Z, loader API level 1). This fork shares **loader API level 1** with upstream; v4.73 and earlier support camera firmware 1.2 / 1.3, while **v4.92 is v1.3 only**. Card file sets and memory layouts differ — **do not mix files between them**.

This is a **fully open-source repository**: ready-to-copy card files (`卡内文件/` and `v4.93-发布包/卡内文件/`), complete v4.93 source (`v4.93-发布包/源码/NOVA-b527-v4.93-完整源码-20261228.zip`), historical v4.73 comparison-baseline source (`源码/NOVA-b527-v4.73/`, 232 entries), baseline b527 source (`源码/NOVA_CN-main/`), reverse-engineering / build / regression / packaging tools (`逆向工具/` plus `tools/`, `gen/`, `host/` in the source trees), research reports and UI previews (`v4.93-发布包/研究报告/`, `预览/`), acceptance reports and on-camera telemetry (`验收报告/`), plus full Chinese/English documentation and SHA-1 / SHA-256 manifests.

> Included: the NOVA SD-card payload, Chinese language pack, all self-developed source/tools, plus the **Chinese-localized body firmware installer** integrated from `EDTmagiclab/nova-zh-cn` v1.1.1 (`机身固件安装程序/`, with a one-click Chinese helper and full installer source). Still NOT included: the 1080p USB Webcam app and decrypted Panasonic firmware images. A stock camera needs the one-time body preparation; afterwards updates are card-root file replacement.

---

## Comparison with the original English NOVA (upstream v1.0.0 ↔ this fork v4.73, historical baseline)

### 1. Scope, distribution and compatibility target

| Dimension | Upstream original English NOVA v1.0.0 | This Chinese fork v4.73 |
| --- | --- | --- |
| Repository & role | [`frxncyyy/nova`](https://github.com/frxncyyy/nova), original English community firmware for GX80/GX85/GX7 Mark II, labelled **pre-release** | This repository, Chinese-localized and extended fork on an independent version line (b527 → v4.73) |
| Release date | 2026-12-02 (v1.0.0, only formal release) | b527 baseline 2026-12-19 → v4.61…v4.73; latest v4.73 on 2026-12-26 |
| Camera / firmware | DMC-GX80 / GX85 / GX7 Mark II; Panasonic firmware **1.2 / 1.3**; loader API level **1** | Lumix GX80 / GX85; Panasonic firmware **1.2 / 1.3**; loader API level **1** (identical) |
| Verification status | Author fully tested firmware 1.2 and 1.3 on their own GX80 (region EG), including installers, Remove NOVA, all features and USB Webcam; **macOS builds untested on a Mac** | b527 baseline rebuilt for ARM byte-identically with on-camera telemetry; v4.70/4.72/4.73 verified mainly with Unicorn and PC emulator byte-for-byte comparisons; **real-camera switching latency not systematically measured yet**; LCD calibration hardware writes not calibrated item by item on a real unit |
| Distribution | `NOVA-1.0.0.zip` (1,267,168 B, 9 card files) + cross-platform Installer (Win/macOS/Linux) + standalone `NOVA Webcam` app (GPL-2.0) + `NOVA-MANIFEST.json` | `NOVA-b527-v4.93-发布包-20261228.zip` (8,021,061 B, 63 entries, 21 card files) + extracted `v4.93-发布包/` + all self-developed source, build and reverse-engineering tools, research reports, previews, SHA-1/SHA-256 manifests + Chinese-localized body installer; **no Remove NOVA or Webcam app** |
| License | NOVA & Installer: MIT + Commons Clause (no selling); Webcam: GPL-2.0 | Inherits MIT + Commons Clause; all self-developed source, tools, language pack and documentation open here; third-party fonts/film sources/LUTs keep their own licences |
| First-time patch / updates | One-time Installer; updates replace card-root files while keeping `NOVA.CFG` and `LUTS/` | Same one-time upstream Installer; updates replace this fork's card-root files, **firmware and `NOVAZH2.BIN` must be updated together**, keep your own `NOVA.CFG` |

### 2. Card-root file comparison (upstream 9 files ↔ this fork 23 files)

| File | Upstream v1.0.0 | This fork v4.73 | Difference |
| --- | --- | --- | --- |
| `GX80LDR.BIN` | 2,008 B<br>`2cf357fb61fa6ab07c4cf0373508d10b85710990` | 2,040 B<br>`ab58e8ee9c643c13bd284f06e273be6b0d7db390` | Rewritten launcher; picks v1.2 / v1.3 payload by camera firmware (same as v4.70; replaces the old 2,048 B loader) |
| `NOVA12.BIN` | 636,900 B<br>`902c93ea97cb5dbeb05908c30293d75489448f13` | 581,664 B<br>`cdb1a3c97e4eeb24bf5b2609b44390679db20a22` | 55,236 B smaller: Chinese engine + custom modules instead of S9 menu/theme assets; 36,668 B free main RAM, `_end 0x9018c4` |
| `NOVA13.BIN` | 637,020 B<br>`ec603cfefbc671c82d12c77f980a19ff2ae76a62` | 581,992 B<br>`b4076d03859455a963289d8e59cb475078dff8b3` | 55,028 B smaller; 36,348 B free main RAM, `_end 0x901a04` |
| `NOVALANG.BIN` | 183,584 B<br>`89ecd4ef53b4ef86cbcb62eba83fe1fb51203ee0` | **absent (removed)** | Upstream multi-language pack (IT/DE/FR/ES complete; FI/PL/RU/PT/NL partial); this fork ships Chinese/English only |
| `NOVAZH.BIN` / `NOVAZH2.BIN` | absent | b527 baseline had `NOVAZH.BIN` 721,390 B; v4.73 ships only `NOVAZH2.BIN` 270,930 B<br>`786f6f81a22f97f61a3ac713935516e33ff3757b` | Added on-demand Chinese glyph engine (748 strings / 581 chars / 6 font sizes), safe English fallback; `NOVAZH2.BIN` must be updated with the firmware |
| `THEME2UI.BIN` / `THEMEDCW.BIN` | 42,356 B / 74,172 B<br>`f331c13c…` / `ddae15e4…` | **absent (removed in b157 / b168)** | Upstream S9-style menu and camera-menu theme assets; `theme2.c` / `s9menu.h` remain in source but are excluded from the slim build, replaced by 11 built-in menu themes |
| `NOVALUTS.BIN` | 721,120 B<br>`499fd5c27665e68ca0d9149702010213946de237` | 157,060 B<br>`0d4f9af9e11edf5f724d6f3136a20c03cc4c48b2` | Built-in film/LUT library slimmed to ~21.8% of upstream size; since v4.69 29 LUT cache slots live in `.far`, expanded to 53 slots in v4.72 |
| `NOVALUTS.IDX` | absent | 1,428 B `1e8f7ee046ec486f120a8c7a1b01417862039392` | LUT index added by this fork |
| `LUT01.GX3` – `LUT06.GX3` | absent (upstream uses `LUTS/*.CUB`) | 2,203 B each (Kodak 5207 / Film / GuZao / Leica / Movie / QingTian) | Stock card-root LUT slots pre-shipped by this fork |
| `LUT07.GX3` – `LUT11.GX3` | absent | 2,203 B each (FujiCC / FujiNC / CoolWhite / RicohNeg / RicohPos) | 5 added GX3 LUTs with Chinese labels translated via the glyph pack; see `LUT中文名-对照表.txt` |
| `NOVA-MANIFEST.json` | 1,353 B | absent | Upstream JSON manifest; this fork uses `SHA1SUMS.TXT`, `SHA256SUMS.txt`, package SHA256 lists and repository-wide `MANIFEST-GITHUB-SHA256.txt` |
| `README.txt` | 1,062 B (English) | `README.txt`, `发布说明.txt`, `安装说明.txt`, LUT name maps | Much fuller Chinese docs plus 11 per-version research reports and 8 previews |
| Other card-root files | absent | `NOVA.CFG` (optional sample), `SHUTTER.WAV`, `LUT07-11-说明.txt`, `SHA1SUMS.TXT`, `SHA256SUMS.txt` | Optional assets and checksum manifests; skip `NOVA.CFG` to keep your own settings |

### 3. Feature comparison matrix

**Languages, menus and UI**

| Feature | Upstream original English NOVA v1.0.0 | This Chinese fork v4.73 |
| --- | --- | --- |
| Languages | English built in; IT/DE/FR/ES complete, FI/PL/RU/PT/NL partial (`NOVALANG.BIN`) | **Chinese/English only**; `NOVALANG.BIN` removed; Chinese implemented by `cn/src/cn.c` + `NOVAZH2.BIN` with English fallback; film-shelf names stay English while Live LUT names display in Chinese |
| Lumix S9-style full settings menu | Yes: unified menu for all 145 camera settings + My Menu | **No**: `s9menu.c` not compiled since b167, no-op stubs remain |
| Camera menu theme | Yes: Camera menu theme (`THEME2UI.BIN` / `THEMEDCW.BIN`) | **No**: removed since b157; `theme2` excluded from the build |
| Themes & icons | Upstream theme system | **11 menu themes** (Cloud/Mint/Sky/Peach/Lavender/Teal/Black/Rose/Sand/Ocean/Plum), 54 2-bit 4-level 28×28 grey icons, round icon badges, opaque cards and 4-swatch theme preview; **wallpaper feature removed** along with "Card usage" |
| Other menu features | Start-up indicator, shutter count, auto-saved settings, Peek | All retained; System page keeps `Card free`, temperature, battery, shutter count, firmware |

**Film, LUTs and imaging**

| Feature | Upstream original English NOVA v1.0.0 | This Chinese fork v4.73 |
| --- | --- | --- |
| Film simulations | 82 film stocks + 14 Lumix looks, Film WB, Tone tuner, Colour mixer, hardware 3D LUT | Same engines, slimmed built-in library (157,060 B `NOVALUTS.BIN`); film-shelf names untranslated |
| Real-Time LUTs (Live LUT) | 300+ built-in LUTs + custom `LUTS/*.CUB`, V-Log L base | 3D LUT / Live LUT retained; adds card-root `LUT01–11.GX3`; removes Fuji FP-100C, Polaroid and X-T3 series from the Live LUT display list; adds `lut_strength` memory and adaptive switch gap |
| Film grain | 5 levels: `Film default / Off / Low / Standard / High`, fine grain or camera Rough grain | **"Film default" removed; explicit 4 levels** `Off / Low/Fine / Standard/Mid / High/Coarse` (`grain=0..3` + `grain_ver=1` migration); adds authentic film grain, colour dye grain, **date stamp** and **soft-threshold three-scale halation** (decoupled from grain, JPEG only) |
| Grain performance | Upstream C / scalar path | **v4.70 adds `src/g9grain_arm_asm.h` hand-written Thumb-2 hot loops + fused chroma/luma pass**: ~18.1% fewer estimated instructions than v4.69 with byte-identical output (18/18 + 24/24); real-camera timing not measured |
| NR & sharpness | Camera native + experimental video Texture | **Separate four-level sets**: stills `nr_mode` + `still_sharp`, video `video_nr` + `texture`, isolated by `video_guard`; legacy configs migrate via `img_ver=1` |
| Screen calibration | None | **15-axis LCD calibration** (brightness/contrast/saturation/temp/tint/midtones + per-channel R/G/B gain/offset/saturation, -50..+50), 24-patch sRGB chart + 16-step grey preview, stored in `lcdc0..lcdc14`; approximate implementation, hardware writes not calibrated on a real unit |

**Exposure, video and connectivity**

| Feature | Upstream original English NOVA v1.0.0 | This Chinese fork v4.73 |
| --- | --- | --- |
| Exposure compensation in M | Supported as an option | Retained and **ON by default** (`cfg.ecm=1`, legacy config migration, applied once at boot; only clears the capability bit NOVA set, never rewrites the camera menu) |
| Video modes | Open gate 4:3 24p, true 4K 24p, hidden FHD high bitrates, no 29:59 limit, Synchro Scan, Frame guides | Core hidden-quality / Open gate / 4K 24p / Synchro Scan retained; adds high-bitrate playback header fix (accepts both `1e 00 00 00` and `1e 00 03 00 <rate>`) |
| USB Webcam | 1080p 30 fps + cross-platform `NOVA Webcam` app (GPL-2.0) | **Not provided** (SD-card payload and Chinese fork source only) |
| First-time installer | Windows / macOS / Linux `NOVA Installer` + `Remove NOVA` | **Not provided**; use upstream Installer once to patch the loader |

**Interaction, caching and stability**

| Feature | Upstream original English NOVA v1.0.0 | This Chinese fork v4.73 |
| --- | --- | --- |
| Touch & redraw | Large-tile touch menu, drag scrolling, Peek | Adds touch mis-tap fix, `FL_LOCAL` coalesced deferred apply (140 ms / 300 ms periodic commit), row-level and toast-only partial repaint, menu dirty-band refresh + full-pixel hash, inertial/spring feel tuning |
| Peek cache | Basic Peek | v4.69 moves 29-slot cache into `.far` freeing ~39 KB main RAM → v4.72 expands to **53 slots** + ±2 neighbour prefetch + no `NOVA.NEW` writes during Peek → **v4.73 idle whole-page warm-up** (emulator: 13 LUT / 26 film tables warmed, 0 SD misses entering Peek; real-camera latency unmeasured) |
| Boot-apply fixes | — | v4.68 fixes `level_size` and focus peaking boost (`peak_sens`/`peak_noiso`/`peak_col`) not applying at boot; level gauge gains Stock/Compact/Mini sizes and optional black-background removal; peaking gains 5 sensitivity levels and 6 stroke colours |
| Progress display | — | Render worker pumps progress at every 10% step; 10 blocks × 60 px fix |
| Shutter sound / splash | See upstream docs | Retains/extends custom shutter sound (`SHUTTER.WAV`, `SHUTTER1..5.WAV`, 4 loudness levels, menu audition) and `SPLASH.BIN` shutdown splash (≤ 38,912 B) |

### 4. Compatibility verdict

- **Shared**: both are non-invasive SD-card payloads that only modify RAM and never write into camera memory; both target GX80/GX85 Panasonic firmware **1.2 / 1.3**, loader API level 1; removing the card or deleting card-root `GX80LDR.BIN` boots stock; both require the upstream Installer for the one-time loader patch.
- **Different**: upstream's `NOVALANG.BIN`, `THEME2UI.BIN`, `THEMEDCW.BIN` and `NOVA-MANIFEST.json` do not exist here; this fork's `NOVAZH2.BIN`, `NOVALUTS.IDX` and `LUT01..11.GX3` do not exist upstream; `GX80LDR.BIN`, `NOVA12.BIN`, `NOVA13.BIN` and `NOVALUTS.BIN` share names but differ completely in size, hashes and memory layout.
- **Never mix files**: do not combine files from upstream `NOVA-1.0.0.zip` and this fork on the same card. When switching in either direction, clear the old NOVA files from the card root and copy the complete target set, keeping your own `NOVA.CFG` (mind the four-level NR/sharpness, grain and `img_ver`/`grain_ver` migration) and `LUTS/` folder. Get upstream packages and the Installer from [`frxncyyy/nova` releases](https://github.com/frxncyyy/nova/releases).

### 5. Advantages of this fork over the upstream original (smoothness first)

> Scope: upstream v1.0.0 and this fork share the same underlying Peek, autosave, grain-install and progress code paths, so the stutter causes below exist in upstream too. All numbers come from Unicorn and PC debug-emulator runs against this fork's **v4.69 / v4.70 baselines** (upstream v1.0.0 was not benchmarked with the same debug scripts, so no invented "percentage faster than upstream" claims). Every optimization below keeps **image output or UI byte-identical** — smoothness is not bought by degrading image quality.

#### ① Smoothness (primary advantage, by stutter source)

| Stutter scenario | Upstream original v1.0.0 mechanism | This fork v4.73 fix | Quantified evidence |
| --- | --- | --- | --- |
| **Fast LUT / film switching in Peek** | First pass reads the card per item: film tables 2,187 B each from `NOVALUTS.BIN`, LUTs from `.GX3`; 29-slot cache thrashed by film↔LUT, `film_cache` only 18 slots (same lineage as v4.70) | v4.69 moves all 29 cache slots into `.far` to free main RAM → v4.72 expands to **53 slots** (FAR 29 + main RAM 24×1641 = 39,384 B) + ±2 neighbour prefetch (80 ms) → **v4.73 warms the entire table group on idle full LUT / film-shelf pages after 150 ms**, with ±2 fallback inside Peek | 51-look sweep of a 26-film group: v4.70 baseline had **26 FC-MISS on the first pass** → v4.72 only 1 initial miss; v4.73 after whole-page warm-up: LUT 13 items / film 26 items enter Peek with **0 SD misses**, 20× b2 and 25× b1 film toggles all CB-HIT, even waiting only 264 ms then fast-tapping hits all |
| **Autosave writes during Peek / menu** | Writes `NOVA.NEW` after ~1 s idle (write + read-back verify = three SD operations), landing between ~1 s taps | v4.66 menu idle window & debounce **1.0 s → 2.5 s** with timer reset on menu open; v4.72 **no `NOVA.NEW` writes at all during compact Peek** (normal save on leaving Peek / closing menu) | ~1.19 s tap script: v4.65 wrote **1.05 s** after the last edit → v4.66 waited **2.64 s**; v4.72 LUT / film preview runs had **0 autosave events** |
| **Opening / navigating / confirming menu with grain on** | `grain_apply()` reinstalls grain 800 ms later while the full menu is open (`grain_set` + `g9g_hook_set3`, historically measured **30–45 ms**), and the grain stage keeps running behind the menu | v4.65 `grain_pause()` / `grain_resume()` + suppress all grain installation while a full menu is open; patch stays installed, stub passes through; restore and apply once on menu close or Peek entry (Peek still shows live grain) | Debug log: **0 `GRAIN_SET`** while opening and navigating; in-menu strength change is `suspended skip`; one `GRAIN_SET` on close; second Peek round-trip is `cachehit` |
| **Engine / LUT rebuild and full-screen repaint on value change** | Every change immediately triggers expensive rebuild and full-screen redraw | b527 `FL_LOCAL` rows update the display instantly while expensive engine/LUT rebuilds coalesce **140 ms** after input stops (300 ms periodic commit during a long hold), flushed before release/leaving menu/key switch; only the edited row and value bands repaint, toast-only repaint, menu dirty-band refresh + full-pixel hash | Repeated rebuilds and full-screen compositing eliminated; 5 UI pages + 2 Peek screenshots byte-identical to v4.70 |
| **Redundant compact preview compositing** | Dirty bottom edge 480 while the panel ends at 334; 3 bands below still composited and hashed every step | v4.72 first frame full screen, then only `PK_Y..PK_Y+PK_H = 64..334` (temporarily 480 for toast, one extra clear frame after) | 3 fewer bands composited/hashed per step; byte-identical picture |
| **Grain rendering itself (export time)** | C / scalar hot path | v4.70 adds `src/g9grain_arm_asm.h` hand-written **Thumb-2 assembly** (3×3 convolution row + noise hash row), exact BT.601 algebraic cancellation (not an approximation), and **single-pass fused chroma+luma** `g9g_band_fused`, eliminating one full-frame Y pass | Unicorn Cortex-A7, 16MP estimated dynamic instruction count vs v4.69: luma −18.7%, chroma −15.9%, separate total −17.2%, **fused 1,381.0M → 1,131M (−18.1%)**; 18/18 + 24/24 byte-identical. **Instruction counts, not camera milliseconds** |
| **Main RAM vs cache contention** | 29-slot LUT cache competes with the Chinese pack for main RAM | v4.69 moves cache to `.far`, free main RAM 39.3 KB → 78.7 KB; v4.72 spends 39,384 B of it on 53 cache slots while keeping the full Chinese pack need 26,302 B (9,986 / 10,306 B spare) | 85 LUTs read twice = 170/170 success; correct 29-slot eviction; `.far` tail spare 960 B (v13) / 1,216 B (v12) unchanged |
| **Stalled progress bar** | Camera does not schedule NOVA tasks during the JPEG capture hook, so progress stalls | Render worker calls `ovl_progress_pump()` directly at every 10% step; 10 blocks × 60 px | Progress advances truthfully instead of freezing on one block |
| **Touch scrolling / animation feel** | Mis-taps on the row above after a list stops; redundant page-turn / overscroll animations | Fixes `ui_hits_relist` hit-range sync per frame; strips redundant animations; retunes inertia decay 330→230 ms, overscroll rebound and list/switch springs | Fewer mis-taps, tighter feel; zero RAM increase |

#### ② Other advantages

- **Full Chinese experience**: Chinese/English only, on-demand `NOVAZH2.BIN` glyph pack (748 strings / 581 chars / 6 font sizes, safe English fallback), Live LUT Chinese name map, colloquial help text; upstream instead ships English + `NOVALANG.BIN` multi-language pack.
- **More in-camera customization and imaging control**: 15-axis LCD calibration (24-patch chart + 16-step grey preview), separate four-level NR/sharpness for stills and video, authentic film grain + date stamp + three-scale halation decoupled from grain, 5 added GX3 LUTs, 11 menu themes with 54 2-bit icons, custom shutter sound and shutdown splash.
- **Better defaults and fixes**: M-mode exposure compensation ON by default with legacy config migration; v4.68 fixes level-gauge size and focus peaking boost not applying at boot; high-bitrate playback header fix.
- **Everything open**: all self-developed source, build/reverse-engineering tools, 11 per-version research reports, 8 previews, emulator tools and SHA-1/SHA-256 manifests are in this repository.

#### ③ Honest limits

- Every smoothness number above comes from **Unicorn ARM and PC debug emulators**, not real-camera milliseconds; **real-camera switching and export latency have not been systematically measured** — judge by your own unit.
- Whole-page warm-up needs about **0.5–1 s** idle on the LUT / film-shelf page; entering Peek immediately and fast-tapping can still trigger one or two card reads; a long-press PLAY/Fn2 directly into Peek skips the warm-up phase; `.cube` LUTs and V-Log base card LUTs are not warmed.
- Since v4.72, powering off inside Peek may lose the last preview selection (normal exit / closing the menu saves); the off-menu glyph cache shrank to ~10.3 KB and its effect on off-menu Chinese HUD needs real-camera confirmation.
- This fork is not a strict feature superset: it does not include the upstream Installer, Remove NOVA, 1080p USB Webcam app, S9 full-settings menu, camera-menu theme or multi-language pack; screen calibration is an approximation whose hardware writes are not calibrated item by item on a real unit; `NR 0` is experimental.

---

## UI previews (menus & live Peek views)

The 8 images below live in `v4.93-发布包/预览/`. They are the release package's own UI previews rendered by the PC simulator (byte-identical to the corresponding version's UI), showing the Chinese menus and live Peek views.

### Live Peek views (v4.73: 53-slot cache + whole-page warm-up)

| Live LUT · Peek view | Colour film · Peek view |
| --- | --- |
| <img src="v4.93-%E5%8F%91%E5%B8%83%E5%8C%85/%E9%A2%84%E8%A7%88/v4.73-Peek-LUT%E9%A2%84%E8%A7%88.png" width="360"><br>`5/15`, Chinese LUT names (Film / GuZao / Leica / Movie / QingTian / FujiCC …); 10 fast toggles after warm-up = 0 SD misses | <img src="v4.93-%E5%8F%91%E5%B8%83%E5%8C%85/%E9%A2%84%E8%A7%88/v4.73-Peek-%E8%83%B6%E7%89%87%E9%A2%84%E8%A7%88.png" width="360"><br>`1/26` colour-film group (Ektar 100 / Elite Color 200 / Gold 200 …); 20× b2 and 25× b1 toggles all CB-HIT after warm-up |

### Real-Time LUT menu & home screen (v4.69)

| Real-Time LUT full page | Home screen · Kodak 5207 LUT active |
| --- | --- |
| <img src="v4.93-%E5%8F%91%E5%B8%83%E5%8C%85/%E9%A2%84%E8%A7%88/v4.69-%E5%AE%9E%E6%97%B6LUT%E9%A1%B5-%E5%9B%9E%E5%BD%92%E5%AF%B9%E6%AF%94.png" width="360"><br>Opacity 100%, Chinese card-LUT names, V-Log to 709 / V-Log L V-Gamut / V-Log L lift, card-LUT management on the right | <img src="v4.93-%E5%8F%91%E5%B8%83%E5%8C%85/%E9%A2%84%E8%A7%88/v4.69-%E5%AE%9E%E6%97%B6LUT%E9%A1%B5-%E6%9F%AF%E8%BE%BE5207-%E7%94%9F%E6%95%88.png" width="360"><br>Portra 400 film + Kodak 5207 Real-Time LUT active, top bar shows the current combination |

### Fine-tune page: grain layout, greying & cursor skip (v4.63 / v4.64 / v4.66)

| v4.63 three-step comparison (760×1732) | v4.64 three-step comparison (760×1732) |
| --- | --- |
| <img src="v4.93-%E5%8F%91%E5%B8%83%E5%8C%85/%E9%A2%84%E8%A7%88/v4.63-%E9%A2%97%E7%B2%92%E5%B8%83%E5%B1%80%E8%BF%98%E5%8E%9F%2B%E5%85%B3%E9%97%AD%E7%81%B0%E5%8C%96-%E9%A2%84%E8%A7%88.png" width="300"><br>① Grain strength / Colour grain / Grain tone layout restored; ② dependent rows greyed when strength is Off; ③ greyed rows scroll past on ↓ | <img src="v4.93-%E5%8F%91%E5%B8%83%E5%8C%85/%E9%A2%84%E8%A7%88/v4.64-%E7%81%B0%E8%89%B2%E8%A1%8C%E5%85%89%E6%A0%87%E8%B7%B3%E8%BF%87-%E9%A2%84%E8%A7%88.png" width="300"><br>Cursor skips disabled grey rows: with grain Off it jumps from Colour grain past Grain tone to Date stamp, and likewise upward |

| v4.66 grain strength Off | v4.66 grain On |
| --- | --- |
| <img src="v4.93-%E5%8F%91%E5%B8%83%E5%8C%85/%E9%A2%84%E8%A7%88/v4.66-%E5%BD%93%E5%89%8D%E9%A2%97%E7%B2%92%E9%A1%B5%E9%9D%A2-%E5%BC%BA%E5%BA%A6%E5%85%B3%E7%81%B0%E5%8C%96%E8%B7%B3%E8%BF%87.png" width="360"><br>Greyed rows + cursor skip active; right-hand preview shows the seven-segment date stamp | <img src="v4.93-%E5%8F%91%E5%B8%83%E5%8C%85/%E9%A2%84%E8%A7%88/v4.66-%E5%BD%93%E5%89%8D%E9%A2%97%E7%B2%92%E9%A1%B5%E9%9D%A2-%E9%A2%97%E7%B2%92%E5%BC%80.png" width="360"><br>Grain Low, Colour grain On, Grain tone Positive, with the positive-tone help card on the right |

---

## Source-only follow-up: explicit four-level sharpness (v4.73 source, not packed into card BINs)

The sharpness menu in `源码/NOVA-b527-v4.73/` now has **four explicit levels from weakest to strongest**, so weakest / default / strongest are unambiguous (the old `Default / Low / Medium / Max` was misleading: Default was "unchanged", not weakest, and Low was already body +3). The vague `Low / Medium` steps are dropped. Both Photo (Enhance detail / sharpness) and Video (Enhance detail / sharpness) share the same choices:

| Level (weak → strong) | UI label | `MG_IMG_SHARP` gain written | Equivalent body sharpness |
| --- | --- | --- | --- |
| 0 | Weakest (-5) | **52** | -5, weaker than the body default |
| 1 | Default (body) | **not written** | keeps the camera's current -5..+5 setting |
| 2 | Strong (+5) | 228 | +5 (camera menu maximum) |
| 3 | Max (beyond menu) | 255 | beyond the camera menu limit |

- **CFG & migration**: `cfg.texture` / `cfg.still_sharp` encode 0..3 and `img_ver` is bumped 1→2. Existing `NOVA.CFG` files (`img_ver=1` or no key) migrate once (old 0 Default / 1 Low → new 1 Default with no forced sharpening; old 2 Medium(+5) → new 2 Strong(+5); old 3 Max(255) → new 3 Max(255)), so existing gains are preserved; fresh installs default to 1 (body untouched) and do not trigger an engine override.
- **What it does to a photo**: `feat_ip_edit` writes four detail-gain registers (`MG_IMG_SHARP`) every frame (128 = body 0, -5..+5 = 52..228), raising or lowering edge contrast and detail strength in the JPEG/live-view pipeline. Higher gain sharpens texture but also amplifies high-ISO noise and the sensor grain NOVA's grain effect deliberately reveals with low NR + high detail gain; **RAW bypasses these registers completely**, and NR remains on its separate four-level `NR 0 / NR 4 (default) / NR 8 / NR 12` control. Pick **Weakest** or **Default** for high ISO / astrophotography.
- **Packaging state**: this change touched `源码/NOVA-b527-v4.73/` (`src/pages.c`, `src/feat.c`, `src/feat.h`, `src/monograin.c`, `src/monograin.h`, `cn/lang/zh.txt`) and was carried forward into the v4.74–v4.93 line, compiled into `v4.93-发布包/卡内文件/NOVA13.BIN`. Root baseline `卡内文件/` still carries the original four-level menu.

---

## Latest release (v4.93 · 2026-12-28)

Complete directory: `v4.93-发布包/` (`README.txt`, `发布说明.txt`, `安装说明.txt`, `卡内文件/`, `校验/`, `源码/`, `研究报告/`, `预览/`); original archive: `NOVA-b527-v4.93-发布包-20261228.zip` (8,021,061 B, SHA-256 `b145b0dfea285a1d78f2802421b125d1b8bd346846bcd65a273ae1fa9b26e7ff`). All 62 entries in `校验/发布包-SHA256.txt` and the 10 card-root checksums pass.

**Scope**: LUMIX GX80 / GX85 / GX7 Mark II with camera firmware **v1.3 only**; `NOVA12.BIN` retired; **21 card files**, excluding `NOVA.CFG` / `NOVA.RUN`.

- Main payload: `卡内文件/NOVA13.BIN` 583,012 B, SHA-1 `0276f4dc935e532344757bd9fd28311d5cbac488`, SHA-256 `886700043ce924ed24ccbf2cfbeb056d7ad792f7a7c693818b64175580c5240c`
- Data packs: `NOVAZH2.BIN` 270,668 B, `NOVALUTS.BIN` 159,272 B, `NOVALUTS.IDX` 1,448 B (identical to v4.92)
- Full source: `v4.93-发布包/源码/NOVA-b527-v4.93-完整源码-20261228.zip` (main `aa15e85` snapshot)
- UI before/after: `v4.93-发布包/预览/v4.93-photo-page-before-v4.92.png` → `v4.93-photo-page-after-v4.93.png` (Photo page 1/10 with two toggles → 1/8 starting at Photo Details)

### What changed in v4.93

The Photo page previously had two toggles under "Photo Style": `Cinelike D / V in Photo Style` (adds hidden Photo Styles 8/9 to the camera's own menu) and `L.Monochrome D in Photo Style` (swaps the L.Monochrome row for Panasonic's L.Monochrome D curve). v4.93 makes **both always on and removes both rows plus the section header**; the Photo page shrinks from 1/10 to 1/8.

- Implementation: `src/pages.c` drops both rows, the empty section and `native_changed()` (only used by Cinelike); `src/feat.c` removes `X(lmonod,0,1)` / `X(cinelike,0,1)` from `CFG_ITEMS` and sets `cfg.cinelike=1`, `cfg.lmonod=1` in `feat_defaults()`; `src/preset_cfg.h` drops both old lines (3 files, +15/−10). Neither feature's image effect changed.
- Legacy config: old `cinelike=0` / `lmonod=0` keys in `NOVA.CFG` are ignored as unknown, so both stay on; the next save writes 118 lines instead of 120. `Reset NOVA settings` also yields 1/1.
- Activation: Cinelike calls `p_cinelike(1)+pstyle_names_enable(1)` in `feat_apply_native()` at boot; L.Monochrome D keeps the existing `fine_active()` / `!lrec` gate (film or Live LUT active; the shipped config has a Live LUT active).

### v4.93 install, verification & caveats

1. **From v4.92 / v4.91 / v4.90**: overwrite only `NOVA13.BIN` + `SHA1SUMS.TXT` + `SHA256SUMS.txt`.
2. **From v4.73 or earlier**: run `机身固件安装程序/一键开始.bat` option 3, or copy all 21 files from `v4.93-发布包/卡内文件/` to the card root; **move any leftover `NOVA12.BIN` to backup**. Keep `NOVA.CFG`, `NOVA.RUN` and `LUTS/`.
3. **Gates**: `verify_v13.py` PASS; `_end 0x901d44`, free 35,516 B, **gcap 9,152 B ≥ 8,192 (+960 B over v4.92, headroom restored)**, `far_end 0x7ffc40`; host 22/22 ×2 runs deterministic; mkv13 626/0 unresolved.
4. **Limits**: v4.91–v4.93 **not tested on a real camera yet**; 4K30 125M in-camera playback unconfirmed; do not try 4K150/200; two P2 issues remain. Legacy `emu.py` still has two interaction steps referencing removed menu labels (not updated/run this round).
5. **Rollback**: with the camera off and battery removed, overwrite `NOVA13.BIN` + both checksum lists with your pre-upgrade backups. Full details in `v4.93-发布包/安装说明.txt` and `发布说明.txt`.

## Baseline release (b527 · 2026-12-19 final)

Root `卡内文件/` and `MANIFEST-SHA256.txt` preserve the b527 baseline files and checksum reference; the baseline archive zip has been removed.

| File | Size (B) | SHA1 | Notes |
| --- | ---: | --- | --- |
| `GX80LDR.BIN` | 2,048 | `827cdb555d7d13a679f0bfbdcd97354f15121638` | Launcher; picks v1.2 / v1.3 payload |
| `NOVA12.BIN` | 558,880 | `c59e0245d66373f1172177bf101ebb1f22db866d` | Main payload for camera fw v1.2 (`_end 0x008fe4f4`, 49,932 B free RAM) |
| `NOVA13.BIN` | 559,280 | `3aa816de61d25dc210226de218c3f1d58b7c5a4d` | Main payload for camera fw v1.3 (`_end 0x008fe674`, 49,548 B free RAM) |
| `NOVAZH.BIN` | 721,390 | `eead06209d41c3796d939d44af2cc7483ac54c89` | Slim Chinese glyph pack (748 strings / 581 chars / 6 fonts) |
| `NOVAZH2.BIN` | 259,190 | `cc73c180c14e6fbcbd434c990efd23f1a36d127c` | Chinese glyph pack copy (NOVAZH2) |
| `NOVALUTS.BIN` | 157,060 | `0d4f9af9e11edf5f724d6f3136a20c03cc4c48b2` | Built-in film / LUT library |
| `NOVALUTS.IDX` | 1,428 | `1e8f7ee046ec486f120a8c7a1b01417862039392` | LUT index |
| `LUT07.GX3` – `LUT11.GX3` | 2,203 each | see `卡内文件/SHA1SUMS.TXT` | Writable card-root LUT slots |

Optional custom assets: `SHUTTER.WAV` (or `SHUTTER1.WAV`–`SHUTTER5.WAV`), `SPLASH.BIN` (shutdown splash, ≤ 38,912 B), `\LUTS\NAMES.TXT` (LUT display aliases; see `NAMES.TXT-示例`).

Integrity: `MANIFEST-SHA256.txt` (573 entries; 574 files including itself), `卡内文件/SHA1SUMS.TXT` (12 card-root files, SHA-1; top-level `SHA1SUMS.TXT` repeats them, LF).

### Highlights of b527

- **M-mode exposure compensation ON by default**: `cfg.ecm=1` in `feat_defaults()`; `ecm_poll()` sets the "EC available" capability bit in the M records while NOVA runs and only clears the bit it set, never rewriting the camera's own menu setting. Legacy `NOVA.CFG` files (`cfgreg<4`) with the old saved `ecm=0` migrate to enabled; files written by this build store `cfgreg=4`, where an explicit `ecm=0` turns it off.
- **Chinese UI & glyph packs**: Chinese/English only, `NOVALANG.BIN` removed; `NOVAZH.BIN` + `NOVAZH2.BIN` load glyphs on demand (748 strings / 581 chars / 6 fonts), safe fallback to English when missing; colloquial help rewrite; fixed the `ISO Auto max. (video)` mistranslation and restored the Glow/Halation mutual-exclusion note; added `No card` / `Unknown` translations.
- **Progress-bar fix (b527 core)**: the render worker calls `ovl_progress_pump()` at each 10% step (the camera does not schedule NOVA tasks during the JPEG capture hook). 10 blocks × 60 px, 4 px gap, 636 px total; rounded up to the current ten (1..10→10 … 81..90→90, 91..99 stays 90, 100 only on real completion).
- **Separate four-level NR & sharpness for stills and video**: NR `0 / 4 (default) / 8 / 12` → NR index `0/4/8/12` (NR 0 is below the camera's -5 minimum, experimental); sharpness `Default / Low / Medium / Max` → gain `0/180/228/255` (no NR write). Stills use `nr_mode` + `still_sharp`; video uses `video_nr` + `texture`; isolated by `video_guard`. `img_ver=1` marks the four-level encoding; legacy three-level configs migrate once, upgraded files are untouched.
- **Grain explicit four-level layout**: `Grain (photos)` drops "Film default" and keeps `Off / Low/Fine / Standard/Mid / High/Coarse`; `grain=0..3` + `grain_ver=1`; old five-value configs migrate once (film default→Off etc.).
- **15-axis screen calibration**: brightness, contrast, saturation, temp blue/yellow, tint magenta/green, midtones, and per-channel R/G/B gain/offset/saturation (-50..+50); live 24-patch sRGB ColorChecker + 16-step grey preview, SET for original-colour compare; applied to the GX85 LCD output stage (approximate, with 5 stock-firmware fingerprint checks); stored in `NOVA.CFG` as `lcdc0..lcdc14`, restored on power-up.
- **LUT strength memory**: `lut_strength=0..100` in `NOVA.CFG` (migrated from `look_strength` when missing), restored on power-up, separate from the per-LUT strength; rapid Live LUT switching uses a cost-adaptive rebuild gap (3× measured cost + 100 ms, clamped 180–500 ms).
- **High-bitrate playback fix**: `expo.c` PANA rate-header parser accepts both `1e 00 00 00` and `1e 00 03 00 <rate>`.
- **Coalesced preview apply & partial redraw**: `FL_LOCAL` rows (WB warmth/tint, still/video NR & sharpness) update the display immediately and defer expensive engine/LUT re-apply by 140 ms after typing stops (periodic commit every 300 ms during a long hold); pending applies flush before release, leaving the menu, non-local edits, key switches and touch actions. Changing a local value repaints only the row and the big preview value bands; toast-only frames repaint only the toast area; list scrolling drops one 48-row band.
- **Slimmer UI**: wallpaper feature removed; 54 2-bit 4-level icons (28×28, round theme badges); 11 menu themes (Cloud/Mint/Sky/Peach/Lavender/Teal/Black/Rose/Sand/Ocean/Plum) with opaque cards/panels/selection, accent-filled selected row, 3 px focus frame, four-swatch theme preview; dirty-band partial repaint + full-pixel hash; System page keeps `Card free`, temperature, battery, shutter count, firmware.
- **Retained NOVA features**: film grain / soft glow / halation / date stamp (b514 scalar core, 0 NEON in `g9grain.o`); Tone tuner / Colour mixer; 3D LUT & Live LUT; Hidden quality / Open gate / 4K 24p / Synchro Scan; focus peaking boost; custom level gauge; inertial touch scrolling; custom shutter sound (48 KiB PCM buffer, 4 loudness levels, 5 slots); custom shutdown splash.

## Repository layout (b527 baseline root + full v4.93)

| Path | Description |
| --- | --- |
| `v4.93-发布包/` | **Only v4.93 complete package** (`README.txt`, `发布说明.txt`, `安装说明.txt`, `卡内文件/` 21 items, `校验/`, `源码/`, `研究报告/` 20 reports, `预览/` 15 PNGs) |
| `NOVA-b527-v4.93-发布包-20261228.zip` | v4.93 original archive (8,021,061 B, SHA-256 `b145b0df…e7ff`) |
| `机身固件安装程序/` | **Chinese-localized body firmware installer (NOVA Installer 1.1.1, Windows x64)**: beginner entry `一键开始.bat` + `xiaobai_helper.py` + `小白操作指南.md`, `NOVA-Installer-1.1.1-windows-x64.zip`, bundled `NOVA-1.1.1.zip`, upstream checksums, `源码/` (Python engine with `i18n_zh.py`, Avalonia GUI, release scripts, docs) and `README-中文整合说明.md`; one-time body preparation only |
| `社交平台发布-NOVA全套安装教程.txt` | **Ready-to-publish plain-text short post** (Chinese, 989 chars); the full install flow is carried by image sheets |
| `配图/` | 8 social-post image sheets: 4 install-flow sheets (`NOVA-v4.92-安装流程-1准备与红线.png` ~ `-4写卡与日常.png`) + 4 UI preview sheets (`NOVA-v4.92-界面四合一.png`, `NOVA-v4.92-LUT与菜单细节.png`, `NOVA-v4.92-修复前后对比.png`, `NOVA-v4.92-颗粒菜单三步对照.png`, composed from historical preview originals) |
| `源码/NOVA-b527-v4.73/` | Historical v4.73 comparison-baseline source (232 entries, not a flashable release) including `src/g9grain_arm_asm.h` |
| `源码/NOVA_CN-main/` | Baseline b527 active source (`src/`, `cn/`, `gen/`, `host/`, `test/`, `emu.py`, `tools/`, `docs/`, `sdk/`) |
| `卡内文件/` | Baseline b527 card files and `SHA1SUMS.TXT` |
| `逆向工具/port13/` | v1.2→v1.3 address-relocation tools (no `fwreloc.pkl` cache) |
| `逆向工具/工作区脚本/` | Build and firmware analysis scripts (`build_v13_b353.ps1`, `build_cn_v12.ps1`) |
| `逆向工具/回归测试/` | Photo-core hash baseline, fill regression, USB monitors |
| `逆向工具/发布打包/` | Historical packaging scripts and `NAMES.TXT` |
| `验收报告/` | Acceptance report,专项 reports and on-camera telemetry CSVs |
| `安装说明.txt` | Baseline install steps, card files, calibration/shutter/splash notes, verification and rollback |
| `当前版本说明-20261219.txt` | Authoritative baseline state, final build results and document index |
| `b527-更新说明.txt` / `b527-简短更新说明.txt` | b527 development log |
| `源码与逆向工具说明.md` | Directory guide, rebuild steps and tool inventory |
| `MANIFEST-SHA256.txt` | Baseline b527 SHA-256 manifest (573 entries) |
| `MANIFEST-GITHUB-SHA256.txt` | Repository-wide SHA-256 manifest |

## Install (camera already running NOVA)

For the latest **v4.93 (v1.3 only)** follow "v4.93 install, verification & caveats" above or `v4.93-发布包/安装说明.txt`. On Windows, double-click `机身固件安装程序/一键开始.bat` option 3 to copy and verify all 21 files and back up any leftover `NOVA12.BIN`.

**First-time install on a stock camera (Chinese body installer)**: this repository now bundles the ready-made Chinese-localized NOVA Installer v1.1.1 from [`EDTmagiclab/nova-zh-cn`](https://github.com/EDTmagiclab/nova-zh-cn) under `机身固件安装程序/` (Windows x64 GUI, Python engine, full installer source and Chinese translation table). It prepares the body over USB once (accepts NOVA-signed firmware + boots `GX80LDR.BIN` from the card), supports GX80/GX85/GX7 Mark II on firmware 1.2 / 1.3 in any region, and offers **Remove NOVA** to restore stock firmware. **After running it, overwrite the SD card root with all 21 files from `v4.93-发布包/卡内文件/`** — the installer embeds upstream 1.1.1, not this v4.93 fork. Beginners: just double-click `机身固件安装程序/一键开始.bat` (auto-extracts, pre-flight checks, launches the installer, then writes and verifies v4.93 to the card — all in Chinese, zero dependencies). See `机身固件安装程序/小白操作指南.md` for the step-by-step beginner guide and `README-中文整合说明.md` / `源码/docs/installation-first-time.md` for details.

For the b527 baseline: copy all 12 files from root `卡内文件/` to the FAT32 SD card root (next to `DCIM`), keeping `NOVA.CFG` and `NOVALUTS.*`; eject and boot. `NOVA12.BIN` and `NOVA13.BIN` coexist; `GX80LDR.BIN` selects by camera firmware. Optional assets: `SHUTTER.WAV` / `SHUTTER1..5.WAV`, `SPLASH.BIN`, `\LUTS\NAMES.TXT` (see `源码/NOVA_CN-main/docs/USER_GUIDE_CN.txt` and `安装说明.txt`). A stock camera requires a one-time loader install with the original NOVA installer (see `安装说明.txt` section 3).

## Verification

- **b527**: ARM rebuild of `NOVA12.BIN` / `NOVA13.BIN` 0 warnings, byte-identical; `g9grain.o` 0 NEON; glyphs regenerated from `cn/lang/zh.txt` match; `zh_verify.py` 168 glyphs, 0 mismatches; `MANIFEST-SHA256.txt` (573) and both card manifests (12) pass.
- **v4.93**: `verify_v13.py` PASS; free 35,516 B; gcap 9,152 B (+960 B over v4.92); host 22/22 ×2 deterministic; mkv13 626/0 unresolved; 62 package checksums and 10 card checksums pass. **Not tested on a real camera yet.**
- Commands: `sha256sum -c MANIFEST-GITHUB-SHA256.txt`; inside `v4.93-发布包/`: `sha256sum -c 校验/发布包-SHA256.txt`; inside a card root: `sha1sum -c SHA1SUMS.TXT` and `sha256sum -c SHA256SUMS.txt`.
- Excluded: `out/`, `tools/port13/cache`, `__pycache__`, personal photos and decrypted firmware.

## Known limits & rollback

- Screen calibration is an approximation: axis strengths are not guaranteed equal to a GX9 and the hardware write is not calibrated on a real unit. On trouble remove the battery, write back b502 and delete the `lcdc` lines from `NOVA.CFG`, or delete the whole file.
- `NR 0` is below the camera's -5 minimum and experimental; after upgrading check NR/sharpness/grain.
- v4.70/v4.72/v4.73 acceleration and warm-up **have not been systematically timed on a real camera**. Powering off inside Peek may lose the last selection.
- Temporary stock UI: rename or delete card-root `GX80LDR.BIN` and boot. Defaults: `Tools → Reset NOVA settings` or delete `NOVA.CFG`.
- Community custom firmware; flash at your own risk. Confirm camera firmware (v1.2 / v1.3) and back up the card first.

## Open-source scope & license

All source (`v4.93-发布包/源码/NOVA-b527-v4.93-完整源码-20261228.zip`, `源码/NOVA-b527-v4.73/`, `源码/NOVA_CN-main/`, `机身固件安装程序/xiaobai_helper.py` and `机身固件安装程序/源码/` with the Chinese Installer engine, `i18n_zh.py` and Avalonia GUI), all tools (`逆向工具/`, `tools/`, `gen/`, `host/`, `test/`, `emu.py`, `build.sh`, `cn/build-*.sh`, `机身固件安装程序/源码/tools-release/`), all research reports, previews, acceptance reports and checksum manifests are open. This repository is a Chinese custom fork of the original English [NOVA](https://github.com/frxncyyy/nova) (Copyright (c) 2026 frxncyyy and the NOVA contributors, MIT + Commons Clause); the Chinese-localized body installer is integrated from [EDTmagiclab/nova-zh-cn](https://github.com/EDTmagiclab/nova-zh-cn) v1.1.1 (same licence; attribution and third-party notices preserved in `机身固件安装程序/源码/LICENSE` and the installer's `THIRD-PARTY-NOTICES.txt`). The NOVA Webcam app and decrypted Panasonic firmware are still not included here; obtain them from upstream / Panasonic support. See `源码/NOVA_CN-main/LICENSE`, `源码/NOVA-b527-v4.73/` and `机身固件安装程序/源码/LICENSE` plus third-party `LICENSE.txt` / `OFL.txt` / `SOURCES.txt` files in the source trees.
