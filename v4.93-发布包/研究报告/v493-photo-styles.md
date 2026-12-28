# v4.93 — 两个 Photo Style 选项改为默认常开并从照片菜单移除（2026-12-28 21:08）

## 1. 用户要求与定位

- 用户：**“照片菜单中的两个照片风格全部默认开启，从菜单中移除选项，然后写卡”**。
- 照片页（`src/pages.c` 的 `it_photo[]`）在 `"Photo Styles"` 分组下只有两条开关，正是“两个照片风格”：
  1. `Cinelike D / V in Photo Style` → `&cfg.cinelike`，回调 `native_changed()`：在相机自己的 Photo Style 菜单里加入固件隐藏的 8（Cinelike D）/ 9（Cinelike V）并启用原生名称/图标。
  2. `L.Monochrome D in Photo Style` → `&cfg.lmonod`，回调 `colour_changed()`：把相机的 L.Monochrome 行换为 Panasonic L.Monochrome D 的 G9 曲线记录（名字仍 L.Monochrome）。
- 用户要求两者**默认开启**并**从菜单移除选项**；因此菜单里再也无法关闭它们，旧 CFG 中曾经的 0 也必须被忽略。

## 2. 修改（main `aa15e85`，v4.93；父 `1361bcd` v4.92）

`git diff --numstat 1361bcd..aa15e85`：`src/feat.c` +12/−3、`src/pages.c` +3/−5、`src/preset_cfg.h` +0/−2；合计 3 文件 +15/−10。

- `src/pages.c`
  - 删除 `"Photo Styles"` 分组标题和上述两条 `IT_TOGGLE` 行；照片页现在以 `"Photo detail"` 开头（原页面行数 10 → 8）。
  - 删除只被 Cinelike 行引用的 `native_changed()`（`st_snap`/`toast_new` 仍被其它回调使用）。
- `src/feat.c`
  - `CFG_ITEMS` 删除 `X(lmonod,0,1)` 与 `X(cinelike,0,1)`：这两个键不再解析、也不再序列化；旧卡里的 `cinelike=0` / `lmonod=0` 变成未知键被忽略（`cfg_parse` 的 unknown-key 行为）。
  - `feat_defaults()` 在 `cfg_def` 快照之前设置 **`cfg.cinelike = 1; cfg.lmonod = 1;`**（放在 rec_limit_off 之后，与 rec_frame2 / rec_limit_off / touch / hud / splash 的“开关移除后常开、不存 CFG”先例一致）。因此：无 CFG（走 PRESET_CFG）、旧 CFG、损坏 CFG、`Reset NOVA settings` 都得到 1/1。
  - `img_effect_set()` 仍包含 `cfg.lmonod`，现在因常开默认值而每次启动为真 → `boot_look` 走 v4.160 的延迟 `feat_apply_look()`（v4.90 已去除该路径 HUD note）：等拍摄画面就绪后安装 L.Monochrome D 行。补充了注释说明这是 v4.93 的预期；`if (cfg.cinelike) feat_apply_native();` 默认每轮启动执行（`p_cinelike(1)` + `pstyle_names_enable(1)`）；若 native patch 失败，原逻辑把内存 `cfg.cinelike` 清 0 并报状态（不持久化，下次启动仍按默认 1 重试）。
- `src/preset_cfg.h`：删除旧预设里的 `"lmonod=0\n"` 与 `"cinelike=0\n"` 两行（避免作者预设携带已删除的键；即使存在也会被忽略）。
- **没有改**：两个功能的实际实现（`p_cinelike` / `pstyle_names_enable` / `mg_lmonod_install`）、生效门控（`fine_active()` / `!lrec`）、画面效果、菜单绘制/布局代码、其它选项、录制、Hidden quality、look/LUT 逻辑。`cfg.cinelike`/`cfg.lmonod` 结构体字段保留（减少改动面；不再来自 CFG）。

### 生效路径说明（既有门控未改）

- Cinelike：`feat_boot_apply()` → `feat_apply_native()` → `p_cinelike(1)`（把隐藏 style 8/9 加入相机菜单）+ `pstyle_names_enable(1)`。此项不依赖胶片/LUT。
- L.Monochrome D：`cfg.lmonod=1` 后仍按既有条件安装：`want_rows` 的 `fine_active() && cfg.lmonod`，`if (!lrec && fine_active() && cfg.lmonod) mg_lmonod_install()`；`fine_active()` 定义为“非视频守卫且 (有胶片 or 有 Live LUT)”。因此有 Live LUT 且没有胶片时（正是本卡当前 `look=0,lut=79` 的状态）启动延迟 apply 会调用安装；没有胶片/LUT 时不会安装任何 Photo Style 行——**这与旧开关的行为一致**，本轮只是把开关状态固定为开。胶片激活时 `lrec` 非空，仍由胶片自己的行逻辑覆盖。

## 3. 验证（host sim only，未真机）

### 3.1 构建 / 门禁

| 项 | v4.92 | v4.93 |
|---|---|---|
| `NOVA13.BIN` | 583,756 B | **583,012 B** |
| SHA1 | `f82ee7de…` | **`0276f4dc935e532344757bd9fd28311d5cbac488`** |
| SHA256 | `0f25a98c…` | **`886700043ce924ed24ccbf2cfbeb056d7ad792f7a7c693818b64175580c5240c`** |
| `_end` | `0x902104` | **`0x901d44`** |
| free | 34,556 | **35,516**（+960） |
| gcap | 8,192（恰好门限） | **9,152**（+960） |
| far_end / far_free | `0x7ffc40` / 960 | 同（未变） |
| mkv13 | 626 literals / 0 unresolved | 同 |
| verify_v13 | PASS | **PASS** |
| host 22 例 ×2（快照 + main） | 22/22 deterministic | **22/22 deterministic** |

- 构建日志：`work/v493-{build-work,main-build,verify,main-verify}.log`；host 日志/报告：`work/v493-host-regression/REPORT.md`、`work/v493-main-host-regression/REPORT.md`（`cases: 22; PASS 22/22; two-run deterministic: True`）。
- 数据包未改：`NOVAZH2.BIN` 270,668 B `bc7df836…` / `NOVALUTS.BIN` 159,272 B `e307c3d5…` / `NOVALUTS.IDX` 1,448 B `e48a9b4b…`。
- 说明：删除两条菜单行 + 死回调使 `.text` 减少 744 B（其中 576 B 是 gcap 余量来源）。

### 3.2 照片页截图（host sim，key 导航 `M0 R b3 D b3 R b3 S b50`，卡 `work/sim/card`）

- 写前/v4.92：`work/v493-photo-menu-test/v493-photo-page-before-v4.92.png` —— 照片页 1/10，顶部“照片风格”下两条：
  - “照片风格中的 Cinelike D / V” = 关
  - “照片风格中的 L.Monochrome D” = 关
- v4.93：`work/v493-photo-menu-test/v493-photo-page-after-v4.93.png` —— 照片页 **1/8**，第一行直接是“照片细节 / 降噪强度”，没有“照片风格”分组及两条开关。
- 截图仅用于主机仿真；真机显示观感需用户确认。

### 3.3 旧 CFG / PRESET_CFG / 保存行为（插桩的 host sim 副本；诊断用 printf 不进发布源码）

`work/v493-photo-menu-test/probe-*.txt`、`save-key-drop.txt`；探针日志摘要：

- **旧 CFG 两开关都为 0，且有 Live LUT**（`look=0,lut=78,lmonod=0,cinelike=0`，`SIM_BOOT_APPLY=1`）：
  `SIM p_cinelike(1)`；`styles: cinelike=1 lmonod=1`；`LMONOD call cfg.lmonod=1`。→ 旧 0 被忽略，Cinelike 原生调用发生，L.Monochrome D 行安装在既有 fine-active 路径上被调用。
- **旧 CFG 两开关都为 0，无胶片/LUT**（`look=0,lut=0`）：`SIM p_cinelike(1)`；`styles: cinelike=1 lmonod=1`；没有 `LMONOD call`（`fine_active()` 为假，既有门控；与旧开关一致）。
- **无 NOVA.CFG 的全新卡**（`NOVA.CFG` 删除，走 `PRESET_CFG`）：`styles: cinelike=1 lmonod=1`、`SIM p_cinelike(1)`。
- **保存时旧键消失**：旧 CFG（120 行，含 `lmonod=0`,`cinelike=0`）启动后在照片页把 `nr_mode` 改为 2，再关闭菜单触发自动保存（`NOVA_CARD_RW=1`）：写出的 `NOVA.CFG` **118 行**、结尾 `end`、`nr_mode=2`，`cinelike` / `lmonod` 两键均不存在；`NOVA.NEW` 已被写后清理。说明：旧卡在 v4.93 上保存一次后，CFG 只剩 118 行；此前读入时这两个旧 0 被忽略并默认 1/1。
- 诊断方式：复制 `work/v493-host-regression/tree` 到 `work/v493-photo-menu-test/probe-tree`，在 `host/sim.c` 增加 `styles:` / `p_cinelike` 打印、在 `src/feat.c` 的 `mg_lmonod_install()` 调用处加打印；用 `run_sharpness_sim.build_sim()` 编译到 `probe-build/sim.exe`。发布源码无这些 printf。

### 3.4 未验证 / 遗留

- **未真机**：需用户上机确认 ① 照片页不再有这两条，只剩 1/8 页；② 相机 Photo Style 菜单仍有 Cinelike D/V（默认 on）；③ Live LUT 下 L.Monochrome D 行仍生效。v4.91 的直进 Peek 预热、v4.92 的胶囊双名也无新的真机确认。
- 旧 `emu.py` 的交互步骤仍引用两个已删除菜单标签（`sel('L.Monochrome D in Photo Style')`、`sel('Cinelike D / V in Photo Style')`）；该 emu 需固件解密转储、本轮未运行未改。`test/boot/emu_cfgrt.py` 中 `cinelike` 的 R1 检查也因键被删而不再枚举。host 回归（22 例）不是 emu。
- F1/F2/F3、R3 等 task-18 既有项未修；gcap 现有 9,152（余量 960）；4K150/200 禁试，无 4K24 125M，4K30 125M 机身回放未确认。

## 4. 写卡与发布

- 写卡：**DD20-814C**（G:）2026-12-28 21:08 +08:00，写前 v4.92；备份 `card-backup-G-DD20814C-v493-before-20261228/`（24 根 = v4.92，含写前 `NOVA.CFG` 与 `NOVA.NEW`）。
- 写前 `NOVA13.BIN` `f82ee7de…`；根 24 / 非根 112；`NOVA.CFG` 2,027 B `025b833e…`（`lmonod=0,cinelike=1`）；`NOVA.NEW` 2,027 B `21fdaef5…`（`lmonod=1,cinelike=1`，仅此键不同）；`NOVA.RUN` ready。用户新增的媒体与 `NOVA.NEW` 均原样保留。
- 写入：`NOVA13.BIN` 583,012 B `0276f4dc…` + 两清单（SHA1SUMS 531 B / SHA256SUMS 771 B）；只改 3 个根文件；清单 10/10；写后根 24 / 非根 112、CFG/NEW 未动、无 tmp、`after.json verification_ok=true`。详见 `work/v493-card-write-G-DD20814C/WRITE-RECORD.md`、`before.json`、`after.json`。
- 发布包：`work/v493-release/NOVA-b527-v4.93-发布包-20261228/` + 外层 `work/NOVA-b527-v4.93-发布包-20261228.zip`（卡内文件 21 个；含本报告与两张照片页前后截图）。
- 3F66-CBCA 未挂载，仍 v4.90。
