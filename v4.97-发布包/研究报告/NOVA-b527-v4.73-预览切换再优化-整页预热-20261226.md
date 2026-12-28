# NOVA v4.73 — 预览切换再优化：整页空闲把整组表温进缓存（2026-12-26）

> 在 v4.72（53 槽表缓存 + Peek 预取 + 预览内不写卡 + 脏区收紧）基础上继续。用户反馈 v4.72 快速切换仍偶尔卡顿。
> 已写两张卡（见末尾）；**真机耗时仍未验证**。

## v4.72 后仍可能偶尔卡的原因

1. v4.72 的预取只在 **Peek（compact）** 里按 cursor ±1/±2 做，且要等 **80 ms + 无 pending look**；快速连点/按住时预取可能来不及或让位给按键，首次见到的表仍在切换帧读卡。
2. 进入 Peek 前在完整 LUT 页 / 胶片架停留时，缓存是冷的；一进 Peek 就开始快切，预取读卡仍可能落在切换过程中（表现为“偶尔卡”）。
3. 26 片胶片组首次整组扫要 26 次 `NOVALUTS.BIN` 读；LUT 页首次切新表也会读 `.GX3`。

## v4.73 改了什么（仅 `menu.c` 的 `preview_prefetch_tick()`）

- 把预取扩展到 **完整页面空闲时**：
  - 屏幕为 `SC_LUT`（Live LUT 整页）或 `SC_SHELF`（胶片架整页）、**非 compact**、菜单打开、无 picker/confirm/adj、`feat_look_defer_pending()==0`、无手指按住、`nova_raw_keys()==0` 时：
  - 从 `pg_gen` 变化的 150 ms 后开始，每个空闲 tick 取 1 个缺失表，顺序遍历整个当前列表（LUT 页 ~13–15 项；胶片架当前组最多 26 项），使用 v4.72 已有的 `feat_preview_warm_lut()/feat_preview_warm_film()`。
  - 读完即停（之后每 tick 只做 `cb_find` 命中检查，不读卡）。
- 进入 Peek 后仍保留原有 ±2 预取兜底（若整页预热未完成/直接由长按 PLAY/Fn2 进入）。
- 其余 v4.72 改动不变：53 槽表缓存（29 FAR + 24 BSS=39,384 B）、compact 预览不写 NOVA.NEW、compact 脏区只画面板（toast 结束多清一帧）、80 ms 预取延迟与冷启动保护。

## 验证（调试 host 模拟器；同 `card-dbg-user`/G 卡 CFG）

| 场景 | 结果 |
|---|---|
| LUT：整页等 `b60` 后看 warm 计数 | **warm 13**（卡 LUT 表全部入池）；进 Peek 后 `warm` 仍 13（**不再新增读卡**） |
| LUT：整页等 `b60` → Peek → 8 次快切 | 10 次 look：8 CB-HIT + 2 个内建 V-Log（RAM 拷贝，本来不读卡）；**0 次 SD 未命中** |
| LUT：整页只等 `b30`（0.99s）→ 12 次 b1（33ms）快切 | 10 次 look 同上；warm 13 |
| 胶片组 1（26 片）：整页等 `b80` | **warm 30**（整组表入池） |
| 同上 → Peek → 20 次 b2 快切 | 21 次 look 全部 CB-HIT；进 Peek 后无新增 warm；**0 次 SD 未命中** |
| 胶片组 1：整页等 `b50` → Peek → 25 次 b1（33ms）快切 | 26 次 look 全部 CB-HIT；warm 30；**0 次 SD 未命中** |
| 胶片组 1：整页只等 `b8`（264ms）→ Peek → b1×25 | 26 次 look 全部 CB-HIT；warm 30（进入后预取补齐） |
| 回归 UI（同卡快照，vs v4.70） | home/home-film/lut-top/lut-on/lut-bottom **5/5 逐字节一致**；Peek `filmpeek`/`lutpeek` **也一致** |
| 构建 | NOVA13/NOVA12 **0 warnings**；mkv13 **0 unresolved** |

（这里 `no_cache_hit` 不计内建 V-Log 的 2 项：它们由 `feat_lut_table()` 从内存 `vlog_lut` 拷贝，不是 SD 读；v4.72 的计数曾把它们算作未命中，实际不读卡。）

## 内存 / 构建

| 项目 | v4.72 | v4.73 |
|---|---:|---:|
| NOVA13 `_end` / `_end`→0x90a800 空闲 | 0x901944 / 36,540 | **0x901a04 / 36,348** |
| NOVA12 `_end` / 空闲 | 0x901804 / 36,860 | **0x9018c4 / 36,668** |
| 对齐后 arena `alen`（v13 / v12） | 36,480 / 36,800 | **36,288 / 36,608** |
| 卡上 `NOVAZH2.BIN` need=26,302 → 余量 | 10,178 / 10,498 | **9,986 / 10,306** |
| 非菜单字形缓存 `gcap`（v13 / v12） | 10,304 / 10,624 | **10,112 / 10,432** |
| `.far` 尾 | 0x7ffc40 / 0x7ffb40 | **未变** |
| 表缓存总槽数 | 53（29 FAR + 24 BSS） | 同 v4.72 |

- NOVA13.BIN **581,992 B** SHA1 `b4076d03859455a963289d8e59cb475078dff8b3` SHA256 `26aa89dd405535f455786d077a88ffb2f8949560d3b33fbd46d7edf024b99e89`
- NOVA12.BIN **581,664 B** SHA1 `cdb1a3c97e4eeb24bf5b2609b44390679db20a22` SHA256 `e92a48a33d8d7a8ddf5aced5b090c9b0d8f8701f603e34fdd0d57e91c218108b`

## 仍有的边界

- 整页预热需要停留约 0.5–1.0 s（13–30 个空闲 tick，每次一张）；**如果一进页面立刻进 Peek 并极快连点**，可能只预热了一部分，剩余由 Peek ±2 预取补；首次未见的表仍可能读一次卡。
- `.cube` LUT、V-Log base 卡 LUT 不预热（避免解析/转换）；内建 V-Log 在内存，不读卡。
- 长按 PLAY/Fn2 直接从拍摄画面进 Peek 时没有整页预热阶段，只有 Peek 预取。
- 预览内直接断电可能丢最后一次预览选择（v4.72 起）；正常退出预览/关菜单会保存。
- 未做真机计时。请在真机试：**慢/快连点、按住连发**，以及“进页面立刻切”与“停一下再切”，告诉我还有没有卡、发生在按下瞬间还是停手后。

## 产物

- `work/v473-candidate/NOVA13.BIN`、`NOVA12.BIN`（+ map）
- 调试日志 `work/sim/dbg473-*.log`；截图 `work/v473-sim/`

---

## 两张卡写入记录（v4.73，2026-12-26）

- 写前两张卡均为 v4.72；本次均写入 v4.73。
- **G: 3F66CBCA（29.1 GB，FAT32）**：31 个根文件、12 项清单；备份 `card-backup-G-3F66CBCA-before-v473-20261226/`；清单 12/12 通过；CFG `b896d7f8…` 未动；非根 99（媒体 43、其它 56）未动。记录 `work/v473-card-write-G-3F66CBCA/`。
- **H: DD20814C（57.6 GB，exFAT）**：24 个根文件、11 项清单；备份 `card-backup-H-DD20814C-before-v473-20261226/`；清单 11/11 通过；CFG `d459c44b…` 未动；非根 70（媒体 0、其它 70）未动。记录 `work/v473-card-write-H-DD20814C/`。
- 两张卡只改 `NOVA13.BIN`、`NOVA12.BIN`、`SHA1SUMS.TXT`、`SHA256SUMS.txt`；无 `.tmpwrite`。
- 写后：NOVA13 581,992 B `b4076d03…`；NOVA12 581,664 B `cdb1a3c9…`；两张卡一致。
- **真机未验证**；请重测快速切换（连点/按住/刚进页就切）是否还偶发卡顿，并说明发生在按下瞬间还是停手后。
