# v4.96 — 导入说明去掉 3D LUT 那一行；同时修正 Blue night 文件名/NAMES

## 1. 用户要求

- 上一轮结束时，我们说明 `LUTS\Blue night.CUB` 的文件名与 `NAMES.TXT` 的 `Blue night＝青橙` 不符合规则，并问是否直接修正。
- 用户回复：

> “改一下，把lut导入说明也改一下，去掉3dlut那一行”

按此授权同时做两件事：
1. 修正卡上 `Blue night.CUB` / `NAMES.TXT`（见 `work/v496-blue-night-fix/FIX-RECORD.md`）；
2. 修改导入说明，去掉“3D LUT = 调色滤镜……”那一行。

## 2. 导入说明改动（main `8b78484`，v4.96；1 文件 +3/−4）

- `src/menu.c` `import_guide_lines[]` 删除第 1 行：
  - 删除：`3D LUT = colour filter: .CUB changes photo colours; 3D only.` / `3D LUT = 调色滤镜：.CUB 文件改变画面颜色；只支持 3D 表。`
  - 保留 6 行：文件放 LUTS / 文件名规则 / 导入步骤 / 转完与备份 / 中文名记法 / 等号左边不是 LUT13。
- `import_guide_draw()` 改为 6 行、`F_SM`、全亮色、`y + 40 + i * 50`；`cn_warm(..., 6)`；注释更新为 v4.96。空出的高度均匀分布，host 截图确认 6 行完整。
- 该字符串仍被转换页 `cube_conv_draw()` 的技术提示使用（用户只要求去掉说明页那一行）；`zh.txt` 无需改，翻译/字库不变。

## 3. Blue night 文件修正（用户授权）

- `LUTS\Blue night.CUB` → **`LUTS\BLUENITE.CUB`**（同名内容，961,040 B / SHA1 `6e103f0614d84e2beea0eb2d03d7f7acd9f7d310`）；`Blue night` 含空格且超 8.3，`BLUENIGHT` 9 字母也不合法，故用 8 字母 `BLUENITE`。
- `LUTS\NAMES.TXT`：`Blue night＝青橙` → **`BLUENITE=青橙`**（半角 `=`，其余字节不变）；701 B `2598c627…` → 697 B `9f00a009f5ac2426db0de6cb8bd7011c51af1c40`。
- 备份原始两文件到 `work/v496-blue-night-fix/backup/`；未自动导入/转换。
- 详见 `work/v496-blue-night-fix/FIX-RECORD.md`。

## 4. 验证（host sim，非真机）

- 构建：NOVA13 **583,700 B / SHA1 `69c77ab3f893dd0d9f0576f22f08e14c3af824dc` / SHA256 `22deddd4bbac19a6611209b54272cfc2dd313b135c4b2b233d11c5ba2b612298`**；`_end 0x902004`、free 34,812、gcap 8,256、far_end 0x7ffc40；verify PASS；mkv13 626/0。NOVAZH/NOVAZH2 与 v4.95 逐字节相同。
- host 回归 `work/v496-host-regression`：22/22 PASS，两轮 deterministic True。
- 截图 `work/v496-guide-test/shots/{lut-page,guide-open,guide-back}.png`：guide-open 显示 6 行，3D LUT 行已消失；返回正常。
- 卡写入：v4.96 于 23:32 写 3F66-CBCA（仅 NOVA13 + 两清单；NOVAZH/NOVAZH2 未变）；写前根 31 / 非根 113（Blue night 修正后）、CFG 2,903 B `6cea31a8…`、NAMES 697 B `9f00a009…`；备份 `card-backup-G-3F66CBCA-v496-before-20261228/`（31 根 + 整个 LUTS）；`after.json verification_ok=true errors=[] changed_nonroot=[]`。记录 `work/v496-card-write-G-3F66CBCA/`；脚本 `work/film-repro/write_card_v496_G_3F66CBCA.py`。

## 5. 结果与后续

- v4.96 已在卡上；随后用户又要求把“更新固件”页二维码改为 GitHub 仓库，做成 **v4.97**（见 `v497-update-github.md`），最终卡上是 v4.97。
- 未真机；4K150/200 禁试、无 4K24 125M、4K30 125M 回放未确认；F1/F2/F3、R3 等既有项未修。
