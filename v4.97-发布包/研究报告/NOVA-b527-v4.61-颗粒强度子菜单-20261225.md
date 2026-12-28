# NOVA v4.61 — 「颗粒影调」「彩色颗粒」收进「颗粒强度」子菜单（2026-12-25）

## 改动

- **根页（微调 / 颗粒与效果）**：原来的三行
  - `颗粒强度`（Grain photos）、`彩色颗粒`（Colour grain）、`颗粒影调`（Grain tone）
  现在只剩一行 **「颗粒强度」**（`IT_SUB`，行尾仍显示当前强度，如 `低`，带 `>` 箭头）；点开进入子菜单。
- **子菜单页「颗粒强度」**（1/3 行，3 行）：
  1. **强度**（Strength）— 关 / 低 / 标准 / 高（= 原颗粒强度，`cfg.grain`）
  2. **颗粒影调**（Grain tone）— 正片 / 负片（`g9g_cfg_amp_neg`）
  3. **彩色颗粒**（Colour grain）— 关 / 开（`g9g_cfg_chroma`）
- 三行仍用原来的 `grain_changed` 延迟应用（按原逻辑 800ms 静默/离开菜单提交）；返回、离开菜单照旧自动保存。**配置键没变**（`grain`、`grain_neg`、`grain_chroma`）→ 你卡上现有设置原样保留，无需迁移。
- 新翻译：`Grain strength`=颗粒强度、根行帮助「颗粒强度、颗粒影调与彩色颗粒（仅照片）」、强度行帮助「照片颗粒强度：关 / 低 / 标准 / 高。需加载胶片或 Live LUT 后生效」；NOVAZH2 重建：784 条/606 字、271,082 B、SHA1 `0bc5474306e1980b75fd79b7d04addf317dd7b5c`；旧 782 条无改动；zh_verify 0 不符。
- 顺手修了一个潜在显示 bug：`inf_grain` 对 `cfg.grain=4` 的旧异常值按老选择行规则夹到 `High`（原本会显示成 Off）。

## 模拟器验证（PC 模拟器，用你 3F66CBCA 卡 CFG 的副本）

`work/sim/card-v461-user` 复制了你卡上当前的 `NOVA.CFG`（`look=4 theme=2 grain=1 grain_neg=1 grain_chroma=0 date_stamp=1`）；用 `sim.exe` 走真实按键：

1. 微调页：只剩一行 **颗粒强度**，右侧值 **低**（= `grain=1`）；HDF/日期水印/日期颜色/日期格式/电影卷光晕/色阶调节 行原样；1/8。
2. 按 SET 进入 **颗粒强度** 子页：1/3，行：强度 **低**、颗粒影调 **负片**、彩色颗粒 **关** —— 与 CFG 的 `grain=1 / grain_neg=1 / grain_chroma=0` 完全对应；强度与颗粒影调带“已修改”圆点，彩色颗粒（默认关）无点。
3. 子页内 D→R（颗粒影调 正片）、D→R（彩色颗粒 开）：值/帮助即时更新，指示 3/3；返回根页正常。
4. 验证 `skip_in_finetune` 不会误伤：它只隐藏根页里标签为 `Strength` 的胶片强度行；子页不被过滤，子页的「强度」行正常显示；根行 `Grain strength` 也不被隐藏（模拟器实拍确认）。
5. 根行 `info` 值、帮助换行、子页标题「颗粒强度」、1/3 与 3/3、图标/圆点均正常（见预览）。

## 构建（v4.61，双版本 0 warnings）

- `NOVA13.BIN` **578,268 B** SHA1 `ac74ef6b34a490019494b2ff53013004bfd140b2`
- `NOVA12.BIN` **577,940 B** SHA1 `f96b3b19584f7981126dcd71f4a9d04c482f9ba0`
- `NOVAZH2.BIN` **271,082 B** SHA1 `0bc5474306e1980b75fd79b7d04addf317dd7b5c`
- `GX80LDR.BIN` 2,040 B `ab58e8ee…`（不变）；free RAM 40,188 / 40,508 B；mkv13 0 unresolved；sim `bin-v461` 编译通过

## 已写卡（G: 3F66CBCA，32GB FAT32）

- 卡上原 v4.60（NOVA13 3ac47afc…、NOVA12 431b5f5b…、NOVAZH2 f73e180f…）→ 已写 v4.61 上述哈希
- 清单 12 项（含旧 NOVAZH.BIN）重算：SHA1 12/12、SHA256 12/12 全过
- `NOVA.CFG` **原样未动**：`look=4 theme=2 grain=1 grain_neg=1 grain_chroma=0 date_stamp=1 date_col=0 date_fmt=0 vq=1 …`；DCIM 4 个媒体未动（名字/大小/时间一致）
- 写前备份：`card-backup-G-3F66CBCA-before-v461-20261225/`（31 个根文件）
- **DD20814C（64GB）现在没插，仍是 v4.60，未动**；要更新它请插上后说一声（64GB 首次启动复位老问题仍未修，仍可能首开复位一次）。

## 预览

`NOVA-v4.61-颗粒强度子菜单预览/NOVA-v4.61-颗粒强度子菜单-预览.png`（三张：微调页入口 / 子菜单 / 改值后）
