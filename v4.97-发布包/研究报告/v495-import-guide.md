# v4.95 — 导入说明改成小白能照做的 7 行

## 1. 用户要求

上一轮用户说“我还是没看懂这个导入说明，3Dlut是什么，中文名应该怎么导入”，随后要求：

> “修改一下导入说明，要小白也能看懂怎么导入”

- 起始基线：main **`de225ea`**（v4.94）。v4.94 的说明页是 4 行压缩格式术语（3D LUT 格式、`LUT_3D_SIZE`、机内 9×9×9、NAMES.TXT 示例），对不知道 3D LUT 的用户过于省略。
- 本轮**只改导入说明/相关帮助文案与中文包**，不改导入、LUT、录制等功能逻辑。

## 2. 改动（main `29fc310`，v4.95；2 文件 +30/−31）

- `src/menu.c`（+16/−15）：
  - `import_guide_lines[]` 从 4 行改为 **7 行**，中文/英文对应：
    1. `3D LUT = colour filter: .CUB changes photo colours; 3D only.`
       `3D LUT = 调色滤镜：.CUB 文件改变画面颜色；只支持 3D 表。`
    2. `1) Copy .CUB to the card's LUTS folder, e.g. CP200.CUB.`
       `1) 把 .CUB 复制到卡的 LUTS 文件夹，例如 CP200.CUB。`
    3. `File name: 1-8 letters/digits; not .cube.`
       `文件名：1-8 位英文/数字；不是 .cube。`
    4. `2) Tap Import card LUTs, then "Yes, continue".`
       `2) 在本页点“导入卡上 LUT”，再点“是，继续”。`
    5. `3) Wait; tap the new LUT below. Source .CUB is deleted - back up first!`
       `3) 转完后在下面列表点新 LUT 就能用。原 .CUB 会删除，先备份！`
    6. `Chinese name: open LUTS\NAMES.TXT in Notepad, add CP200=YourName, save, restart.`
       `中文名：用记事本打开 LUTS\NAMES.TXT，加一行 CP200=中文名，保存重启。`
    7. `Left of "=" is the LUT name (CP200), not LUT13.`
       `等号左边写 LUT 英文名（如 CP200），不是 LUT13 槽位号。`
  - 绘制：7 行均用 `F_SM`、`C_TEXT`（不是前两行亮后两行暗），固定 `y + 30 + i * 44`，单行 `g_textb_fit`，不依赖 `ui_wrap`；`cn_warm(..., 7)`。页面高度 352，最后一行 y+294，已由 host 截图确认 7 行完整、不截断、不重叠。
  - 说明页的打开方式不变：实时 LUT 整页顶栏“导入说明 / Import guide”按钮（触控命中 326..478 × 4..64），左上返回 / Fn2 关闭；紧凑 Peek 仍不显示。
  - **共享字符串的转换页也同步改文案**：`cube_conv_draw()` 里原来的 `File name`、`Chinese names`、`3D LUT: LUT_3D_SIZE...`、`Tap Import...` 四处使用上述新句子；删除了转换页的 `Hardware LUT is always 9x9x9; no 33x33x33 table is stored.` 技术提示（小白看不懂，且释放字库空间）。转换逻辑、文件名校验、`LUT_3D_SIZE 2-65` 错误诊断本身未改。
  - 没有新增按钮、没有改顶部按钮位置、没有改 `pages.c` 或 LUT/录制/诊断逻辑。
- `cn/lang/zh.txt`（+14/−16）：
  - 用 7 对新的 `英文 key = 中文译文` 替换 v4.94 的 4 条指南 key（`File name...`、`3D LUT:...`、`Tap Import...`、`Chinese names...`）；另删除转换页的 `Hardware LUT...` 译文。保留 `Import guide = 导入说明`。
  - 中文名那句明确写“用记事本打开 LUTS\NAMES.TXT，加一行 CP200=中文名，保存重启”，并单独一行强调“等号左边是 LUT 英文名（CP200），不是 LUT13 槽位号”。
  - 指南标题/按钮仍走 `Import guide`。

## 3. 内存/字库门禁（首轮不过 → 调整后通过）

- 第一次 7 行初稿：`gcap 7,936 < 8,192`（差 256 B），`NOVA13 583,876 B`，原因是新 English key 加长、中文译文池增加，并新增 3 个 guide 字符串。user-facing 的 3D LUT 解释、`.cube` 提醒、中文名写法都必须保留，所以改为：
  1. 删除转换页冗余的“硬件固定 9×9×9”提示（上、下两个分支各一处）及其译文；
  2. 压缩重复词（如 `gives your shot a new colour look` → `changes photo colours`、`the card's`、去掉“回到/文件”等）。
- 最终门禁（verify_v13.py 严格校验，tree `work/v495-opt` 与 main 合并后均验证）：
  - `NOVA13.BIN` **583,740 B**，SHA1 **`d2ab5d697ca4cb7401bbd17c343fd2c6be81285f`**，SHA256 **`efdb20580c758cf959390f85d3e9908c1b3401692bf8d8f4ca7748dc638d6eac`**
  - `_end 0x902004`，free **34,812 B**（≥30,000），gcap **8,256 B**（≥8,192），far_end `0x7ffc40`
  - `NOVAZH2.BIN` **271,692 B**，SHA1 **`6540f4d1611addb0e9bb567d0a1064f3486d5c99`**，791 strings / 607 chars（SHA256 `18df6a68…`）
  - `NOVAZH.BIN` **753,596 B**，SHA1 **`a1949901a80a52d317422cd67d603509822f9f75`**
  - verify **RESULT: PASS**；mkv13 626/0 unresolved；host 回归 22/22 PASS、两轮 deterministic True。
- 改动统计：2 files，+30/−31（menu.c +16/−15、zh.txt +14/−16）。

## 4. 界面验证（host sim，非真机）

- 工具：`work/v495-host-regression/{tree,sim.exe}`（由 `run_sharpness_sim.py` 对 `work/v495-src-snapshot` 构建与运行）、测试卡 `work/v495-guide-test/card/`（在 v4.94 测试卡基础上换成 v4.95 的 `NOVAZH.BIN`/`NOVAZH2.BIN`）、环境 `NOVA_CARD_DIR=<test-card> NOVA_CARD_RW=0 SIM_BOOT_APPLY=1 SIM_DEBUG=1`。
- 指南：`M1 R S b40 @lut-page p400,32 b2 u400,32 b30 @guide-open p40,30 b2 u40,30 b30 @guide-back`；截图：
  - `work/v495-guide-test/shots/lut-page.png`：实时 LUT 顶栏仍有“导入说明”按钮。
  - `work/v495-guide-test/shots/guide-open.png`：7 行全部完整显示（含“用记事本打开 LUTS\NAMES.TXT”一行）；没有截断/重叠。
  - `work/v495-guide-test/shots/guide-back.png`：点左上返回回到实时 LUT。
- 转换页（共享文案）：先用临时 fakecube-tree：把 `feat_cube_count` 置 1、让 `feat_cube_batch_start` 在无真实 .CUB 枚举时也返回 1 以停留在页面上（**仅测试副本**，不在发布源码中）。截图 `work/v495-guide-test/shots/converter2.png`：新共享文案完整、不截断，页面无重叠；技术提示已移除。
- 说明：host `fs_find` 是 stub，不能真实枚举 .CUB；上述 fakecube 只用于显示确认弹窗/转换页，不证明导入文件系统路径或相机行为。**v4.95 未真机。**

## 5. 写卡（已写入 3F66-CBCA v4.95）

- 本轮开始 G: 曾在：**3F66-CBCA** v4.94（根 31，LUT01..13、无 LUT14；`LUTS\NAMES.TXT` 当时 681 B；`NOVA.CFG` 2,921 B `5070cd87…`）。开发/验证期间 G: 曾被拔出，完成构建时无移动盘；**随后卡重新插回，23:15:10 已写入 v4.95**（23:14–23:17 含前后全卡哈希）。卡上现在 v4.95；DD20-814C 未被操作，仍 v4.93。
- 写前（23:14）：根 **31** / 非根 **112**；`NOVA13 583,572 B 2e298371…`（v4.94）、`NOVAZH2 271,926 B ae66b1ca…`、`NOVAZH 756,006 B df682993…`；用户新增 `LUTS\Blue night.CUB` **961,040 B `6e103f06…`**（33³ 源文件），`LUTS\NAMES.TXT` **701 B `2598c627…`**（含 `GoldAutumn=金秋`、`Blue night＝青橙`）；`NOVA.CFG` 2,921 B `5070cd87…`（`cfgreg=6, look=0, lut=0, lmonod=0, cinelike=0, grain=0, still_sharp=3, texture=1, img_ver=2, theme=10`）；两清单 10/10（`902d8c07…` / `6319187f…`）。无 tmp/DBG，RUN=ready。
- 只更新 5 个根文件：`NOVA13.BIN` **583,740 B `d2ab5d697ca4cb7401bbd17c343fd2c6be81285f` / SHA256 `efdb20580c758cf959390f85d3e9908c1b3401692bf8d8f4ca7748dc638d6eac`**、`NOVAZH2.BIN` **271,692 B `6540f4d1611addb0e9bb567d0a1064f3486d5c99`**、`NOVAZH.BIN` **753,596 B `a1949901a80a52d317422cd67d603509822f9f75`**、`SHA1SUMS.TXT` **541 B `ec9bb849…`**、`SHA256SUMS.txt` **781 B `7450df65…`**（CRLF 保留，10/10）。NOVA13/NOVAZH/NOVAZH2 独立回读 = `work/v495-candidate/`。
- 备份：**`card-backup-G-3F66CBCA-v495-before-20261228/`**（**31 个根文件 + 整个 LUTS 文件夹**，含 NAMES.TXT 与 Blue night.CUB，均校对 SHA1）。写后根 **31** / 非根 **112**；仅 5 个根文件改变；`NOVA.CFG`、`NOVA.RUN`、`LUTS\NAMES.TXT`、`LUTS\Blue night.CUB` 与备份逐字节一致，LUT01..13 与媒体未动；无 tmp/DBG；`after.json verification_ok=true errors=[] changed_nonroot=[]`。记录 `work/v495-card-write-G-3F66CBCA/{WRITE-RECORD.md,before.json,after.json,write-card.log}`；脚本 `work/film-repro/write_card_v495_G_3F66CBCA.py`。
- **Blue night.CUB 未被改名/转换**；`NAMES.TXT` 的 `Blue night＝青橙` 使用全角等号且名字含空格，按固件规则不会被识别（文件名须 1-8 位英文/数字的 `.CUB`，等号须半角 `=`）；按用户要求本轮只改固件说明，未动这些文件。指南新增的“文件名 1-8 位英文/数字 / 不是 .cube / 等号左边写法”正好对应这类问题。
- 发布包：`work/v495-release/NOVA-b527-v4.95-发布包-20261228/`（含写入后状态、v495 报告与预览）；源码 main @ `29fc310`。

## 6. 风险与遗留

- 指南只改文字/排版，不改变导入功能、文件名校验或转换；从 4 行变 7 行只影响显示。
- 去掉了页面上的 `LUT_3D_SIZE 2-65` / `33x33x33 recommended` / `机内 9x9x9` 说明：真正的尺寸约束仍在 `cube_reason()` 的错误诊断里（“size must be 2..65”等），但**指南本身不再解释格式数值**；这是为了小白可读性和 gcap 的取舍，写入 ADR-030。
- 4K150/200 仍禁试；无 4K24 125M；4K30 125M 机身回放未确认。F1/F2/F3、R3 等既有项未修。
- **v4.95 未真机；已写 3F66-CBCA 23:15**。真机请确认：实时 LUT 顶栏“导入说明”→ 7 行指南完整可读；返回有效；中文名行与实际 `LUTS\NAMES.TXT` 一致。
