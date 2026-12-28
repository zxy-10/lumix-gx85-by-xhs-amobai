# NOVA v4.90 final QA report

- **Task:** task-25 — independent final QA before SD-card write / release packaging
- **Verdict:** **PASS** (all requested gates passed; see deviations/observations)
- **Date:** 2026-12-28 (Asia/Shanghai)
- **Baseline:** `work/nova-card-hdf` @ `9a66c2370711743347abf22910b90c51b9776137` — `fix(ui): drop post-close/boot HUD warning note for late look apply (v4.90)`
- **QA output directory:** `work/v490-final-qa` only. No firmware source, main `out/`, SD card or shared docs were modified.

## 0. Bottom line

| Area | Result |
|---|---|
| Git HEAD / clean worktree (before and after QA) | **PASS** — HEAD `9a66c23…`, `git status --porcelain` empty |
| Release payload size/hashes vs expected | **PASS** — 583,188 B; SHA1 `a030c222…`; SHA256 `257104bf…` all exact |
| `verify_v13.py` release gate | **PASS** — exit 0; free 35132 ≥ 30000; gcap 8768 ≥ 8192; far_end 0x7ffc40 ≤ 0x800000 |
| `mkv13` rewrite | **PASS** — 626 address literals + 8 encodings + 4 layout constants in 41 files; **0 unresolved** |
| Host-sim regression | **PASS** — 22/22 run1, 22/22 run2, two-run deterministic **True**, exit 0 |
| Forbidden / required marketing strings | **PASS** — `4K 30p 125M` present 3×; no `4K 24p 125M`, no 4K 150/200 Mbps claim |
| Candidate copies vs main `out/` | **PASS** — 5/5 files byte-identical |

**QA sign-off: clear for the final write / release package from the QA side.** This is a host/build/static QA; it is not a camera or card-write test.

---

## 1. Baseline: git state, sizes and hashes

### Commands

```powershell
$git = 'work/tools/git-portable/cmd/git.exe'   # git is not on PATH; bundled portable git is used
& $git -C work/nova-card-hdf status --short
& $git -C work/nova-card-hdf rev-parse HEAD
& $git -C work/nova-card-hdf log -1 --oneline
Get-FileHash work/nova-card-hdf/out/cn/cam13/GX80LDR_nova.BIN -Algorithm SHA1
Get-FileHash work/nova-card-hdf/out/cn/cam13/GX80LDR_nova.BIN -Algorithm SHA256
Get-FileHash work/nova-card-hdf/out/cn/NOVAZH2.BIN -Algorithm SHA1
Get-FileHash work/nova-card-hdf/out/cn/NOVAZH2.BIN -Algorithm SHA256
```

### Results

- HEAD = `9a66c2370711743347abf22910b90c51b9776137`; commit subject above.
- `git status --short` / `--porcelain`: **empty** before QA and again after QA (0 lines) — worktree clean.
- Main `out/` hash checks (read-only):

| Artifact | Size (B) | SHA1 | SHA256 | Expected | Result |
|---|---:|---|---|---|---|
| `work/nova-card-hdf/out/cn/cam13/GX80LDR_nova.BIN` (release payload) | **583,188** | `a030c22205471ae0cd503a14699d4461f3a71626` | `257104bf9fdeca954d7edb954e44e832568c0f84b6b8115d402f9e8e0ef91708` | 583,188 B / SHA1 `a030c222…` / SHA256 `257104bf…` | **PASS (exact match)** |
| `work/nova-card-hdf/out/cn/NOVAZH2.BIN` | **270,668** | `bc7df836d6a1d80a4244fc7522cf306a2c002d06` | `0af5b18d0214fb5b740df816eabc379267a95ac2f0fdd37be45aafcdbb3f587f` | byte-identical to `work/v490-candidate/NOVAZH2.BIN`; no separate expected hash supplied | **PASS** |

### Candidate / release-staging cross-check (`work/v490-candidate` vs main `out/`)

All 5 file pairs are byte-identical (SHA256 comparisons; log: `candidate-match.log`):

| Candidate file | Main out counterpart | Match |
|---|---|---|
| `NOVA13.BIN` (583,188 B) | `out/cn/cam13/GX80LDR_nova.BIN` | True — `257104bf…` |
| `NOVAZH2.BIN` (270,668 B) | `out/cn/NOVAZH2.BIN` | True — `0af5b18d…` |
| `NOVALUTS.BIN` (159,272 B) | `out/NOVALUTS.BIN` | True — `d68897a6…` |
| `NOVALUTS.IDX` (1,448 B) | `out/NOVALUTS.IDX` | True — `8d9b786f…` |
| `novap13.map` (260,657 B) | `out/cn/cam13/novap.map` | True — `79e53bbd…` |

**Observation (not a failure):** `work/nova-card-hdf/out/cn/NOVA13.BIN` does not exist. The worktree build places the release payload at `out/cn/cam13/GX80LDR_nova.BIN`; the release-candidate file `work/v490-candidate/NOVA13.BIN` is its byte-identical copy. `work/nova-card-hdf/out/cn/NOVAZH2.BIN` *was present*, so no copy was needed for `verify_v13.py`.

---

## 2. Release gate — `verify_v13.py` — PASS

### Command (exit 0)

```powershell
$env:PYTHONIOENCODING='utf-8'; $env:PYTHONUTF8='1'
$py = 'C:\Users\19426\.dsh\dsh-runtimes\dsh-primary-runtime\dependencies\python\python.exe'
& $py work/nova-team/tools/verify_v13.py --tree work/nova-card-hdf *> work/v490-final-qa/verify.log
```

Full stdout/stderr: `work/v490-final-qa/verify.log`.

### Output (verbatim)

```text
NOVA13.BIN 583188 B  SHA1 a030c22205471ae0cd503a14699d4461f3a71626  SHA256 257104bf9fdeca954d7edb954e44e832568c0f84b6b8115d402f9e8e0ef91708
_end 0x901ec4  free 35132 B  far_end 0x7ffc40  far_free 960 B
NOVAZH2.BIN 270668 B  strings 787  chars 605  fonts 6  need 26448 B  gcap 8768 B
NZH2 glyphs checked 3630, ink 3630; fonts 6, codepoints 605, strings 787
  tr 'Weakest (-5)' -> 最弱（机身 -5）
  tr 'Default (camera)' -> 默认（跟随机身）
  tr 'Strong (+5)' -> 强增强（机身 +5）
  tr 'Max (beyond +5)' -> 最强（超原厂上限）
  tr 'Sharpness applied' -> 锐度设置已应用
RESULT: PASS
```

### Gate check table

| Gate | Threshold | Observed | Result |
|---|---|---|---|
| Payload size | ≤ 1 MiB (1,048,576 B) | 583,188 B | PASS |
| `_end` | ≤ 0x90A800 | 0x901EC4 | PASS |
| `free` (`END_LIMIT - _end`) | ≥ 30,000 B | **35,132 B** | PASS |
| `__far_end` | ≤ 0x800000 | **0x7FFC40** (far_free 960 B) | PASS |
| `gcap` (arena − CN table need) | ≥ 8,192 B | **8,768 B** (need 26,448 B; arena 35,072 B) | PASS |
| NOVAZH2 | NZH1 v3, CRC, spans, sorted strtab, all glyphs, 5 labels | 787 strings / 605 codepoints / 6 fonts / 3630 glyphs all ink / all 5 translations resolve; 0 errors | PASS |
| mkv13 rewrite | 0 unresolved | **626 address literals, 8 byte/word encodings, 4 layout constants in 41 files; 0 unresolved** | PASS |

### mkv13 evidence (from main build log + rewrite TSV)

`work/v490-main-build.log` (v4.90 build produced before QA; QA did not rebuild firmware):

```text
FW=13: regenerating .../work/nova-card-hdf/out/v13/tree via build.sh (mkv13 must report 0 unresolved)
mkv13: 626 address literals and 8 byte/word encodings, 4 layout constants rewritten in 41 files; 0 unresolved -> ...\work\nova-card-hdf\out\v13\tree
FW=13: out/v13/ (release) and out/v13/test (test flavour); rewrite log out/v13/V13_REWRITE.tsv
fw13 release: 583188 B GX80LDR_nova.BIN; _end 0x00901ec4, 35132 B of free RAM for the glyph cache
```

Independent cross-check: `out/v13/V13_REWRITE.tsv` has 639 lines = header + 638 edit rows (= 626 + 8 + 4), and **0** lines matching `unresolved`/`UNRESOLVED`.

---

## 3. Host-sim regression — PASS (22/22, deterministic)

### Command (exit 0)

```powershell
$env:PYTHONIOENCODING='utf-8'; $env:PYTHONUTF8='1'
& $py work/nova-team/tools/run_sharpness_sim.py --main work/nova-card-hdf --out work/v490-final-qa/host-regression *> work/v490-final-qa/host.log
```

- Main tree was copied to `work/v490-final-qa/host-regression/tree`; main checkout and main `out/` were not used as output and were not modified.
- Full stdout: `work/v490-final-qa/host.log`; structured results: `host-regression/results.json`; report: `host-regression/REPORT.md`; patch audit: `host-regression/patch-audit.txt`; build log: `host-regression/build.log`.

### Key results

| Item | Observed |
|---|---|
| Exit code / final line | exit 0; `RESULT: PASS` |
| Records main HEAD / dirty | `9a66c2370711743347abf22910b90c51b9776137`; dirty **False** |
| Patch audit | changed: `host/sim.c`, `src/g9menu.c`, `src/unhook.h`; added: `host/sim_card.c`, `host/sim_shim.c`; removed: none; **unexpected: none** |
| Host build (`sim.exe`) | ok, exit 0, 960,512 B, SHA256 `873f8d930c087a3c80f518d491db5704516359ce25f7241929524f2bdbcc78ac` |
| Run 1 | **22/22 PASS** |
| Run 2 | **22/22 PASS** |
| Two-run determinism | **True** — 22/22 cases identical (stdout hash, screenshot hashes, parsed results) |
| Generated | 2026-12-28T09:19:59Z |

Case groups (22 total): 8 sharpness photo/video persistence (gains 52/off/228/255), 2 NR-not-retained, 2 Photo↔Video switch, 9 CFG migration, 1 real remembered-LUT CFG boot (`lut-real-cfg-boot`, gain 255, cfg.lut 78).

Excerpt from `host.log`:

```text
patch audit: {'changed': ['host/sim.c', 'src/g9menu.c', 'src/unhook.h'], 'added': ['host/sim_card.c', 'host/sim_shim.c'], 'removed': [], 'unexpected': [], 'ok': True}
build: {'ok': True, 'exit': 0, 'exe': '...\\work\\v490-final-qa\\host-regression\\sim.exe', 'size': 960512, 'sha256': '873f8d930c087a3c80f518d491db5704516359ce25f7241929524f2bdbcc78ac', ...}
  PASS sharp-photo-0: gains=[[52, 52, 52, 52]] ...
  ...
  PASS lut-real-cfg-boot: gains=[[255, 255, 255, 255]] probe={..., 'cfg.lut': 78, ... 'still': 3, 'tex': 1, 'iver': 2, ...}
RESULT: PASS  (report: ...\work\v490-final-qa\host-regression\REPORT.md)
```

**Limits:** this is a host simulator build with test-only patches; it is not a camera test and does not prove real JPEG/video output, camera timing, or real hardware behaviour.

---

## 4. Release binary string / claim audit — PASS

Read-only byte scan of `out/cn/cam13/GX80LDR_nova.BIN` (payload, 583,188 B) and `out/cn/NOVAZH2.BIN` (270,668 B). Scripts/logs: `claims_check.py`, `claims-check.log`, `inspect_strings.py`, `binary-strings.log`, `inspect_zh2.py`, `fnv_keys.py`.

| Check | Payload | NOVAZH2 | Result |
|---|---:|---:|---|
| Required `4K 30p 125M` | **3** hits: 0x7937f, 0x7b389, 0x7cdf6 | 0 (quality names are untranslated by design) | **PASS** |
| Forbidden `4K 24p 125M` (any spacing / `.00p` variant) | 0 | 0 | **PASS (absent)** |
| 4K-context 150/200 Mbps (same printable string) | 0 | 0 | **PASS (absent)** |
| `150 Mbps` / `150M` anywhere | 0 | 0 | **PASS (absent)** |
| `200 Mbps` | 0 | 1 standalone legacy entry at 0x5667 | see observation below |
| Allowed FHD 200M labels | 3: `FHD 60p 200M ALL-I`, `FHD 30p 200M ALL-I`, `FHD 24p 200M ALL-I` | 3 same FHD strings | **PASS (allowed)** |

Required label occurrences in payload:

- `0x7937f`: `… 4K 30p 125M selected …`
- `0x7b389`: `4K 30p 125M: camera UI task not reachable`
- `0x7cdf6`: `4K 30p 125M` (menu choice value; context: `… cinema and camera looks | Deep red | 4K 30p 125M | Auto ISO …`)

All `4K` occurrences were inspected with printable-string context: the other `4K 24p` strings belong to the separate legitimate 4K 24p/open-gate feature and carry no bitrate/125M claim. No 4K string mentions 150 or 200 Mbps.

**Observation — standalone `200 Mbps` translation in NOVAZH2:** one pool entry at file offset 0x5667 (pool offset 0x43cd), FNV key `0xfa0da78d` = English key `200 Mbps` (`lang/en.txt:306`; `cn/lang/zh.txt:287`). Current source (`src/`, `cn/src/`) has **no** reference to this label (grep for `200 Mbps`/`125 Mbps`/`150 Mbps` finds only comments); it is a residual translation entry from the removed old bitrate experiment. It is a separate hash-sorted pool string — its neighbours (`…SPLASH.BIN`, `4K 24p: …`) are unrelated entries, not a composed claim. No `4K` + `200 Mbps`/`150 Mbps` string exists in either binary. Judged **not misleading / non-blocking**; noted for release-note awareness only.

---

## 5. Deviations and observations

1. **`out/cn/NOVA13.BIN` is absent in main.** The worktree builds the payload at `out/cn/cam13/GX80LDR_nova.BIN` (this is the "NOVA13.BIN" the gate hashes), and `work/v490-candidate/NOVA13.BIN` is byte-identical. No staging discrepancy.
2. **`out/cn/NOVAZH2.BIN` was present** in main, so no copy was required; it equals the candidate copy.
3. **`200 Mbps` legacy translation in NOVAZH2** (see §4) — not referenced by current source, no 4K context, FHD 200M is allowed; non-blocking.
4. **mkv13 evidence is from the existing v4.90 main build log** (`work/v490-main-build.log`) plus independent `V13_REWRITE.tsv` check (638 edit rows, 0 unresolved); QA did not rebuild firmware, to keep main `out/` read-only.
5. **Host sim is a host test only** (test-only patches; no camera/hardware proof), and **QA did not write the SD card** — the final write remains with the lead.
6. **No changes made to main:** git status clean after QA; payload hashes unchanged; all QA outputs confined to `work/v490-final-qa`.

---

## 6. Artifact index (`work/v490-final-qa/`)

| File | Contents |
|---|---|
| `QA-REPORT.md` | this report |
| `verify.log` | full `verify_v13.py` stdout/stderr (exit 0) |
| `host.log` | full `run_sharpness_sim.py` stdout/stderr (exit 0) |
| `host-regression/` | test tree, `sim.exe`, `results.json`, `REPORT.md`, `patch-audit.txt`, `build.log`, `run1/`, `run2/` |
| `claims-check.log` | focused required/forbidden claim audit (exit 0) |
| `binary-strings.log` | full string/context scan of payload and NOVAZH2 |
| `candidate-match.log` | candidate vs main-out SHA256 equality (5/5 True) |
| `inspect_strings.py`, `claims_check.py`, `inspect_zh2.py`, `fnv_keys.py` | read-only inspection scripts used above |
