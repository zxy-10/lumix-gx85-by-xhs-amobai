# NOVA v4.72 — 预览（Peek）切换 LUT / 胶片卡顿：RAM 扩表缓存 + 预览预取 + 预览内不写卡（2026-12-26）

> 状态：已在工作区实现、模拟器验证并构建候选固件；**未写卡**。基线 v4.70（`work/v472-backup/` 保存了改前的 feat.c / feat.h / menu.c）。

## 根因（调试模拟器测得，不是猜）

用带日志的 host 模拟器（`work/sim/tree-v470-dbg` + 当前用户 CFG 的 `card-dbg-user`）跑真实按键序列：

1. **胶片预览首轮每个表都读卡**：26 个片的「彩色胶片」组，第一次逐片切换时 26 次全部 `FC-MISS`，且没有表缓存命中 → `feat_film_table()` 从 `NOVALUTS.BIN` 打开/seek/读 2,187 B。模拟器是本地文件所以看不到时间；真机一次 SD 读约 7–40 ms，正好每按一下卡一下。回扫 25 步时 `film_cache` 只命中 17 次，另 8 次靠 `cube_cache` 命中。
2. **LUT 预览首轮也读卡**：`.GX3` 表第一次逐项切换走 `feat_lut_table()` 的卡文件路径；第二轮才 `cb_find` 命中。
3. **胶片表和 LUT 表共用 29 槽 `cube_cache`**：26 个胶片表把 29 槽占满，再切 LUT 会逐出胶片/LUT 表；来回切换就反复读卡。`film_cache` 只有 18 槽，装不下 26 个片。
4. **预览中停手后写 NOVA.NEW**：v4.66 只关掉了普通页面的提前写；compact 预览仍会在静默约 2.5 s 后 `cfg_write_new`（remove + write + read-back 三次 SD 操作）→ 又一下卡顿。调试日志在 v4.70 的 LUT 预览序列里确实出现 `cfg_write_new START`。
5. **预览每步重画 9 条带**：`menu_dirty_top()` 在 compact 只限制了上沿（PK_Y），下沿仍到 480；面板实际到 334，336..480 三条带每步仍被合成并 hash（不会显示，但花时间）。

## v4.72 改了什么

### 1) `feat.c`：表缓存 29 → 53 槽（用主 RAM 39,384 B）
- `CUBE_CACHE_FAR 29`（保持原 FAR 47,589 B 不变）+ **`CUBE_CACHE_RAM 24`**（BSS：`cube_cache_ram[24][1641]` = **39,384 B**）。
- `cb_tab()` 按槽号返回 FAR 或 BSS 指针；`cb_ok/cb_idx/cb_base/cb_rr` 与所有查找/淘汰/reset 循环自动按 53 槽工作；`film_cache` 18 槽保持。
- 53 槽能同时放下：最大胶片组 26 + LUT 预览 ~15 + V-Log 项/其它常用表；在「先扫 26 个胶片再切 LUT」的调试序列里，LUT 也全部走 `CB-HIT`。

### 2) `feat.c` + `menu.c`：预览查表的空闲预取
- 新增 `feat_preview_warm_lut(idx)` / `feat_preview_warm_film(lk)`（返回 2=本来已缓存，1=本次从卡取了，0=跳过/失败）；只预取 `.GX3` / pack 表，**不解析 `.cube`、不构建 V-Log base 变体**；内建 V-Log 表视为已缓存（不读卡）。
- `menu.c` `preview_prefetch_tick()`：在 compact 预览里、距上次移动 ≥ **80 ms**、且没有 pending look、没有手指按住时，每帧最多取 1 个缺失表；按「前进方向 +1、+2，再另一侧 -1、-2」顺序。`peek_enter`、`peek_film_step`、LUT 左右键、触摸挑行都会重置计时/方向。
- 目的：把首轮读卡从「按下那一帧」挪到「上一次按键后的空闲帧」，按键时直接命中缓存。按住连发时 `feat_look_defer_pending()` 仍阻止预取，不抢当前 apply。

### 3) `feat.c`：预览中不写 NOVA.NEW
- `feat_autosave_tick()`：`if (menu_compact() && !as_force) return;`。预览内改变的选择保留在 cfg；**退出预览（compact=0）或关闭菜单后照常保存**（退出预览后 2.5 s / 关闭菜单立即全量写）。代价：在预览界面直接断电，最后一次预览选择可能没落盘（原本 2.5 s 自动保存会落盘）；这是为了不再在切换后写卡卡一下而做的取舍。

### 4) `menu.c`：compact 预览的脏区下沿收紧
- 第一帧全屏（清上一页）；之后 `m_dirty_top=PK_Y(64)`、`m_dirty_bot=PK_Y+PK_H(334)`：不再合成/hash 336..480 三条带。有 toast 时仍用整段到 480（toast 不被裁）。面板内 footer 最下到 328，仍在 334 内。

## 验证（host 调试模拟器 + 正式模拟器）

- **未命中计数**（`[look] … done` 前没有 CB-HIT/FC-HIT 即视为没有表缓存命中；不含进入预览时那一次初始加载）：
  - LUT 慢速（330 ms/步）：6 次切换，**0 次未命中**，warm 11 次（首轮都预取）。
  - LUT 快速（132 ms/步）：8 次切换，**0 次未命中**，warm 11 次。
  - 胶片慢速：7 次加载（含进入预览初始 1 次），**1 次未命中（初始加载）**，其余 6 次 CB-HIT；warm 8。
  - 胶片快速：9 次加载，**1 次未命中（初始加载）**，其余 8 次 CB-HIT；warm 10。
  - 整组「彩色胶片」26 片来回扫（51 次 look）：仅进入预览初始 1 次未命中；CB-HIT 33、FC-HIT 17；warm 25。v4.70 首轮是 26 次全 FC-MISS（无命中）。
  - 以上运行中 **autosave 事件=0**（v4.70 相同脚本会写 NOVA.NEW）；离开预览后 `cfg_write_new` 恢复出现（模拟器拒绝真实写盘所以会重试）。
- **UI 回归**：正式模拟器 vs v4.70，同一卡快照：home / home-film / lut-top / lut-on / lut-bottom **5/5 逐字节一致**；compact 预览 `filmpeek` / `lutpeek` 截图 **也逐字节一致**。
- **构建**：mkv13.py **0 unresolved**；NOVA13 / NOVA12 **0 warnings**。

## 内存与中文包（重要）

| 项目 | v4.70 | v4.72 |
|---|---:|---:|
| `cube_cache_ram`（新增 BSS） | 0 | **39,384 B** |
| 表缓存总槽数 | 29 | **53** |
| NOVA13 `_end` / `_end`→0x90a800 空闲 | 0x8f8144 / 75,452 | **0x901944 / 36,540** |
| NOVA12 `_end` / 空闲 | 0x8f8004 / 75,772 | **0x901804 / 36,860** |
| 对齐后 arena `alen`（v13 / v12） | 75,392 / 75,712 | **36,480 / 36,800** |
| 卡上 `NOVAZH2.BIN` need（实测 26,302） | 过 | **过**（余 10,178 / 10,498） |
| 非菜单字形缓存 `gcap`（v13 / v12） | 49,216 / 49,600 | **10,304 / 10,624** |
| `.far` 尾 | 0x7ffc40 / 0x7ffb40 | **未变** |

- 主 RAM 75.4 KB 中用了 39.4 KB 做表缓存，剩下 36.5 KB 里必须保留中文包 26,302 B，因此不能再全拿走；`gcap` 约 10.3 KB（菜单中文仍用 `0x910000` 的 64 KB 静态区，不受影响）。是否会给「菜单外中文 HUD」带来更多读卡，需真机确认；如有，可把 `CUBE_CACHE_RAM` 从 24 降到 22 回收 3,282 B。
- NOVA13.BIN **581,824 B** SHA1 `e2a09d2e59794310fdd881a23d9886a5c9756b95` SHA256 `670bfcd07d190c95502b661103b504b04e637ccc14be57234891d2eab5bac301`
- NOVA12.BIN **581,504 B** SHA1 `ef84bdf875ad7736e897497ff524d31c7ab05e1e` SHA256 `0633f3607865c01ea374311597e472e6f72c867d8ac3373c345b35df889f64e6`

## 边界 / 未验证

- **没有真机计时**；以上是 host 模拟器的命中/未命中与功能证据。真机收益要看 SD 延迟、实际按键节奏。
- 第一次见到的表仍要读一次卡——只是被挪到上一次按键后 ≥80 ms 的空闲帧；如果按得比预取更快（或按住连发），仍可能落在切换帧上。`.cube` LUT、V-Log base 卡片 LUT 不预取（避免解析/转换卡更久）。
- 预览内断电可能丢失最后一次预览选择（见上）；正常退出预览/关闭菜单仍会保存。
- 候选未写卡；卡 `3F66-CBCA` 仍 v4.70（写卡前会按规矩确认卷序列号并备份）。

**产物**：`work/v472-candidate/NOVA13.BIN`、`NOVA12.BIN`（+ `novap13.map` / `novap12.map`）；调试日志 `work/sim/dbg472-*.log`；截图 `work/v472-sim/`。

## 写卡前复查（2026-12-26）

- 复查发现并修复一个边界 bug：compact 预览**有 toast 时**下沿是全屏，toast 消失后若立刻收紧到 334，会留下 toast 残影。新增 `pf_toast_on`，toast 结束后的第一帧仍用整段下沿清一次，再恢复只画面板。
- 给 `pf_t0` 增加 0 值保护：冷进入预览（`now==0` 的那一帧）时先以首个 tick 重新起算 80 ms，避免首帧立刻发起预取读卡。
- 复查了缓存扩容边界：`cb_ok/cb_idx/cb_base` 等数组按 53 槽，`cb_tab` 统一分发 FAR/BSS；`cb_find/cb_put/reset` 全部走 `CUBE_CACHE`，无遗留 29 槽硬编码；`cube_cache` 的 FAR 区未变，`.far` 结束仍 0x7ffc40/0x7ffb40。
- 最终复核：slow/fast LUT 与胶片未命中数与上文一致（LUT 0；胶片仅初始 1）；5 张页面截图仍与 v4.70 逐字节一致；双版本 0 warnings、mkv13 0 unresolved。
- 最终哈希（候选）：NOVA13 581,824 B SHA1 `e2a09d2e…` SHA256 `670bfcd0…`；NOVA12 581,504 B SHA1 `ef84bdf8…` SHA256 `0633f360…`。

---

## 写卡记录（2026-12-26，已完成）

- 目标卡：`G:`，卷标 LUMIX，**卷序列号 `3F66-CBCA`**（写前确认）；写前为 v4.70（NOVA13 `38029c8a…`、NOVA12 `33199c3a…`）。
- 备份：`card-backup-G-3F66CBCA-before-v472-20261226/`（全部 **31** 个根文件，逐文件 SHA-256 核对）。
- 写入：按卡上原有 **12 项**清单重算 SHA1/SHA256，**12/12 通过**；仅 `NOVA13.BIN`、`NOVA12.BIN`、`SHA1SUMS.TXT`、`SHA256SUMS.txt` 改变。
- 写后：NOVA13 **581,824 B** `e2a09d2e59794310fdd881a23d9886a5c9756b95`；NOVA12 **581,504 B** `ef84bdf875ad7736e897497ff524d31c7ab05e1e`。
- CFG 原样未动（写前/写后 SHA1 `b896d7f84e91ba3940aa4cfa460ddc97ce2a30c4`）。
- 根文件 31；DCIM 媒体 **43**、其它非根 **56**；非根文件清单（路径/大小/mtime）逐项一致；无 `.tmpwrite` 残留。
- 记录：`work/v472-card-write-3F66CBCA/before.json`、`after.json`。
- **尚未做真机运行测试**（写卡后请开机试 Peek 预览 LUT/胶片切换、中文/拍照/录像）；异常可从写前备份回退 v4.70。

## 两张卡写入记录（2026-12-26）

- **G: 3F66CBCA（29.1 GB FAT32）**：此前已写入 v4.72；写前 v4.70、12 项清单、31 个根文件；备份 `card-backup-G-3F66CBCA-before-v472-20261226/`；写后 NOVA13 `e2a09d2e…` / NOVA12 `ef84bdf8…`，清单 12/12 通过；CFG `b896d7f8…` 未动；DCIM 43、其它非根 56。复核仍为 v4.72（12/12 通过）。
- **H: DD20814C（57.6 GB exFAT）**：写前 v4.70（NOVA13 `38029c8a…`、NOVA12 `33199c3a…`），24 个根文件、**11 项清单**；备份 `card-backup-H-DD20814C-before-v472-20261226/`（24 个根文件）。写后 NOVA13 `e2a09d2e…`、NOVA12 `ef84bdf8…`；清单按原有 11 项重算，**11/11 通过**；仅 NOVA13、NOVA12、两个清单改变；CFG 原样 `2470d11f…`；根文件 24；非根 70（DCIM 媒体 0、其它 70）逐项未变；无 `.tmpwrite`。记录：`work/v472-card-write-DD20814C/`。
- 两张卡均未做真机运行测试；建议分别开机试 Peek 预览 LUT/胶片切换、中文、拍照/录像。

> **后续：v4.73 已取代本版**（整页空闲预热整组表），并已写入两张卡（G 3F66CBCA / H DD20814C）。见桌面 `NOVA-b527-v4.73-预览切换再优化-整页预热-20261226.md`；本文保留为 v4.72 记录。
