# v4.88 第二轮 bug 复审（2026-12-28 12:55）

> **后续（12:59）**：v4.89 修复已合并 main `662b38d` 并写入 3F66-CBCA（stable v4.88→v4.89；写前备份 `card-backup-G-3F66CBCA-v489-before-20261228/`）。写卡记录 `work/v489-card-write-G-3F66CBCA/WRITE-RECORD.md`；用户已确认稳定 v4.88 中文正常。v4.89 未真机。

对象：`work/nova-card-hdf` main **`ba15799`**（v4.88 稳定版；已写 3F66-CBCA 后又做语言诊断并恢复）。
方式：lead 复核 + 独立复审任务 task-20（状态机）、task-21（中文/语言路径）。**两位复审员（state-reviewer、lang-reviewer）的会话在收尾前被中断，未落盘正式报告**；lead 回收其 scratch 脚本/状态模型（`work/v488-review2-state-scratch/`、`work/v488-review2-lang-scratch/`）并自行完成本报告，task-20/21 由 lead 收尾。
范围：v4.88 相对 v4.87 的全部改动（`src/feat.c`、`src/menu.c`）+ 中文语言加载/切换路径 + 直接相关调用者（`ql_install/remove`、`qv_install/remove`、`p_recording_ext`、`i18n_init/tick`、`fw.c` 启动）。未做完整固件审计；v4.87 第一次审计的其余条目仍未完成（见文末）。

## 0. 结论

- **主路径（4K30 125M / FHD hidden 成功路径）无 P0、无 P1 新回归**；v4.88 的两处首次加固逻辑（generation guard、restore retry）静态复核正确，host 22/22、门禁 PASS。
- **新发现 1 个 v4.88 引入的 P2 BUG**：`vq_trace_tick` 的隐藏补丁拆除条件还在要求 `S+0x15c == 5`（MP4）。如果用户在 hidden 生效期间把 Rec Format 切走（非 MP4），再选 Camera menu 恢复，restore 完成后补丁不会拆，残余到之后切回 MP4 的 tick 才清掉。**v4.89 候选已删除这个条件**。
- **确认 1 个既有 P2 BUG（与本轮英文菜单事件最吻合）**：`cn_tick()` 在 `cn_wanted()` 稳定为中文但 `cn_load()` 失败一次后**不会重试**（`if (w == want_last) return;`）。一次瞬态失败（例如启动阶段卡忙/过早录制）就会让整个 NOVA UI 在该次启动内一直是英文，直到语言状态改变。诊断已证明中文包可加载（见 §2）；**v4.89 候选已加“中文未激活时继续重试”**。
- **未修残余风险**（既有，非 v4.88 新回归）：restore job 无录制中守卫；无 setter 回读；`br_apply` 无原值校验/快照；漂移检测只查 2/8 份副本；3 条 Toast/help 未译等（见 §3）。
- **v4.89 修复候选已构建（worktree/分支，未合并 main、未写卡）**：见 §4。**卡上仍是稳定 v4.88**（`fb26e1b3…`，根 30 / 非根 107 / `NOVA.RUN=ready`）；v4.88 恢复后尚未再上机，用户需先确认中文是否保持，再决定是否写 v4.89。**v4.88 与 v4.89 均未做真机功能验证**。

## 1. 新发现问题

### R1 [P2 · BUG，v4.88 引入] 恢复后的隐藏补丁拆除被 MP4 条件卡住

- **位置**：`src/feat.c:613-617`（v4.88 `vq_trace_tick`，第 616 行 `&& p_peek8(S_BASE + 0x15c) == 5`）。
- **触发**：选 hidden FHD（此时 Rec Format 必为 MP4）→ 在相机侧把 Rec Format 改为非 MP4（或任何使 `S+0x15c != 5` 的状态）→ 回 NOVA 选 `Camera menu`。restore job 会把 qid/8 副本写回 listed；tick 的清理条件却要求当前 format==5，于是 `ql_remove()/qv_remove()` 一直不执行。
- **后果**：NOVA 的隐藏 id 校验补丁（`ql_on/qv_on`）继续挂在相机 RAM，直到之后某次 format 回到 5 的 tick（或重启）。cfg.vq 已是 OFF、当前 qid 是 listed，普通拍摄不受直接影响；但残留补丁违反“Camera menu 即拆除”的设计，且 warm restart / 之后再次选 hidden 的边界更难推理。
- **证据**：
  - 静态：`ql_install/qv_install` 只在 hidden 分支安装（`feat.c:835`）；`ql_remove/qv_remove` 在 v4.87 OFF 分支原本无条件执行（`git show 6b43425:src/feat.c` 对应行），v4.88 改为只由 tick 条件拆除。
  - 状态模型：用 `work/v488-review2-state-scratch/vq_model2.py` 跑 hidden(0x2a)→录制态→fmt=1→Camera→restore job→tick，得到 `qid=0x28, ql=1, qv=1`；把 fmt 改回 5 再 tick 才 `PATCHES_CLEANED`。
- **修复（v4.89 候选 `662b38d`）**：将条件改为 `if ((ql_on || qv_on) && !p_recording() && !vq_is_hidden(p_peek8(S_BASE+0x1db))) { ql_remove(); qv_remove(); }`（去掉 format 条件）。`ql_remove/qv_remove` 自带指针/状态校验，任何 format 下都安全；且 `!vq_is_hidden` 仍保证 qid 还是 hidden 时绝不拆。
- **验证**：v4.89 构建 + verify PASS + host 22/22；**未真机**。

### R2 [P2 · BUG，既有但与本轮英文菜单事件吻合] 中文加载失败一次后不重试

- **位置**：`cn/src/cn_hooks.c:34-41`，第 37 行 `if (w == want_last) return;`（v4.88 与 v4.87 相同）。
- **机制**：`cn_wanted()` 返回 `CN_LANG(19)` 后，`cn_tick()` 设 `want_last=19` 并调用 `cn_load()`。如果这次 `cn_load()` 失败（`loaded=0`），后续 500 ms 的 `i18n_tick()` → `cn_tick()` 看到 `w == want_last` 直接返回，**永不重试**（除非相机语言先改成 English 再改回中文，让 w 变化）。`tr()` 全部回退英文，于是整个 NOVA 菜单英文、相机语言仍是中文。
- **为什么与本轮事件吻合**：
  - 用户报告英文菜单、相机语言中文；当时 `NOVA.RUN` 仍是 `starting`（12:21:54 写 starting，12:21:56 就产生 `P1000224.MP4`；用户说“没打开 NOVA 菜单，直接录制的”）。启动阶段卡 I/O 忙或过早开始录制，足以让 `cn_load_one()` 的一次读失败。
  - 语言诊断构建（强制 `cn_wanted=CN_LANG`）在用户**等 10–15 秒**后启动：`NOVA.DBG` = `[6,19,1,1,0,34496,8192,19]` → 相机语言字节 6（中文）、`cn_active=1`、loads=1、failures=0、`i18n_lang=19`。说明中文包/内存/相机字节都正常，此后界面中文。诊断日志只是“强制中文 + 一次采样”，**没有记录事故那次启动的 `cn_stats[1]`**，所以“正是瞬态加载失败”仍属推断，不是已证事实。
  - 另一可能：事故那次启动早期语言字节临时为 1（English），之后变成 6。若如此，现有 `i18n_tick` 在 w 从 1→19 时会自动加载，通常不会永久英文；但无法从现有证据排除那次会话中字节一直为 1（如用户之后才把相机语言设回中文）。
- **修复（v4.89 候选 `662b38d`）**：`if (w == want_last && (w != CN_LANG || cn_active())) return;` —— 中文 wish 相同但引擎未激活时，允许每 500 ms 的 `cn_tick()` 继续尝试 `cn_load()`；English (w=1) 仍只在语言变化时切换。
- **风险/注意**：包永久缺失/损坏时会反复尝试读卡（每次最多读头表/热前缀，不是整包）；可接受但可再设重试上限。host/firmware 构建通过；**未在相机上复现“失败→重试成功”**。
- **未采用但值得记录的替代**：仅改 `i18n_init` 延迟加载；需要更多状态；当前重试更小。无法证明事故一定由 R2 引起，但它是确定的代码缺陷，且在两种解释下都只有收益。

### R3 [P2 · RISK，既有] restore job 没有录制守卫

- **位置**：`src/feat.c:578`（`if (!restore && (p_recording() || p_recording_ext())) return -1;`）；restore 分支 `:582-583` 直接写 8 份副本并调用 `QL_SET`，无录制检查。
- **场景**：选 Camera menu 后 `p_ui_call` 已排队 restore job；在 UI task 执行前用户开始录制（红键或快门）。v4.88 的 non-restore 隐藏/125M job 会被拒绝并等停录后 tick 重试，restore job 不会；它可能在录制中改 quality/8 副本。旧版也有此风险，v4.88 未恶化。
- **为何本轮没直接加守卫**：若 restore 被拒且主路径已 `vq_saved=-1`（OFF 分支 `:856` 在 ticket>=0 即清），就会丢掉重试状态；要加必须同时改成功判定/tick 保留 `vq_saved`。属独立小改动，建议下一版与 setter 回读一起做。
- **建议**：restore job 内若 `p_recording()||p_recording_ext()` 返回 -1，并让主路径在真正 job 成功后（或检测到 vq 仍不一致时）再清 `vq_saved`；或 tick 发现 cfg=OFF、vq_orig_ok/补丁仍在时继续重试。**未验证**。

## 2. 排除项 / 已验证正常的部分

- **generation guard 映射**：`VQ_ID[] = {0, 0x2a,0x2d,0x34,0x2b,0x2e,0x35,0x2c,0x2f}` 共 9 项；k=1..8 → cfg.vq=k+1=2..9；`id & 0x7f` 同时接受 0x80 变体；125M→1、restore→0；所有 `vq_set_job` 调用者的目标与 cfg 一致。静态通过。
- **restore/OFF 顺序**：v4.88 OFF 分支不再先拆补丁；restore 入队成功后 `vq_saved=-1`，失败保留并 tick 重试；tick 仅非录制时移除补丁；当 `vq_orig_ok` 时用原字节恢复。静态通过；`vq_saved` 初始 -1，无启动误触发。
- **重复 vq 键迁移**：`vq_seen` 按最后一条 vq 行决定；此前 v4.88 host 迁移探针 15/15 PASS（含 `cfgreg=5` 的 0→999 / 1→10 / 9→x 等）。
- **menu Reset 录制中拦截**：label 匹配英文 `reset nova settings`，`item_blocked` 覆盖；无其它 `feat_reset_all` 调用者。
- **中文路径正常性**：相机字节 6、`cn_active=1`、loads=1、failures=0、arena 34,496、gcap 8,192、i18n_lang=19；v4.88 稳定版内存更宽裕（arena 34,688 / gcap 8,384），`need 26,448 < arena`，不是内存不足。`NOVAZH2` 与 v4.87 同哈希；卡上的旧 `NOVAZH.BIN` 只在 NOVAZH2 缺失时作为回退，且 diag `loads=1` 说明正常路径可加载。
- **v4.89 构建**：`43e82f99…` 583,580 B；`_end 0x902044`、free 34,748、gcap 8,384；mkv13 626/0；verify PASS；host 22/22（two-run deterministic）。两项改动：`feat.c` 去掉清理的 format 条件（−1 条件）；`cn_hooks.c` 重试条件（+注释）。数据包未变。

## 3. 仍未关闭的既有风险（自第一次审计）

- `vq_set_job` 未做 setter 后回读 `S+0x1db/S2+0x8f5`，setter 拒绝时可能静默停在旧 qid 仍套 125M 表（arch F-02，P1 risk）。
- `br_apply()` 无原厂值校验/原值快照，关闭时硬编码恢复（arch F-03，P1 risk）。
- `br_apply` 入口无录制守卫（F3 部分；菜单拦截 + `vq_set_job` 守卫覆盖常规路径，`feat_apply_video` 本身仍无录制检查）。
- 漂移检测只比较 2/8 份副本（core O2）；未跳过冗余 setter/`br_apply`（UI O-01/O-02）。
- 3 条 v4.84 Toast / 新增 `Camera quality restored` 等字符串无中文；help 文案过期、Open gate 静默回退（UI F-01/F-02/F-04）。
- 旧 `emu.py`/`test/video/emu_video.py` 仍是 0x24/br4k 断言；深层 docs/旧 ADR 标记未更新。
- **本轮未重复做完整真机矩阵**：hidden FHD→125M、hidden FHD→Camera、125M→Camera、hidden A→B、重启 vq=1..9、回放均未全部实测；v4.89 也未上机。

## 4. v4.89 修复候选（未合并、未写卡）

- worktree：`work/v489-opt`，branch `feat/v489-opt`，commit **`662b38d`**（基于 main `ba15799`）。
- 改动：`src/feat.c`（R1：tick 清理去掉 `S+0x15c==5`）；`cn/src/cn_hooks.c`（R2：中文未激活时重试）。
- 候选产物：`work/v489-candidate/{NOVA13.BIN,novap13.map,NOVAZH2.BIN,NOVALUTS.BIN,NOVALUTS.IDX}`。
- `NOVA13.BIN` **583,580 B / SHA1 `43e82f9951dffa91b9167cf543d25349b835385a` / SHA256 `3aaa0f53194419b2b1fc2d6e45b24ef19b180844f466c03ed080eb4a5814e6bb`**。
- 验证：`work/v489-build-work.log`、`work/v489-verify.log`（RESULT PASS，free 34,748 / gcap 8,384 / far_end 0x7ffc40）；`work/v489-host-regression/REPORT.md` **22/22 PASS, two-run deterministic True**；mkv13 626 / 0 unresolved。
- 数据包与 v4.88/v4.87 同哈希；`NOVAZH2` 270,668 B；与 stable v4.88 相比只有 NOVA13 变（数据包不变）。
- **状态**：main 仍 `ba15799` clean；卡 3F66-CBCA 仍为稳定 v4.88 `fb26e1b3…`（根 30 / 非根 107 / CFG `ef614570…` 未动 / NOVA.RUN ready）。**没有写 v4.89**。
- 若要写 v4.89：仍需先备份当前根文件（30），只写 NOVA13 + 两清单，再按 `v488-optimization.md` §4 做真机矩阵；v4.89 改动未真机。

## 5. 待用户 / 下一步

1. 先按上一条消息把当前稳定 v4.88 在 3F66-CBCA 上开机一次（等 10–15 秒），确认 NOVA 菜单是否保持中文；若又变英文，先把结果告诉我（可以直接上 v4.89，因为 R2 的重试就是针对它）。
2. 决定是否写 v4.89 修复候选（或先只测稳定 v4.88 的中文/125M）。
3. 真机矩阵与机身回放仍未完成；4K 150/200 继续禁用，无 4K24 125M。

## 6. 限制

- 没有相机/固件模拟器；所有新结论为静态/状态模型 + host；状态模型是简化模型（无真实相机 apply chain/timing），只用于证明可达路径，不等同于真机复现。
- 两位复审员未产出正式报告，lead 的复核可能遗漏；其 scratch 模型/草稿保留在 `work/v488-review2-*`。
- 无法解释事故那次启动 `cn_load` 的失败计数（当时没有该日志）；R2 是“确定的代码缺陷 + 最吻合的解释”，不是已证实的唯一原因。
