# NOVA_CN v4.90 — final independent bug review (pre-release)

- **Task:** task-24 (independent reviewer: final-review)
- **Date:** 2026-12-28 17:29 +08:00 (Asia/Shanghai)
- **Reviewed:** `work/nova-card-hdf` main **`9a66c2370711743347abf22910b90c51b9776137`** (v4.90), parent `662b38d` (v4.89), cumulative range `ba15799..HEAD` (v4.88→v4.90).
- **Method:** read-only source review of the v4.90 diff, its direct callers/callees, the v4.88/v4.89 changes, plus isolated **host-sim probes in `work/v490-final-review-scratch/`** (a scratch copy of the v4.90 host tree with debug `printf`s added only there). Main source/out, SD card and shared docs were not touched.
- **Verdict: PASS WITH RISKS — no P0/P1, no release blocker.** The v4.90 change does what the user-confirmed fix needs: the normal 176 px status chip is intact, and every toast that was a real menu toast is still shown. Two adjacent issues are reported below: **F1 is a new failure-only feedback regression of the v4.90 guard (P2)**; **F2 is a pre-existing pending-Live-LUT loss bug (P2) that v4.90 neither introduces nor fixes**. Neither blocks v4.90; both are candidates for a small follow-up.

---

## 1. Codes reviewed / diff summary

`9a66c23` changes only `src/feat.c` (+9/−2):

| Location | Change | Review result |
|---|---|---|
| `src/feat.c:349-365` `look_flush()` | `if (!peek) menu_toast(feat_status(), 4500);` → `if (!peek && menu_is_open()) ...` | Correct for the normal paths (see §3). Only behaviour change is suppression when the menu is closed, which is the intended HUD-note removal. |
| `src/feat.c:3141-3146` `feat_tick()` `boot_look` branch | removed `menu_toast(feat_status(), 4500)`; `feat_apply_look()` kept | Correct for the reported HUD note; same failure-visibility side effect as F1. |

State at review: `git status --porcelain` empty, HEAD = `9a66c23…` (checked before and after the review). Working tree clean.

---

## 2. Findings

### F1 — P2 · REGRESSION (new in 9a66c23, failure path only): post-close / boot film apply hides the diagnostic `feat_status()` text

**Where:** `src/feat.c:364` (guard) and `src/feat.c:3146` (boot branch, note removed).

**What:** before v4.90, after a deferred film apply from the closed menu (or the late boot apply), `menu_toast(feat_status(), 4500)` was the channel that showed non-success messages produced by `feat_apply_look()`: e.g.

- `look_status()` → `"No film table: copy NOVALUTS.BIN to the card"` / short form `"no film table"` (`src/feat.c:173-188`, `film_missing`),
- `feat_apply_engine()` → `"Could not read that LUT (file missing or not a 3D .cube)"` (`src/feat.c:2059`),
- `feat_apply_engine()` → `"Image-engine hook site not as expected: live features off"` (`src/feat.c:2102`).

After v4.90, with the menu closed, none of these is displayed: the 176 px chip is built from `cfg.look` / `cfg.lut` only (`feat_chip_text`, `src/feat.c:2215-2263`) and never reads `status`. `feat_status()` is only read by `menu_toast`-based paths (`src/feat.c:364`, `3193`, `3211`, `3220`, `3239`; `pages.c:163-164`). So the message is now silently lost. This is **not** the normal success path (which correctly shows only the film/LUT chip).

**Trigger (host-sim reproduced):** card with `NOVALUTS.BIN` missing/unreadable (70 built-in looks still listed), full Film shelf → pick a film (`T0`, `S`) → close menu (`H`). `look_flush(0)` → `feat_apply_look()` → `look_status()` sets the error. v4.89 would have shown the note; v4.90 shows nothing.

**Evidence (scratch):** `work/v490-final-review-scratch/missing-film-lookflush3.log` (v4.90 host tree, `feat_note` instrumented):

```
DBG look_flush peek=0 open=0 look=4 lut=0
PROBE2 ... status=[No film table: copy NOVALUTS.BIN to the card]
```

No `DBG feat_note ...` line was emitted (0 `feat_note` hits across all scratch logs; the feature is only reached when the menu is open, i.e. via `feat_look_flush_now()`). The same happens for the boot branch (seen in `missing-film.log`, where the boot branch owns the apply). Pre-v4.90 code at `662b38d:364` called `menu_toast(feat_status(), 4500)` unconditionally whenever the menu was closed, which routed to `feat_note()` → full-width HUD note.

**Impact:** a rare but actionable failure/warning ("copy NOVALUTS.BIN…", corrupt LUT, hook mismatch) is no longer surfaced after closing the menu; the chip can still show the selected film name while the film did not really load. Not a crash / recording-safety issue. No effect on the normal (success) path.

**Minimal proposal (not implemented):** surface diagnostics but keep suppressing the routine success note, e.g. add a small `status_warn`/severity flag set where `look_status()` gets `film_missing`, where `feat_apply_engine()` sets the LUT/hook error (`2059`, `2102`), and in `look_flush` use `if (!peek && (menu_is_open() || status_warn)) menu_toast(feat_status(), 4500);`; or route those diagnostics directly to `feat_note()`. The old note's short form (`no film table`) is fine as long as it is shown. If the product decision is "no note at all after close", record that this failure-path feedback was intentionally dropped.

### F2 — P2 · BUG, PRE-EXISTING (not introduced by 9a66c23): a pending Live LUT flip can be silently discarded

**Root cause:** a LUT choice is stored only in `lut_kind` / `lut_want` until `look_flush()`; `cfg.lut` is *not* updated when the user picks a LUT (`feat_lut_toggle()` at `src/feat.c:346` → `look_arm()` at `334-343`; `lut_pill()` / `lut_set_q()` at `src/menu.c:988, 1000`; commit happens only in `look_flush()` at `src/feat.c:352-355`). Film choices, by contrast, update `cfg.look` immediately in `feat_look_set()` (`src/menu.c:605`). Therefore any code that clears `look_pending` or overwrites `lut_kind` before the flush silently loses the LUT choice. Three reproducible triggers:

| # | Trigger | Host-sim script (scratch) | Observed |
|---|---|---|---|
| a | `boot_look` pending; open menu before the late boot apply; toggle Live LUT off; close menu | `T1 q S q H q b20 q` with `SIM_BOOT_APPLY=1` (`boot-lutdrop.log`) | before close: `pending=1, lut_kind=1, lut_want=0, cfg.lut=78`; `DBG boot_branch enter …`; **no** `DBG look_flush`; after: `pending=0, cfg.lut=78` → LUT-off lost |
| b | same, with a Creative-Video/stills position change while the menu is open (drives `video_guard_tick` pending path) | `B b30 O T1 q S q V1 q H q b10 q` (`vguard-lutdrop.log`) | after `V1`: `pending=1`; after close: `pending=0, cfg.lut=78`, `IPHOOK … gains=0,0,0,0` (guard apply), **no** `DBG look_flush` → LUT-off lost |
| c | full menu: Live LUT page toggle a LUT, then (still in menu, no close) go to Film shelf, pick a film, close | `B b30 O T1 q S q T0 q S q H q b20 q` (`navmix-lutdrop.log`) | LUT toggle pending (`pending=1`, `cfg.lut=78`); film load (`cfg.look=4`) re-arms with `look_arm(0)` which sets `lut_kind=0`; close: `DBG look_flush peek=0 open=0 look=4 lut=78` → film applied with **old** LUT; LUT-off lost |

**Code points:**

- Trigger a: `src/feat.c:3141` `boot_look = 0; look_pending = 0;` then `feat_apply_look()` (`3146`) runs *before* the `look_pending` block at `3149`; `look_pending` is gone, `lut_kind/lut_want` still set and never consumed.
- Trigger b: `src/feat.c:3100-3104` (`video_guard_tick`) `pending = 0; look_pending = 0; feat_apply_look();` runs before the `look_pending` block.
- Trigger c: `look_arm(0, 0)` (`src/feat.c:340`) does `lut_kind = kind`, overwriting a pending LUT; `feat_look_defer()` at `344` is called by `load_film_ex()` (`src/menu.c:607`); navigation inside the full menu never flushes the pending look (`feat_tick` only flushes when `!open || menu_compact()`, `src/feat.c:3149`).

**Pre-existing:** `git blame` attributes `look_pending = 0;` at both `3102` and `3141`, and the `look_arm` shape, to baseline `ce8ac2d` (v4.75 import); v4.88–v4.90 did not touch those data paths. `9a66c23` only removes the toast from the boot branch. So this is not a v4.90 regression and is not on the lead's known-residual list; it is the highest-value follow-up found here.

**Severity:** P2 — user's explicit LUT choice silently ignored (no crash, no recording risk; can be re-applied). Trigger c needs only a normal full-menu navigation (toggle LUT → Film shelf → load film), no special timing; triggers a/b need the boot-pending / guard-change windows. Real-camera reachability of a/b was not tested.

**Minimal proposal (not implemented, needs care to avoid applying synchronously from key handlers):**

1. Do not drop a pending LUT when `look_arm(0, …)` arrives: keep `lut_kind/lut_want` (or add a separate `lut_pending` flag) and make `look_flush()` apply both the pending LUT and the current `cfg.look` (handle the `l == cfg.lut` early return at `feat.c:354` without skipping the film apply). This fixes trigger c.
2. At `feat.c:3102` and `3141`, only clear `look_pending` when `!lut_kind`; if a LUT flip is pending, leave `look_pending` set so the normal block at `3149-3173` runs `look_flush(0)` in the same tick after the guard/boot apply (costs one extra apply in this edge; no key-handler apply). This fixes a/b.
3. Add host regressions for the three sequences above (the scratch tree/commands are reusable) and assert `cfg.lut` + `feat_look_defer_pending()` after close.

### F3 — NIT / accepted trade-off: boot-only sharpness/texture/grain restore now has no confirmation; normal film/LUT chip is intact

`feat_chip_text()` only produces text for film, Live LUT or `tone` (`src/feat.c:2252-2262`; `cfg.hud` is forced on at `2485`). A boot whose only remembered image state is non-default sharpness/texture/grain (or `img_effect_set()` from those) previously got the 4.5 s note (`Sharpness applied` etc., `look_status`); v4.90 removes the note and the chip is empty. Cosmetic only; all film/LUT/tone boots still have the 176 px chip, and the user confirmed the red-note removal. Also note the deliberate change: a normal film switch after closing the menu no longer shows any explicit "loaded" note — the chip is the only confirmation (verified `cfg.hud` is always 1). Accepted per the lead's decision.

---

## 3. Caller / toast audit — why the guard does not suppress a real menu toast

All `feat_look_flush_now()` sites (`src/feat.c:367` → `look_flush(0)`):

| Site | Context | Menu open? |
|---|---|---|
| `feat.c:1284` `luts_rescan_card()` | via `feat_cube_take_rescan_pending()` from `menu.c:1624, 1631` (after `if (!g_open) return;` at `menu.c:1614`), via `feat_card_lut_delete()` from the card-LUT app (`menu.c:2536`), or from `feat_tick` `!open` paths `3181`, `3227` | menu-open callers: yes; `feat_tick` !open callers run **after** the look block `3149-3173`, which already flushes pending look when `!open` (`go=1`), so no pending look/toast is left for them |
| `feat.c:1512` `feat_cube_batch_start()` | `menu.c:1022` `cube_import_go()` (confirm/app, menu open) | yes |
| `feat.c:1616` `feat_card_lut_delete()` | card-LUT app (`menu.c:2536`), menu open | yes |
| `menu.c:1050` `lut_base_toggle()` | LUT page action (key/touch), menu open | yes |

- `look_flush(0)` from `feat_tick` happens only when `!open`: when `open && menu_compact()` it passes `peek=1` (no toast before or after); when `open && !menu_compact()` the block is not entered at all. So the guarded `look_flush(0)` cases are exactly the menu-closed ones the fix targets.
- `menu_toast()` (`menu.c:241`: `g_open` → `ui_toast_show`, else `s9_is_open` → `s9_toast`, else `feat_note`) and `menu_is_open()` (`menu.c:318`: `g_open || s9_is_open`) use the **same predicate**. In the CN build `s9_is_open()` is an inline `return 0` (`src/s9menu.h:15-17`). Therefore the new guard is true exactly when the old `menu_toast` would have produced a menu/S9 toast; it only suppresses the `feat_note` HUD-note route. No "still produces a toast when it should not" path found.
- `look_pending` can only be set from menu code (`look_arm` callers: `menu.c:607` `load_film_ex`, `menu.c:988/1000` LUT actions, `menu.c:1290-1296` peek toggle) — all when the menu is open.
- `menu_close()` clears `g_open` (`menu.c:341`) before the next `feat_tick(now, menu_is_open())` (`fw.c:797`), so the close-time flush sees menu closed, as intended. No same-tick close-vs-flush window was found in `fw.c`'s key loop.
- Normal paths remain functional (host sim, v4.90):
  - post-close film switch: `DBG look_flush peek=0 open=0 look=4 lut=78` → `cfg.look=4`, status `Portrait 400 loaded`, no note (`normal-film-switch.log`);
  - plain LUT-off after close: `DBG look_flush peek=0 open=0 …` → `cfg.lut=0` (`normal-lut-off.log`);
  - user-confirmed camera result for the HUD note (lead-provided / `v490-hud-note.md`), and task-25 QA A/B screenshots.

**Boot apply / chip:** the boot branch still applies (`feat.c:3146`); the 176 px chip is derived from `cfg.look`/`cfg.lut` (`2252-2262`), `cfg.hud` is forced 1 (`2485`), and `ovl_tick()` invalidates the chip when its text/kind changes (`ovl.c:168-195`). Removing the boot note does not affect the chip text.

---

## 4. v4.88–v4.89 spot check (no new P0/P1 found; not a full re-audit)

- `9a66c23` is the only commit after `662b38d`; cumulative `662b38d..HEAD` is exactly `src/feat.c +9/−2` (toast guard + boot note removal). `ba15799..HEAD` adds only the v4.89 hidden-quality cleanup condition (`feat.c:620-621`) and CN retry (`cn/src/cn_hooks.c:39`).
- v4.89 cleanup removal of `p_peek8(S+0x15c)==5`: `ql_remove()`/`qv_remove()` only restore original code literals / copied table words (`feat.c:683-698`) and have no format-specific branch; the condition still requires `!p_recording()` and `S+0x1db` not hidden. No new format-related hazard found. (This fixes the prior `v488-review2` R1.)
- v4.89 CN retry (`cn_hooks.c:39`): retries only while Chinese is wanted and `!cn_active()`; failed loads are cheap (two open/header reads; `cn_unload()` only clears pointers/state + bumps `gen`), and success sets `cn_active`. No new P1 found; a missing/corrupt pack will retry every 500 ms indefinitely (accepted by the prior review).
- v4.88 generation guard (`feat.c:576-582`), restore retry (`607-615`), `vq_saved` clearing, `br_apply` ordering (`853-865`) and menu Reset recording block (`menu.c:211-215`): static spot check only; consistent with the prior `v488-review2` report. No new severe issue spotted. Restore-job recording guard, setter readback/rollback, `br_apply` original-byte validation/snapshoting, all-8-copy drift and Chinese toast/help remain **known pre-existing residuals** (§6) and are not re-reported as new.
- Recording safety: v4.90 touches only toast display; no recording guard, setter order, or quality write path changed. Spot check of v4.88 recording guard (`feat.c:582`, non-restore only) and `vq_trace_tick` non-recording checks unchanged.

---

## 5. Build / gate sanity (light, not duplicating task-25)

- `git status --porcelain` empty; `HEAD=9a66c2370711743347abf22910b90c51b9776137` (before and after review).
- `work/nova-card-hdf/out/cn/cam13/GX80LDR_nova.BIN`: **583,188 B**, SHA1 `a030c22205471ae0cd503a14699d4461f3a71626`, SHA256 `257104bf9fdeca954d7edb954e44e832568c0f84b6b8115d402f9e8e0ef91708` — I recomputed both; matches the expected v4.90 artifact.
- `work/v490-main-build.log`: no `error`/`warning` lines; `_end 0x901ec4`, free 35,132; `mkv13 … 0 unresolved`. `menu_is_open` is declared in `menu.h:17` and `feat.c` includes `menu.h:7`; the diff is type-correct and compiled into the hash above.
- `work/v490-final-qa/QA-REPORT.md` (task-25): **PASS** — verify_v13 exit 0 (`free 35132 ≥ 30000`, `gcap 8768 ≥ 8192`, `far_end 0x7ffc40`), mkv13 626 literals / 0 unresolved, host 22/22 twice + deterministic, forbidden-string audit PASS, candidate 5/5 byte-identical. The report notes QA did not rebuild firmware (kept main `out/` read-only; relied on the existing v4.90 build log). I did **not** rerun verify or the 22-case host regression.

---

## 6. Not verified / limitations

- No real-camera testing by me. The "user confirms HUD fix works" statement is from the lead / `v490-hud-note.md`; I did not operate the camera or inspect its display.
- Host-sim evidence uses a scratch copy with debug prints and test-only commands (`T0/T1`, `S`, `H`, `O`, `V1`, `SIM_BOOT_APPLY`) and host stubs; it proves code paths, not camera timing. In particular F2(a)'s boot-pending window and F2(b)'s "mode/guard change while the menu is open" reachability on the GX85 were not confirmed on hardware; F2(c) is a normal in-menu flow and does not need timing.
- I did not rebuild the firmware or rerun the host regression; build/QA facts above are the existing v4.90 artifact/logs and the task-25 report.
- Hidden-quality state machine was only spot-checked statically for this report; no end-to-end re-audit or camera matrix (task-20/25 cover the prior audit/QA). No 4K30 125M recording/playback or in-camera playback was verified.
- Card contents and any release package were not inspected; no card writes or doc edits were made by this review (only this report and scratch probes under `work/v490-final-review-scratch/`).
- Known pre-existing residuals explicitly not counted as new blockers: R3 restore-job recording guard, setter readback/rollback, `br_apply` original-byte validation/snapshot, all-8-copy drift check, Chinese toast/help untranslated, old emu assertions.

---

## 7. Scratch evidence map

`work/v490-final-review-scratch/` (scratch only; derived from `work/v490-realflow-tree` + debug `printf`s):

- `tree/` — v4.90 host tree copy; `src/feat.c` prints `DBG look_flush…`, `DBG boot_branch enter…`, `DBG feat_note…`; `host/sim.c` adds `q` probe (`cfg.look/lut`, pending, open, compact, `feat_status()`).
- `sim.exe` — built from that tree with the task-25 `run_sharpness_sim.py` source list/flags.
- `boot-lutdrop.log` — F2(a); `vguard-lutdrop.log` — F2(b); `navmix-lutdrop.log` — F2(c).
- `missing-film-lookflush3.log` — F1 (`NOVALUTS.BIN` removed; no `feat_note` hit despite status error). `missing-film.log` — same at boot.
- `normal-film-switch.log`, `normal-lut-off.log` — normal post-close film/LUT apply still works, no note.
- Scratch card copies: `card-*`; main `work/nova-card-hdf` was never modified (git clean).
