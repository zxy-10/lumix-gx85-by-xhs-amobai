# NOVA v4.68 — 水平仪尺寸开机生效修复 + 同类设置排查（2026-12-25）

## 修复的 bug

**现象**：相机开机加载 NOVA 后，电子水平仪仍是原厂样式；必须在菜单里把「水平仪尺寸」重新改一次才生效。
**根因**：`level_size`（`level_cfg_size`）虽然保存在 NOVA.CFG 里，但 `level_apply()` 只在菜单 `level_changed()` 回调里调用；`feat_boot_apply()` / `feat_tick()` 从不在开机后恢复它（v4.42 起把 peaking/level 当作“本次会话有效、重启回原厂”的设置）。

**修复（v4.68，只改 `src/feat.c`）**：
- 新增 `boot_ui_pending`：`feat_boot_apply()` 末尾置 1；`feat_tick()` 在 **`!open && p_peek32(0x01d6dbd4u)==1`**（相机回到拍摄画面、NOVA 菜单关闭）时执行一次，与 LCD 校准同一时机：
  ```c
  if (boot_ui_pending && !open && p_peek32(0x01d6dbd4u) == 1) {
      boot_ui_pending = 0;
      if (level_cfg_size > 0) level_apply();
      if (peak_cfg_sens || peak_cfg_color) peaking_apply();
  }
  ```
- `feat_reset_all()` 清 `boot_ui_pending`；`level_apply` 仅在 size>0 时调用（size=0 就是 Stock，无需做法）；`peaking_apply` 仅在 boost 激活（sens 或 colour 非 0）时调用。
- 更新 `feat_boot_apply` 的 v4.42 注释：ECM/相机设置快照仍不自动恢复；NOVA 自己的 level size / peaking boost 属于可选设置（默认 Stock/Off），按用户 CFG 在开机后恢复。

## “检查还有没有 bug”：同类排查结果

| 设置（CFG 键） | 之前开机是否生效 | 结论 |
|---|---|---|
| `level_size`（水平仪尺寸 0 原厂/1 紧凑/2 迷你） | ❌ 不生效（只在菜单改时生效） | **已修**：开机回拍摄画面后按 CFG 应用；默认 0 不变 |
| `peak_sens` / `peak_noiso` / `peak_col`（峰值对焦增强） | ❌ 同样不生效（v4.42 的同一规则） | **已一并修**：且只在 boost 激活时调用 `peaking_apply()`（避免非激活路径 `push_cached(0)` 把缓存的 stock 推回、覆盖相机原生 peaking；boost 关闭时完全不动原生设置） |
| `ecm`（M 档曝光补偿） | 不自动恢复（v4.42 设计） | **不改**：它会改相机原生 M 档拨盘行为；保持“本次会话有效”，以免每次开机覆盖相机自身设置。如果你希望它也开机恢复，可单独说 |
| 相机设置快照 / G9P 自动回灌（`g9_cs_*` 等） | 不自动（v4.42 / 自身 `g9_boot` 控制） | 设计如此，未改 |
| 图像类（film/look、LUT、tone/mixer、颗粒、HDF、光晕、日期） | ✅ 开机由 `feat_tick` 应用（`boot_look`/`img_effect_set`） | 正常，未改 |
| `shutter_snd`/`shutter_slot`/`shutter_vol` | ✅ 开机 `shutsnd_apply()` | 正常 |
| `lcdc0..14`（LCD 校准） | ✅ 开机 `lcd_boot_pending` 后应用 | 正常 |
| 视频类（`open_gate`/`c24`/`vq`/`sscan`）、`alc_off`、`cinelike` | ✅ 按原逻辑 | 正常 |
| `level_cfg_nobg`（水平仪黑底） | 强制 1（无菜单/配置开关） | 设计如此，无 bug |

结论：在 CFG 持久化设置里，**除 `ecm`/相机快照等按 v4.42 有意不自动恢复的项外，只有 `level_size` 和 `peak_*` 存在“保存了但开机不生效”的缺口，现已一并修复**；没有发现其它同类开机恢复缺口。

## 构建（v4.68，双版本 0 warnings）

- `NOVA13.BIN` **579,160 B** SHA1 `da8a4c700b6e0ff9dc3247ff440682aa9c4963d2`
- `NOVA12.BIN` **578,840 B** SHA1 `3bb8699962721804507726d777eff1d518f17737`
- `NOVAZH2.BIN` 270,930 B `786f6f81…`（未变；无新翻译）
- `GX80LDR.BIN` 2,040 B `ab58e8ee…`（未变）；free RAM **39,292 / 39,612 B**（v4.66 为 39,356/39,676，仅 +约 64 B 代码）；mkv13 0 unresolved；sim `bin-v468b` 编译通过；相对 v4.66 源码仅 `src/feat.c` 有差异。

## 已写卡（G: 3F66CBCA，29.1GB FAT32，当前插入）

- 写前 v4.66 → 已写 **v4.68**：NOVA13 `da8a4c70…`、NOVA12 `3bb86999…`；NOVAZH2 未变；GX80LDR 未变；清单 **11 项**（此时卡上为 11 项；`NOVAZH.BIN` 已不在卡根）SHA1/SHA256 全过。
- `NOVA.CFG` **原样保留**：`look=0 theme=6 grain=0 peak_sens=3 peak_noiso=1 peak_col=3 level_size=2`（level 迷你 + 峰值增强已开 → 开机后应自动生效，不用再进菜单改尺寸）。
- 媒体 16 个、非根文件 84 个未动；写前备份 `card-backup-G-3F66CBCA-before-v468-level-boot-20261225/`（24 个根文件）。
- 58C10C1D / DD20814C 未插：仍是 v4.66（不含本次修复）；要更新请插上。
- 注：检查期间卡根文件/媒体数与上次（v4.66 写卡后）不同（卡上 NOVAZH.BIN 等不在了、媒体 28→16），应是相机/读卡过程中卡内容有变化；本次按当时实际卡内容备份并写卡，未删任何文件。

## 怎么验证

1. 插 **3F66CBCA**，正常开机到拍摄画面（先别进 NOVA 菜单）：
   - 电子水平仪应为 **迷你** 尺寸（CFG level_size=2）；不再需要进菜单重选。
   - 若之前开过峰值增强（CFG peak_sens=3、peak_col=3），峰值对焦应自动为增强后的灵敏度/颜色。
2. 进菜单改「水平仪尺寸」→ 立即生效仍正常；再重启，开机应保持新尺寸。
3. 若开机仍原厂：请告诉我是否开过机后立刻打开 NOVA 菜单/是否刚从别的模式切回；我会再查应用时机（`feat_tick` 目前等 `!open` 且 app==1）。
