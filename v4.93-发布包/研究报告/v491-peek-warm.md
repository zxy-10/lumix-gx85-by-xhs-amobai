# v4.91 — 长按 Fn2 / PLAY 直接进 Peek 的快速切换卡顿：根因与修复（2026-12-28 17:35）

## 1. 用户反馈与定位

- 用户反馈（2026-12-28 约 17:20，v4.90 3F66-CBCA）：**“快速切换 LUT 和胶片又开始出现偶发卡顿了”**。
- 追问确认：场景是 **长按 Fn2 的 Live LUT 预览**、**长按 PLAY 的胶片架预览**；“快速点按”，LUT 和胶片都卡。
- 代码路径：
  - 长按 PLAY → `fw.c:321` `q_push(0x80000002u)` → `fw.c:781 menu_open_shelf()` → `open_peek(SK_SHELF)`。
  - 长按 Fn2 → `fw.c:348` `q_push(0x80000003u)` → `fw.c:782 menu_open_lut()` → `open_peek(SK_LUT)`。
  - 两者都直接进 `compact=1` 的 Peek，从不经过完整 LUT 页 / 胶片架页。
- **不是 v4.90 引入的回归**：把 v4.73 发布包源码 zip 解出逐函数比较，v4.90 的 `preview_prefetch_tick()`（以及整页预热）与 v4.73 完全相同；`menu.c` 相对 v4.73 只改了 v4.76 布局和 v4.88 Reset 录制守卫。v4.73 报告 §“仍有的边界”原文就写明：
  > 长按 PLAY/Fn2 直接从拍摄画面进 Peek 时没有整页预热阶段，只有 Peek 预取。
  > 如果一进页面立刻进 Peek 并极快连点，可能只预热了一部分，剩余由 Peek ±2 预取补；首次未见的表仍可能读一次卡。
- 为什么“又出现”：这条直进 Peek 的边界当时没做；v4.72/v4.73 的整页预热只对“先进入完整列表页、停留空闲 ≥150ms”的路径有效。用户现在用的正是长按直进路径。
- 具体机制：
  1. 完整页的 `preview_prefetch_tick()` 非 compact 分支有 v4.73 整页空闲预热；直进 Peek 的 `compact` 分支没有这一步。
  2. compact 分支原本 `if (tc.down || feat_look_defer_pending()) return;`，且每次步进 `pf_t0=now`，要空闲（或 ≥80ms 无键/无 pending）才预取；**快速点按**时 `pf_t0` 不断被刷新、look 持续 pending，预取基本不跑。
  3. 快速切换时，实际生效的 LUT/胶片表未缓存 → `feat_lut_table()` 在 apply 当帧读 SD（NOVALUTS 记录 / LUTnn.GX3，约 7–40ms/张）→ 偶发卡顿。
  4. 另外 LUT 页平铺列表为 `73 74 75 76 77 78 79 80 81 82 83 84 0 71 72`（本测试卡；0-based 表索引，71/72 是 2 张内建 V-Log 内存表，不读 SD）。快速点按时 look 调度会合并中间步骤，apply 序列可能跨好几项（如 79→83→72→73）；仅 ±2 预取也覆盖不全。

## 2. 修复（main `d5143b6`，基于 v4.90 `9a66c23`，仅 `src/menu.c` +16/−1）

在 `open_peek()` 中，`peek_enter()` 之后调用新函数 `preview_peek_warm_list()`，**仅在长按 PLAY/Fn2 直接进 Peek 的入口**同步预热：

| Peek 类型 | 预热内容 |
|---|---|
| `SC_SHELF` | 当前胶片组 `sh_list[0..sh_n)` 的全部胶片表 + 若 `cfg.lut>0`，当前 Live LUT 表（film+LUT 叠加时需要两张） |
| `SC_LUT` | `lut_flat_list()` 平铺列表的全部 LUT 表 + 若 `cfg.look>0`，当前胶片表（保持常驻） |

- 用已有的 `feat_preview_warm_film()` / `feat_preview_warm_lut()`（v4.72 的函数；已缓存的表直接命中，不会重复读卡）。
- 不改变 look/LUT apply 逻辑、不改变整页预热、不改变任何菜单/录影状态机；不新增缓冲区。
- 第一次直接进 Peek 若缓存是冷的，会先把缺的表读进 53 槽表缓存（一次性）；之后重复进同一页应为全命中。**这是用“进入预览的轻微等待”换“切换过程不掉帧”**；真机 SD 耗时未量，需用户复测确认可接受。
- `.cube` LUT 与 V-Log base 卡 LUT 仍跳过预热（`feat_preview_warm_lut` 的既有约束：不能在这里解析 .cube）；本测试卡的 12 个 `LUT*.GX3` 全部预热。若用户用 `.cube` 列表，仍可能有首次读卡。

## 3. 主机仿真 A/B（真实长按直进路径）

测试树：`work/v491-peek-debug/{base-tree, sync-tree}`（仅 host 用；scratch debug printf 只在 scratch；均带 `SIM_BOOT_APPLY=1`，`NOVA_CARD_DIR=work/sim/card-dbg-user`，`NOVA_CARD_RW=0`）。`base-tree` 的 `menu.c` 与 v4.90 main 逐字节相同；`sync-tree` 与最终 worktree 的 `menu.c` 内容相同（仅换行 CRLF/LF 差）。
命令：`B b20` 先回到拍摄画面，然后用 host-only 命令 `e`=`menu_open_lut()` / `c`=`menu_open_shelf()` 模拟长按入口，再 `f20,<gap>` = 20 次 Down（每次间隔 gap ms）。这是用户描述的“长按 Fn2/PLAY 预览 + 快速点按”。

指标：`sdmiss` = 真正 SD 表读（`MISS` 且非下一行 `VLOG-RAM` 的内建 V-Log 内存拷贝）；`during` = 发生在 `[look] ... start`→`done` 之间的真实 SD miss（真正会卡掉当前帧的读）。`hit` = CB-HIT。

| 模式 | gap ms | 基线 v4.90（sdmiss / hit / during / looks） | v4.91 sync（sdmiss / hit / during / looks） |
|---|---:|---|---|
| LUT 直进（gap100, 立即开始） | 100 | 9 / 0 / **8** / 10 | 13 / 8 / **0** / 10 |
| LUT 直进（gap100, 先等 10 tick） | 100 | 11 / 2 / **6** / 10 | 13 / 8 / **0** / 10 |
| LUT 直进（gap67, 立即开始） | 67 | 9 / 0 / **8** / 10 | 13 / 8 / **0** / 10 |
| LUT 直进（gap150, 立即开始） | 150 | 9 / 0 / **8** / 10 | 13 / 8 / **0** / 10 |
| 胶片直进（gap100, 立即开始） | 100 | 5 / 0 / **4** / 4 | 6 / 4 / **0** / 4 |
| 胶片直进（gap67, 立即开始） | 67 | 4 / 0 / **3** / 3 | 6 / 3 / **0** / 3 |
| 胶片直进（gap150, 立即开始） | 150 | 5 / 0 / **4** / 4 | 6 / 4 / **0** / 4 |

- 完整矩阵覆盖 gap 67/100/150、启动后等待 0/3/10 tick、LUT/胶片两类，共 18 组：**v4.91 的 during SD miss 全部为 0**；v4.90 基线为 LUT 6–8 次、胶片 3–4 次/轮（每轮 10 次 LUT apply 或 4–5 次胶片 apply）。
- 代价：预热把当前列表一次读入缓存（本卡 LUT 13 个真实 SD 表，胶片组 5 个 + 当前 LUT 1 个），所以总 sdmiss 由 9→13 / 5→6，但这些读发生在**进入预览时**而不是切换 apply 时。
- 测试脚本/原始 stderr 在 `work/v491-peek-debug/`（`base-lut0.log` 等、`tree/src/feat.c` 的 debug 行、`tree/src/menu.c` 的 `PF...` 行只属于 scratch）。最终候选自身不包含任何 debug 代码。

## 4. 构建 / 门禁 / 回归

- 源码：main `d5143b6`（`feat/v491-opt` 快进合并），相对 v4.90 `9a66c23`：only `src/menu.c` +16/−1；`git status --short` clean。
- 构建：`work/v491-build-work.log`、`work/v491-main-build.log`；`mkv13: 626 address literals and 8 byte/word encodings, 4 layout constants rewritten in 41 files; 0 unresolved`。
- `work/v491-candidate/`：`NOVA13.BIN` **583,404 B / SHA1 `fa940285521717551b34616c3f7bd564c370c9cf` / SHA256 `f9a071f2abe7309dbc7b910ff3adaef1ad7e59e2fd731ee7cecd19382e0373bb`**；`novap13.map` 260,851 B；`NOVAZH2.BIN` 270,668 B `bc7df836…`；`NOVALUTS.BIN` 159,272 B `e307c3d5…`；`NOVALUTS.IDX` 1,448 B `e48a9b4b…`（数据包与 v4.90 相同）。
- `work/v491-verify.log` / `work/v491-main-verify.log`：**RESULT: PASS**；`_end 0x901f84`，free **34,940**（≥30,000），gcap **8,576**（≥8,192），far_end `0x7ffc40`（≤0x800000），NOVAZH2 3630/3630 字形有墨。
- Host 回归：`work/v491-host-regression/REPORT.md`（v4.91 快照）与 `work/v491-main-host-regression/REPORT.md`（main 合并后）均 **22/22 PASS，two-run deterministic True**；日志 `work/v491-host-regression.log`、`work/v491-main-host-regression.log`。
- 相对 v4.90 内存变化：free 35,132→34,940（−192 B），gcap 8,768→8,576（−192 B），仍过门禁；新增代码/注释只占少量空间。

## 5. 写卡与发布包

- 写卡目标：**DD20-814C**（64GB exFAT，当时 G:），写前 v4.89；本报告写完时主机上 **G: 已不在**（SD 读卡器被移除），写卡尚未执行；待卡插回后按 v4.91 写卡脚本做备份/写入/读回，另见 `work/v491-card-write-G-DD20814C/WRITE-RECORD.md`。
- 3F66-CBCA 当前未挂载，仍为 v4.90（用户已确认其 HUD note 修复正常）；待以后插入可另写 v4.91。
- 发布包 `work/v491-release/NOVA-b527-v4.91-发布包-20261228/`（见其 README/发布说明）。
- 未真机：v4.91 的预热耗时/流畅度需用户上机复测（直接长按 Fn2 和 PLAY，先等与立刻快速点按都试）；4K150/200 仍禁试；无 4K24 125M。

## 6. 与本轮独立审查的关系（final-v490-review）

- task-24 `work/nova-team/audits/final-v490-review.md`：v4.90 **PASS WITH RISKS**，无 P0/P1 阻塞；新发现 failure-path P2（F1：缺 NOVALUTS/坏 LUT 时菜单关闭后的诊断文字不再显示）、既存 P2（F2：pending Live LUT 可能被后续操作丢失）以及 NIT（仅 sharpness/texture/grain 的开机恢复无 note，正常 chip 尚在）。
- F1/F2 **未在 v4.91 修复**（v4.91 只处理用户报告的长按直进 Peek 卡顿）。F2 的 (c) 是普通菜单导航：Live LUT 页切换 LUT → Film 页选胶片 → 关闭菜单时，`look_arm(0)` 会丢掉 pending LUT。两者均非本次改动的回归；保留为已知 P2 风险并记录。
- task-25 QA（v4.90）PASS；v4.91 由 lead 重跑 verify/host 回归 + 本报告 A/B。未重新做完整独立审阅；如要合并后复审可另开任务。
