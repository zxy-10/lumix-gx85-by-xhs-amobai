# v4.90 — 拍摄页“状态胶囊红闪 + 太长”根因与修复（2026-12-28 16:41）

对象：main `662b38d`（v4.89）→ `9a66c23`（v4.90）。用户报告：拍摄页顶部居中 NOVA 状态胶囊，在切换 **内置胶片（Film 列表）**、关闭菜单回到拍摄画面后，有时变红闪动、几秒后消失，并且胶囊太长。

## 1. 结论（先看）

- **不是**状态胶囊主体变红，也**不是** LUT/胶片加载失败；真正的红色来自 **HUD note 提示条**：它固定 640×48 px，左侧圆点使用 `T.warn = RGB(255,122,69)`（橙红），显示 4.5 秒。正常 176 px 状态胶囊的圆点用 `T.accent`（主题色）。
- 触发链：**Film 列表（SC_SHELF，常规非 peek 模式）** 切内置胶片 → `shelf_load()` → `load_film()` → `feat_look_set()` + `feat_look_defer()`（只改 cfg.look，`look_pending=1`，不立即应用）→ 关闭菜单 → `feat_tick()` 里 `look_pending && !open` → `look_flush(0)` → `feat_apply_look()` → **`menu_toast(feat_status(), 4500)`** → 菜单已关闭 → `feat_note()` → HUD note。
- 同一类长 note 还来自 `feat_tick()` 的 **`boot_look` 延迟应用**分支：`boot_look=1` 时若用户在它清掉前打开菜单并切胶片，关闭菜单后该分支执行 `feat_apply_look(); menu_toast(feat_status(),4500)`；开机恢复 look/LUT 时也会以同一长 note 出现。
- 修复：**这两处延迟应用不再弹 HUD note**（正常 176 px 状态胶囊仍显示胶片/LUT 名）；不改 look/LUT 应用逻辑、不改状态胶囊布局、不改 `feat_note`/`feat_draw_note` 本身。
- 复现状态为**主机仿真 + 代码路径**；v4.90 写卡时未上真机。**后续（2026-12-28）：用户上机后报告“现在正常了”，即本 HUD note 问题已消失**（仅此问题；完整矩阵/回放仍未验证）。

## 2. 代码证据

- `src/menu.c:1127-1131` `shelf_load()` → `load_film(f)`；`load_film_ex()` (`menu.c:603-609`)：菜单打开时用 `feat_look_defer()`（非 toggle）。
- `src/feat.c:334-346` `look_arm()` 设 `look_pending=1`；`feat_tick()`（`feat.c:3142+`）只在 `!open || menu_compact()` 时 flush。普通 Film shelf `compact=0`，所以**菜单开着时不应用，关闭菜单后才应用**。
- `feat_tick` 关闭菜单后 `peek=menu_compact()=0` → `look_flush(0)`：原 `feat.c:360` `if (!peek) menu_toast(feat_status(), 4500);` → 菜单关闭 → `menu_toast` 走 `feat_note(m, ms)`（`menu.c:241`）。
- `feat.c:2250` `feat_chip_text()`：`note_until` 未过期时 `s_cat(b, note_txt); return 3;`；`ovl.c` 对有 `e_note`（640×48, NOTE_X=72, NOTE_Y=120）的 kind 3 显示 note banner；`feat_draw_note`（`feat.c:2342+`）背景 `RGBA(16,16,19,232)`，圆点 **`T.warn`**（`feat.c:2349`），边框 `ALPHA(T.accent,110)`。
- 正常 chip：`feat_draw_chip`（`feat.c:2332-2334`）176×28，圆点 `kind==3 ? T.warn : T.accent`（`feat.c:2333`）；normal look kind=1 → `T.accent`。
- `boot_look` 分支：`feat.c:3137-3139` 原 `feat_apply_look(); menu_toast(feat_status(), 4500);`。`boot_look` 在 `feat_boot_apply` 里由 `img_effect_set()` 设置（有保存的 look/LUT/调色时），等到 `feat_tick()` 见 `!open && shooting app` 才应用。
- 相关常量：`T.warn = RGB(255,122,69)`、`T.accent` 按主题（测试卡 theme=10 → `RGB(113,57,146)`）；`feat_draw_chip`/`feat_draw_note` 见 `menu.c:23-24`、`pages.c:495-514`。

## 3. 复现与 A/B 证据（主机 sim，`work/v490-hud-test/`）

- 工具：`work/v489-main-host-regression/{tree,sim.exe}`（v4.89）与 `work/v490-host-regression/{tree,sim.exe}`（v4.90）；两者均按 `run_sharpness_sim.py` 的标准 host patch 构建（只读）。
- 测试卡：复制 `work/v489-main-host-regression/run1/cards/lut-real-cfg-boot`，把 `vq=1` 改为 `vq=0`（避免“Hidden quality: not restored…”的无关 6 s 开机 note 干扰），保留 `lut=78`、theme=10、look=0；`NOVA_CARD_RW=0`。
- 真实流程脚本（用给 sim 增加 scratch-only `O`=`menu_open()` 命令的 debug 树 `work/v489-realflow-tree` / `work/v490-realflow-tree`）：
  `B b30 b180 O b20 S b20 R b5 S b30 B b20 B b30 @realflow`
  - `B` 关初始菜单，`b180` ≈ 6 s 让启动延迟应用/其 note 过去；
  - `O` 重开菜单；`S` 进入 Film 列表；`R b5` 选胶片；`S` 载入（defer）；`B` 回 home；`B` 关菜单。
- 结果（圆点像素 `(220,130)`；见 `realflow489.png`、`realflow490.png`）：

| 版本 | 关闭菜单后胶囊圆点 | 含义 |
|---|---|---|
| v4.89 | `RGB(255,122,69)` = T.warn | HUD note 激活（相机上 640 px 长条，橙色红点，4.5 s） |
| v4.90 | `RGB(113,57,146)` = T.accent（theme 10） | 无 note；正常 176 px 状态胶囊，显示 `Cine 500T · LUT Movie` |

- 另一组（sim 固定从菜单打开开始；`boot_look` 挂起）debug build 捕获 `feat_note ms=4500 text=Cine 500T loaded`；`look_flush` debug 未打印，证明该组走的是 `boot_look` 分支。真实相机通常走 `look_flush(0)`；两处都已修复，并被 A/B 覆盖。
- 修复前 v4.89 控制实验（`vq=0`）：`v489c-after.png`；修复后 `v490c-after.png`（同一脚本、同一测试卡）。
- 无 note 时 host sim 正常短胶囊（`realflow490.png`）：`Cine 500T · LUT Movie`；不会出现 640px 长条。

## 4. 修改（v4.90，`9a66c23`）

`src/feat.c` 仅 +9/−2：
1. `look_flush()`：`if (!peek && menu_is_open()) menu_toast(feat_status(), 4500);`（菜单已关闭的延迟应用不弹 HUD note；菜单还开着时的 toast 行为保留）。
2. `feat_tick()` `boot_look` 分支：删掉 `menu_toast(feat_status(), 4500);`（只保留 `feat_apply_look()`）。

设计取舍：
- HUD note 的 640px 固定宽度与 `T.warn` 橙红圆点是给“警告/错误”用的；把日常胶片加载做成这种视觉本来就不对。正常短胶囊（176px）已经在显示当前胶片/LUT，因此直接去掉冗余 note 是最小、最稳的修复，同时解决“红闪”和“太长”。
- 没有改 `feat_note`/`feat_draw_note` 的通用样式，因此启动警示（如 NOVA.CFG 损坏、Hidden quality 未恢复）等真正的 note 仍保留红色告警语义。
- 没有改状态胶囊的 176px 布局或 film/LUT 名称组合（v4.1 的“双显”仍在）。

## 5. 构建 / 回归

- `NOVA13.BIN` 583,188 B / SHA1 `a030c22205471ae0cd503a14699d4461f3a71626` / SHA256 `257104bf9fdeca954d7edb954e44e832568c0f84b6b8115d402f9e8e0ef91708`。
- `_end 0x901ec4`、free 35,132、gcap 8,768、far_end 0x7ffc40 / far_free 960；mkv13 626/0；verify PASS；host 22/22（worktree 与 main，两轮 deterministic）。
- 数据包未变；改动只涉及 `feat.c`。host A/B 脚本/截图：`work/v490-hud-test/`（`realflow489.png`、`realflow490.png`、`v489c-after.png`、`v490c-after.png` 等）。

## 6. 写卡

G: **3F66-CBCA**（29.1GB FAT32）：写前 v4.89 `43e82f99…`；备份 30 根 `card-backup-G-3F66CBCA-v490-before-20261228/`；只写 NOVA13+两清单（10/10）；写后 NOVA13 `a030c222…`，根 30、非根 107、CFG `ef614570…` 未动、无 tmp/DBG、RUN ready；`after.json` `verification_ok=true`。记录 `work/v490-card-write-G-3F66CBCA/WRITE-RECORD.md`。DD20-814C 未挂载，仍 v4.89。

## 7. 未验证 / 后续

- **v4.90 未上真机**；A/B 是主机仿真 + 代码路径；相机上真实 HUD note banner 的合成未实测（但 `feat_chip_text` 的 kind 3 与像素颜色是直接证据）。用户测试重点：切胶片/关闭菜单后不再有长红胶囊；开机恢复 look/LUT 后不再弹长 note；正常状态胶囊仍显示胶片/LUT。
- 本次是“去掉冗余长 note”，不是把长 note 改短；如果用户希望切换胶片后**仍保留**一条短确认，可另做短胶囊/短 toast。其他 HUD note（真正告警、Open gate 等）仍是 640px + T.warn 样式，如嫌长可做 auto-width。
- 既有未修项（R3 restore job 录制守卫、setter 回读/回滚、`br_apply` 原值校验/快照、全 8 副本漂移、中文 Toast/help、旧 emu 断言等）不在本轮。
- 机身回放（P1000221 或新录 125M）仍待用户确认；4K 150/200 禁试、无 4K24 125M。
