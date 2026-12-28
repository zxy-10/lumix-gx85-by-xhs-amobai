# NOVA v4.65 — 修复：颗粒开启时打开菜单/移动光标/确认选项卡顿（2026-12-25）

## 根因分析（host 调试模拟器 + 代码走查）

用带调试打印的模拟器跑真实按键脚本（`work/sim/tree-v465-dbg`），并对照源码：

1. **打开菜单、上下移动光标本身不调用 `grain_apply()`**（调试日志里没有 `grain_apply`/`GRAIN_SET`），所以卡顿不是每次光标都重装颗粒。
2. **确认/更改颗粒选项** → `grain_changed()` 把 `grain_pending=1`、800ms 后 `pages_tick()` 调 `grain_flush()` → `feat_grain_changed()` → `grain_apply()`：
   - `grain_apply()` 在强度 > 0 时走安装路径：`grain_set()` + `g9g_hook_set3()`（历史实测 30–45 ms 的固件字节核对/重写补丁；b195 记录），并让相机进入 Rough 颗粒 stage；
   - 强度 = Off 时走的是便宜的 `grain_off()/g9g_hook_off()` 早退 → 所以“关的时候不卡”。
   - `pages_tick()` 在**完整 NOVA 菜单仍开着**时也会在 800ms 静默后执行这个 `grain_flush()`（只要那一瞬没有按键在按）→ 表现为确认选项后卡一下、或光标移动途中撞上一次重装。
   - `enter()`（过页/回 Home）也会 flush 待处理的 grain → 菜单内切页/回首页时撞上安装。
3. **强度 > 0 时相机 Rough 颗粒 stage 在菜单背后仍处于启用状态**（`grain_cfg` 非 0；grain stub 每帧要算 NOVA 颗粒），而 Off 时 `grain_off()` 会清掉；这也让整个菜单（打开、光标、确认）都慢一点。

## 修复（v4.65）

### 1. 轻量暂停/恢复相机颗粒（`grain.c` / `grain.h`）
- `void grain_pause(void)`：保存当前 `grain_cfg`，把 `grain_cfg = 0`（**补丁不卸载**，stub 变直通、不再算颗粒）。
- `u32 grain_resume(void)`：把保存的 `grain_cfg` 写回（一次存储，不是重装），返回保存值。
- `grain_set()` / `grain_off()` 会清掉暂停状态，避免旧值被错误恢复。

### 2. 完整菜单打开期间：暂停颗粒 + 抑制一切 grain 安装（`feat.c`）
- 新增 `grain_menu_tick(open)`，在 `feat_tick()` 里 `video_guard_tick(open)` 之后调用：
  - **完整菜单**（`open && !menu_compact()`，即非 Peek）且颗粒强度 > 0 → `grain_menu_suspend()`：`grain_pause()` + `grain_dirty = 0`；
  - **菜单关闭或 Peek（compact）** → `grain_menu_resume()`：恢复 `grain_cfg`，再 `grain_apply()`（若设置没变 → `grain_inst_lv` cache hit，**不重装**；若在菜单里改过颗粒 → 这一次重新应用新值）。
- `grain_apply()` 开头：`if (grain_menu_susp) return;`；另加保护：若 `grain_menu_full && lv > 0` 则立刻 `grain_menu_suspend()` 并 return —— 即使 800ms 定时器 / `enter()` 先于下一次 `feat_tick()` 触发，也不会在菜单里安装。
- 结果：
  - 打开完整菜单 → 颗粒直通；**800ms 定时器/回 Home/切页都不再重装颗粒** → 打开、光标、确认不再撞安装；
  - 关闭菜单 / 进入 Peek → 恢复 `grain_cfg`（一次写回）；设置没变时 cache hit，**零重装**；改过颗粒才在关闭/Peek 时应用一次新值（这是必须的）；
  - **Peek（DISP）仍能看颗粒实时效果**：进入 Peek 会 resume + 应用 pending；退出 Peek 再 pause；
  - 强度 = Off 时：`feat_grain_level()==0`，不触发暂停（保持原有行为，本来就不卡）；
  - 不改任何菜单布局/灰化/光标跳过/正负片映射/配置键。

## 调试模拟器验证（`work/sim/tree-v465-dbg`，真实按键脚本）

- **打开+移动（grain on）**：`grain_menu_suspend lv=1` → `GRAIN_PAUSE saved=80000001`；光标移动期间**没有** `GRAIN_SET`。
- **菜单内改强度 低→标准**：`grain_changed pending`；回 Home 时 `grain_apply enter ... susp=1 full=1` → **`suspended skip`**（不安装）；关闭菜单（H）→ `grain_menu_resume lv=2` → `GRAIN_RESUME restored=80000001` → `grain_apply INSTALL` → **`GRAIN_SET st=2` 仅一次**（关闭时应用新值）。
- **Peek 往返**：P → resume +（首次）`GRAIN_SET st=2`；P → suspend；P → resume + **`grain_apply cachehit`**（没有再次 `GRAIN_SET`）→ 补丁未卸，恢复只是一次写回。
- **颗粒=关**：打开菜单无 suspend/pause；灰化与光标跳过仍正常（`v465-offskip` 截图：变灰两行 + 光标直接跳到日期水印/日期颜色）。
- 功能模拟器截图无异常；UI 未变。

## 构建（v4.65，双版本 0 warnings）

- `NOVA13.BIN` **578,984 B** SHA1 `761f7fc87fc230acffed26b934f240d3355de154`
- `NOVA12.BIN` **578,656 B** SHA1 `bfea44c5e4e998a59f49feac60a6ee9655b7022f`
- `NOVAZH2.BIN` **270,930 B** SHA1 `786f6f81a22f97f61a3ac713935516e33ff3757b`（未变）
- `GX80LDR.BIN` 2,040 B `ab58e8ee…`；free RAM 39,484 / 39,804 B；mkv13 0 unresolved；sim `bin-v465` 编译通过

## 已写卡（G: 3F66CBCA，32GB FAT32）

- 卡上 v4.64 → 已写 v4.65 上述哈希；清单 12 项 SHA1/SHA256 全过
- `NOVA.CFG` 原样未动：`look=4 theme=2 grain=1 grain_neg=1 grain_chroma=1 date_stamp=1 date_col=0 date_fmt=0 vq=1 …`；DCIM 5 个 JPG 未动
- 写前备份：`card-backup-G-3F66CBCA-before-v465-20261225/`（32 个根文件）
- **DD20814C（64GB）未插、未动**（仍 v4.60）；64GB 首次启动复位老问题仍未修

## 请实测并告诉我

我无法在这里测真实相机耗时。请试：grain 开（低/标准/高，影调/彩色颗粒任意）→ 打开微调页 → 上下移动 → 确认选项 → 返回/关闭。**预期：打开、光标、确认都不再顿；关闭菜单时若有改动只应用一次新值（可能有一瞬正常应用耗时），若没改动则无重装。**

如果仍有轻微卡顿，请告诉我是“打开瞬间 / 光标每一步 / 确认后约 0.8 秒 / 关闭菜单”中的哪个，我再针对处理（下一步可选项：完整菜单期间连 `g9g_hook` 也临时卸下，或排查菜单内 NOVA.NEW 保存写卡）。
