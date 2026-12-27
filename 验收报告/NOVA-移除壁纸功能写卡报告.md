> 发布注记（2026-12-19）：功能保留至最终发布版；最终固件尺寸、SHA1 与内存数字见《当前版本说明-20261219.txt》。

# NOVA 移除壁纸功能并重新写卡报告

日期：2026-12-18

## 已移除

- 设置页的 `Card wallpaper`（Off / Wallpaper 1 / Wallpaper 2）菜单项
- `menu_wall` 配置项
- `menu_wall_on`、`wallpaper_check`、全部 NWP2/LZ4 解码、OSD 尾部缓存及背景绘制代码
- 中文包中新增的所有壁纸文案（语言包恢复到无色壁纸文案状态）
- 卡根目录的 `WALLPAP1.NWP`、`WALLPAP2.NWP`
- 发布包里的 `壁纸工具` 文件夹以及源码 `tools/mkwallpaper.py`
- 桌面的独立 `NOVA壁纸工具` 文件夹已移到工作区归档 `archive-removed-wallpaper-tool-20261218`

## 保留

- 当前 11 个菜单背景色（无 iOS 7）
- 2-bit 图标
- 原版 48 KiB 快门声
- 主页选中框完整哈希修复
- 不透明菜单
- 首页/列表脏带刷新
- LUT 强度持久化 `lut_strength`
- `Card free` 系统项

## 构建

- `NOVA13.BIN`：557,528 B，SHA1 `7b5abf32653768e3baec6185a71e025a707383eb`
  `_end=0x008fdef4`，可用 RAM 51,468 B
- `NOVA12.BIN`：557,128 B，SHA1 `59e9e7fac12ac32bd9f3c5c2f3faae2ef1ed73a8`
  `_end=0x008fdd74`，可用 RAM 51,852 B
- `NOVAZH.BIN`：711,084 B，SHA1 `e40f18217390ce77465b69848210efa28b7b2ad4`
- `NOVAZH2.BIN`：254,928 B，SHA1 `63d0de3c30cb2271f00673ebf924fca24b59d2ad`
- 两版本构建 0 warnings；v1.3 迁移 628 字面量、0 unresolved。
- 固件二进制中已无 `WALLPAP` / `Card wallpaper` 字符串。

## 写卡

- 已写入 `G:\NOVA12.BIN`、`G:\NOVA13.BIN`、`G:\NOVAZH.BIN`、`G:\NOVAZH2.BIN`。
- 已删除 `G:\WALLPAP1.NWP`、`G:\WALLPAP2.NWP`。
- 两份卡内校验清单各 12 项读回通过；`NOVA.CFG` 未改，SHA1 `83ab37d91ff9f12109122a45d4f6a65735600351`。
- 写卡前备份：`card-backup-before-remove-wallpaper-20261218`。

## 桌面发布包

- 全量同步到 `D:\19426\桌面\NOVA-b527-中文固件-发布包`：898 个文件、138,886,379 B。
- `卡内文件` 已更新为无壁纸版本，不含 NWP、不含 `NOVALANG.BIN`。
- `MANIFEST-SHA256.txt` 567 项全部校验通过；桌面发布包不含 `壁纸工具`。
