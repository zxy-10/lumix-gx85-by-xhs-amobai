# NOVA_CN — 松下 Lumix GX85 / GX80 中文自定义固件源码

基于开源 [NOVA](https://github.com/frxncyyy/nova)（Panasonic Lumix GX85 / GX80 机身固件 `v1.2` / `v1.3`）扩展的中文定制固件工程。
本目录是 **b527 最终发布版（2026-12-19，含 UI 美化第四轮与 M 档曝光补偿默认开启修订）** 的活跃源码快照。

> **范围说明**：本目录只包含 NOVA SD 卡载荷本体与中文语言包源码（对应卡根 `GX80LDR.BIN`、`NOVA12.BIN`、`NOVA13.BIN`、`NOVAZH.BIN`、`NOVAZH2.BIN`），**不包含**官方写机安装器（`installer/`）、解密后的 Panasonic 原厂固件镜像（`decrypted_*`）、`out/` 编译产物、`tools/port13/cache/`（`fwreloc.pkl`）及 `__pycache__`。
> 纯原厂未打补丁的机身需先使用原项目 Installer 配合官方固件完成首次加载器写入，之后更新只需替换 SD 卡根目录文件。

---

## 当前版本（b527，2026-12-19 最终）

| 输出 | 大小 | SHA1 |
| --- | ---: | --- |
| `NOVA13.BIN`（v1.3，`out/cn/cam13/GX80LDR_nova.BIN`） | 559,280 B | `3aa816de61d25dc210226de218c3f1d58b7c5a4d` |
| `NOVA12.BIN`（v1.2，`out/cn/cam/GX80LDR_nova.BIN`） | 558,880 B | `c59e0245d66373f1172177bf101ebb1f22db866d` |
| `NOVAZH.BIN`（`cn/tools/mkzh.py`） | 721,390 B | `eead06209d41c3796d939d44af2cc7483ac54c89` |
| `NOVAZH2.BIN`（`cn/tools/mkzh3.py`） | 259,190 B | `cc73c180c14e6fbcbd434c990efd23f1a36d127c` |
| `GX80LDR.BIN`（调度器） | 2,048 B | `827cdb555d7d13a679f0bfbdcd97354f15121638` |

- ARM 构建：`clang --target=armv7a-none-eabi -mthumb -mcpu=cortex-a7 -mfloat-abi=soft -O3` + `ld.lld`（`nova_payload.ld`），**0 warnings**。
- 内存：`_end` v1.3 = `0x008fe674`、v1.2 = `0x008fe4f4`，低于 `0x0090a800` 上限；v1.3 可用 RAM **49,548 B**（v1.2 为 49,932 B）。
- 照片核：`g9grain.c` 为 b514 标量算法，`g9grain.o` **0 条 NEON**；14 组照片核输出哈希与 b514 基线一致。
- 字库：`cn/lang/zh.txt` 748 条、581 个字符、6 个字号；`zh_verify.py` 168 个代表字形 0 失配。
- 相对上一轮发布包（2026-12-19 早先版本，NOVA12 558,288 / NOVA13 558,688）新增：颗粒四挡显式化、UI 配色/图标底座/主题色块预览、FL_LOCAL 延迟合并应用与行级局部重绘、提示条单独重绘、LUT 切换自适应间隔、帮助文字口语化，以及 M 档曝光补偿默认开启。

## 本定制版主要特性

0. **M 档曝光补偿默认开启（`src/feat.c`、`src/expo.c`）**
   - `feat_defaults()` 将 `cfg.ecm` 设为 `1`（`NOVA.CFG` 键 `ecm`，0..1）；开机 `feat_boot_apply()` 调用 `feat_apply_ecm()`，`ecm_poll()` 在 M 档（静照 / 创意视频 M）置位“可用曝光补偿”能力位，仅回收 NOVA 自己置的位，不改写机身菜单设置。
   - 迁移：旧版 `NOVA.CFG`（`cfgreg=3` 或更低）中旧默认保存的 `ecm=0` 读取时自动改为开启；本版保存文件写 `cfgreg=4`，此时 `ecm=0` 才表示显式关闭。恢复默认（`feat_reset_all`）同样回到开启。

1. **中文界面与字库（`cn/`）**
   - 只保留中文/英文：移除 `NOVALANG.BIN` 多语言包；中文由 `cn/src/cn.c` 实现，字符串表常驻 RAM、字形按需从 `NOVAZH.BIN`（及 `NOVAZH2.BIN`）读取。
   - `cn/lang/zh.txt` 为翻译源，`cn/lang/extra_chars.txt` 为额外字符集；`cn/tools/mkzh.py` / `mkzh3.py` 打包，`cn/tools/zh_verify.py` 按固件读回方式逐字形校验。
   - 缺少字库文件时回退英文原文，不会白屏；帮助文字已做口语化精简，保留 NR、LUT、V-Log L、Synchro Scan 等原名。

2. **双套四挡降噪与锐度（`src/monograin.c/.h`、`src/feat.c`、`src/pages.c`）**
   - 微调页（静照/非视频）与视频页（视频/实时取景）各自独立：
     - 降噪强度：`NR 0 / NR 4（默认）/ NR 8 / NR 12` → 写 NR index `0/4/8/12`（`NR_LEVELS[4] = {0,4,8,12}`），同时写 `MG_IMG_NR` 与 `MG_IMG_NR_POST`；NR 0 低于机身菜单 -5 下限，属实验性；NR 12 为 +5 上限。
     - 锐度：`Default / Low / Medium / Max` → 写锐度增益 `0/180/228/255`（`g_vsharp[4]`，Default 不覆盖），不写 NR；两处帮助卡注明建议低 ISO 使用。
   - 配置键：微调用 `nr_mode`、`still_sharp`；视频用 `video_nr`、`texture`，由 `video_guard` 隔离互不串扰。
   - 迁移：`img_ver=1` 标记四挡编码；旧三挡配置（无 `img_ver` 且无 `still_sharp`）自动迁移 `nr_mode/video_nr 2→3`、`texture 1→2、2→3`，已升级文件不动。

3. **胶片颗粒四挡显式化（`src/feat.c`、`src/pages.c`）**
   - 删除“Film default（胶片默认）”；`Grain (photos)` 仅保留 `Off / Low/Fine / Standard/Mid / High/Coarse` 四挡，均为显式强度，不再自动读取各胶片默认颗粒；Live LUT 下同样适用。
   - 配置键 `grain=0..3`，新增 `grain_ver=1`；旧配置一次性迁移：0 胶片默认→Off，1 Off→Off，2 Low→Low，3 Standard→Standard，4 High→High。
   - 柔光/光晕各有 3 档强度并保持互斥；分带近似实现，仅作用于 JPEG 静照。

4. **屏显校色 15 轴（`src/lcdcal.c/.h`、`src/pages.c`）**
   - 轴：明度、对比度、饱和度、色温蓝/黄、色调品红/绿、中间调，以及 R/G/B 各自的 Gain/Offset/Saturation；范围 `-50..+50`，默认 0。
   - 右侧预览色卡（24 色 sRGB ColorChecker + 16 级灰阶）由纯整数公式实时着色；SET 切换原色对比。
   - 持久化：`NOVA.CFG` 的 `lcdc0..lcdc14`（越界回落 0），重启后 `lcdcal_load()` 自动重建并提交。
   - 硬件侧写 GX85 LCD 输出级 16 段逐通道色调表 + 色度增益，带 5 处原厂指纹校验（不匹配则只保留预览）；这是近似实现，非 GX9 原生 setter，硬件写入尚未逐项实机标定。`lcdcal_tick()` 每 1.5 s 重新提交，跨休眠/显示重初始化保持生效。

5. **LUT 强度记忆与高码率回放修复（`src/feat.c`、`src/expo.c`）**
   - `NOVA.CFG` 新增 `lut_strength=0..100`，全局记住 LUT 强度并在重启后恢复；与单张 LUT 的 `look_strength` 分离；旧配置缺失键时从 `look_strength` 迁移。
   - `find_rate_byte()` 的 PANA 标记解析同时接受旧格式 `1e 00 00 00` 与当前专业路径 `1e 00 03 00 <rate>`，恢复对隐藏画质片段的消费级头/标签修复。
   - Live LUT 快速连按时按实测耗时自适应重建间隔（约 3 倍耗时 + 100 ms，限 180–500 ms）；停手按自适应窗口提交最终 LUT。

6. **进度条修复（`src/ovl.c`、`src/g9grain.c`）**
   - 渲染 worker 在进度跨过 10% 档时直接调用 `ovl_progress_pump()` → `prog_update(1, p)` + `hud_tick()`，绕开 JPEG 捕获 hook 期间 NOVA 任务不被调度的限制。
   - 10 格进度块：每格 60px（4 字节对齐）、间隔 4px、总宽 636px；进度向上归档到当前十位（1..10→10 … 81..90→90，91..99 保持 90，真实完成才 100）。

7. **界面、交互与资源精简**
   - 11 套菜单主题（Cloud / Mint / Sky / Peach / Lavender / Teal / Black / Rose / Sand / Ocean / Plum）；卡片/面板/选中块不透明，壁纸功能已完全移除。
   - UI 配色统一：主题柔和彩底、白卡、深色强调；选中行主题色实底 + 浅色文字；焦点边框 3px、圆角 14px；图标圆形底座（普通淡主题色，焦点/启用白/深色反差）；主题色块预览显示当前主题的背景/卡片/强调/选中四色；设置页右侧预览卡使用淡主题高亮底；`Black` 主题统一冷蓝石墨色。
   - 2-bit 四级灰度图标 54 个（28×28，`g_icon()` 解码，`icons_M`）。
   - 预览性能：`FL_LOCAL` 行（WB 暖调/色调、静照与视频的降噪/锐度等 6 项）显示即时变化，耗时引擎/LUT 重建合并到输入停顿 140 ms 后应用（长按最多 300 ms 周期提交一次，松手/离开菜单/非本地项变更/按键切换前强制提交）；改值时只重绘当前行与预览大数值相关条带；提示条单独变化时只重绘提示条覆盖区；列表滑动只重绘列表范围，少刷一条 48 行带。
   - 菜单脏带局部刷新（`menu_dirty_top()` / `menu_dirty_bottom()`）与全像素哈希 `g_band_hash()`，消除主页选中框缺边；菜单选项展开行高上限 70px；System 页保留卡空间（`Card free`）、温度、电池、快门数、固件（原“内存卡使用率”已删除）。
   - 交互手感：惯性衰减加快、越界回弹更快、列表/选择滚动与开关/滑块弹簧更跟手；底部键帽提示间距收紧、底部文字提亮。

8. **保留的 NOVA 能力**
   - 自定义快门声（`src/shutsnd.c`）：48 KiB PCM 缓冲（约 0.5 s @ 48 kHz/16-bit 单声道），支持 `SHUTTER.WAV` 与 `SHUTTER1..5.WAV`、48/24 kHz、16-bit/8-bit PCM WAV，4 档响度与试听。
   - 自定义关机画面（`src/splash.c` + `tools/mk_splash.py`）：卡根 `SPLASH.BIN`（<= 38,912 B，原厂 type-7 调色板 RLE），可设最长 2.0 s 额外停留。
   - 胶片颗粒 / 柔光 / 光晕 / 日期水印（`src/g9grain.c`）、Tone tuner / Colour mixer（`src/looks.c`、`src/lut3d.c`）、3D LUT 与 Live LUT（`src/cube.c`、`src/lutc.c`、`NOVALUTS.BIN`/`IDX`、`GX3` 槽位、`\LUTS\NAMES.TXT` 中文别名）。
   - 隐藏画质 / Open gate / 4K 24p / Synchro Scan（`src/pages.c` 视频页）、峰值对焦增强（`src/peaking.c`）、电子水平仪定制（`src/level.c`）、触控惯性与防误触（`src/menu.c`、`src/ui.c`）。

## 目录结构

| 路径 | 说明 |
| --- | --- |
| `src/` | 固件补丁与 UI 核心 C / Thumb-2 汇编源码 |
| `cn/` | 中文引擎（`cn/src/cn.c`、`cn_hooks.c`、`i18n_renamed.c`）、翻译表 `cn/lang/zh.txt`、字体子集 `cn/fonts/`、打包/校验工具 `cn/tools/`、`build-map.sh` 构建入口 |
| `sdk/` | 机身固件符号头（`gx80.h`、`gx80_state.h` 等），v1.3 使用 `sdk13/`（由 `mkv13.py` 生成） |
| `tools/` | `mksites.py`（生成 `unhook_tab.inc`）、`mk_splash.py`、`mk_shutter_wav.py`、`mklook.py`、`cube2gx3.py`、`fhd_repair.py`、`port13/`（v1.2→v1.3 地址迁移工具） |
| `gen/` | 资产、字库、LUT/查找表生成脚本与源素材 |
| `host/`、`test/`、`emu.py` | PC 端模拟器、Unicorn 仿真与测试脚本 |
| `docs/` | 工程设计文档与 `USER_GUIDE_CN.txt` 中文使用/制作指南 |
| `opt_removed_dead_src_b518/` | 已移出构建的历史源码（`minihud`、`g9_night`、`natmenu`），仅存档不参与编译 |

活跃核心模块：`fw.c`（主循环/渲染）、`feat.c`（配置 `NOVA.CFG` 与功能调度）、`pages.c`（全部菜单页与延迟合并应用）、`menu.c`/`ui.c`/`gfx.c`（界面与绘制、脏带局部刷新）、`lcdcal.c`（屏显校色）、`shutsnd.c`（快门声）、`splash.c`（关机画面）、`g9grain.c`/`monograin.c`（颗粒/光晕/降噪锐度注入）、`looks.c`/`lut3d.c`/`cube.c`/`lutc.c`（Look/LUT）、`expo.c`（曝光/视频/回放修复）、`peaking.c`、`level.c`、`ovl.c`/`hud.c`（进度 HUD）、`g9menu.c`/`g9_*.c`（菜单辅助）、`assets.c`（2-bit 图标）。`src/` 为 v1.2 地址文本；v1.3 由 `mkv13.py` 重定位生成 `out/v13/tree` 后再编译，**不要直接用 `src/` 编译 v1.3**。

## 配置持久化（`NOVA.CFG`）

卡根 `NOVA.CFG` 保存全部菜单设置；缺失的键自动取默认值，越界值回落默认/0。b527 相关的键：

| 键 | 范围 | 说明 |
| --- | --- | --- |
| `lut_strength` | 0..100 | LUT 总强度（重启恢复） |
| `look_strength` | 0..100 | 单张 LUT/胶片强度 |
| `nr_mode` | 0..3 | 静照降噪挡位（对应 NR 0/4/8/12；`4` 为内部禁用哨兵） |
| `still_sharp` | 0..3 | 静照锐度（Default/Low/Medium/Max） |
| `video_nr` | 0..3 | 视频降噪挡位 |
| `texture` | 0..3 | 视频锐度 |
| `grain` | 0..3 | 照片颗粒：Off/Low/Standard/High（默认 0） |
| `grain_ver` | 0..1 | 颗粒四挡编码标记（本版写 1；缺键按旧五挡迁移） |
| `img_ver` | 0..1 | 降噪/锐度四挡编码标记（本版写 1；缺键按旧三挡迁移） |
| `lcdc0`..`lcdc14` | -50..50 | 屏显校色 15 轴，默认 0 |
| `ecm` | 0..1 | M 档曝光补偿，默认 1（旧 `cfgreg<4` 文件中的 0 迁移为 1） |
| `cfgreg` | 内部标记 | 配置格式版本，本版写 4 |
| `theme` | 0..10 | 11 套菜单主题（含旧主题值迁移） |

恢复默认：菜单「Tools → Reset NOVA settings」（`feat_reset_all()` 同步 `lcdcal_reset()` / `lcdcal_restore()`）或直接删除 `NOVA.CFG`。

## 构建

### 依赖

- LLVM：`clang`、`ld.lld`、`llvm-objcopy`、`llvm-nm`（Windows 上通常在 `C:/Program Files\LLVM\bin`，`build-map.sh` 会自动探测）。
- Python 3：打包字库需 `pillow`（`mkzh.py`）；`mk_splash.py` 需 `pillow`；部分回归脚本需 `numpy` / `capstone`。
- v1.3 需在源码根同级自备解密固件目录（`decrypted_v12/`、`decrypted_v13/`、`decrypted_v12loader/`）并通过 `GX80_ROOT` 指定（或复用随包说明中的现有重定位树，但发布包本身不带 `out/`、`cache/`）；v1.2 不需要。

### 1. 编译主固件（v1.2 / v1.3）与调度器

```bash
# v1.2（输出 out/cn/cam/GX80LDR_nova.BIN，release+test 两种口味）
FLAVOUR=release sh cn/build-map.sh

# v1.3：先生成重定位树（需解密固件），再编译（输出 out/cn/cam13/GX80LDR_nova.BIN）
python3 tools/port13/mkv13.py "$PWD" "$PWD/out/v13/tree"
GX80_ROOT=/path/to/decrypted_root FW=13 FLAVOUR=release sh cn/build-map.sh

# 调度器 out/card/GX80LDR.BIN（<= 2048 B）
mkdir -p out/card
clang --target=armv7a-none-eabi -mthumb -mcpu=cortex-a7 -mfloat-abi=soft -Oz \
  -fomit-frame-pointer -ffreestanding -fno-builtin -nostdlib -fno-unwind-tables \
  -fno-asynchronous-unwind-tables -fno-pic -mno-unaligned-access \
  -ffunction-sections -fdata-sections -Isdk -Isrc \
  -Wall -Wno-misleading-indentation -Wno-parentheses -Wno-unused-function -Werror \
  -c src/fwdisp.c -o out/card/fwdisp.o
ld.lld -T fwdisp.ld --gc-sections out/card/fwdisp.o -o out/card/fwdisp.elf
llvm-objcopy -O binary out/card/fwdisp.elf out/card/GX80LDR.BIN
```

发布包 `逆向工具/工作区脚本/build_v13_b353.ps1` 是本次实际使用的 v1.3 构建脚本（环境变量 `NOVA_MAIN`、`GX80_ROOT`、`LLVM`）；发布包的 `卡内文件/` 已含本次通过校验的成品，可跳过编译直接写卡。

### 2. 重新打包中文字库

```bash
python3 cn/tools/mkzh.py -o out/NOVAZH.BIN
python3 cn/tools/mkzh3.py out/NOVAZH.BIN out/NOVAZH2.BIN
python3 cn/tools/zh_verify.py out/NOVAZH.BIN
```

`NOVAZH.BIN` 与 `NOVAZH2.BIN` 写入卡根；`zh_verify.py` 应按固件读回方式校验（预期 0 失配）。

### 3. 写卡

将 `out/card/GX80LDR.BIN`、`out/cn/cam/GX80LDR_nova.BIN`（改名 `NOVA12.BIN`）、`out/cn/cam13/GX80LDR_nova.BIN`（改名 `NOVA13.BIN`）、`NOVAZH.BIN`、`NOVAZH2.BIN` 复制到 FAT32 SD 卡根目录（与 `DCIM` 同级）；`NOVALUTS.BIN`、`NOVALUTS.IDX`、`LUT07..11.GX3`、`SHA1SUMS.TXT` 与可选 `SHUTTER.WAV` / `SPLASH.BIN` 同样放卡根。详见 [`docs/USER_GUIDE_CN.txt`](docs/USER_GUIDE_CN.txt) 与发布包 `安装说明.txt`。

## 已知限制与回退

- 屏显校色为近似实现：各轴强度与 GX9 真机不保证等值，硬件写入尚未逐项实机标定；出现异常请取电池，或写回 b502 并删除 `NOVA.CFG` 中的 `lcdc` 行。
- `NR 0` 低于机身菜单 -5 下限，属实验性选项。
- 临时回到原厂界面：重命名或删除卡根 `GX80LDR.BIN` 后开机；恢复默认设置：`Tools → Reset NOVA settings` 或删除 `NOVA.CFG`。
- 升级后首次开机请检查降噪/锐度/颗粒三项（旧三挡或五挡值会按上述迁移表重新解释）。
- 本项目为社区定制固件，刷写风险自担；请先确认机身固件版本（v1.2 / v1.3）并备份卡内数据。

## 许可

基于 NOVA（Copyright (c) 2026 frxncyyy and the NOVA contributors，MIT + Commons Clause）。完整许可见 [`LICENSE`](LICENSE)。
