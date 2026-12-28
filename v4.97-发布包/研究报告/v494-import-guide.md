# v4.94 — 实时 LUT 页“导入说明”指南 + 导入弹窗改为 `.CUB`

## 1. 用户要求

“修改固件，在实时lut页面顶部加入一个导入说明书，点击可以查看导入lut的方法和文件格式，字数尽量精简，另外点击导入卡上lut时的弹窗也改，应该是.CUB 而不是.cube。”

- 起始基线：main **`aa15e85`**（v4.93）；当时挂载的 3F66-CBCA 已装 v4.90 + 金秋 LUT13 + 新 NOVAZH2。
- 开发/验证期间 G: 曾被拔出（卡在开始修改后不久被用户取走），v4.94 包先按“未写卡”做成；随后用户重新插卡并说“写卡”，**已于 22:44 写入 3F66-CBCA**（见 §5）。DD20-814C 未挂载仍 v4.93。

## 2. 改动（main `de225ea`，v4.94；3 文件 +55/−29）

- `src/menu.c`（+29/−10）：
  - Live LUT 整页顶部、标题与时钟之间新增一个 **“Import guide / 导入说明”** 按钮（`ui_button(330,12,144,40)`，触控命中 `T_LGUIDE` 326..478 × 4..64；仅整页显示，`draw_peek` 的 compact Peek 不受影响）。
  - 点击调用 `menu_import_guide()` → 自定义 app 页（`menu_run_app`，标题 `Import guide` / `导入说明`，左上返回 / Fn2 返回）。页内用 4 条单行简短文字（`F_SM` 16px；固定 y 间距 64）：
    1. `File name: 1-8 letters/digits, e.g. FUJICC.CUB` / `文件名：1-8 位字母/数字，如 FUJICC.CUB`
    2. `3D LUT: LUT_3D_SIZE 2-65 (33x33x33 recommended); camera 9x9x9; no 1D/shaper.` / `3D LUT：LUT_3D_SIZE 2-65（推荐 33x33x33）；机内 9x9x9；不支持 1D/shaper。`
    3. `Tap Import card LUTs. Source .CUB is deleted - back up first.` / `点“导入卡上 LUT”转换；源 .CUB 会删除，请先备份。`
    4. `Chinese names: \\LUTS\\NAMES.TXT, one per line, e.g. FUJICC=富士CC` / `中文名：\\LUTS\\NAMES.TXT，每行一个，如 FUJICC=富士CC`
    - 第 1、4 条复用转换页已有字符串；第 2、3 条把原来转换页的两句长文案（33x33x33... / Sources converted...）改短并改成 `.CUB`；转换页/指南共用。页面使用 `g_textb_fit` 单行绘制（不依赖 `ui_wrap` 的按 band 返回值，避免跨 band 的换行计数错误——曾用 ui_wrap 动态排版，host 截图发现下两行错位后改掉）。
    - `warm_page(SC_LUT)` 的 F_MDB 预暖列表加入 `Import guide`；`menu_import_guide` 打开前 `cn_warm(&F_SM, import_guide_lines, 4)`。
  - **`.cube` → `.CUB`**（导入流程与卡 LUT 帮助文字）：
    - `cube_import_confirm` 帮助（点击“导入卡上 LUT”后的确认弹窗）：“Convert all .CUB files in \\LUTS? …”；
    - 无文件提示 `No .CUB files in \\LUTS`、`No .CUB in \\LUTS - use 8.3 uppercase names (e.g. FUJICC.CUB)`、页面被禁用提示 `No .CUB files`；
    - 转换结果页两行（共用上面的第 2/3 条 `.CUB` 文案）；
    - 另：`pages.c` 的帮助 `LUT slots, input base, .CUB conversion…`、`Card cube conversion` 帮助、`Delete card LUTs` 帮助也改 `.CUB`。
    - 未改：注释中的 `.cube`、`feat.c` 读 LUT 失败诊断里的“3D .cube”（格式术语，不是导入流程弹窗）。
- `src/pages.c`（+3/−3）：上述卡 LUT 管理帮助三处 `.cube` → `.CUB`。
- `cn/lang/zh.txt`（+23/−16）：
  - 对应改 `.CUB` 的中文译文；
  - 新加 `Import guide = 导入说明`；
  - 为 v4.94 的卡加入之前只存在于隔离副本中的 `GoldAutumn = 金秋`（等价于把 3F66 金秋 LUT 的中文名并入 main；新 NOVAZH2 同时含金秋字形与导入指南）；
  - 第 2/3 条译文按新英文改写。
- 内存影响：首版加入 4 条新英文/中文指南 + 长文案使 gcap 降到 **7,872 < 8,192（FAIL）**；改为复用已有字符串 + 精简转换页两条文案后，NOVA13 从 583,892 降到 583,572，gcap **8,576 PASS**。

## 3. 验证（host sim only；无真机）

- 构建/门禁：NOVA13 **583,572 B / SHA1 `2e29837173cba845e97e26c03e4ca0a55d74c2b7` / SHA256 `6e976c92058598986a6bf454a014944c162c56aac58f4ed0e439114875758a8d`**；`_end 0x901f84`、free **34,940**、gcap **8,576**（≥8,192）、far_end `0x7ffc40`；mkv13 626 literals / **0 unresolved**；`verify_v13` RESULT PASS。
- 中文包（main 源重建）：`NOVAZH.BIN` 756,006 B SHA1 `df682993…`；`NOVAZH2.BIN` **271,926 B** SHA1 `ae66b1ca3eb32e46376644905f5cfce63c28e3d4` / SHA256 `f02ddbdf…`；789 strings / 608 chars / 6 fonts；`zh_verify` 0 mismatch；查表确认 `GoldAutumn→金秋`、`Import guide→导入说明`、新格式行/备份行/弹窗行译文正确。
- host 回归：快照与 main 均 **22/22 PASS，two-run deterministic True**（`work/v494-host-regression`、`work/v494-main-host-regression`）。
- 界面截图（`work/v494-guide-test/shots/`；用 v4.94 host tree + `work/v494-goldautumn-lut/test-card` 副本 + 新 NOVAZH2）：
  - `lut-page-v494.png`：实时 LUT 顶栏 `返回 | 实时 LUT | [导入说明] | 09:41 …`，标题与时钟不重叠。
  - `guide-open2.png`：通过触摸点击 (400,32) 打开的指南页，标题“导入说明”，4 条单行文字全部完整显示；`guide-back2.png`：点击左上返回后回到实时 LUT。
  - `import-no-cub-b.png`：无 .CUB 时点“导入卡上 LUT”，toast 为 `\LUTS 里没有 .CUB（用8.3大写名，如 FUJICC.CUB）`。
  - `import-confirm.png`：**测试用临时副本**把 `feat_cube_count()` 返回 1（不修改发布源码）以打开确认弹窗，标题“导入卡上 LUT?”，正文 `将转换 \LUTS 内全部 .CUB；转换成功的 .CUB 会从卡上删除，请先保留电脑备份。继续？` —— `.CUB` 正确。
  - 说明：host sim 的 `fs_get_volume`/`fs_find` 是 stub（cube_list 返回 0），所以确认弹窗的截图用 fakecube-tree 临时桩；其它截图用真实 host 回归树。
- 未验证：未真机；新指南在真机上的字距/触控手感需确认。注：`ui_button` 的按钮文字 `Import guide` 预暖；英文布局（title "Live LUT" 更短，按钮仍在 330..474）未单独截图。

## 4. 取舍 / 已知

- 指南只有 4 行、无动画，返回依赖顶栏返回胶囊或 Fn2；没有键盘专用快捷键打开它（只能点顶部按钮；界面本身为触控优先）。
- 转换页原来解释“overflow .cube keeps a .GXC cache”的一句随精简被替换，未再显示；功能未变。
- 读 LUT 失败的诊断 `Could not read that LUT (file missing or not a 3D .cube)` 仍用 `.cube` 格式术语（未改，非导入弹窗）。
- 之前 3F66-CBCA 上的金秋 pack（含 GoldAutumn）已合并进 main 的 zh.txt；v4.94 新包同时含金秋+导入指南，v4.93 旧包不再是最新。
- 4K150/200 仍禁试；无 4K24 125M；4K30 125M 机身回放未确认；F1/F2/F3、R3 等既有项未修。

## 5. 写卡（22:44，已写入 3F66-CBCA v4.94）

- 修改/验证期间 G: 曾消失；22:43 卡重新挂载为 **3F66-CBCA**（29.1GB FAT32，v4.90 + 金秋 LUT13 + 用户新增 LUT14 CP200 + 金秋中间 pack）。22:44 写入成功（22:43:56–22:46:40 含前后全卡哈希）。
- 只改 5 个根文件：**NOVA13.BIN 583,572 B `2e298371…`（=候选）**、**NOVAZH2.BIN 271,926 B `ae66b1ca…`**、**NOVAZH.BIN 756,006 B `df682993…`**、`SHA1SUMS.TXT`（541 B `902d8c07…`）、`SHA256SUMS.txt`（781 B `6319187f…`，只更新 NOVA13/NOVAZH2 两行、保留 CRLF/10 项）。
- 写前根 **32**（含 LUT13、LUT14、`NOVA.CFG` 2,921 B `5070cd87…`、`NOVA13 a030c222…`）/ 非根 **111**；`LUTS\NAMES.TXT` 681 B `c6b9c4ff…`（含 GoldAutumn=金秋）未动。备份 **`card-backup-G-3F66CBCA-v494-before-20261228/`**（32 根 + `LUTS\NAMES.TXT`）。
- 写后根 **32** / 非根 **111**；仅 5 个根文件改变，无新增/删除；`NOVA.CFG`、`NOVA.RUN`、`LUT13.GX3`（`a86046f4…`）、`LUT14.GX3`（`f506e849…`，header `CP200`）、`LUTS\NAMES.TXT` 及所有媒体未动；两清单 **10/10**；无 tmp/DBG；独立回读 = `work/v494-candidate`；`after.json verification_ok=true`。
- 记录：`work/v494-card-write-G-3F66CBCA/{WRITE-RECORD.md,before.json,after.json,write-card.log}`；脚本 `work/film-repro/write_card_v494_G_3F66CBCA.py`。
- **上机确认**：重启 → 实时 LUT 顶栏出现“导入说明”；点击 4 行指南；返回；点“导入卡上 LUT”确认弹窗是 `.CUB`；LUT13 金秋 / LUT14 CP200 仍在（CFG 未改：`lut=0,look=0`，需在列表里手动选）。**v4.94 尚未真机**；此前 host 验证结果见 §3。
- 3F66-CBCA 现在 **v4.94**；DD20-814C 未挂载仍 v4.93。
