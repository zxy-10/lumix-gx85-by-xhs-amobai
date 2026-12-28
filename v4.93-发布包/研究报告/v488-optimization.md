# v4.88 第一轮优化/加固 — Hidden quality 状态机边界（2026-12-28）

- 基线：`work/nova-card-hdf` main `6b43425`（v4.87）。
- 分支/提交：`feat/v488-opt` = `7e190a6`；`ba15799` 仅清理重复的 `static int qv_on;` 声明（无二进制变化）。已快进合并到 main。
- 范围：只处理审计中**确定性高、可用 host/静态验证**的边界与 bug；未新增功能，未改菜单顺序、`cfg.vq` 映射、qid `0x25`、125M 编码表参数。
- **未上真机；2026-12-28 12:05 已写 3F66-CBCA（不是 DD20-814C）**：G: 挂载为 3F66-CBCA（旧 v4.80 实验版），已备份并写 v4.88（仅 NOVA13+两清单）；记录 `work/v488-card-write-G-3F66CBCA-v488/WRITE-RECORD.md`。统一 `work/v488-candidate/`。**DD20-814C 不在主机、仍 v4.87**。
- 硬约束保持：无 4K 150/200；无 4K24 125M；200M 仅原生 FHD 200M ALL-Intra；菜单顺序不变。

## 1. 改了什么

| 编号 | 来源 | 位置（v4.88 main） | 改动 | 目的 |
|---|---|---|---|---|
| A | core F2 / arch 排队 job | `src/feat.c:565-580` | `vq_set_job()` 入口用 `cfg.vq` 校验目标：restore 需 `VQ_OFF`，125M 需 `VQ_125_IDX`，hidden id 需映射到 `cfg.vq == k+1`；其他 target 直接 `-1` | 旧 125M 排队 job 不会在新选 hidden FHD 之后拆掉隐藏补丁；陈旧 restore/hidden job 同理 |
| B | core F3 | `src/feat.c:578` | `vq_set_job()` 非 restore 分支若 `p_recording() || p_recording_ext()` 返回 `-1` | 录制中绝不写 8 份 qid/编码表；`vq_trace_tick` 在停录后自动重试 |
| C | core F1 / arch F-14 | `src/feat.c:602-618, 852-860` | OFF/Camera 分支不再立即 `ql_remove()/qv_remove()`；由 `vq_trace_tick` 仅在**非录制、MP4、当前 qid 已不是 hidden** 时才移除隐藏校验补丁（restore job 的 `QL_SET` 已跑） | 修复 hidden FHD → Camera menu 时提前拆补丁导致回落 4K24 的窗口 |
| D | core F5 | `src/feat.c:852-858` + `602-612` | 仅当 `p_ui_call` 返回 ticket >= 0 才 `vq_saved=-1` 并提示 restored；入队失败保留 `vq_saved`，提示 unreachable，由 tick 每 500ms 重试 restore | 不再因为 camera UI task 暂时不可达而丢失要恢复的原 qid/拆掉补丁 |
| E | core F4 / arch F-13 | `src/feat.c:2781` | `cfg_parse` 中 `vq_seen = (!bad && v >= 0 && v <= 9)`（按**最后一条** `vq` 行决定有效性），不再一旦合法就锁死 | `cfgreg=5` 下重复 `vq` 且最后一条非法时，正确回落到 Camera（0），不再误成 4K30 |
| F | core F3 / UI Reset 窗口 | `src/menu.c:212` | `item_blocked` 录制中阻止列表增加 `reset nova settings` | 录制中不能通过 Reset NOVA settings 触发 `feat_apply_video`/`br_apply` 写表 |
| G | 清理 | `src/feat.c:597` | 合并三处 `static int qv_on;` 为 tick 前的一处（`ba15799`） | 同一对象只保留一个声明，纯清理、同哈希 |

说明：
- A 是**代际校验**（用 `cfg.vq` 作为当前请求代号），不需要新增字段/ABI 变化；`vq_set_job` 第 3 个参数仍不使用。
- C 的 tick 清理条件是 `(ql_on || qv_on) && !p_recording() && S+0x15c==5 && !vq_is_hidden(S+0x1db)`。若 restore 入队失败，`vq_saved>=0` 的 tick 分支会先每 500ms 重试，不会在 qid 还是 hidden 时清补丁。
- D 的恢复重试只在 `cfg.vq==VQ_OFF && vq_saved>=0` 且 `vq_want==0` 时生效；正常成功路径仍把 `vq_saved` 清为 -1，不会周期性重发 job。
- B 的录制守卫依赖 `p_recording_ext()` 前向声明（`feat.c:565`，与已有的定义同原型）；host 构建已实现。

## 2. 没有改的

- 主 4K30 125M 成功路径（8 副本 0x25 → `QL_SET|1(0x25)` → `br_apply()` → 最后 `ql_remove()/qv_remove()`）逻辑不变。
- 菜单 10 项顺序、`cfg.vq` 0/1/2..9 语义、`cfgreg=6` 迁移、`br_apply` 参数（entry 9/mode27、entry 10/mode28）、qid `0x25` 均不变。
- 未做（保留在 task-18/下一批）：setter 后回读 0x1db/0x8f5 并回滚（arch F-02）；`br_apply` 原值校验/快照（arch F-03）；全 8 副本漂移比较（core O2）；跳过已生效时的重复 setter/`br_apply`（UI O-01/O-02）；3 条中文 Toast 与 Hidden quality help/Open gate 提示（UI F-01/F-02/F-04，需重建 NOVAZH2/写卡）；旧 `emu.py`/`test/video/emu_video.py` 断言（core F6）；深层 docs/旧 ADR 标记（arch F-10 等）。

## 3. 验证（2026-12-28，均为主机/静态证据，不是真机）

| 项 | 结果 | 证据 |
|---|---|---|
| v4.88 构建（worktree） | `NOVA13.BIN` **583,580 B / SHA1 `fb26e1b3677549e4d27000935d51634d9e46f7db` / SHA256 `05204d3cba2d7171b6d94d7f11c6796a04cb075836e0c827a85180a6c81bb129`**；`_end 0x902044`；mkv13 626 literals / 0 unresolved | `work/v488-build-work.log` |
| v4.88 严格门禁 | **PASS**；free **34,748**（≥30,000）、gcap **8,384**（≥8,192）、far_end `0x7ffc40`（far_free 960）；NOVAZH2 270,668 B、787 strings、605 chars、gcap 8,384 | `work/v488-verify.log` |
| main 合并后重建 | 同字节（`fb26e1b3…`），`verify_v13.py` **exit 0 / RESULT PASS**；mbuild 无 warning/error | `work/v488-main-build.log`、`work/v488-main-verify.log` |
| host 回归（预合并快照） | 22/22 PASS，两轮 deterministic True | `work/v488-host-regression/REPORT.md`、`work/v488-host-regression.log` |
| host 回归（main 合并后） | 22/22 PASS，two-run deterministic True | `work/v488-main-host-regression/REPORT.md`、`work/v488-main-host-regression.log` |
| CFG 迁移探针（v4.88 host sim，`probe0: cfg.vq`） | **15/15 PASS**：`cfgreg=5` 的 `vq=0→vq=999`/`vq=1→vq=10`/`vq=9→vq=x` 均落到 0（Camera）；合法后续值生效；`0→1` 保持 0；`old4-8-then-9→1`、非法最后项→0；`v6` 1→0 等 | `work/v488-vq-migtest/results.txt`；探针工程 `work/v488-migprobe-tree`、`work/v488-migprobe-build/` |
| 数据包 | `NOVAZH2.BIN` `bc7df836…`、`NOVALUTS.BIN` `e307c3d5…`、`NOVALUTS.IDX` `e48a9b4b…` 与 v4.87 逐字节相同 | 已核对；候选 `work/v488-candidate/` |
| 候选 | `NOVA13.BIN`、`novap13.map`、`NOVAZH2.BIN`、`NOVALUTS.BIN`、`NOVALUTS.IDX` | `work/v488-candidate/` |
| 源码状态 | main `ba15799` clean；`feat.c` +45/−4、`menu.c` +1（相对 `6b43425`，含清声明） | git log/diff |

内存代价：相对 v4.87 free 35,580→**34,748**（−832 B）、gcap 9,216→**8,384**（−832 B）；仍过两个门限（≥30,000 / ≥8,192），但 gcap 余量只剩 192 B，后续若再加功能需先回收。该变化来自新增代码/字符串（含 restore 失败提示字符串）；host probe/验证无异常。

## 4. 写卡与真机待测（2026-12-28 12:05 更新）

- **已写 3F66-CBCA（不是 DD20-814C）**：12:05 G: 挂载为 29.1GB FAT32 的 3F66-CBCA（写前旧 v4.80 实验版 `b5184b36…`，CFG `ef614570…`、`cfgreg=4,vq=0`）。已备份全部 30 个根文件到 `card-backup-G-3F66CBCA-v488-before-20261228/`，仅写 `NOVA13.BIN` + 两清单（10/10）；根 30、非根 106、CFG 未动，无 `.tmpwrite`。详见 `work/v488-card-write-G-3F66CBCA-v488/WRITE-RECORD.md`。
- **DD20-814C 仍为 v4.87**，本次未挂载、未修改；若要在 DD20 上写 v4.88，需另行备份写入。
- **v4.88 尚未真机**。按 `WRITE-RECORD.md` 的清单在相机上测：hidden FHD→Camera（不能落 4K24）、FHD A→B→Camera、125M↔Camera、录制中 Hidden/Reset 被拦、停录重试、重启恢复 `vq=1..9`、机身回放 P1000221/新录 125M。
- 异常回滚：拔电池；v4.88 写前备份是 v4.80 实验版（仅取证，不推荐日常回滚）；推荐回 v4.87（`work/v487-candidate/`）或 v4.79（`card-backup-G-3F66CBCA-before-v480-20261227/` 整包恢复）。注意 CFG 语义；4K 150/200 仍禁止尝试。

## 5. 审计条目对应（本轮处理）

- **已处理**：core F1、F2、F3（部分：`vq_set_job` 录制守卫 + Reset 菜单阻止；`br_apply` 入口守卫未加）、F4、F5；arch F-13、F-14；UI Reset 录制窗口。
- **未处理**：arch F-02/F-03、core O2/F6、UI F-01/F-02/F-04/O-01/O-02、arch F-10/F-11 等文档/中文项。
- task-18 仍用于跟踪剩余加固项（状态见 task board）。
