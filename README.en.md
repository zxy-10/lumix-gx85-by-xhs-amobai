# NOVA b527 Chinese Custom Firmware (GX85 / GX80)

Chinese custom fork of NOVA for Panasonic LUMIX GX80 / GX85 / GX7 Mark II. **Camera firmware v1.3 only** — v1.2 is not supported. Current release: **v5.02 (2026-12-29)**.

v5.02 focuses on menu motion and left/right key interaction: smooth sliding highlight on settings pages, no extra full-screen trailing frame on toggles, and a fix for stutter when rapidly tapping Left/Right on Grain strength, Highlight Diffusion Filter (HDF) and Date stamp in the Fine-tune page. Relative to v5.01 only `src/menu.c` changed; fonts, LUTs and native trampoline are untouched. **v5.02 has not been confirmed on a real camera yet** — host simulation, band/pixel assertions and regression tests only.

## Repository layout

| Path | Purpose |
|---|---|
| `NOVA-b527-v5.02-发布包-20261229.zip` | Original complete release archive (includes historical research reports and UI previews) |
| `v5.02-发布包/卡内文件/` | **The 21 files to copy to the SD card root** (next to `DCIM`) |
| `v5.02-发布包/校验/` | Full package SHA-256 manifest + 10 card-root SHA-1 / SHA-256 checksums |
| `v5.02-发布包/源码/NOVA-b527-v5.02-完整源码-20261229.zip` | Complete source (main `c4572e4`) |
| `v5.02-发布包/README.txt`, `发布说明.txt`, `安装说明.txt` | Release notes, changelog, install & verification guide |
| `机身固件安装程序/` | Chinese body firmware installer + installer source, beginner one-click helper and illustrated guide |
| `NOVA-LUT一键导入工具/` | Convert any common text LUT to firmware-standard `.CUB`, customize Chinese display names, write to card |
| `WiFi传图APP-影渡GX85/` | Android Wi-Fi photo-transfer APK for GX85/GX80 + third-party licence notices |
| `MANIFEST-GITHUB-SHA256.txt` | SHA-256 manifest covering every file in this repository |

## Install (card-root firmware, no flashing tool)

1. Back up existing `NOVA13.BIN`, `NOVAZH2.BIN`, `SHA1SUMS.TXT` and `SHA256SUMS.txt` from the card root (a full card backup is recommended).
2. Copy all **21 files** from `v5.02-发布包/卡内文件/` to the SD card root, overwriting duplicates.
   - **From v5.01**: overwrite only `NOVA13.BIN`, `SHA1SUMS.TXT`, `SHA256SUMS.txt`; add `NOVAZH2.BIN` if missing.
   - **From v4.98 or earlier**: overwrite `NOVA13.BIN`, `NOVAZH2.BIN` and both checksum lists; copy all 21 files if the card is incomplete.
3. Verify the 10 card-root files against `v5.02-发布包/校验/SHA256SUMS.txt` (10/10).
4. Safely eject the card, reinsert it into the camera and power on.

**Leave untouched**: `NOVA.CFG` (your settings), `NOVA.RUN`, `NOVA.NEW`, `LUTS/`, photos and videos. This package **does not contain `NOVA12.BIN`**; move any leftover `NOVA12.BIN` to backup and never use it on v1.3.

## First-time install from stock firmware (requires body patch)

Full beginner instructions: `机身固件安装程序/小白操作指南.md`. Short version: upgrade the camera to official v1.3 → format the SD card in-camera and take one photo → double-click `机身固件安装程序/一键开始.bat`, choose **2** to launch the Chinese installer → when finished choose **3** to write and verify v5.02 to the card. The installer embeds upstream 1.1.1 card files, so **the last step is mandatory**.

## Key checksums

- Release archive: `NOVA-b527-v5.02-发布包-20261229.zip`, 11,090,058 B, SHA-256 `e673b8d695fcbbaebbd96ff442d4cbfda0e248f59f15d696f5771da75c56831c`
- Main payload: `NOVA13.BIN` 577,420 B, SHA-1 `67665af15139fece5b68f694356c77a183d64efc`, SHA-256 `a6d4e14ed5745a69f1c6fe0dd6dfd9d787ccc7fbdde66135546c299172cc8620`
- Gates: `verify` PASS; `mkv13` 626/0; host motion 15/15, regression 22/22 ×2; `_end 0x901a84`, free 36,220 B, gcap 9,728 B (threshold 8,192), far_free 960

## Red lines & limits

- **Never use 4K150 / 4K200** (camera freezes); no 4K24 125M; 200M is native FHD ALL-Intra only; 4K30 125M in-camera playback unconfirmed.
- v5.02 passed host simulation and gate checks only, **not real-camera retesting**. If the feel is off, roll back with the v5.01 release (do not use the deprecated v4.99 / v5.00).
- Smooth highlight sliding applies only to settings pages; Home, Live LUT, page switches, pickers and menu open/close remain instant; multi-row/scroll/overlay jumps land immediately.

## Licence

Firmware and tools follow the licences in their respective source trees. `WiFi传图APP-影渡GX85/` is a third-party binary APK **without app source**; its embedded LumaLink Apache-2.0 licence and trademark notice are in that directory's `第三方许可/`.
