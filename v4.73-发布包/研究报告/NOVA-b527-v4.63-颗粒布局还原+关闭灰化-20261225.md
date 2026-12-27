# NOVA v4.63 — 颗粒布局改回原样（无子菜单/折叠组）+ 颗粒关闭时影调/彩色颗粒灰化不可改（2026-12-25）

## 改动

### 1. 布局改回原来的三行
- 微调页根页恢复（顺序同原版）：**颗粒强度**（Grain photos）/ **彩色颗粒**（Colour grain）/ **颗粒影调**（Grain tone），后面接 HDF、日期等。
- 删除 v4.62 的 `IT_FOLD` 折叠组与摘要、`inf_grain_fold`/`fold_grain`、`Strength` 子行；也删除 v4.61 的子页面方案。无子菜单、无折叠。
- 标签/帮助/配置键沿用原版：`grain` / `grain_chroma` / `grain_neg`；**上一版的「正片/负片效果调换」保留**（正片=高光加权、负片=暗部/中间调；`KV = amp_neg ? KV_N : KV_I` 不变）。

### 2. 颗粒效果关闭时：影调、彩色颗粒灰掉且不可选
- `menu.c` 的 `item_blocked()` 新增（v4.63）：
  ```c
  else if ((s_has(it->label, "grain tone") || s_has(it->label, "colour grain")) && cfg.grain == 0) w = "Grain is off";
  ```
- 当 **颗粒强度 = 关（`cfg.grain == 0`）**：
  - 彩色颗粒、颗粒影调 两行标签/图标变灰，右侧不显示各自当前值而显示 **「颗粒已关闭」**；
  - 光标可以移上去（沿用 Halation 等现有 blocked 行规则），但按 左/右/SET 更改会被 `activate`/`change` 拦截，弹 toast **「颗粒已关闭」**，选项值不变；
  - 颗粒强度行仍可选回 低/标准/高；一旦大于 0，两行立即恢复可选、显示各自的值。
- 翻译新增 `Grain is off` = `颗粒已关闭`（与已有 `Halation is off`=光晕已关闭 一致）；同时清理了 v4.61/62 留下的未用翻译（Grain strength/折叠帮助/强度帮助）。`NOVAZH2` 重建：786 条、606 字、270,930 B、SHA1 `786f6f81a22f97f61a3ac713935516e33ff3757b`；旧 785 条无改动；zh_verify 0 不符。
- 说明：判定用 `cfg.grain == 0`（即「颗粒强度」选项=关）。没有胶片/LUT 时颗粒实际也不生效，但此时不灰化，允许预先设置影调/彩色颗粒；如需按“实际生效”灰化可再改。

## 模拟器验证（用你卡 CFG 副本）

- **强度=低**（card-v463-on：`grain=1 grain_neg=1 grain_chroma=0`）：三行原布局恢复；`颗粒强度 低`、`彩色颗粒 关`、`颗粒影调 负片`，后接 HDF/日期…，1/10，均可选可改。
- **把颗粒强度按左键调到关**（grain 1→0）：截图中 彩色颗粒、颗粒影调 立即变灰，行尾显示「颗粒已关闭」；强度行仍正常显示「关」。1/10。
- **在灰色行按右键**（彩色颗粒 / 颗粒影调）：弹「颗粒已关闭」，值保持（彩色颗粒 关 / 颗粒影调 负片），未弹出选择器、未改值。
- 重新选回 低/标准/高 后两行恢复可选（逻辑为同一条件即时判断，无缓存）。
- 预览：`NOVA-v4.63-颗粒布局还原+关闭灰化预览/NOVA-v4.63-颗粒布局还原+关闭灰化-预览.png`（三张：低强度原布局 / 关后灰化 / 按更改被拦）。

## 构建（v4.63，双版本 0 warnings）

- `NOVA13.BIN` **578,088 B** SHA1 `6c9eb842c15141c4ecfe7bad76a992ddaca51a9c`
- `NOVA12.BIN` **577,760 B** SHA1 `6f67be63e35ae35f2bf316c958fd3e1c9edf1dfc`
- `NOVAZH2.BIN` **270,930 B** SHA1 `786f6f81a22f97f61a3ac713935516e33ff3757b`
- `GX80LDR.BIN` 2,040 B `ab58e8ee…`（不变）；free RAM 40,444 / 40,764 B；mkv13 0 unresolved；sim `bin-v463` 编译通过

## 已写卡（G: 3F66CBCA，32GB FAT32）

- 卡上 v4.62 → 已写 v4.63 上述哈希；清单 12 项 SHA1/SHA256 全过
- `NOVA.CFG` 原样未动（`look=4 theme=2 grain=0 grain_neg=0 grain_chroma=0 date_stamp=1 date_col=0 date_fmt=0 vq=1…`）；DCIM 5 个 JPG 未动
- 写前备份：`card-backup-G-3F66CBCA-before-v463-20261225/`（32 个根文件）
- **DD20814C（64GB）未插、未动**（仍 v4.60）；64GB 首次启动复位老问题仍未修

## 提醒

- 颗粒强度是 **每胶片调校（looktune）** 的一部分：带胶片启动时，CFG 的 `grain` 可能被该胶片自己的 looktune 记录覆盖（模拟器里你的 look=4 记录把 `grain=0` 显示成「低」就是此原因，v4.62 之前就这样）。要让两行变灰，请在微调页把 **颗粒强度** 实际选到 **关**（`cfg.grain==0`）；重启后若胶片 looktune 又给出非 0，两行会随强度恢复可选。这是原有 per-film grain 逻辑，本轮没改。
