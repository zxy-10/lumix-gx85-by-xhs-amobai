# v4.87 部门分工审计 — 最终汇总与 lead 审核（2026-12-28 上午）

对象：`work/nova-card-hdf` main `059f1e0`（v4.87，v1.3 only，已写 G: DD20-814C）。
方式：五个部门独立只读审计 + lead 复核/裁定。G: 卡当日上午在相机中，本轮**未触碰卡、未改行为代码**。

## 0. 审核结论（先看）

- **主成功路径（4K24 启动 → cfg.vq=1 → 8 副本 0x25 → QL_SET(0x25) → br_apply → entry 9/10 125M）无 P0、无阻断缺陷。** v4.86 真机证据：`P1000221` 6.006s / 3840×2160 / 29.97fps / 114.42Mbps / QFH / rate 0x42；v4.87 只去日志，二进制更小/同结构，`e4f7dcce…`。
- **未发现 v4.87 引入的新回归**：build/verify/host/strings/manifest 复查 PASS；film/LUT/grain/NR/sharpness 未改；NOVAZH2/NOVALUTS/IDX 原字节不变。
- **但状态机边界尚未全部真机验证**；审计确认了若干**预先存在/边界**的 P1 风险与 P2 小 bug（详见 §2），建议放下一版（v4.88+）集中加固，不在当前已验证的 v4.87 上盲改。
- **v4.87 二进制未改**（仅修正错误注释/文档；重建仍是 `e4f7dcce716e827b1668151d359e1b81b9eef109`，字节与 `work/v487-candidate/NOVA13.BIN` 一致）。
- **机身回放仍未获用户确认**；hidden FHD→125M / hidden FHD→Camera / 125M→Camera / 完整重启矩阵在 qid 修正后未单独实测。

## 1. 部门分工与结果

| 部门/任务 | 负责人 | 报告 | 结论 |
|---|---|---|---|
| task-16 架构/文档一致性 | architect | `v487-arch.md` | 主路径状态机与 ADR-020/021 一致，无 P0；16 条 DOC/RISK/OPT 发现（0x25 单机硬编码、br_apply 无校验、回滚矩阵、README/QA 陈旧等） |
| task-14 UI/UX | ui-dept | `v487-ui.md` | 顺序/映射/宽度 PASS；无 P0/P1；4 条 P2（help 文案过期、3 条中文 Toast 缺失、注释陈旧、Open gate 静默回退）+ 3 组优化 |
| task-13 核心状态机 | core-dept | `v487-core.md`（额度中断前已写完报告） | 主路径无 P0；F1 restore/OFF 补丁拆除顺序、F2 排队 job 无代际、F3 录制中缺守卫、F4 重复 vq 键、F5 p_ui_call 失败丢状态、F6 旧 emu 断言、F7 注释 |
| task-17 跨模块/产物 | film-dept | `v487-film.md` | PASS；film 70/LUT 72、NOVALUTS/IDX/NOVAZH2 与 v4.79 同哈希；diff 仅 feat.c 13+/6−（v4.87）等；无 film/LUT 回归；提出 after.json 快照/自动 gate 优化 |
| task-15 QA 独立复核 | qa-dept → **ACCOUNT_QUOTA 中断**；lead 回收 out 数据 | `v487-qa.md` | 独立重建 hash 一致；verify PASS；host 22/22；strings PASS；CFG 迁移 pre-boot 19/19；指出缺 vq 状态机自动测试/旧 emu 测试/回放未确认 |
| 最终审核 | lead | 本文件 | 汇总/去重/裁定；见 §3 修改清单与 §4 下一步 |

注：core-dept 与 qa-dept 在收尾时遇到 `ACCOUNT_QUOTA`；core 报告已落盘，QA 的结果数据从其 `work/nova-team/worktrees/qa/out/v487-*` 回收（未新增无证据结论）。

## 2. 发现汇总（去重、按优先级）

### P1 — 边界风险 / 需下一版加固（当前 v4.87 不盲改）

1. **restore/OFF 仍提前拆隐藏补丁**（core F1 / arch F-14）。`feat.c:822-823`：`p_ui_call(restore)` 后立即 `vq_saved=-1` 并 `ql_remove()/qv_remove()`，而 restore job 还没执行；与 125M 分支“setter 后再拆”（:575-580）对称性不符。可能影响 hidden FHD→Camera 或 open gate/c24 强制清 vq。**未在真机证实为实际故障**（旧版曾用过 hidden→Camera）；建议把拆除移进 restore job 的 `QL_SET(orig)` 之后并做真机用例。
2. **排队 UI job 无代际**（core F2）。UI FIFO 16 槽无取消；旧 125M job 若在新 hidden 选择之后才执行，会无条件 `ql_remove/qv_remove` 拆掉新补丁。建议用 `vq_set_job` 的未使用参数 `b` 传 generation，过期 job 直接丢弃；或至少拆补丁前确认 `cfg.vq==VQ_125_IDX` 且目标仍是 0x25。
3. **录制中写路径缺复检**（core F3）。菜单 `item_blocked` 已拦 Hidden quality/4K24/Open gate 等（`menu.c:211-215`），但 `vq_set_job`/`br_apply` 本身没有 `p_recording()` 守卫；排队 job 可能在按下录制后才跑，且 **Reset NOVA settings 在录制中未被拦**。`og_qid_job` 已有同类复检可参照。建议入口 guard + 停录后 tick 重试。
4. **4K30 qid 0x25 硬编码且 fail-open**（arch F-02 / core O3）。已验证此 NTSC 机；若其他区域/固件拒绝 0x25，setter 静默回退 0x28、仍套 125M 表并周期重试。建议 setter 后回读 `S+0x1db`/`S2+0x8f5`，不符则回退 `cfg.vq=VQ_OFF` 并提示（或由合法 quality 列表推导 qid）。
5. **`br_apply()` 无原字节校验/快照**（arch F-03）。仅凭 `mode_entry` 指针判断是否写 entry 9/10；写死“stock/125M”数值，不匹配时静默 continue，所谓恢复是参考机硬编码值。建议写前校验白名单/保存原始值，失败回退并提示。属 v4.82 起既有设计，v4.86 主体已实测成功。

### P2 — 小 bug / 低风险（记录，建议 v4.88）

- **重复 `vq` 键迁移边界**（arch F-13 / core F4，确认）：`cfgreg=5` 文件中若出现合法 `vq=` 后又出现非法 `vq=`，`vq_seen` 仍为 1，`X()` 把值回落为 0，随后 `cfgreg==5` 分支 0→1（4K30）而非承诺的 Camera。修法：`if (keyeq(l,"vq",kl)) vq_seen = (!bad && v>=0 && v<=9);` + host 用例。仅在损坏/手改重复键 CFG 且 cfgreg=5 时触发。
- **`p_ui_call` 失败丢恢复状态**（core F5）：回 Camera 时忽略 `p_ui_call` 返回 <0（队列满/不可用），仍 `vq_saved=-1` 并拆补丁。建议只在 restore job 成功时清 `vq_saved`/补丁，失败下 tick 重试；Reset 时也清 `vq_orig_ok`。
- **Open gate 开启时选 Hidden quality 静默回 Camera menu**（ui F-04）：`feat.c:795-798` 直接清 `cfg.vq`，无 toast；对比 4K24 拒绝有明确提示。建议 `set_status("Hidden quality: switch Open gate off first")` 或 item_blocked 行禁用。旧有 UX，同样影响 4K 125M。
- **3 条新状态文案无中文**（ui F-02，确认）：`4K 30p 125M selected` / `4K 30p 125M needs Rec Format = MP4` / `4K 30p 125M: camera UI task not reachable` 不在 `cn/lang/zh.txt` → 中文 UI Toast 回落英文。补译并重建 NOVAZH/2（会改包哈希，须重新写卡/清单）。
- **help 文案过期/中英混杂**（ui F-01）：`pages.c:267` / `zh.txt:332-333` 仍称 Hidden encoder modes、关机前切回 Camera menu，并把 Camera menu 留英文；与 listed 4K30 125M / boot 自动恢复不符。建议重写；需改 zh 并重建字库。
- **代码/文档陈旧**：`src/feat.h:11`、`feat.c:585`（**已修**，见 §3）；`docs/ENGINEERING-NOTES.md:329-330`（无 4K30 125M，仍列 720p/150/200）、`DEVELOPERS.md:246-249`（旧 4K bitrate 描述）、`ARCHITECTURE.md`/`MODULES.md` 仍 v4.75（未修，属历史总览）；`lang/en.txt` 缺 3 条新键。
- **旧 emu 测试陈旧**（core F6）：`emu.py:966-967` 仍断言 Hidden quality RIGHT→0x2a、LEFT→0x24；`test/video/emu_video.py:168-187` 引用已删除的 `SYM['br4k']`/`br_w0`。需下一版重写为 0x25/entry9-10 断言并纳入 gate。

### 优化候选

- `vq_trace_tick` 目前只比较 S+0x1db / S2+0x8f5 两字节；可用 `vq_pack(0)==0x25252525 && vq_pack(1)==0x25252525` 或全 8 副本比较，发现部分漂移（每 500ms 多 8 次读，代价小）。
- 125M 分支/`feat_apply_video` 每次调用都无条件排队 setter、`br_apply()` 重写 2 个 entry；可先比对当前镜像/表状态跳过冗余工作（保留 tick 兜底、boot 显式 restore）。
- 共享 enum/静态断言把 `VQN[]` 顺序与 cfg.vq 数值绑定，去掉 `VQ_ID[0]=0` dummy 与 `VQ_125_IDX+sizeof VQ_ID` 魔法边界。
- 写卡记录补 after-cleanup 快照；把 `gen/mkluts.py --check`、`check_looks.py` 加入发布 gate；vq 状态机加入 host/emu gate。
- UI 可选：同项选择可作“重试”；`Hidden quality` 名称已含 listed 4K30 125M（改名成本高，暂保留，先改 help）；10 项仅 7 行可见，可加计数提示。

## 3. lead 本轮实际修改（不改行为、不改 v4.87 二进制）

| 文件 | 修改 | 验证 |
|---|---|---|
| `src/feat.h:11` | comment 改正：0=Camera menu、1=4K 30p 125M、2..9=FHD hidden | 重建 **同哈希** `e4f7dcce…` |
| `src/feat.c:585` | `vq_want` 注释：hidden id 或 0x25，off=0 | 同上 |
| `work/nova-team/README.md` | 重写「当前状态」为 v4.87（旧段停在 v4.79 且与 ADR-016 相反）；加审计入口/回放未确认/卡在相机 | 人工核对 |
| `work/nova-team/docs/QA.md` | 文首加 2026-12-28 v4.87 审计注（现基线 hash/free/gcap/回放未确认）；旧 §1 构建描述标为历史并纠偏（FW=13 默认、FW12/CARD 拒绝、每次重建树） | 人工核对 |
| `work/nova-team/docs/DECISIONS.md` | ADR-021 修正“删除全部诊断代码”措辞（临时 NOVA.DBG 已删，vq_dbg/vq_trace 保留）；更正“完整切换已验证”口径；加审计引用 | 人工核对 |
| `work/v487-card-write-G-DD20814C-v487/WRITE-RECORD.md` | 补 CFG 兼容/回滚矩阵（不要只换 NOVA13 而留 cfgreg=6/vq=1；先设 Camera 或整包恢复）；说明 after.json 是清 DBG 前快照；诊断措辞纠正 | 人工核对 |
| 审计报告 | 新增 `v487-qa.md`（回收 QA 数据）、本 `v487-consolidated-audit.md` | 人工核对 |

**未修改**：`src/feat.c` 行为、`pages.c`、`menu.c`、`cn/lang/zh.txt`、`NOVAZH2.NOVALUTS`、卡片；主分支仅将重新编译验证同哈希的两行注释提交（commit **`6b43425`** = `059f1e0` + comments only）。因此 v4.87 卡仍与候选字节一致。**未在缺卡状态下重写卡**。

## 4. 建议的下一步（按优先）

1. **真机回放确认**：P1000221 或 v4.87 新录的 125M 可播；确认前保持“录制已验证、回放待确认”。
2. **v4.88 加固候选**（需真机/可注入延迟的 emulator 验证，不直接覆盖 v4.87）：
   - restore/OFF 补丁拆除移入 restore job；排队 job 加 generation；`vq_set_job`/`br_apply` 录制复检；Reset 录制保护。
   - setter 后回读 qid，不符回退 `cfg.vq=VQ_OFF` 并提示；`br_apply` 校验原字节/保存原值。
   - 修 `vq_seen` 重复键；`p_ui_call` 失败保留 vq_saved。
   - 补中文 3 条 Toast、修 help 文案、修 Open gate 提示（会重建 NOVAZH2 → 需重新写卡）。
   - 更新 emu 断言并把 vq 状态机 + film/LUT 检查纳入 gate。
3. 文档：更新 `ARCHITECTURE.md`/`MODULES.md`/`ENGINEERING-NOTES.md`/`DEVELOPERS.md`；对旧 ADR/QA「待真机」逐条加「已由 ADR-021 取代」。

## 5. 限制

- 未运行真机、未跑真固件 emulator（本机无完整 GX80_ROOT 工作区；QA 用的 host sim 是 sharpen/migration 回归，不模拟 qid setter/ql patch/录像）。
- core 的 F1/F2/F3/F5、arch 的 F-02/F-03 属静态/结构性风险，未在真机复现；不等同于已发生 bug。
- 卡 G: 本轮不可见；卡状态引用 2026-12-28 02:34 的写后独立复核（root 23 / nonroot 101 / no DBG）。

## 6. 后续 — v4.88 第一轮优化/加固（2026-12-28 当日）

- 已实施并合并 main `7e190a6` + `ba15799`：core F1/F2/F4/F5、arch F-13/F-14 已修；F3 在 `vq_set_job` 加录制守卫并在菜单阻止录制中 Reset（`br_apply` 入口守卫未加）。详见 `work/nova-team/audits/v488-optimization.md` 与 ADR-022。
- 候选 `work/v488-candidate/`：NOVA13 583,580 B / `fb26e1b3…`；strict verify PASS（free 34,748 / gcap 8,384）；host 22/22；CFG 迁移探针 15/15。**12:05 已写 3F66-CBCA**（旧 v4.80 实验版→v4.88；不是 DD20-814C）；**未真机**。DD20-814C 仍 v4.87 `e4f7dcce…`。记录 `work/v488-card-write-G-3F66CBCA-v488/WRITE-RECORD.md`。
- 未做项（setter 回读/`br_apply` 校验、全 8 副本漂移、跳过冗余 setter、中文 Toast/help、旧 emu 断言、深层 docs）保留 task-18；真机与写卡见 task-19。
