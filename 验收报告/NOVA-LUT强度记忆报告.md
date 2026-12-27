> 发布注记（2026-12-19）：功能保留至最终发布版；最终固件尺寸、SHA1 与内存数字见《当前版本说明-20261219.txt》。

# NOVA LUT 强度记忆功能报告

日期：2026-12-18

## 原因

- Live LUT 页面的 `Opacity`、Fine-tune 的 LUT `Strength` 实际使用独立的 `ui_lut_strength`（默认 100）。
- 旧版只持久化了 `cfg.look_strength`；`ui_lut_strength` 没有写入 `NOVA.CFG`，也没有从配置恢复，所以重启后回到 100。
- 另外，旧版在旧配置只有 `look_strength` 时，即使 Fine-tune 行保存过 LUT 强度，启动后 `ui_lut_strength` 仍从 100 开始。

## 实现

- `EXTRA_ITEMS` 新增：
  `X(lut_strength, ui_lut_strength, 0, 100, 100)`
- `NOVA.CFG` 新键：`lut_strength=<0..100>`，默认 100、范围 0–100。
- 自动保存机制（配置序列化哈希）会检测 `ui_lut_strength` 变化并写入 `NOVA.NEW`/`NOVA.CFG`；重启后由 `cfg_parse()` 恢复到 `ui_lut_strength`，再用于 Feat 的 LUT 合成和菜单显示。
- 旧配置迁移：若配置里没有 `lut_strength`，但当前 `look=0` 且启用了 LUT，则用旧的 `look_strength` 值初始化 `ui_lut_strength`，尽量继承升级前的 Fine-tune 调整。
- 既有的 `cfg.look_strength` 仍是胶片 Strength；LUT 的 Opacity/Strength 在无胶片模式下通过 `ui_lut_strength` 独立记忆。两套功能互不覆盖。

## 构建与写卡

- `NOVA13.BIN`：559,852 B，SHA1 `7387ac361e0bc0a64208143755c5ebd70dfd6c1f`
- `NOVA12.BIN`：559,452 B，SHA1 `cac66de1d158dc1a1e958031d505fc89fc788ca3`
- 两版本构建 0 warnings；v1.3 迁移 628 地址字面量，0 unresolved。
- v1.3 可用 RAM：**48,076 B**（`_end=0x008fec34`）；v1.2 可用 **48,460 B**。
- 中文包未变，壁纸文件未变，两份 SHA 清单各 12 项通过。
- 写卡前 `NOVA.CFG` 未改，SHA1 `83a723db422092633ab06021e03cffbab6a897e5`；当前保存值 `look_strength=100`、`lut=70`、`theme=4`、`menu_wall=0`。
- 写卡前备份：`card-backup-before-lut-strength-persist-20261218`。

## 使用说明

- 更新开机后，在 **Live LUT → Opacity** 或无胶片时的 **Fine-tune → Strength** 调整强度，菜单会自动保存为新键 `lut_strength`。
- 关机重启后，Live LUT 应保留上次强度，不再固定回到 100%。
- 若旧配置升级首次启动后仍显示 100，请调整一次到目标值后正常退出菜单，待自动保存完成再关机；之后即可记忆。
