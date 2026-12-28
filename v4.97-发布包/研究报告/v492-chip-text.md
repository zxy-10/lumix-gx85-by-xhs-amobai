# v4.92 — 状态胶囊：胶片 + Live LUT 同时使用时两个名字都显示（2026-12-28 17:58）

## 1. 用户要求与复现

- 用户：**“lut和胶片同时使用时，胶囊应该要同时显示”**。
- 复现（v4.91 host，`work/v492-chip-test/card`：把 `work/sim/card-dbg-user` 的 `look` 改成 5（Portrait 400 NC），`lut=78`（Movie，中文 `电影`），`SIM_BOOT_APPLY=1`，`NOVA_CARD_RW=0`）：
  - v4.91 截图 `work/v492-chip-test/both-long.png`：胶囊只显示 `LUT 电影`（旧截图英文为 `LUT Movie`），**胶片名 Portrait 400 NC 被丢掉**。
- 根因（`src/feat.c` `feat_draw_chip` 旧 b179 逻辑）：胶囊文字区 144 px，先用 F_SMALL，再 F_XS；若 F_XS 仍放不下，就循环 `chip_after_sep(s)` 只保留第一个 ` · ` 之后的 LUT 名。`Portrait 400 NC · LUT 电影` 在 F_XS 宽 156 px > 144 → 丢掉胶片段。
- 短名组合（如 `Cine 500T · LUT Movie`）本来就在 144 px 内，能够显示两个名字（`work/v490-hud-test/realflow490.png`），所以用户看到的是“有时两个、换成较长名就只剩一个”的行为。

## 2. 修复（main `1361bcd`，v4.92，3 文件 +25/−19）

### `src/feat.c` `feat_chip_text()`

- 保留原有 `show_look` / `show_lut` 合成逻辑（短组合保持原字符串完全不变）。
- 新增：`show_look && show_lut && g_textb_w(&F_XS, b, 0) > 144` 时：
  1. 胶片段 `fbuf` = `look_get(cfg.look)->name`（若 tone+fine 同时启用，加 `tr(" +tone")`）；
  2. LUT 名 `ln = feat_lut_display_name(cfg.lut - 1)`，`lt = tr(ln)`（中文时 `Movie → 电影`）；
  3. 144 − ` · ` − `LUT ` 的宽度 = 名字可用的 `room`（本机 110 px）；
  4. 分配：`f = min(fw, room/2)`，`l = room - f`；若 `l > lw`（LUT 更短）则 `l = lw; f = room - l` —— 各占一半，短的让出宽度给长的；
  5. `fs = g_fit(&F_XS, tr(fbuf), 0, f, ff, sizeof ff)`；`ls = g_fit(&F_XS, lt, 0, l, lf, sizeof lf)`；各自 UTF-8 安全截断加 `…`；
  6. `b = ff + " · " + tr("LUT ") + lf`。
- 两个名字永远保留；不修改 cfg / 应用逻辑 / 文字颜色 / 胶囊尺寸。

### `src/gfx.c` / `src/gfx.h`

- 把原 `static const char *fit(...)` 导出为 **`const char *g_fit(const font *f, const char *s, int track, int maxw, char *buf, int n)`**（与 `g_textb_fit` 同一截断实现；`g_textb_fit`/`g_textb_cfit` 调用改名，行为不变）。
- 注意：`g_fit` 按 **原字符串** 的 `raw_w` 量宽；`g_textb_w` 会先 `tr()`。v4.92 初版曾把未翻译的 `Movie`（raw 宽大于中文 `电影` 26px）传给 `g_fit`，结果按预算 26px 截成 `M…`；修正为先 `lt = tr(ln)` 并 `g_fit(&F_XS, lt, …)`，同时胶片段也传 `tr(fbuf)`。截图确认中文 `电影` 完整显示。

### `src/feat.c` `feat_draw_chip()`

- 删除 `chip_after_sep()` 函数与“只保留 ` · ` 之后部分”的 while 循环；`if (g_textb_w(&F_SMALL, s, 0) > avail) f = &F_XS;` 后交给既有 `g_textb_fit` 收尾。
- **副作用（已知）**：其它超宽单行 chip（如 `Synchro Scan … · 胶片名`）不再优先保留尾部，而是从末尾省略；3F66 当前 `sscan=0`，常规 film+LUT 在 `feat_chip_text` 已两段截断，不受影响。
- 删掉的函数/循环也是把代码空间从初版 −640 B 拉回门禁内的关键；最终 gcap 8,192（正好门限，余量 0）。

## 3. 截图 / host 验证

- 测试卡：`work/v492-chip-test/card`（look=5, lut=78, CN 激活）；同 `work/v492-host-regression/tree` + `sim.exe`；命令 `B b30 @name`（关闭启动时的 NOVA 菜单，回拍摄画面）。
- **v4.91**（未修）：`work/v492-chip-test/both-long.png` → `LUT Movie`（旧） / `LUT 电影`；胶片名不见。
- **v4.92**（最终）：`work/v492-chip-test/both-long-v492c.png` / `-zoom.png` → **`Portrait 400… · LUT 电影`**（两个名字都在；胶片段用省略号，LUT 全名）。
- 第一版 v4.92（比例分配，未翻译宽度）`both-long-v492b.png` 显示 `Portrait 400… · LUT M…`，说明只看 `LUT M…` 还不理想 → 改为半宽+让余宽、`tr()` 后量宽；最终为 `Portrait 400… · LUT 电影`。
- 短名 `Cine 500T · LUT Movie`：full width ≤144 → `if` 不进入，字符串与绘制都保持 v4.91 完全一致。
- Host 回归：`work/v492-host-regression/REPORT.md`（快照）与 `work/v492-main-host-regression/REPORT.md`（main）均 **22/22 PASS，two-run deterministic True**。原有 22 例不检查胶囊文本，因此这是“不回归”而非该项的自动断言；该项用上面截图验证。

## 4. 构建 / 门禁

- main `1361bcd`（`feat/v492-opt` 快进；父 `d5143b6` v4.91）；`git status --short` clean。
- 改动：`src/feat.c`（+21/−16）、`src/gfx.c`（+3/−3）、`src/gfx.h`（+1）；`git diff d5143b6..1361bcd --stat` = 3 files changed, 25 insertions(+), 19 deletions(-)。
- `NOVA13.BIN` **583,756 B / SHA1 `f82ee7de45bd2fb5a517d4e52a185ca914919de7` / SHA256 `0f25a98cdaa0affa3e1311dfd93907180c12483e5f695b7206e5d2159ee6eb69`**。
- `work/v492-verify.log` / `work/v492-main-verify.log`：**RESULT PASS**；`_end 0x902104`，free **34,556**，gcap **8,192**，far_end `0x7ffc40`；NOVAZH2 3630/3630 字形；mkv13 626/0 unresolved。
- 数据包与 v4.91 相同：NOVAZH2 `bc7df836…`；NOVALUTS `e307c3d5…`；IDX `e48a9b4b…`。
- 内存:free 34,556 − v4.91 34,940 = −384 B；gcap −384 B（8,576→8,192）。**余量 0**，后续若再加代码必须先缩。

## 5. 写卡与发布

- 17:58 G: **DD20-814C**（写前 v4.91 `fa940285…`；根 23 / 非根 105 / CFG `223911a7…` 未动；写前 v4.91 备份 `card-backup-G-DD20814C-v492-before-20261228/` 23 根）→ v4.92；只改 NOVA13+两清单，清单 10/10，`after.json verification_ok=true`。记录 `work/v492-card-write-G-DD20814C/WRITE-RECORD.md`；脚本 `work/film-repro/write_card_v492_G_DD20814C.py`。
- 3F66-CBCA 未挂载，仍 v4.90。
- 发布包 `work/v492-release/NOVA-b527-v4.92-发布包-20261228/` + `work/NOVA-b527-v4.92-发布包-20261228.zip`（详见该包 README/发布说明；56 文件结构沿用 v4.91 包，含本报告与胶囊前后截图）。
- **未真机**；待用户确认同时开胶片+LUT 时胶囊两个名字都在，并复测 v4.91 的长按 Fn2/PLAY Peek 快速切换。

## 6. 备注

- 本轮未修 F1/F2/F3（见 `final-v490-review.md`）、R3 等 task-18 遗留。
- 4K150/200 禁试；无 4K24 125M；4K30 125M 机身回放未确认。
