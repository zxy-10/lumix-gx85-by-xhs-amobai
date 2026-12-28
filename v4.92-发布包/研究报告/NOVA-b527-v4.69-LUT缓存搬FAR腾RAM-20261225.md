# NOVA v4.69 — LUT 缓存搬入 FAR 尾部，主 RAM 空闲 39.3 KB → 78.7 KB（2026-12-25）

## 一句话

把 `cube_cache` 的 **24 个 BSS 槽（39,384 B）** 连同原有 FAR 的 5 槽合并成 **29 槽、全部放在 `.far` 尾部**：LUT 缓存容量不变、界面/效果不变，主 RAM 空闲翻倍到 **78,652 B（NOVA13）/ 78,972 B（NOVA12）**，为后续 64 KB 加速表等腾出空间。**本次没有实现加速表/算法改动，也没有动 CFG 键或 UI。**

## 改了什么（仅 `src/feat.c`）

- 删除 `CUBE_CACHE_BSS 24` / `CUBE_CACHE_FAR 5` 两套数组，改为单一 `CUBE_CACHE 29` 的 `static u8 cube_cache[29][1641] FAR`；`cb_tab(s)` 直接返回 `cube_cache[s]`。
- `cb_ok[]`、`cb_idx[]`、`cb_base[]`（BSS）与 `cube_cache_reset()` 保持原逻辑。FAR 是 NOLOAD（开机内容未定义），但一个槽只有在 `cb_put()` 写入后、由 `cb_ok` 证明有效才会被 `cb_find()`/`cb_tab()` 使用，所以不会读到未初始化数据。
- 源码相对 v4.68：**只有 `src/feat.c` 有差异**（两处代码块 + 注释）；v4.68 的 `boot_ui_pending` 等全部保留。v4.69 包含 v4.62 → v4.68 的全部既有改动。

## 内存布局（v4.69）

| 指标 | v4.68 | v4.69 | 变化 |
|---|---:|---:|---:|
| NOVA13 主 RAM 空闲（`_end`→0x90a800） | 39,292 B | **78,652 B** | +39,360 B |
| NOVA12 主 RAM 空闲 | 39,612 B | **78,972 B** | +39,360 B |
| NOVA13 `_end` | 0x00900e84 | **0x008f74c4** | −39,360 B（=39,384 B 数组 − 24 B 代码增长） |
| NOVA12 `_end` | 0x00900d44 | **0x008f7384** | 同上 |
| `.far` 已用 / 结束（v13） | 101,952 B / `0x7f6240` | **141,376 B / `0x7ffc40`** | +39,424 B（39,384 B 数组 + 40 B 对齐）；尾部剩 **960 B** |
| `.far` 尾部空闲（v12） | — | 结束 `0x7ffb40`，剩 **1,216 B** | — |
| `cube_cache` 槽数 | 24 BSS + 5 FAR | **29 FAR**（47,589 B） | 容量不变 |

- `.far` 位置：v13 的 `cube_cache` 在 `0x7dfed0..0x7eb8b5`（0xb9e5 = 47,589 B），紧接着 `film_cache`（0x7eb8b5 起），无重叠；随后 `g_gauss`、`shutsnd_pcm`，`__far_end=0x7ffc40`，低于 0x800000。
- 主 RAM 多出的约 39.36 KB 回到 BSS 之后的字库/栈空闲区（`feat.h` 所说的 glyph arena）。字库/中文包行为未改（NOVAZH/NOVAZH2 未重建，哈希不变）。

## 构建与哈希

| 文件 | 大小 | SHA1 | 备注 |
|---|---:|---|---|
| NOVA13.BIN | 579,224 B | `79741961b78672d7eeab31ea7b92a2df16809d3c` | v4.68 为 579,160 / da8a4c70… |
| NOVA12.BIN | 578,904 B | `284132f657f9a1207649a4fc3e71e64472392caa` | v4.68 为 578,840 / 3bb86999… |
| NOVAZH2.BIN | 270,930 B | `786f6f81a22f97f61a3ac713935516e33ff3757b` | 未变 |
| GX80LDR.BIN | 2,040 B | `ab58e8ee9c643c13bd284f06e273be6b0d7db390` | 未变 |
| NOVA13 SHA-256 | — | `974bf18939e875a55dedf7ecd835e16f1aa2f8ddd4980ba1ba508971daaf7f66` | — |
| NOVA12 SHA-256 | — | `d23bdba390be93ace8776eb2429af2ede64f7c1bbcba62705e95ed84aa705c99` | — |

- 两版本构建均 **0 warnings**、无未解析符号；链接脚本的 `__far_end <= 0x800000` 与 `_end <= 0x90a800` 断言均通过。
- 重新构建可复现：修完注释后两次构建哈希一致。

## 验证（模拟器，不代替真机）

1. **界面回归**：v4.69 模拟器 5 个场景（home、home-film、lut-top、lut-on、lut-bottom）与 v4.68b 的 720×480 截图 **逐字节一致**（SHA-256 相同）。
2. **真实 UI 路径**：模拟器里选 `柯达 5207` 并关闭菜单，`feat_lut_select` → `feat_apply_look` → `feat_lut_hw_table` 走通，缓存被填充（debug：puts=2）。A→B→A 切换（柯达→电影→柯达）中第二次选 A **命中缓存**（puts=3, hits=1，没有再调 `cb_put`）。
3. **容量/淘汰**：模拟器里把 85 个 LUT（包内 71 + V-Log 2 + 卡上 GX3 12）连续通过 `feat_lut_table()` 读两遍：**170/170 成功**；调试计数 `maxslot=29`，有淘汰（evicts=140）；同一 LUT 两次读回 2187 B 完全一致；`feat_lut_hw_table(73)` 正常返回。
4. **29 槽自检**（在 debug 模拟器树里加的测试函数，只用于测试，未进发布源码）：填满 29 槽 → 校验每槽指针偏移/解包内容 → 第 30 次写入落到 `cb_rr=0` 并淘汰旧项 → `cb_find(5000)==0`、旧 key miss；结果 **bad=0, puts=30, evicts=1, maxslot=29, hits=2, misses=1**。
5. 真实相机 **尚未验证**（无真机接口）：已写卡，开机后请实际看一眼 LUT 页面/切换和成片；若异常可用写前备份回退。

## 写卡记录（G: 3F66CBCA，29.1 GB，LUMIX）

**写前发现**：卡上固件不是 v4.68，而是 **v4.66**（NOVA13 579,128 `d8172cf5…`、NOVA12 578,808 `9f5d10e0…`）；CFG 当前 `look=0 theme=2 grain=0 lut=78 lutname=Movie level_size=2 peak_sens=3 peak_noiso=1 peak_col=3 shutter_snd=0`。本次写 v4.69 等于从 v4.66 升到 v4.69（一并包含 v4.68 的水平仪/峰值开机修复）。

- 写前备份：`card-backup-G-3F66CBCA-before-v469-20261225/`（**31 个根文件**，含写前 NOVA13/NOVA12、CFG、两清单、NOVAZH.BIN 等）。
- 已写：NOVA13.BIN → 579,224 B `79741961…`；NOVA12.BIN → 578,904 B `284132f6…`；NOVAZH2.BIN/GX80LDR.BIN 未动（哈希不变）。
- 清单按卡上原有 **12 项**（含 NOVAZH.BIN）重算 SHA1/SHA256 → 12/12 全过。
- **CFG 原样未动**：`look=0`、`lut=78 (Movie)`、`theme=2`、`grain=0`、`level_size=2`、`peak_sens=3`、`peak_col=3` 等全部保留；开机后 LUT 78 会走新的 FAR 缓存。
- 根文件 31 个，仅 4 个改变（NOVA13、NOVA12、SHA1SUMS、SHA256SUMS）；DCIM 媒体 28 个、非根文件 84 个未动；无残留 `.tmpwrite`。

## 注意 / 后续

- `.far` 尾部只剩 **960 B（v13）/1,216 B（v12）**；以后还要往 FAR 放东西需先腾 FAR（如缩短 `shutsnd_pcm` 或不用自定义快门声）。主 RAM 现有 78,652 / 78,972 B 空闲。
- 下一步若做“64 KB 加速表”：放主 RAM 后约还剩 13 KB（65,536 B 表 + 新代码），需要另测加速收益并验证；本次没有做。
- 如果卡上原来确实是 v4.66 且你不想现在升级到 v4.68/69 的行为：用写前备份里的 NOVA13.BIN/NOVA12.BIN/清单（以及未动的 CFG）恢复即可。
