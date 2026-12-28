# NOVA Chinese Custom Firmware · Panasonic Lumix GX85 / GX80

This repository is the **Chinese custom fork** of the open-source project **[NOVA](https://github.com/frxncyyy/nova)** (**the original English release**, latest **v1.0.0 / 2026-12-02**, referred to below as "upstream original"). It is neither the upstream firmware itself nor a plain translation: on top of the upstream SD-card payload it rebuilds the Chinese/English UI, drops the S9 menu and camera-menu theming, replaces the built-in LUT library and card-root LUT slots, and adds self-developed features such as authentic film grain/halation, Thumb-2 acceleration, a 53-slot table cache with whole-page warm-up, 15-axis LCD calibration, and separate four-level NR/sharpness for stills and video. **Latest release: v4.93 (2026-12-28, b527 line, camera firmware v1.3 only)**; previous release: **v4.92 (2026-12-28)**; older release: **v4.73 (2026-12-26)**; baseline release: **b527 (2026-12-19 final)**.

> **v4.93 key change**: both Photo Style toggles (Cinelike D/V, L.Monochrome D) are now always on and removed from the Photo menu (1/10 → 1/8). Accumulates v4.74–v4.93, **camera firmware v1.3 only, no `NOVA12.BIN`**, 21 card files. See `v4.93-发布包/` and `NOVA-b527-v4.93-发布包-20261228.zip`. The detailed upstream comparison, smoothness benchmarks and UI previews below use **v4.73** as the historical baseline (v4.92 / v4.93 build on top; see "Latest release (v4.93)").

> All comparisons below refer to upstream `frxncyyy/nova` **`NOVA 1.0.0`** SD-card package `NOVA-1.0.0.zip` (1,267,168 B, SHA-256 `844a89cff973cfb0728ef96784239b20aaf9ec9bffdf9740c5217d0f8461cc8c`, build date 2026-12-02T14:54:23Z, loader API level 1). This fork shares **loader API level 1** with upstream; v4.73 and earlier support camera firmware 1.2 / 1.3, while **v4.92 is v1.3 only**. Card file sets and memory layouts differ — **do not mix files between them**.

This is a **fully open-source repository**: ready-to-copy card files (`卡内文件/` and `v4.73-发布包/卡内文件/`), complete v4.73 source (`源码/NOVA-b527-v4.73/`, 232 entries), baseline b527 source (`源码/NOVA_CN-main/`), reverse-engineering / build / regression / packaging tools (`逆向工具/` plus `tools/`, `gen/`, `host/` in the source trees), per-version research reports and UI previews (`v4.73-发布包/研究报告/`, `预览/`), acceptance reports and on-camera telemetry (`验收报告/`), plus full Chinese/English documentation and SHA-1 / SHA-256 manifests.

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
| Distribution | `NOVA-1.0.0.zip` (1,267,168 B, 9 card files) + cross-platform Installer (Win/macOS/Linux) + standalone `NOVA Webcam` app (GPL-2.0) + `NOVA-MANIFEST.json` | `NOVA-b527-v4.73-发布包-20261226.zip` (8,100,072 B, 49 entries, 23 card files) + extracted `v4.73-发布包/` + all self-developed source, build and reverse-engineering tools, research reports, previews, SHA-1/SHA-256 manifests; **no Installer, Remove NOVA or Webcam app** |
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

The 8 images below live in `v4.73-发布包/预览/`. They are the release package's own UI previews rendered by the PC simulator (byte-identical to the corresponding version's UI), showing the Chinese menus and live Peek views.

### Live Peek views (v4.73: 53-slot cache + whole-page warm-up)

| Live LUT · Peek view | Colour film · Peek view |
| --- | --- |
| <img src="v4.73-%E5%8F%91%E5%B8%83%E5%8C%85/%E9%A2%84%E8%A7%88/v4.73-Peek-LUT%E9%A2%84%E8%A7%88.png" width="360"><br>`5/15`, Chinese LUT names (Film / GuZao / Leica / Movie / QingTian / FujiCC …); 10 fast toggles after warm-up = 0 SD misses | <img src="v4.73-%E5%8F%91%E5%B8%83%E5%8C%85/%E9%A2%84%E8%A7%88/v4.73-Peek-%E8%83%B6%E7%89%87%E9%A2%84%E8%A7%88.png" width="360"><br>`1/26` colour-film group (Ektar 100 / Elite Color 200 / Gold 200 …); 20× b2 and 25× b1 toggles all CB-HIT after warm-up |

### Real-Time LUT menu & home screen (v4.69)

| Real-Time LUT full page | Home screen · Kodak 5207 LUT active |
| --- | --- |
| <img src="v4.73-%E5%8F%91%E5%B8%83%E5%8C%85/%E9%A2%84%E8%A7%88/v4.69-%E5%AE%9E%E6%97%B6LUT%E9%A1%B5-%E5%9B%9E%E5%BD%92%E5%AF%B9%E6%AF%94.png" width="360"><br>Opacity 100%, Chinese card-LUT names, V-Log to 709 / V-Log L V-Gamut / V-Log L lift, card-LUT management on the right | <img src="v4.73-%E5%8F%91%E5%B8%83%E5%8C%85/%E9%A2%84%E8%A7%88/v4.69-%E5%AE%9E%E6%97%B6LUT%E9%A1%B5-%E6%9F%AF%E8%BE%BE5207-%E7%94%9F%E6%95%88.png" width="360"><br>Portra 400 film + Kodak 5207 Real-Time LUT active, top bar shows the current combination |

### Fine-tune page: grain layout, greying & cursor skip (v4.63 / v4.64 / v4.66)

| v4.63 three-step comparison (760×1732) | v4.64 three-step comparison (760×1732) |
| --- | --- |
| <img src="v4.73-%E5%8F%91%E5%B8%83%E5%8C%85/%E9%A2%84%E8%A7%88/v4.63-%E9%A2%97%E7%B2%92%E5%B8%83%E5%B1%80%E8%BF%98%E5%8E%9F%2B%E5%85%B3%E9%97%AD%E7%81%B0%E5%8C%96-%E9%A2%84%E8%A7%88.png" width="300"><br>① Grain strength / Colour grain / Grain tone layout restored; ② dependent rows greyed when strength is Off; ③ greyed rows scroll past on ↓ | <img src="v4.73-%E5%8F%91%E5%B8%83%E5%8C%85/%E9%A2%84%E8%A7%88/v4.64-%E7%81%B0%E8%89%B2%E8%A1%8C%E5%85%89%E6%A0%87%E8%B7%B3%E8%BF%87-%E9%A2%84%E8%A7%88.png" width="300"><br>Cursor skips disabled grey rows: with grain Off it jumps from Colour grain past Grain tone to Date stamp, and likewise upward |

| v4.66 grain strength Off | v4.66 grain On |
| --- | --- |
| <img src="v4.73-%E5%8F%91%E5%B8%83%E5%8C%85/%E9%A2%84%E8%A7%88/v4.66-%E5%BD%93%E5%89%8D%E9%A2%97%E7%B2%92%E9%A1%B5%E9%9D%A2-%E5%BC%BA%E5%BA%A6%E5%85%B3%E7%81%B0%E5%8C%96%E8%B7%B3%E8%BF%87.png" width="360"><br>Greyed rows + cursor skip active; right-hand preview shows the seven-segment date stamp | <img src="v4.73-%E5%8F%91%E5%B8%83%E5%8C%85/%E9%A2%84%E8%A7%88/v4.66-%E5%BD%93%E5%89%8D%E9%A2%97%E7%B2%92%E9%A1%B5%E9%9D%A2-%E9%A2%97%E7%B2%92%E5%BC%80.png" width="360"><br>Grain Low, Colour grain On, Grain tone Positive, with the positive-tone help card on the right |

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
- **Packaging state**: this change touches source only (`源码/NOVA-b527-v4.73/`: `src/pages.c`, `src/feat.c`, `src/feat.h`, `src/monograin.c`, `src/monograin.h`, `cn/lang/zh.txt`). The card BINs were NOT rebuilt; `v4.73-发布包/` and root `卡内文件/` still carry the original four-level menu until the next compiled release.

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

## Previous release (v4.92 · 2026-12-28, superseded by v4.93)

Complete directory: `v4.92-发布包/` (`README.txt`, `发布说明.txt`, `安装说明.txt`, `卡内文件/`, `校验/`, `源码/`, `研究报告/`, `预览/`); original archive: `NOVA-b527-v4.92-发布包-20261228.zip` (7,955,887 B, SHA-256 `8fad2598ec36c60f0d8f4f101b307fceb54f4667a2106e74714dc9ba938df6d4`). All 58 entries in `校验/发布包-SHA256.txt` and the 10 card-root checksums pass.

**Scope (important change)**: LUMIX GX80 / GX85 / GX7 Mark II with camera firmware **v1.3 only**. v1.2 is retired and **`NOVA12.BIN` is no longer shipped**; `NOVA.CFG` and `NOVA.RUN` are excluded. Card-root set slimmed from 23 (v4.73) to **21 files**.

- Main payload: `卡内文件/NOVA13.BIN` 583,756 B, SHA-1 `f82ee7de45bd2fb5a517d4e52a185ca914919de7`, SHA-256 `0f25a98cdaa0affa3e1311dfd93907180c12483e5f695b7206e5d2159ee6eb69`
- Data packs: `NOVAZH2.BIN` 270,668 B, `NOVALUTS.BIN` 159,272 B, `NOVALUTS.IDX` 1,448 B (70 looks, no B&W / 72 LUTs since v4.79)
- Full source: `v4.92-发布包/源码/NOVA-b527-v4.92-完整源码-20261228.zip` (main `1361bcd` snapshot)

### Cumulative changes v4.74 → v4.92

| Version | Highlights |
| --- | --- |
| v4.92 | Status chip now shows **both names** when a film and a Live LUT are active and the combined text is too wide (each truncated with an ellipsis, e.g. `Portrait 400… · LUT 电影`) instead of dropping the film name; `g_fit` exported, `chip_after_sep` removed |
| v4.91 | Warm-up on **direct-to-Peek** entries (long-press PLAY film shelf / Fn2 Live LUT) into the existing 53-slot cache; host-simulated apply-frame SD misses dropped from 8/10 and 4/4 to 0 |
| v4.90 | Removed the spurious 4.5 s orange-red HUD note after switching film/LUT (user-confirmed fixed on camera); normal 176 px chip and real warnings unchanged |
| v4.89 | Hidden-quality patch teardown hardening + 500 ms retry of Chinese load to avoid an English-only boot after a transient failure |
| v4.88 | Hidden-quality state-machine hardening (generation checks, recording guard, restore retry) |
| v4.87 | **4K30 125M official (qid `0x25`)**; fixed menu order; **4K150/200 disabled** (freezes); no 4K24 125M; 200 M only native FHD ALL-Intra |
| v4.74–v4.79 | Four-level sharpness persists across reboots; v1.3-only + strict `verify_v13.py` gate; film data cleanup, all B&W removed |

### v4.92 install, verification & caveats

1. **From v4.90**: overwrite only `NOVA13.BIN` + `SHA1SUMS.TXT` + `SHA256SUMS.txt`.
2. **From v4.73 or earlier**: run `机身固件安装程序/一键开始.bat` option 3, or copy all 21 files from `v4.92-发布包/卡内文件/` to the card root; **move any leftover `NOVA12.BIN` to backup** (unused on v1.3-only). Keep `NOVA.CFG`, `NOVA.RUN` and `LUTS/`.
3. **Gates**: `verify_v13.py` PASS; `_end 0x902104`, free 34,556 B, **gcap 8,192 B exactly at the floor (zero headroom — free memory before adding code)**, `far_end 0x7ffc40`; `NOVAZH2` 3630/3630 glyphs; host 22/22 ×2 runs deterministic; mkv13 626/0 unresolved.
4. **Limits**: v4.91 / v4.92 **have not been tested on a real camera yet** (host simulation and gates only); 4K30 125M recorded 6.006 s / 29.97 fps / 114.42 Mbps / QFH on a v4.86 diagnostic build, but **in-camera playback is unconfirmed**; do not try 4K150/200. No P0/P1 blockers in independent review; two P2 issues remain (suppressed failure diagnostics after menu close, pending Live LUT can be dropped by later menu actions). `.cube` LUTs are not pre-warmed.

## Older release (v4.73 · 2026-12-26, superseded by v4.92 / v4.93)

**Summary**: v4.70 accelerates grain rendering (hand-written Thumb-2 hot loops + fused chroma/luma pass, byte-identical output); v4.72 smooths Peek switching (table cache 29→53 slots, neighbor prefetch, no `NOVA.NEW` writes during Peek, tighter compact dirty bands); v4.73 adds idle whole-page warm-up of the entire table group. **Image/filter output, CFG keys and UI are unchanged; 5 UI pages + 2 Peek screenshots are byte-identical to v4.70.** Real-camera switching latency has not been measured yet.

Card-root files are in `v4.73-发布包/卡内文件/` (23 files; copy to the SD card root, next to `DCIM`; `NOVA.CFG` is an optional sample config — skip it to keep your own settings):

| File | Size (B) | SHA1 | Notes |
| --- | ---: | --- | --- |
| `GX80LDR.BIN` | 2,040 | `ab58e8ee9c643c13bd284f06e273be6b0d7db390` | Launcher; picks v1.2 / v1.3 payload by camera firmware (same as v4.70; replaces the old 2,048 B loader) |
| `NOVA12.BIN` | 581,664 | `cdb1a3c97e4eeb24bf5b2609b44390679db20a22` | Main payload for camera fw v1.2 (`_end 0x9018c4`, 36,668 B free main RAM) |
| `NOVA13.BIN` | 581,992 | `b4076d03859455a963289d8e59cb475078dff8b3` | Main payload for camera fw v1.3 (`_end 0x901a04`, 36,348 B free main RAM) |
| `NOVAZH2.BIN` | 270,930 | `786f6f81a22f97f61a3ac713935516e33ff3757b` | Chinese glyph pack (since v4.70; unchanged in v4.73; must be updated with firmware) |
| `NOVALUTS.BIN` | 157,060 | `0d4f9af9e11edf5f724d6f3136a20c03cc4c48b2` | Built-in film / LUT library |
| `NOVALUTS.IDX` | 1,428 | `1e8f7ee046ec486f120a8c7a1b01417862039392` | LUT index |
| `LUT01.GX3` – `LUT06.GX3` | 2,203 each | see `SHA1SUMS.TXT` | Stock card-root LUT slots 01–06 |
| `LUT07.GX3` | 2,203 | `bb8dec0f780c48c59a9f999352d47100a32f14ce` | FujiCC (Chinese label from glyph pack) |
| `LUT08.GX3` | 2,203 | `39ffe025c28cf7f22ae759cafb9826457ecfd0f7` | FujiNC |
| `LUT09.GX3` | 2,203 | `c9ee8fdfbba088887c8614a1041086063366f523` | CoolWhite |
| `LUT10.GX3` | 2,203 | `9c6006604fc544df8166073424d2e5d7fcf0fb5d` | RicohNeg |
| `LUT11.GX3` | 2,203 | `96cdc652d120ce8d39c0c7ad545c5865d64980ab` | RicohPos |
| `LUT07-11-说明.txt` | 2,155 | `305dc9fdfe678ee2bbdbb1cf3c77a8b3a33505e4` | Chinese names, origin and SHA1 of the 5 added GX3 LUTs |
| `LUT中文名-对照表.txt` | 1,183 | `529480236544f3ac07f0ee592170a30c23b1267d` | Complete Chinese LUT name mapping |
| `NOVA.CFG` | 1,722 | `721cc0b10c75d1b98791f6a0a5219a808a3e909c` | Optional sample config (from v4.55; no `date_fmt` → short date) |
| `SHUTTER.WAV` | 36,776 | `bfee2c53d524e1ecb9806184c4c339fba212bbe0` | Optional custom shutter sound sample |
| `SHA1SUMS.TXT` | 595 | `4c3168b9ecf6e8ee27f3f28f387908821eb83674` | 11 core card files, SHA-1 (LF) |
| `SHA256SUMS.txt` | 859 | `17c8c7b54ade76b585dc85efd56d547158b8ca21` | Same 11 files, SHA-256 |

Key SHA-256 values (matching `v4.73-发布包/卡内文件/SHA256SUMS.txt`):

| File | SHA-256 |
| --- | --- |
| `GX80LDR.BIN` | `b8b9bb015b29c8335dbf16c9b177c1e445faeff9d3fffc18725b3e440d21cc05` |
| `NOVA12.BIN` | `e92a48a33d8d7a8ddf5aced5b090c9b0d8f8701f603e34fdd0d57e91c218108b` |
| `NOVA13.BIN` | `26aa89dd405535f455786d077a88ffb2f8949560d3b33fbd46d7edf024b99e89` |
| `NOVAZH2.BIN` | `934a9c673012fa56277049bb3957caf054d86b9859c054d3233d5afea5bc672b` |

Integrity: `v4.73-发布包/校验/发布包-SHA256.txt`, `v4.73-发布包/卡内文件/SHA1SUMS.TXT` & `SHA256SUMS.txt`, and repository-wide `MANIFEST-GITHUB-SHA256.txt`.

Archives: root `NOVA-b527-v4.73-发布包-20261226.zip` (8,100,072 B), extracted full package at `v4.73-发布包/` (`README.txt`, `发布说明.txt`, `安装说明.txt`, `卡内文件/`, `校验/`, 11 research reports in `研究报告/`, 8 PNG previews in `预览/`, and `源码/NOVA-b527-v4.73-完整源码-20261226.zip`).

### v4.73 highlights (idle whole-page cache warm-up)

- **Why**: after v4.72, fast repeated Peek toggles could still stutter; ±2 / 80 ms prefetch was too late, and the full LUT/film pages had cold caches.
- **Change** (only `src/menu.c`, `preview_prefetch_tick`): on full LUT / film-rack pages, non-compact, 150 ms after page entry, with no picker/confirm/adj, no pending look, and no key/touch activity, warm the entire current table group into the 53-slot cache (about 13 LUT items, up to 26 films; max 1 missing table per idle tick). ±2 prefetch remains as a fallback inside Peek. `.cube` LUTs and V-Log base card LUTs are not warmed; built-in V-Log copies from memory without SD reads.
- **Verification** (debug emulator, G-card CFG): LUT page wait b60 → warm 13, 0 additional SD reads on Peek entry; 10 fast toggles = 8 CB-HIT + 2 built-in V-Log, 0 SD misses. Film group 1 (26 films) wait b80 → warm 30; 20× b2 / 25× b1 Peek toggles all CB-HIT, 0 SD misses; waiting only b8 (264 ms) also hits all. 5 UI pages + 2 Peek screenshots byte-identical to v4.70; 0 warnings both builds; mkv13 0 unresolved.
- **Memory**: 36,348 B (v13) / 36,668 B (v12) free main RAM; Chinese pack need 26,302 B (9,986 / 10,306 B spare); gcap 10,112 / 10,432 B; cache 53 slots = FAR 29 + main RAM 24×1641 = 39,384 B; `.far` tail unchanged (0x7ffc40 / 0x7ffb40).
- **Card logs**: G 3F66CBCA (12/12, CFG untouched), H DD20814C (11/11, CFG untouched), with pre-write backups. **Real-camera timing not yet measured.**

### v4.72 highlights

- Root cause (emulator): 26 first-switch film tables all FC-MISS (2,187 B read from `NOVALUTS.BIN` each), first LUT round reads `.GX3`; `film_cache` 18 slots too small and `cube_cache` 29 slots evicted by cross-contamination; `NOVA.NEW` still written after idle; compact repainted/hashed 3 strips below the panel.
- Changes: `CUBE_CACHE` 29→53; `feat_preview_warm_lut/film` + menu ±2 prefetch (80 ms, no pending look); no `NOVA.NEW` writes during compact Peek; compact repaints only the panel (`PK_Y..PK_Y+PK_H = 64..334`) after the first frame.
- Verification: v4.70 51-look sweep had 26 first-round misses → v4.72 has 1 initial miss; LUT slow/fast switching 0 misses; UI/Peek screenshots identical to v4.70; 0 warnings / 0 unresolved.
- Note: off-menu glyph cache shrank from ~49 KB to ~10.3 KB; powering off inside Peek may lose the last preview selection.

### v4.70 highlights (Thumb-2 grain hot loops + fused chroma/luma, byte-identical output)

- New `src/g9grain_arm_asm.h` embedded from `g9grain.c` under `__arm__`: `g9g_apply_row_fast_arm` (kc=40/ka=5/kd=1 3×3 convolution + `amp[y]` + toward-zero /128 + clamp; `KERN[0..3]` only) and `g9g_noise_row_arm` (rowkey + NOISE_IDX hash, 4-sample unroll).
- BT.601 luma cancellation is exact (Cb/Cr row coefficient sums are zero), chroma loop unrolled 2→8, and `g9g_band_fused` computes chroma then luma per row in one band pass (halo in-place and no-halo paths, fmt 0/1, fallback if fused returns non-zero).
- Instruction counts (Unicorn ARM, 4592 wide, 16MP estimate — **not camera time**): luma 658.3M→535.3M (−18.7%); chroma fmt0 722.7M→608.1M (−15.9%); separate total 1,381.0M→1,143.4M (−17.2%); fused 1,131M (−18.1% vs v4.69).
- Verification: 18/18 + fused 24/24 byte-identical vs v4.69; 5 UI screenshots identical; mkv13 0 unresolved; 0 warnings. **Not tested on a real camera.**

### v4.68 / v4.69 summary (included in v4.73)

- **v4.68**: fixed `level_size` and focus peaking boost (`peak_sens`/`peak_noiso`/`peak_col`) not applying at boot; applied once when the camera returns to shooting view with the NOVA menu closed. ECM and camera-setting snapshots remain intentionally non-auto-restored (v4.42 design).
- **v4.69**: moved all 29 LUT cache slots into `.far` tail (`cube_cache[29][1641]`), freeing ~39 KB of main RAM without changing results, UI or CFG keys; 85 LUTs × 2 reads = 170/170 success; `.far` tail spare 960 B (v13) / 1,216 B (v12).

### v4.73 install, verification & caveats

1. Copy all 23 files from `v4.73-发布包/卡内文件/` to the FAT32 SD card root (next to `DCIM`); minimum firmware overwrite: `GX80LDR.BIN`, `NOVA12.BIN`, `NOVA13.BIN`, `NOVAZH2.BIN`. Skip `NOVA.CFG` to preserve your settings.
2. Optionally verify with `SHA1SUMS.TXT` / `SHA256SUMS.TXT` (11 files).
3. Eject safely and boot. If `NOVA.CFG` has `grain=0`, set grain strength to Low/Standard/High to exercise the v4.70 accelerated grain path.
4. Whole-page warm-up needs ~0.5–1 s idle; entering Peek immediately and tapping very fast may still hit the card once or twice. `.cube` LUTs and V-Log base card LUTs are not warmed. Powering off in Peek may lose the last selection.
5. Known 64 GB exFAT card quirk (unfixed): first boot after switching cards may black-screen/reset once after ~2 s; 32 GB FAT32 unaffected. `NOVAZH2.BIN` must be updated with the firmware; old `NOVAZH.BIN` is neither shipped nor needed.
6. Rollback: restore `NOVA13.BIN` / `NOVA12.BIN` / `NOVAZH2.BIN` / `GX80LDR.BIN` / `NOVA.CFG` / manifests from your pre-write backup, or use `NOVA-b527-v4.70-发布包-20261226.zip`. Temporary stock UI: rename or delete card-root `GX80LDR.BIN`.

---

## Baseline release (b527 · 2026-12-19 final)

Root `卡内文件/`, `NOVA-b527-中文固件-发布包.zip` and `MANIFEST-SHA256.txt` preserve the b527 baseline release as a historical reference.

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

Integrity: `MANIFEST-SHA256.txt` (573 entries; 574 files including itself), `卡内文件/SHA1SUMS.TXT` (12 card-root files, SHA-1; top-level `SHA1SUMS.TXT` repeats them, LF). Full baseline archive: `NOVA-b527-中文固件-发布包.zip` (8,994,126 B, 574 files, SHA256 `e3d28c09c093090b0bc64a8df2d7d8cc2b97a3cd16fd495c3ec8681285810db0`).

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

## Repository layout (baseline package root + full v4.93 / v4.92 / v4.73)

| Path | Description |
| --- | --- |
| `v4.93-发布包/` | **Latest v4.93 complete package** (`README.txt`, `发布说明.txt`, `安装说明.txt`, `卡内文件/` 21 items, `校验/`, `源码/`, `研究报告/` 20 reports, `预览/` 15 PNGs) |
| `NOVA-b527-v4.93-发布包-20261228.zip` | v4.93 original archive (8,021,061 B, SHA-256 `b145b0df…e7ff`) |
| `v4.92-发布包/` | Previous v4.92 complete package (21 card files, reports, previews, source zip) |
| `NOVA-b527-v4.92-发布包-20261228.zip` | v4.92 original archive (7,955,887 B, SHA-256 `8fad2598…36d4`) |
| `机身固件安装程序/` | **Chinese-localized body firmware installer (NOVA Installer 1.1.1, Windows x64)**: beginner entry `一键开始.bat` + `xiaobai_helper.py` + `小白操作指南.md`, `NOVA-Installer-1.1.1-windows-x64.zip`, bundled `NOVA-1.1.1.zip`, upstream checksums, `源码/` (Python engine with `i18n_zh.py`, Avalonia GUI, release scripts, docs) and `README-中文整合说明.md`; one-time body preparation only |
| `社交平台发布-NOVA全套安装教程.txt` | **Ready-to-publish plain-text short post** (Chinese, 989 chars); the full install flow is carried by image sheets |
| `配图/` | 8 social-post image sheets: 4 install-flow sheets (`NOVA-v4.92-安装流程-1准备与红线.png` ~ `-4写卡与日常.png`) + 4 UI preview sheets (`NOVA-v4.92-界面四合一.png`, `NOVA-v4.92-LUT与菜单细节.png`, `NOVA-v4.92-修复前后对比.png`, `NOVA-v4.92-颗粒菜单三步对照.png`, composed from the 13 originals in `v4.92-发布包/预览/`) |
| `v4.73-发布包/` | Previous v4.73 package (`README.txt`, `发布说明.txt`, `安装说明.txt`, `卡内文件/`, `校验/`, `研究报告/`, `预览/`, `源码/`) |
| `v4.73-发布包/卡内文件/` | 23 v4.73 ready-to-copy card files + `SHA1SUMS.TXT` + `SHA256SUMS.txt` |
| `v4.73-发布包/研究报告/` | 11 per-version research reports, v4.61 → v4.73 |
| `v4.73-发布包/预览/` | 8 UI / Peek PNG previews |
| `v4.73-发布包/校验/` | Card manifest copies + `发布包-SHA256.txt` |
| `源码/NOVA-b527-v4.73/` | v4.73 full source (232 entries) including `src/g9grain_arm_asm.h` |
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
| `NOVA-b527-v4.73-发布包-20261226.zip` | v4.73 original archive (7.8 MB) |
| `NOVA-b527-v4.70-发布包-20261226.zip` / `NOVA-b527-v4.68-发布包-20261225.zip` | Historical release archives |
| `NOVA-b527-中文固件-发布包.zip` | Baseline b527 full package (8.99 MB / 574 files) |
| `MANIFEST-SHA256.txt` | Baseline b527 SHA-256 manifest (573 entries) |
| `MANIFEST-GITHUB-SHA256.txt` | Repository-wide SHA-256 manifest |

## Install (camera already running NOVA)

For the latest **v4.93 (v1.3 only)** follow "v4.93 install, verification & caveats" above or `v4.93-发布包/安装说明.txt`. On Windows, double-click `机身固件安装程序/一键开始.bat` option 3 to copy and verify all 21 files and back up any leftover `NOVA12.BIN`.

**First-time install on a stock camera (Chinese body installer)**: this repository now bundles the ready-made Chinese-localized NOVA Installer v1.1.1 from [`EDTmagiclab/nova-zh-cn`](https://github.com/EDTmagiclab/nova-zh-cn) under `机身固件安装程序/` (Windows x64 GUI, Python engine, full installer source and Chinese translation table). It prepares the body over USB once (accepts NOVA-signed firmware + boots `GX80LDR.BIN` from the card), supports GX80/GX85/GX7 Mark II on firmware 1.2 / 1.3 in any region, and offers **Remove NOVA** to restore stock firmware. **After running it, overwrite the SD card root with all 21 files from `v4.93-发布包/卡内文件/`** — the installer embeds upstream 1.1.1, not this v4.93 fork. Beginners: just double-click `机身固件安装程序/一键开始.bat` (auto-extracts, pre-flight checks, launches the installer, then writes and verifies v4.93 to the card — all in Chinese, zero dependencies). See `机身固件安装程序/小白操作指南.md` for the step-by-step beginner guide and `README-中文整合说明.md` / `源码/docs/installation-first-time.md` for details.

For the b527 baseline: copy all 12 files from root `卡内文件/` to the FAT32 SD card root (next to `DCIM`), keeping `NOVA.CFG` and `NOVALUTS.*`; eject and boot. `NOVA12.BIN` and `NOVA13.BIN` coexist; `GX80LDR.BIN` selects by camera firmware. Optional assets: `SHUTTER.WAV` / `SHUTTER1..5.WAV`, `SPLASH.BIN`, `\LUTS\NAMES.TXT` (see `源码/NOVA_CN-main/docs/USER_GUIDE_CN.txt` and `安装说明.txt`). A stock camera requires a one-time loader install with the original NOVA installer (see `安装说明.txt` section 3).

## Verification

- **b527**: ARM rebuild of `NOVA12.BIN` / `NOVA13.BIN` 0 warnings, byte-identical; `g9grain.o` 0 NEON; glyphs regenerated from `cn/lang/zh.txt` match; `zh_verify.py` 168 glyphs, 0 mismatches; `MANIFEST-SHA256.txt` (573) and both card manifests (12) pass.
- **v4.70**: Unicorn Cortex-A7 18/18 + fused 24/24 byte-identical vs v4.69; 5 UI screenshots identical; mkv13 0 unresolved; 0 warnings.
- **v4.72 / v4.73**: 51-look sweep 1 initial miss in v4.72; 0 SD misses after whole-page warm-up in v4.73; 5 UI pages + 2 Peek screenshots byte-identical to v4.70; 0 warnings; mkv13 0 unresolved.
- Commands: `sha256sum -c MANIFEST-GITHUB-SHA256.txt`; inside a card root: `sha1sum -c SHA1SUMS.TXT` and `sha256sum -c SHA256SUMS.txt`.
- Excluded: `out/`, `tools/port13/cache`, `__pycache__`, personal photos and decrypted firmware.

## Known limits & rollback

- Screen calibration is an approximation: axis strengths are not guaranteed equal to a GX9 and the hardware write is not calibrated on a real unit. On trouble remove the battery, write back b502 and delete the `lcdc` lines from `NOVA.CFG`, or delete the whole file.
- `NR 0` is below the camera's -5 minimum and experimental; after upgrading check NR/sharpness/grain.
- v4.70/v4.72/v4.73 acceleration and warm-up **have not been systematically timed on a real camera**. Powering off inside Peek may lose the last selection.
- Temporary stock UI: rename or delete card-root `GX80LDR.BIN` and boot. Defaults: `Tools → Reset NOVA settings` or delete `NOVA.CFG`.
- Community custom firmware; flash at your own risk. Confirm camera firmware (v1.2 / v1.3) and back up the card first.

## Open-source scope & license

All source (`v4.93-发布包/源码/NOVA-b527-v4.93-完整源码-20261228.zip`, `v4.92-发布包/源码/NOVA-b527-v4.92-完整源码-20261228.zip`, `源码/NOVA-b527-v4.73/`, `源码/NOVA_CN-main/`, `机身固件安装程序/xiaobai_helper.py` and `机身固件安装程序/源码/` with the Chinese Installer engine, `i18n_zh.py` and Avalonia GUI), all tools (`逆向工具/`, `tools/`, `gen/`, `host/`, `test/`, `emu.py`, `build.sh`, `cn/build-*.sh`, `机身固件安装程序/源码/tools-release/`), all research reports, previews, acceptance reports and checksum manifests are open. This repository is a Chinese custom fork of the original English [NOVA](https://github.com/frxncyyy/nova) (Copyright (c) 2026 frxncyyy and the NOVA contributors, MIT + Commons Clause); the Chinese-localized body installer is integrated from [EDTmagiclab/nova-zh-cn](https://github.com/EDTmagiclab/nova-zh-cn) v1.1.1 (same licence; attribution and third-party notices preserved in `机身固件安装程序/源码/LICENSE` and the installer's `THIRD-PARTY-NOTICES.txt`). The NOVA Webcam app and decrypted Panasonic firmware are still not included here; obtain them from upstream / Panasonic support. See `源码/NOVA_CN-main/LICENSE`, `源码/NOVA-b527-v4.73/` and `机身固件安装程序/源码/LICENSE` plus third-party `LICENSE.txt` / `OFL.txt` / `SOURCES.txt` files in the source trees.
