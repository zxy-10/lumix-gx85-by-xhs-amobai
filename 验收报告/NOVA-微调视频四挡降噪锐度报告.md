> 发布注记（2026-12-19）：本报告中的固件尺寸/SHA1 为功能合入当时的构建记录；最终发布版为
> NOVA13.BIN 559,280 B（SHA1 3aa816de61d25dc210226de218c3f1d58b7c5a4d）、NOVA12.BIN 558,880 B
> （SHA1 c59e0245d66373f1172177bf101ebb1f22db866d），v1.3 可用 RAM 49,548 B，详见《当前版本说明-20261219.txt》。

# NOVA 微调 / 视频四挡降噪与锐度报告

日期：2026-12-19

## 菜单结构

- 微调页：
  - `Noise reduction strength` → `cfg.nr_mode`，四挡 `NR 0 / NR 4 / NR 8 / NR 12`
  - `Enhance detail / sharpness` → 新增 `cfg.still_sharp`，四挡 `Default / Low / Medium / Max`
- 视频页：
  - `Enhance detail / sharpness` → `cfg.texture`，四挡 `Default / Low / Medium / Max`
  - `Noise reduction strength` → `cfg.video_nr`，四挡 `NR 0 / NR 4 / NR 8 / NR 12`

微调两项只作用非视频（静照/普通实时取景）；视频两项只作用 `video_guard`（创意视频/录像）。

## 降噪四挡映射

`NR_LEVELS[4] = {0, 4, 8, 12}`，配置值0..3为选择器：

| 显示 | 配置值 | 实际 NR index | 说明 |
|---|---:|---:|---|
| NR 0 | 0 | 0 | 低于机身菜单 -5 下限，实验性 |
| NR 4 | 1 | 4 | 机身菜单有效 index；约 -2 档 |
| NR 8 | 2 | 8 | 机身菜单有效 index；约 +2 档 |
| NR 12 | 3 | 12 | 机身菜单 +5 上限 |

- `mg_nr_edit` 允许0..12，0可以直接写入不再被当作“不覆盖”。
- 计划字段用 `0xFF` 表示本次不写NR，与真正的index0分开。
- 微调 NR 配置键 `nr_mode`、视频 NR 配置键 `video_nr`；两者仍独立保存。
- 默认值：新装机 `nr_mode=1`、`video_nr=1`，即两处默认 NR 4；本卡旧 `nr_mode=1` 升级后也解释为 NR 4。
- 注意：旧版三挡（Detail priority/Camera default/Noise reduction priority）的数值与新四挡选择器不一一对应，升级后请按新菜单重新选择一次。

## 锐度四挡映射

两处共用同一个增益函数 `mg_sharp_edit`，数组 `g_vsharp[4] = {0, 180, 228, 255}`：

| 显示 | 配置值 | 写入到 `MG_IMG_SHARP` 的增益 | 说明 |
|---|---:|---:|---|
| Default | 0 | 不写 | 保持机身锐度 |
| Low | 1 | 180 | 旧 Low（机内约 +3） |
| Medium | 2 | 228 | 旧 Standard（机内 +5） |
| Max | 3 | 255 | 旧 High（8位上限，超出原机内菜单） |

- 只写 `MG_IMG_SHARP` 四路增益，不写 NR 寄存器。
- 视频锐度保存于 `cfg.texture`（范围0..3）；微调锐度保存于新增 `cfg.still_sharp`（范围0..3）。
- 两处均默认0（Default）。`feat_ip_edit` 根据 `video_guard` 选微调或视频锐度，互不混用。
- 两处锐度菜单的右侧帮助卡均注明“建议低 ISO 使用”；两处降噪选项中的 `NR 4` 显示为 `NR 4（默认）`。

## 启动与持久化

- `CFG_ITEMS` 已加入 `texture`、`still_sharp`、`nr_mode`、`video_nr`，范围均为0..3。
- `img_effect_set` 返回恒真（降噪四挡均为固定覆盖，即使选NR 0也必须应用）。
- `feat_boot_apply` 启动暂用 `nr_mode=4`、`video_nr=4` 作为内部禁用哨兵；`feat_apply_engine` 只接受0..3。
- `feat_boot_apply` 同时清空/恢复 `texture`、`still_sharp`、`nr_mode`、`video_nr`。
- 新增中文帮助翻译2条，`zh_verify` 168字形0不匹配。

## 构建与写卡

- `NOVA13.BIN`：557,652 B，SHA1 `0eeaf73675b176e75e6834c63d7ad9d7769d3c12`（含后续 PANA v3 回放修复）
  `_end=0x008fdff4`，可用 RAM 51,212 B
- `NOVA12.BIN`：557,252 B，SHA1 `cdc28964bcab7fc938247137b8e61bf73433cc6b`（含后续 PANA v3 回放修复）
  `_end=0x008fde74`，可用 RAM 51,596 B
- `NOVAZH.BIN`：718,544 B，SHA1 `c6eb5ae4200161d196a08a4e16335b1c5c6f23f9`
- `NOVAZH2.BIN`：257,536 B，SHA1 `04f58ab9dedde91c7b36d9b513f1e7dcc5785f68`
- 两版本构建0 warnings；v1.3迁移628字面量、0 unresolved；`zh_verify` 168字形0不匹配。
- 已写入 `G:\NOVA12.BIN`、`G:\NOVA13.BIN`、`G:\NOVAZH.BIN`、`G:\NOVAZH2.BIN`；卡内两份清单各12项通过。
- 写卡前 `NOVA.CFG` 未改，SHA1 `1dc0b631275efabf8a76223e6b9979c7937b0fa4`；旧键 `texture=0`、`nr_mode=1`。新版首次启动后微调降噪显示NR4；`still_sharp`默认0、`video_nr`默认1(NR4)。
- 菜单备注与默认标签更新后的备份：`card-backup-before-menu-notes-20261219`（四挡版备份 `card-backup-before-four-levels-20261219` 也保留）。

## 桌面发布包

- 已同步到 `D:\19426\桌面\NOVA-b527-中文固件-发布包`：897个文件、约138.91 MB。
- `卡内文件` 中NOVA12/13、NOVAZH/NZ2与卡一致。
- `MANIFEST-SHA256.txt` 567项全部校验通过。

## 上机确认

- 微调 → Noise reduction strength：应有 `NR 0 / NR 4 / NR 8 / NR 12` 四挡。
- 微调 → Enhance detail / sharpness：应有 `Default / Low / Medium / Max` 四挡。
- 视频 → Enhance detail / sharpness：同样四挡锐度。
- 视频 → Noise reduction strength：同样四挡降噪。
- 改任意微调项不应改变视频项显示；反之亦然。
