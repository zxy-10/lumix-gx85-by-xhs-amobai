# NOVA v4.62 — 颗粒强度改成电影卷光晕式折叠菜单 + 正片/负片效果调换（2026-12-25）

两条一起做了，已写卡（3F66CBCA，32GB）。

## 一、正片 / 负片效果调换（grain tone）

- `g9grain.c` 的幅度表选择从 `amp_neg ? KV_I : KV_N` 改为 **`amp_neg ? KV_N : KV_I`**：
  - **正片 Positive（`grain_neg=0`）→ KV_I**：高光加权（峰值 179/255 ≈ 70% 亮度，mean 高光 90 / 暗部 21）
  - **负片 Negative（`grain_neg=1`）→ KV_N**：暗部/中间调加权（峰值 89/255 ≈ 35% 亮度，mean 暗部 57 / 高光 27）
- 改动前正好相反（正片→KV_N 暗/中，负片→KV_I 高光）——你实测“反了”与代码一致；现在与菜单帮助文字（正片=高光颗粒明显、负片=暗部/中间调）一致。
- 只交换了效果映射；**配置键 `grain_neg`、选项标签、帮助文字均不变**；`ensure_tables`/`feat.c` 的 key 都含 `amp_neg` 位，切换时会重算幅度表与重装 hook，不会用到旧表。你卡上 `grain_neg=0`（正片）保留，现在是高光加权。
- 注释同步更新（`g9grain.c` / `g9grain.h`）。
- host 数值验证（`work/v462-qa/amp_test.c`，直接调用 `amp_table_film`）：
  ```
  Positive (grain_neg=0): peak at brightness 179/255 (70%), mean amp shadows=21 mid=101 highlights=90
  Negative (grain_neg=1): peak at brightness 89/255 (35%), mean amp shadows=57 mid=104 highlights=27
  ```
- 曲线图：`NOVA-v4.62-颗粒强度折叠+影调调换预览/NOVA-v4.62-颗粒影调曲线-调换前vs后.png`

## 二、颗粒强度 = 和「电影卷光晕」一样的折叠菜单

- 不再是独立子页面，改成和 Halation 完全相同的 **`IT_FOLD` 折叠组**：
  - 微调页根行：**颗粒强度**，左侧折叠箭头，右侧摘要：`低 - 负片/关`（强度为关时只显示 `关`；开启时 `强度 - 影调/彩色颗粒`，如 `标准 - 正片/开`）。
  - **SET / 右** 打开右侧子菜单；右侧列出三行：**强度 / 颗粒影调 / 彩色颗粒**（`it->max=3`，紧跟在后的 3 行；后面的 HDF 行不会被吞）。
  - 在子项上按 **SET / 右** 弹出右侧内联选择器（关/低/标准/高、正片/负片、关/开），上下选、SET/右应用；**Fn2 / 左** 关闭组；摘要实时同步。与 Halation 的 group_panel / inline picker 同一套代码路径。
  - `skip_in_finetune` 不误伤：根行 `Grain strength` 不隐藏（不是 `Strength`）；子行由 fold 机制从根列表隐藏、组内正常显示。模拟器从微调页实际打开验证通过。
  - 摘要对 `cfg.grain=4` 旧异常值仍夹到「高」（与老选择行一致）；`grain=0` 显示「关」。
- 翻译：新增折叠帮助「颗粒强度设置（强度、颗粒影调、彩色颗粒）。SET/右打开右侧子菜单。仅照片」；**NOVAZH2** 重建：786 条/607 字、271,602 B、SHA1 `bf36e9bef72b0022d8f0884d830de2ffb57f05c7`；旧 785 条无改动；zh_verify 0 不符。
- 模拟器截图（使用你 3F66CBCA 卡 CFG 的副本，浅色主题）：`NOVA-v4.62-颗粒强度折叠+影调调换预览/NOVA-v4.62-颗粒强度折叠菜单-预览.png`
  1. 微调页：颗粒强度行 = 折叠开关（摘要 `低 - 负片/关`），同电影卷光晕；
  2. SET/右打开右侧子菜单 → 子项上右/左弹内联选项（颗粒影调：正片/负片）；
  3. 改完后：颗粒影调 正片、彩色颗粒 开，摘要 `低 - 正片/开`。

> 你卡上当前 CFG 是 `grain=0`（关）、`grain_neg=0`（正片）、`grain_chroma=0`（关）——已原样保留。所以开机根行摘要会显示 **关**；把「强度」调到 低/标准/高 后才会出现颗粒，正片现在对应高光加权、负片对应暗部/中间调。

## 构建（v4.62，双版本 0 warnings）

- `NOVA13.BIN` **578,480 B** SHA1 `ecdca1d54e96334cc3856c213a0c1e1ceb0d6a51`
- `NOVA12.BIN` **578,152 B** SHA1 `cc9b3e514ff9e3460c20ed7503697bfceb32d165`
- `NOVAZH2.BIN` **271,602 B** SHA1 `bf36e9bef72b0022d8f0884d830de2ffb57f05c7`
- `GX80LDR.BIN` 2,040 B `ab58e8ee…`（不变）；free RAM 39,896 / 40,216 B；mkv13 0 unresolved；sim `bin-v462` 编译通过

## 已写卡（G: 3F66CBCA，32GB FAT32）

- 卡上原 v4.61（NOVA13 ac74ef6b…、NOVA12 f96b3b19…、NOVAZH2 0bc54743…）→ 已写 v4.62 上述哈希
- 清单 12 项（含旧 NOVAZH.BIN）重算：SHA1 12/12、SHA256 12/12 全过
- `NOVA.CFG` **原样未动**（`look=4 theme=2 grain=0 grain_neg=0 grain_chroma=0 date_stamp=1 date_col=0 date_fmt=0 vq=1 …`）；DCIM 5 个 JPG 未动（名字/大小/时间一致）
- 写前备份：`card-backup-G-3F66CBCA-before-v462-20261225/`（31 个根文件）
- **DD20814C（64GB）写卡时不在电脑上，未动**（仍 v4.60：NOVA13 3ac47afc… / NOVA12 431b5f5b… / NOVAZH2 f73e180f…）。要更新请插上后说一声；64GB 首次启动复位老问题仍未修。

## 建议怎么试

1. 插卡开机 → 微调页 → 颗粒强度行显示 `关`（当前强度关），右侧帮助说明折叠组。
2. SET/右 打开右侧子菜单 → 选「强度」→ SET/右 → 选「低」或「标准」→ SET；再选「颗粒影调」→ 试 **正片**（高光颗粒明显）/ **负片**（暗部与中间调颗粒明显），拍同一亮暗场景对比；「彩色颗粒」开/关另试。
3. 返回（Fn2）后根行摘要应更新为 `低 - 正片/关` 之类；CFG 自动保存。
