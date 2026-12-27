# NOVA 中文定制固件 · 松下 Lumix GX85 / GX80

本仓库是开源项目 **[NOVA](https://github.com/frxncyyy/nova)**（**最原版英文版**，最新发布 **v1.0.0 / 2026-12-02**，下文称「上游原版」）的**中文定制分支**。它不是原版本身，也不只是翻译汉化：在上游 SD 卡载荷基础上重建了中文/英文界面、精简了 S9 菜单与相机菜单主题、替换了内置 LUT 库与卡根 LUT 槽位，并新增真实胶片颗粒/光晕、Thumb-2 加速、53 槽表缓存与整页预热、15 轴屏显校色、双套四挡降噪/锐度等自研功能。**当前最新发布：v4.73（2026-12-26，b527 线）**；基准发布：**b527（2026-12-19 最终版）**。

> 对比基准固定为上游 `frxncyyy/nova` 的 **`NOVA 1.0.0`** 英文原版 SD 卡包 `NOVA-1.0.0.zip`（1,267,168 B，SHA-256 `844a89cff973cfb0728ef96784239b20aaf9ec9bffdf9740c5217d0f8461cc8c`，构建日期 2026-12-02T14:54:23Z，loader API level 1）。本版与上游**共享 loader API level 1 与机身固件 1.2 / 1.3 支持**，但卡内文件集合和内存布局不同，**不可混拷**。

本仓库为**完整开源仓库**：可直接写卡的成品（`卡内文件/` 与 `v4.73-发布包/卡内文件/`）、最新 v4.73 完整源码（`源码/NOVA-b527-v4.73/`，232 项）、b527 活跃源码（`源码/NOVA_CN-main/`）、逆向/构建/回归/打包工具（`逆向工具/` 与源码内 `tools/`、`gen/`、`host/`）、逐版本研究报告与界面预览（`v4.73-发布包/研究报告/`、`预览/`）、验收报告与机内遥测（`验收报告/`），以及全套中文/英文说明与 SHA-1 / SHA-256 校验清单。

> 仅包含 NOVA SD 卡载荷本体、中文包与全部自研源码/工具；**不含**上游首次写机安装器（NOVA Installer / Remove NOVA）、1080p USB Webcam 应用、解密后的 Panasonic 原厂固件镜像、`out/` 编译产物与编译缓存。纯原厂机身请先按上游 Installer 或 `安装说明.txt` 第三节完成首次加载器写入，之后更新只需替换卡根文件。

---

## 与最原版英文 NOVA 的对比（上游 v1.0.0 ↔ 本定制版 v4.73）

### 1. 定位、发行与适配范围

| 维度 | 上游最原版英文 NOVA v1.0.0 | 本中文定制版 v4.73 |
| --- | --- | --- |
| 仓库与性质 | [`frxncyyy/nova`](https://github.com/frxncyyy/nova)，面向 GX80/GX85/GX7 Mark II 的英文原版社区固件，作者标注 **pre-release** | 本仓库，基于上游载荷的中文定制与扩展分支，独立版本线（b527 → v4.73） |
| 版本时间 | 2026-12-02（v1.0.0，唯一正式 release） | b527 基准 2026-12-19 → v4.61…v4.73，最新 v4.73 于 2026-12-26 |
| 适配机身 / 固件 | DMC-GX80 / GX85 / GX7 Mark II；原厂固件 **1.2 / 1.3**；loader API level **1** | Lumix GX80 / GX85；原厂固件 **1.2 / 1.3**；loader API level **1**（一致） |
| 实机验证状态 | 作者在自己的 GX80（region EG）固件 1.2/1.3 上完整实机测试，含安装器、Remove NOVA、全部功能与 USB Webcam；**macOS 包未在 Mac 测试** | b527 基准有 ARM 重建逐字节一致与机内遥测；v4.70/4.72/4.73 以 Unicorn 与 PC 模拟器逐字节对照为主，**真机切换耗时尚未系统量测**；屏显校色硬件写入未逐项实机标定 |
| 发行内容 | `NOVA-1.0.0.zip`（1,267,168 B，9 个卡内文件）+ 跨平台 Installer（Win/macOS/Linux）+ 独立 `NOVA Webcam` 应用（GPL-2.0）+ `NOVA-MANIFEST.json` | `NOVA-b527-v4.73-发布包-20261226.zip`（8,100,072 B，49 项，卡内 23 个文件）+ 解压目录 `v4.73-发布包/` + 全部自研源码、构建与逆向工具、研究报告、预览、SHA-1/SHA-256 清单；**不含 Installer、Remove NOVA 与 Webcam 应用** |
| 许可 | NOVA 与 Installer：MIT + Commons Clause（禁止销售）；Webcam：GPL-2.0 | 继承 MIT + Commons Clause；自研源码、工具、中文语言包与文档一并在本仓库开源；第三方字体/胶片源/LUT 保留各自许可 |
| 首次写机 / 更新 | 首次用 Installer 写入加载器一次；更新只拖卡根文件，不动 `NOVA.CFG` 与 `LUTS/` | 同样需上游 Installer 首次写机；更新只替换本版卡根文件，但**必须整组更新固件与 `NOVAZH2.BIN`**，保留自己的 `NOVA.CFG` |

### 2. 卡内文件逐项对照（原版 9 项 ↔ 本版 23 项）

| 文件 | 上游 v1.0.0 | 本版 v4.73 | 差异说明 |
| --- | --- | --- | --- |
| `GX80LDR.BIN` | 2,008 B<br>`2cf357fb61fa6ab07c4cf0373508d10b85710990` | 2,040 B<br>`ab58e8ee9c643c13bd284f06e273be6b0d7db390` | 调度器重写；按机身固件版本选择 `NOVA12.BIN` / `NOVA13.BIN`，与 v4.70 相同（替换旧 2,048 B 版） |
| `NOVA12.BIN` | 636,900 B<br>`902c93ea97cb5dbeb05908c30293d75489448f13` | 581,664 B<br>`cdb1a3c97e4eeb24bf5b2609b44390679db20a22` | 本版小 55,236 B：中文引擎与自研模块替换 S9 菜单/主题资源；主 RAM 空闲 36,668 B，`_end 0x9018c4` |
| `NOVA13.BIN` | 637,020 B<br>`ec603cfefbc671c82d12c77f980a19ff2ae76a62` | 581,992 B<br>`b4076d03859455a963289d8e59cb475078dff8b3` | 本版小 55,028 B；主 RAM 空闲 36,348 B，`_end 0x901a04` |
| `NOVALANG.BIN` | 183,584 B<br>`89ecd4ef53b4ef86cbcb62eba83fe1fb51203ee0` | **无（已移除）** | 原版多语言包（英/意/德/法/西完整 + 芬/波/俄/葡/荷部分）；本版移除，只保留中文/英文 |
| `NOVAZH.BIN` / `NOVAZH2.BIN` | 无 | b527 基准含 `NOVAZH.BIN` 721,390 B；v4.73 仅 `NOVAZH2.BIN` 270,930 B<br>`786f6f81a22f97f61a3ac713935516e33ff3757b` | 本版新增中文引擎按需字库（748 条 / 581 字符 / 6 字号），缺字安全回退英文；`NOVAZH2.BIN` 必须与固件同步更新 |
| `THEME2UI.BIN` / `THEMEDCW.BIN` | 42,356 B / 74,172 B<br>`f331c13c…` / `ddae15e4…` | **无（b157 / b168 起移除）** | 原版 S9 风格菜单与相机原生菜单主题资源；本版源码仍留 `theme2.c` / `s9menu.h` 但不参与精简构建，改 11 套内置菜单主题 |
| `NOVALUTS.BIN` | 721,120 B<br>`499fd5c27665e68ca0d9149702010213946de237` | 157,060 B<br>`0d4f9af9e11edf5f724d6f3136a20c03cc4c48b2` | 内置胶片/LUT 库大幅精简（约为原版 21.8%）；v4.69 起 29 槽 LUT 缓存迁入 `.far`，v4.72 起扩为 53 槽 |
| `NOVALUTS.IDX` | 无 | 1,428 B `1e8f7ee046ec486f120a8c7a1b01417862039392` | 本版 LUT 索引文件 |
| `LUT01.GX3` – `LUT06.GX3` | 无（原版用 `LUTS/*.CUB` 自定义） | 各 2,203 B（柯达 5207 / 胶片 / 古早 / 徕卡 / 电影 / 晴天） | 本版随包预置卡根 LUT 槽位 01–06 |
| `LUT07.GX3` – `LUT11.GX3` | 无 | 各 2,203 B（富士CC / 富士NC / 冷白皮 / 理光负片 / 理光正片） | 本版新增 5 款 GX3 LUT，中文显示名经字库翻译，详见 `LUT中文名-对照表.txt` |
| `NOVA-MANIFEST.json` | 1,353 B | 无 | 原版 JSON 清单；本版用 `SHA1SUMS.TXT`、`SHA256SUMS.txt`、发布包 SHA256 与仓库 `MANIFEST-GITHUB-SHA256.txt` |
| `README.txt` | 1,062 B（英文） | `README.txt` + `发布说明.txt` + `安装说明.txt` + LUT 对照/说明 | 本版中文文档更完整，另有 11 篇逐版本研究报告与 8 张预览 |
| 其他卡根文件 | 无 | `NOVA.CFG`（可选示例）、`SHUTTER.WAV`、`LUT07-11-说明.txt`、`SHA1SUMS.TXT`、`SHA256SUMS.txt` | 本版可选素材与校验清单；`NOVA.CFG` 保留用户自有配置时可跳过 |

### 3. 功能对比矩阵

**语言、菜单与界面**

| 功能 | 上游最原版英文 NOVA v1.0.0 | 本中文定制版 v4.73 |
| --- | --- | --- |
| 语言 | 英文内置；意/德/法/西完整，芬/波/俄/葡/荷部分（`NOVALANG.BIN`） | **仅中文/英文**；移除 `NOVALANG.BIN`；中文由 `cn/src/cn.c` + `NOVAZH2.BIN` 实现，缺字库时回退英文；胶片架名称保持英文，Live LUT 列表显示中文名 |
| S9 风格全设置菜单 | 有：145 项相机设置统一入口 + My Menu | **无**：b167 起 `s9menu.c` 不编译，仅保留空 stub |
| 相机原生菜单主题 | 有：Camera menu theme（`THEME2UI.BIN` / `THEMEDCW.BIN`） | **无**：b157 起移除，`theme2` 不参与构建 |
| 主题与图标 | 原版主题系统 | **11 套菜单主题**（Cloud/Mint/Sky/Peach/Lavender/Teal/Black/Rose/Sand/Ocean/Plum）、54 个 2-bit 四级灰度 28×28 图标、圆形图标底座、不透明卡片与主题四色块预览；**移除壁纸功能**与"内存卡使用率" |
| 其他菜单能力 | 启动指示、快门数、设置自动保存、Peek | 全部继承；System 页保留 `Card free`、温度、电池、快门数、固件 |

**胶片、LUT 与成像**

| 功能 | 上游最原版英文 NOVA v1.0.0 | 本中文定制版 v4.73 |
| --- | --- | --- |
| 胶片模拟 | 82 款胶片 + 14 种 Lumix looks、Film WB、Tone tuner、Colour mixer、硬件 3D LUT | 继承引擎，内置库精简为 157,060 B `NOVALUTS.BIN`；胶片架名称不翻译 |
| 实时 LUT（Live LUT） | 300+ 内置 LUT + 自定义 `LUTS/*.CUB`，支持 V-Log L base | 继承 3D LUT / Live LUT；新增卡根 `LUT01–11.GX3`；从 Live LUT 显示列表移除 Fuji FP-100C、Polaroid、X-T3 系列；新增 `lut_strength` 记忆与自适应切换间隔 |
| 胶片颗粒 | 五挡：`Film default / Off / Low / Standard / High`，可选 fine grain 或相机 Rough grain | **删除 Film default，改显式四挡** `Off / Low/Fine / Standard/Mid / High/Coarse`（`grain=0..3` + `grain_ver=1` 迁移）；新增真实胶片颗粒、彩色染料颗粒、**日期水印**与**软阈值三尺度光晕**（与颗粒解耦，仅 JPEG） |
| 颗粒渲染性能 | 原版 C/标量路径 | **v4.70 新增 `src/g9grain_arm_asm.h` Thumb-2 手写汇编热点 + 彩色/亮度融合**：Unicorn 估计指令数较 v4.69 降约 18.1%，18/18 + 24/24 逐字节输出不变（真机耗时未测） |
| 降噪与锐度 | 相机原生 + 视频 Texture（实验性） | **双套四挡**：静照 `nr_mode` + `still_sharp`，视频 `video_nr` + `texture`，由 `video_guard` 隔离；`img_ver=1` 自动迁移旧配置 |
| 屏显校色 | 无 | **新增 15 轴 LCD 校色**（明度/对比度/饱和度/色温/色调/中间调 + RGB Gain/Offset/Saturation，-50..+50），24 色色卡 + 16 级灰阶预览，存 `lcdc0..lcdc14`；近似实现，硬件写入未实机逐项标定 |

**曝光、视频与连接**

| 功能 | 上游最原版英文 NOVA v1.0.0 | 本中文定制版 v4.73 |
| --- | --- | --- |
| M 档曝光补偿 | 支持（作为可选功能） | 继承并**改为默认开启**（`cfg.ecm=1`，旧配置自动迁移，开机应用一次，只回收 NOVA 自己置的能力位，不改写机身菜单） |
| 视频模式 | Open gate 4:3 24p、真 4K 24p、隐藏 FHD 高码率、无 29:59 限制、Synchro Scan、Frame guides | 保留隐藏画质 / Open gate / 4K 24p / Synchro Scan 等核心视频能力；新增高码率回放头解析修复（同时接受 `1e 00 00 00` 与 `1e 00 03 00 <rate>`） |
| USB Webcam | 1080p 30 fps + 跨平台 `NOVA Webcam` 应用（GPL-2.0） | **不提供**（本仓库仅 SD 卡载荷与中文定制源码，不含 Webcam 程序） |
| 首次安装器 | Windows / macOS / Linux `NOVA Installer` + `Remove NOVA` | **不提供**，沿用上游 Installer 完成一次加载器写入 |

**交互、缓存与稳定性**

| 功能 | 上游最原版英文 NOVA v1.0.0 | 本中文定制版 v4.73 |
| --- | --- | --- |
| 触控与重绘 | 大磁贴触控菜单、拖动滚动、Peek | 新增触控防误触修复、`FL_LOCAL` 延迟合并应用（140 ms / 长按 300 ms 周期提交）、行级与提示条局部重绘、菜单脏带刷新 + 全像素哈希、惯性/回弹手感调整 |
| Peek 预览切换缓存 | 基础 Peek | v4.69 29 槽缓存迁入 `.far` 释放约 39 KB 主 RAM → v4.72 扩至 **53 槽** + ±2 邻项预取 + 预览内不写 `NOVA.NEW` → **v4.73 完整页空闲预热整组表**（模拟器 LUT 13 项 / 胶片 26 项进入 Peek 0 次 SD 未命中，真机耗时未测） |
| 开机生效修复 | — | v4.68 修复水平仪尺寸（`level_size`）与峰值对焦增强（`peak_sens`/`peak_noiso`/`peak_col`）开机不生效；水平仪支持原厂/紧凑/迷你与去除黑底，峰值支持 5 档灵敏度与 6 种配色 |
| 渲染进度 | — | 渲染 worker 在每 10% 档直接泵进度，10 格 × 60 px 修复 |
| 快门声 / 关机画面 | 见上游文档 | 保留并扩展自定义快门声（`SHUTTER.WAV`、`SHUTTER1..5.WAV`，4 档响度、当场试听）与 `SPLASH.BIN` 关机画面（≤ 38,912 B） |

### 4. 兼容性与切换结论

- **相同**：都是仅运行在 SD 卡上的非侵入式载荷，只改 RAM，不动机身内部存储；都面向 GX80/GX85 原厂固件 **1.2 / 1.3**，loader API level 1，拔卡或删除卡根 `GX80LDR.BIN` 即回原厂界面；首次写机都需要上游 Installer。
- **不同**：上游的 `NOVALANG.BIN`、`THEME2UI.BIN`、`THEMEDCW.BIN`、`NOVA-MANIFEST.json` 在本版不存在；本版的 `NOVAZH2.BIN`、`NOVALUTS.IDX`、`LUT01..11.GX3` 在上游不存在；`GX80LDR.BIN`、`NOVA12.BIN`、`NOVA13.BIN`、`NOVALUTS.BIN` 同名但大小、哈希与内存布局完全不同。
- **严禁混拷**：不要把上游 `NOVA-1.0.0.zip` 的文件与本版文件混合放在同一张卡上。从原版切到本版或反向切换，先清空卡根原有的 NOVA 相关文件，再整组复制目标版本，按需保留自己的 `NOVA.CFG`（注意四挡 NR/锐度、颗粒与 `img_ver`/`grain_ver` 迁移表）与 `LUTS/` 目录；原版与上游 Installer 请从 [`frxncyyy/nova` releases](https://github.com/frxncyyy/nova/releases) 获取。

### 5. 本版相对原版的优点（流畅度优先）

> 口径说明：上游 v1.0.0 与本版共享 Peek、自动保存、颗粒安装、进度条等基础代码路径，下列卡顿成因在原版同样存在。量化数字来自本版开发过程中对 **v4.69 / v4.70 基线**跑的 Unicorn 与 PC 调试模拟器（原版 v1.0.0 未在同一套调试脚本下计数，因此不虚构「对原版的百分比」）。所有结果均保持**输出逐字节不变**或**UI 逐字节不变**，流畅度优化不靠牺牲画质换取。

#### ① 流畅度（核心优势，按卡顿来源逐条列出）

| 卡顿场景 | 上游原版 v1.0.0 的机制 | 本版 v4.73 的改法 | 量化证据 |
| --- | --- | --- | --- |
| **Peek 快速切 LUT / 胶片** | 首轮逐项读卡：胶片表从 `NOVALUTS.BIN` 每次读 2,187 B，LUT 读 `.GX3`；29 槽缓存被胶片与 LUT 互相挤出，`film_cache` 仅 18 槽（与 v4.70 同源） | v4.69 把 29 槽缓存整体搬入 `.far` 释放主 RAM → v4.72 扩到 **53 槽**（FAR 29 + 主 RAM 24×1641 = 39,384 B）+ ±2 邻项预取（80 ms）→ **v4.73 在完整 LUT 页 / 胶片架空闲 150 ms 后整页预热整组表**，进 Peek 后仍保留 ±2 兜底 | 26 片胶片组来回扫 51 次：v4.70 基线首轮 **26 次全 FC-MISS** → v4.72 仅进入预览初始 1 次未命中；v4.73 整页预热后 LUT 13 项 / 胶片 26 项进入 Peek **0 次 SD 未命中**，胶片 20×b2、25×b1 全 CB-HIT，只等 264 ms 再快切也全命中 |
| **预览 / 菜单内自动保存写卡** | 静默约 1 s 即写 `NOVA.NEW`（写 + 读回校验三次 SD 操作），点按间隔约 1 s 时正好夹在两次按键之间 | v4.66 菜单内安静窗口与 debounce **1.0 s → 2.5 s** 并重置打开菜单计时；v4.72 **compact 预览期间完全禁写 `NOVA.NEW`**（退出预览或关菜单后照常保存） | 间隔约 1.19 s 的连按脚本：v4.65 最后一次改动后 **1.05 s** 触发写卡 → v4.66 静默 **2.64 s** 才写；v4.72 LUT / 胶片预览全程 **autosave 事件 = 0** |
| **开颗粒时打开菜单 / 移动光标 / 确认选项** | 800 ms 后 `grain_apply()` 在完整菜单开着时重装颗粒（`grain_set` + `g9g_hook_set3`，历史实测 **30–45 ms**），且菜单背后颗粒 stage 一直在算 | v4.65 `grain_pause()` / `grain_resume()` + 完整菜单期间抑制一切颗粒安装，补丁不卸载、stub 直通；关闭菜单或进入 Peek 才恢复并按需应用一次，Peek 里仍能看到实时颗粒效果 | 调试日志：打开+移动光标期间 `GRAIN_SET = 0`；菜单内改强度为 `suspended skip`；关闭时只 `GRAIN_SET` 一次；Peek 往返第二次为 `cachehit` |
| **改值时引擎 / LUT 重建与整屏重绘** | 每项改动即时触发昂贵重建与整屏刷新 | b527 `FL_LOCAL` 行显示即时变化、昂贵引擎/LUT 重建合并到输入停顿 **140 ms** 后（长按最多 300 ms 周期提交），松手/离菜单/切换前强制提交最终值；改值只重画当前行与预览数值条带，提示条单独重绘，列表滑动少刷一条 48 行带；菜单脏带局部刷新 + 全像素哈希 | 同一脚本下减少重复重建与整屏合成；UI 5 页 + 2 张 Peek 截图与 v4.70 逐字节一致 |
| **compact 预览每步多余合成** | 脏区下沿到 480，面板只到 334，336..480 三条带每步仍合成并 hash | v4.72 首帧全屏，之后只刷 `PK_Y..PK_Y+PK_H = 64..334`，toast 时临时扩到 480 并结束后多清一帧 | 每步少合成/hash 3 条带；画面逐字节不变 |
| **颗粒渲染本身（出片耗时）** | C / 标量热点路径 | v4.70 新增 `src/g9grain_arm_asm.h` 手写 **Thumb-2 汇编**（3×3 卷积行 + 噪声 hash 行）+ BT.601 精确代数抵消（非近似）+ 彩色/亮度**单遍融合** `g9g_band_fused`，省掉一遍整幅 Y 读取 | Unicorn Cortex-A7、16MP 估计动态指令数相对 v4.69：亮度 −18.7%、彩色 −15.9%、分开合计 −17.2%、**融合 1,381.0M → 1,131M（−18.1%）**；18/18 + 24/24 逐字节一致。**这是指令计数，不是相机毫秒** |
| **主 RAM 与缓存容量互相挤压** | 29 槽 LUT 缓存与中文包争用主 RAM | v4.69 缓存整体迁 `.far`，主 RAM 空闲 39.3 KB → 78.7 KB；v4.72 用其中 39,384 B 扩到 53 槽，仍完整保留中文包 need 26,302 B（余 9,986 / 10,306 B） | 85 个 LUT 连续读两遍 170/170 成功，29 槽淘汰正确；`.far` 尾余 960 B（v13）/ 1,216 B（v12）未变 |
| **渲染进度假卡** | JPEG 捕获 hook 期间相机不调度 NOVA 任务，进度不刷新 | 渲染 worker 每跨 10% 档直接调用 `ovl_progress_pump()` 刷新 HUD，10 格 × 60 px | 进度真实推进，不再长时间停在同一格 |
| **触控滑动 / 动画手感** | 列表停止后易误触上方条目，冗余翻页/回弹动画 | 修复 `ui_hits_relist` 命中区间每帧同步；移除冗余翻页与回弹动画；惯性衰减 330→230 ms、越界回弹与列表/开关弹簧参数重调 | 防误触与跟手度提升；零 RAM 增加 |

#### ② 其他相对优点

- **完整的中文体验**：中/英文双语、按需字库 `NOVAZH2.BIN`（748 条 / 581 字符 / 6 字号，缺字回退英文）、Live LUT 中文名对照、口语化帮助文字；上游则是英文 + 多语言包（意/德/法/西完整，若干语言部分）。
- **更多机内自定义与成像控制**：15 轴屏显校色（24 色色卡 + 16 级灰阶预览）、静照/视频分离的双套四挡 NR 与锐度、真实胶片颗粒 + 日期水印 + 与颗粒解耦的三尺度光晕、五款新增 GX3 LUT、11 套菜单主题与 54 个 2-bit 图标、自定义快门声与关机画面。
- **默认行为更顺手**：M 档曝光补偿默认开启并自动迁移旧配置；v4.68 修复水平仪尺寸与峰值增强开机不生效；高码率回放头解析修复。
- **全部自研源码、工具与逐版本研究报告开源**：从 b527 到 v4.73 的 11 篇研究报告、8 张预览、模拟器与逆向构建工具、SHA-1 / SHA-256 清单均在仓库内，可复现、可回退。

#### ③ 边界（不吹牛）

- 上表所有流畅度数字均来自 **Unicorn ARM 与 PC 调试模拟器**，不是真机毫秒；**真机切换与出片耗时尚未系统量测**，请以实机表现为准。
- 整页预热需在 LUT 页 / 胶片架停留约 **0.5–1 s**；一进页面立刻进 Peek 并极快连点，仍可能读一两次卡；长按 PLAY/Fn2 直接从拍摄画面进 Peek 没有整页预热阶段；`.cube` LUT 与 V-Log base 卡 LUT 不预热。
- v4.72 起为消除预览写卡，在 Peek 内直接断电可能丢失最后一次预览选择（正常退出预览/关菜单会保存）；菜单外字形缓存缩至约 10.3 KB，对菜单外中文 HUD 的影响需真机确认。
- 功能上并非上游超集：本版不含上游 Installer、Remove NOVA、1080p USB Webcam 应用、S9 全设置菜单与相机菜单主题、多语言包；屏显校色为近似实现，硬件写入未逐项实机标定；`NR 0` 属实验性选项。

---

## 当前最新发布（v4.73 · 2026-12-26）

**一句话**：v4.70 完成颗粒渲染加速（Thumb-2 手写汇编 + 彩色/亮度融合，输出逐字节不变）；v4.72 提升预览（Peek）切换流畅度（表缓存 29→53 槽、邻项预取、预览内不写卡、紧凑预览脏区收紧）；v4.73 再优化为完整页空闲预热整组表。**画面效果、滤镜、CFG 键与 v4.70 一致，UI 5 页 + 2 张 Peek 截图与 v4.70 逐字节相同**；真机切换耗时尚未量测。

最新卡内文件位于 `v4.73-发布包/卡内文件/`（共 23 个文件，复制到 SD 卡根目录，与 `DCIM` 同级；`NOVA.CFG` 为可选示例配置，不想改自己的设置就跳过）：

| 文件 | 大小 (B) | SHA1 | 说明 |
| --- | ---: | --- | --- |
| `GX80LDR.BIN` | 2,040 | `ab58e8ee9c643c13bd284f06e273be6b0d7db390` | 调度器，按机身固件版本自动选择 v1.2 / v1.3 载荷（与 v4.70 相同，旧 2,048 B 版需替换） |
| `NOVA12.BIN` | 581,664 | `cdb1a3c97e4eeb24bf5b2609b44390679db20a22` | 主载荷 v1.2（`_end 0x9018c4`，主 RAM 空闲 36,668 B） |
| `NOVA13.BIN` | 581,992 | `b4076d03859455a963289d8e59cb475078dff8b3` | 主载荷 v1.3（`_end 0x901a04`，主 RAM 空闲 36,348 B） |
| `NOVAZH2.BIN` | 270,930 | `786f6f81a22f97f61a3ac713935516e33ff3757b` | 中文字库（v4.70 起版本，未随 v4.73 改动；必须与固件一起更新） |
| `NOVALUTS.BIN` | 157,060 | `0d4f9af9e11edf5f724d6f3136a20c03cc4c48b2` | 内置胶片 / LUT 库 |
| `NOVALUTS.IDX` | 1,428 | `1e8f7ee046ec486f120a8c7a1b01417862039392` | LUT 索引 |
| `LUT01.GX3` | 2,203 | `73b12b49bc9e5efef8200c2cb2b95f359fd4daa1` | 卡根 LUT 槽位 01（原厂保留） |
| `LUT02.GX3` | 2,203 | `9aa85af1c4be57a35cef200000e9691d97de49d8` | 卡根 LUT 槽位 02（原厂保留） |
| `LUT03.GX3` | 2,203 | `3f76474a7767e4f75b8409fdf2420c9e1f94e96f` | 卡根 LUT 槽位 03（原厂保留） |
| `LUT04.GX3` | 2,203 | `35a2b50f3b7ecf364f9ee1b92b729aa71176babd` | 卡根 LUT 槽位 04（原厂保留） |
| `LUT05.GX3` | 2,203 | `a0c00ca0d7d17651a354dbed9b17ece97431d1d2` | 卡根 LUT 槽位 05（原厂保留） |
| `LUT06.GX3` | 2,203 | `eef7b74a10f5d83c13c0b40c3f1587b629f612c9` | 卡根 LUT 槽位 06（原厂保留） |
| `LUT07.GX3` | 2,203 | `bb8dec0f780c48c59a9f999352d47100a32f14ce` | 富士 CC / FujiCC（中文名由字库翻译） |
| `LUT08.GX3` | 2,203 | `39ffe025c28cf7f22ae759cafb9826457ecfd0f7` | 富士 NC / FujiNC |
| `LUT09.GX3` | 2,203 | `c9ee8fdfbba088887c8614a1041086063366f523` | 冷白皮 / CoolWhite |
| `LUT10.GX3` | 2,203 | `9c6006604fc544df8166073424d2e5d7fcf0fb5d` | 理光负片 / RicohNeg |
| `LUT11.GX3` | 2,203 | `96cdc652d120ce8d39c0c7ad545c5865d64980ab` | 理光正片 / RicohPos |
| `LUT07-11-说明.txt` | 2,155 | `305dc9fdfe678ee2bbdbb1cf3c77a8b3a33505e4` | 新增 5 个 GX3 LUT 的中文名、来源与 SHA1 对照 |
| `LUT中文名-对照表.txt` | 1,183 | `529480236544f3ac07f0ee592170a30c23b1267d` | Live LUT 列表中文名完整对照 |
| `NOVA.CFG` | 1,722 | `721cc0b10c75d1b98791f6a0a5219a808a3e909c` | 可选示例配置（沿用 v4.55，无 `date_fmt` 默认短日期；保留自己的配置请跳过） |
| `SHUTTER.WAV` | 36,776 | `bfee2c53d524e1ecb9806184c4c339fba212bbe0` | 可选自定义快门声示例 |
| `SHA1SUMS.TXT` | 595 | `4c3168b9ecf6e8ee27f3f28f387908821eb83674` | 11 项核心卡内文件 SHA-1 清单（无 BOM，LF） |
| `SHA256SUMS.txt` | 859 | `17c8c7b54ade76b585dc85efd56d547158b8ca21` | 同一组 11 项 SHA-256 清单 |

关键文件 SHA-256（与 `v4.73-发布包/卡内文件/SHA256SUMS.txt` 一致）：

| 文件 | SHA-256 |
| --- | --- |
| `GX80LDR.BIN` | `b8b9bb015b29c8335dbf16c9b177c1e445faeff9d3fffc18725b3e440d21cc05` |
| `NOVA12.BIN` | `e92a48a33d8d7a8ddf5aced5b090c9b0d8f8701f603e34fdd0d57e91c218108b` |
| `NOVA13.BIN` | `26aa89dd405535f455786d077a88ffb2f8949560d3b33fbd46d7edf024b99e89` |
| `NOVAZH2.BIN` | `934a9c673012fa56277049bb3957caf054d86b9859c054d3233d5afea5bc672b` |
| `NOVALUTS.BIN` | `cd94a34b7bdad4d66b690d36fd49a9836e5f6a33678d29b85cef68d93e6880e7` |
| `NOVALUTS.IDX` | `0866383b145bfbe56208dabec833814982f89029a82d8830806cd20e010f28aa` |

完整校验：`v4.73-发布包/校验/发布包-SHA256.txt`（发布包内每个文件的 SHA-256）、`v4.73-发布包/卡内文件/SHA1SUMS.TXT` 与 `SHA256SUMS.txt`（11 项卡内核心文件）、`v4.73-发布包/校验/`（同组清单副本）；仓库根目录 `MANIFEST-GITHUB-SHA256.txt` 覆盖本 GitHub 仓库全部文件。

发布包归档：仓库根目录 `NOVA-b527-v4.73-发布包-20261226.zip`（8,100,072 B）；解压后的完整发布包目录为 `v4.73-发布包/`（含 `README.txt`、`发布说明.txt`、`安装说明.txt`、`卡内文件/`、`校验/`、`研究报告/` 11 篇、`预览/` 8 张、`源码/NOVA-b527-v4.73-完整源码-20261226.zip`）。另保留历史归档 zip `NOVA-b527-v4.68-发布包-20261225.zip`、`NOVA-b527-v4.70-发布包-20261226.zip` 与 b527 系列。

### v4.73 主要特性（预览切换再优化：完整页空闲预热整组表）

- **背景**：v4.72 后快速连点/按住仍偶尔卡。根因是 Peek 预取只在光标 ±2、80 ms 后进行，快速按键来不及；完整 LUT/胶片页停留时缓存是冷的，刚进 Peek 就切仍会读卡。
- **改法**（仅 `src/menu.c` 的 `preview_prefetch_tick`）：在完整 LUT 页 / 胶片架、非 compact、进入页面 150 ms 后、无 picker/confirm/adj、无 pending look、无按键/触摸的空闲 tick，把当前列表整组表逐一温进 53 槽缓存（LUT 页约 13 项，胶片组最多 26 项，每 tick 最多取 1 个缺失表）；进 Peek 后仍保留 ±2 预取兜底。不解析 `.cube`、不构建 V-Log base；内建 V-Log 从内存拷贝不读卡。
- **验证**（调试模拟器，G 卡 CFG）：LUT 整页等 b60 → warm 13，进 Peek 后新增读卡 0；10 次快切 8 CB-HIT + 2 内建 V-Log，0 次 SD 未命中。胶片组 1（26 片）整页等 b80 → warm 30；Peek 20 次 b2 / 25 次 b1 全部 CB-HIT，0 次 SD 未命中；只等 b8（264 ms）再快切也全命中。UI 5 页 + 2 张 Peek 截图与 v4.70 逐字节一致；双版本 0 warnings；mkv13 0 unresolved。
- **内存**：主 RAM 空闲 36,348 B（v13）/ 36,668 B（v12）；中文包 need 26,302 B 仍保留（余 9,986 / 10,306 B）；非菜单字形缓存 gcap 10,112 / 10,432 B；表缓存 53 槽 = FAR 29 + 主 RAM 24×1641 = 39,384 B；`.far` 尾未变（0x7ffc40 / 0x7ffb40）。
- **写卡记录**：G 卡 3F66CBCA（12/12 清单，CFG b896d7f8… 未动，非根 99）、H 卡 DD20814C（11/11，CFG d459c44b… 未动，非根 70）；写前备份目录 `card-backup-G-3F66CBCA-before-v473-20261226` / `card-backup-H-DD20814C-before-v473-20261226`。**真机耗时尚未量测。**

### v4.72 主要特性（Peek 切换优化）

- **根因**（调试模拟器）：胶片组 26 个首次切换全部 FC-MISS，每次从 `NOVALUTS.BIN` 读 2,187 B；LUT 首轮读 `.GX3`；`film_cache` 18 槽装不下、`cube_cache` 29 槽被胶片/LUT 表互相挤出；预览停手后仍会写 `NOVA.NEW`；compact 每步还合成/hash 面板下方 3 条带。
- **改法**：`CUBE_CACHE` 29→53（FAR 29 + BSS 24×1641 = 39,384 B）；`feat_preview_warm_lut/film` + menu 预取（80 ms、无 pending look，±2）；compact 预览期间禁写 `NOVA.NEW`（退出预览/关菜单后照常保存）；compact 首帧后只画面板（`PK_Y..PK_Y+PK_H = 64..334`），toast 用全下沿且结束后多清一帧。
- **验证**：v4.70 同脚本整组扫 51 次 look 中首轮 26 次全未命中 → v4.72 只进入预览初始 1 次未命中；LUT 慢/快切 0 次未命中（内建 V-Log 不读卡）；UI 5 页 + Peek 截图与 v4.70 一致；0 warnings / 0 unresolved。详见 `v4.73-发布包/研究报告/NOVA-b527-v4.72-*.md`。
- **注意**：菜单外字形缓存从约 49 KB 缩到约 10.3 KB；Peek 预览中直接断电可能丢最后一次选择。

### v4.70 主要特性（颗粒渲染加速：Thumb-2 热点汇编 + 彩色/亮度融合，效果逐字节不变）

- **① Thumb-2 汇编**（新增 `src/g9grain_arm_asm.h`，`g9grain.c` 在 `__arm__` 下内嵌）：
  - `g9g_apply_row_fast_arm`：kc=40/ka=5/kd=1 的 3×3 卷积 + `amp[y]` 幅度表 + toward-zero /128 + 0..255 clamp；2 像素展开、旋转窗口状态寄存器；只用于 `KERN[0..3]`（相机静态尺寸 class 1/2/3 均 40/5/1），cls=4/5 保留 C。
  - `g9g_noise_row_arm`：完整 rowkey + NOISE_IDX 噪声 hash，4 采样展开；在 `ensure_tables` 里加了 `g_gauss` 的 asm escape，避免编译器把填充/表当死代码删除。
- **② 彩色 + 亮度融合**：
  - chroma 抽成 `chroma_row()`（`chroma_prepare` 一次）；`g9g_chroma_band` 对外行为不变。
  - BT.601 精确化简：luma 分量 dyv/rr/gg/bb 在 Cb/Cr 两行系数和均为 0 的情况下精确抵消，去掉该 pass（不是近似）。
  - 彩色循环 unroll 2→8（编译器展开）；单条 82.3→76.8 指令/对（相对 v4.69 91.3 → −15.9%）。
  - `g9g_band_fused`：以条带为外层、同一行先彩色后亮度，原 Y 源行只从整幅取一次，D/Dc 同一遍产出；halo 原地（D/Dc）和无 halo（A/Ac→D/Dc）都走 fused；fmt 0/1；worker 在 fused 返回非 0 时回退旧路径。
- **指令数**（Unicorn ARM，4592 宽，16MP 估计，**不是相机耗时**）：亮度单独 658.3M→535.3M（−18.7%）；彩色单独 fmt0 722.7M→608.1M（−15.9%）；两者分开合计 1,381.0M→1,143.4M（−17.2%）；融合路径 1,131M（较 v4.69 −18.1%，较本版分开 −1.1%）。
- **验证**：Unicorn Cortex-A7（相机 flags）18/18 逐字节对照 v4.69（6 组宽度/等级/class × luma + chroma fmt0/fmt1，含 2401/2400/2401 跨条带）；fused 24/24 逐字节；模拟器 5 张 UI 截图与 v4.69 逐字节一致；mkv13 0 unresolved；双版本 0 warnings。**真机未测试。**
- **构建**：NOVA13 582,464 B `38029c8a7b5444ee80702482a4ae7c5c73ae4e6a`；NOVA12 582,144 B `33199c3ad340767658e2994fc0c4e5e07055e05f`；NOVAZH2 270,930 B `786f6f81…` 未变；GX80LDR 2,040 B `ab58e8ee…` 未变；free RAM 75,452 / 75,772 B；`.far` 不变。

### v4.68 / v4.69 摘要（v4.73 已包含）

- **v4.68**：修复电子水平仪尺寸（`level_size`）与峰值对焦增强（`peak_sens`/`peak_noiso`/`peak_col`）开机不生效；`feat_boot_apply()` 末尾置 `boot_ui_pending`，`feat_tick()` 在相机回到拍摄画面且菜单关闭时应用一次；默认原厂/关时完全不动原生设置。ECM 与相机设置快照按 v4.42 设计仍不自动恢复。
- **v4.69**：29 槽 LUT 缓存整体搬入 `.far` 尾部（`cube_cache[29][1641]`），主 RAM 空闲 39.3 KB → 78.7 KB；槽数与渲染结果、UI、CFG 键完全不变；85 个 LUT 连续读两遍 170/170 成功，29 槽轮转/淘汰正确；`.far` 尾余 960 B（v13）/ 1,216 B（v12），后续往 FAR 加数据需先腾空间。

### v4.73 安装、验证与注意事项

1. 把 `v4.73-发布包/卡内文件/` 全部 23 个文件复制到 FAT32 SD 卡根目录（与 `DCIM` 同级）覆盖同名文件；只想升固件至少覆盖 `GX80LDR.BIN`、`NOVA12.BIN`、`NOVA13.BIN`、`NOVAZH2.BIN`；保留自己的 `NOVA.CFG` 就跳过该文件。
2. 校验（可选）：对卡根跑 `SHA1SUMS.TXT` / `SHA256SUMS.TXT`（11 项应全通过）。
3. 安全弹出后装回相机开机；首次开机可能略慢（正常）。若当前 `NOVA.CFG` 是 `grain=0`，需进微调页把颗粒强度调成低/标准/高才能跑到 v4.70 的颗粒加速代码。
4. **注意**：整页预热需停留约 0.5–1 s；一进页面立刻进 Peek 并极快连点，仍可能读一两次卡。`.cube` LUT 与 V-Log base 卡 LUT 不预热。Peek 预览中直接断电可能丢失最后一次预览选择（正常退出/关菜单会保存）。
5. **已知旧现象**：64GB exFAT 卡换卡后首次开机约 2 秒可能黑屏自动复位一次，之后正常；32GB FAT32 卡无此现象，不需要拔电池。`NOVAZH2.BIN` 必须与固件一起更新；旧 `NOVAZH.BIN` 不随包也不需要。
6. **回退**：把写前备份中的 `NOVA13.BIN` / `NOVA12.BIN` / `NOVAZH2.BIN` / `GX80LDR.BIN` / `NOVA.CFG` / 清单复制回卡根，或使用旧发布包 `NOVA-b527-v4.70-发布包-20261226.zip`。临时回原厂界面：重命名或删除卡根 `GX80LDR.BIN` 后开机。

---

## 基准发布（b527 · 2026-12-19 最终版）

根目录 `卡内文件/`、根目录 `NOVA-b527-中文固件-发布包.zip` 与 `MANIFEST-SHA256.txt` 为 b527 基准发布，保留作为历史与核对基线。

卡内文件（复制到 SD 卡根目录，`NOVA.CFG` 保留不动）：

| 文件 | 大小 (B) | SHA1 | 说明 |
| --- | ---: | --- | --- |
| `GX80LDR.BIN` | 2,048 | `827cdb555d7d13a679f0bfbdcd97354f15121638` | 调度器，按机身固件版本自动选择 v1.2 / v1.3 载荷 |
| `NOVA12.BIN` | 558,880 | `c59e0245d66373f1172177bf101ebb1f22db866d` | 主载荷 v1.2（`_end 0x008fe4f4`，可用 RAM 49,932 B） |
| `NOVA13.BIN` | 559,280 | `3aa816de61d25dc210226de218c3f1d58b7c5a4d` | 主载荷 v1.3（`_end 0x008fe674`，可用 RAM 49,548 B） |
| `NOVAZH.BIN` | 721,390 | `eead06209d41c3796d939d44af2cc7483ac54c89` | 精简中文字库（748 条 / 581 字符 / 6 字号） |
| `NOVAZH2.BIN` | 259,190 | `cc73c180c14e6fbcbd434c990efd23f1a36d127c` | 中文字库副本（NOVAZH2） |
| `NOVALUTS.BIN` | 157,060 | `0d4f9af9e11edf5f724d6f3136a20c03cc4c48b2` | 内置胶片 / LUT 库 |
| `NOVALUTS.IDX` | 1,428 | `1e8f7ee046ec486f120a8c7a1b01417862039392` | LUT 索引 |
| `LUT07.GX3` ~ `LUT11.GX3` | 各 2,203 | 见 `卡内文件/SHA1SUMS.TXT` | 卡根可写 LUT 槽位 |

可选自定义素材：`SHUTTER.WAV`（或 `SHUTTER1.WAV`…`SHUTTER5.WAV`，自定义快门声）、`SPLASH.BIN`（关机画面，≤ 38,912 B）、`\LUTS\NAMES.TXT`（LUT 中文别名，格式见 `NAMES.TXT-示例`）。

完整校验：`MANIFEST-SHA256.txt`（b527 基准包 573 项文件 SHA-256，基准包共 574 个文件含清单自身）、`卡内文件/SHA1SUMS.TXT`（卡根 12 项 SHA1，顶层 `SHA1SUMS.TXT` 为同一组哈希加说明；行尾 LF）。

完整打包：根目录 `NOVA-b527-中文固件-发布包.zip`（8.99 MB / 8,994,126 B，574 个文件，SHA256 `e3d28c09c093090b0bc64a8df2d7d8cc2b97a3cd16fd495c3ec8681285810db0`），解压后目录结构与基准包一致。

### b527 基准主要特性

- **M 档曝光补偿默认开启**：`cfg.ecm` 默认 `1`，M 档（静照 / 创意视频 M）自动置“可用曝光补偿”能力位，只设/清 NOVA 自己置的位，不改写机身菜单；旧 `NOVA.CFG`（`cfgreg<4`）的旧默认 `ecm=0` 自动迁移为开启，本版保存写 `cfgreg=4`，此时手写 `ecm=0` 才是显式关闭。
- **中文界面与字库**：菜单/帮助/提示中文化，仅保留中文/英文，已移除 `NOVALANG.BIN`；`NOVAZH.BIN` + `NOVAZH2.BIN` 按需加载字形（748 条 / 581 字符 / 6 字号），缺失时安全回退英文；帮助文字已口语化精简；修正 `ISO Auto max. (video)` 误译并补回柔光“与 Halation 互斥”说明，`No card`/`Unknown` 已译。
- **进度条修复（b527 核心）**：渲染 worker 在进度跨过 10% 档时直接调用 `ovl_progress_pump()` 刷新 HUD（实测相机在 JPEG 捕获 hook 期间不调度 NOVA 任务）；10 格 × 60px、间隔 4px、总宽 636px，向上归档到十位（1..10→10 … 81..90→90，91..99 保持 90，真实完成才 100）。
- **微调 / 视频双套四挡降噪与锐度**：降噪 `NR 0 / NR 4（默认）/ NR 8 / NR 12` → NR index `0/4/8/12`（NR 0 低于机身 -5 下限，属实验性）；锐度 `Default / Low / Medium / Max` → 增益 `0/180/228/255`、不写 NR；微调用 `nr_mode` + `still_sharp`（仅静照），视频用 `video_nr` + `texture`（仅视频/实时取景），`video_guard` 隔离；`img_ver=1` 标记四挡编码，旧三挡配置自动迁移，已升级文件不动。
- **颗粒四挡显式化**：`Grain (photos)` 删除“Film default”，固定 `Off / Low/Fine / Standard/Mid / High/Coarse`；`grain=0..3` + `grain_ver=1`，旧五挡配置一次性迁移（胶片默认→Off 等）。
- **屏显校色 15 轴**：明度/对比度/饱和度、色温蓝黄、色调品红绿、中间调，以及 RGB 各自 Gain/Offset/Saturation（-50..+50）；右侧 24 色 sRGB 色卡 + 16 级灰阶实时预览，SET 原色对比；写 GX85 LCD 输出级（近似实现，带 5 处原厂指纹校验），存 `NOVA.CFG` 的 `lcdc0..lcdc14`，重启恢复。
- **LUT 强度记忆**：`NOVA.CFG` 新增 `lut_strength=0..100`（缺失时从 `look_strength` 迁移），重启恢复，与单张 LUT 强度分离；连续切换 LUT 时重建间隔按实测耗时自适应（3×耗时+100 ms，限 180–500 ms）。
- **高码率回放修复**：`expo.c` 的 PANA 率头解析同时接受 `1e 00 00 00` 与 `1e 00 03 00 <rate>`，恢复隐藏画质片段的消费级头/标签修复。
- **延迟合并应用与局部刷新**：WB 暖调/色调、静照与视频的降噪/锐度等 `FL_LOCAL` 行即时改显示，昂贵引擎/LUT 重建在输入停顿 140 ms 后应用（长按最长 300 ms 周期提交），松手、离开菜单、非本地项变更、按键切换与触摸操作前强制提交最终值；改值只重画当前行与预览大数值所在条带，提示条单独变化只重绘提示条区域，列表滑动少刷一条 48 行带。
- **界面与资源精简**：移除壁纸功能；2-bit 四级灰度图标 54 个（28×28，带圆形主题底座）；11 套菜单主题（Cloud/Mint/Sky/Peach/Lavender/Teal/Black/Rose/Sand/Ocean/Plum），卡片/面板/选中块不透明，选中行主题色实底 + 浅色文字，焦点边框 3px，Menu background 右侧顶部显示当前主题四色块；菜单脏带局部刷新 + 全像素哈希；System 页保留 `Card free`、温度、电池、快门数、固件。
- **保留的 NOVA 能力**：真实胶片颗粒/柔光/光晕/日期水印（b514 标量核，`g9grain.o` 0 条 NEON）；Tone tuner / Colour mixer；3D LUT 与 Live LUT；隐藏画质 / Open gate / 4K 24p / Synchro Scan；峰值对焦增强；电子水平仪定制；触控惯性滑动；自定义快门声（48 KiB PCM 缓冲、4 档响度、5 槽位）；自定义关机画面。

## 目录结构（仓库根 = 基准发布包根 + v4.73 全套）

| 路径 | 说明 |
| --- | --- |
| `v4.73-发布包/` | 最新 v4.73 完整发布包解压内容（`README.txt`、`发布说明.txt`、`安装说明.txt`、`卡内文件/`、`校验/`、`研究报告/`、`预览/`、`源码/`） |
| `v4.73-发布包/卡内文件/` | v4.73 可直接复制到 SD 卡根目录的 23 个成品 + `SHA1SUMS.TXT` + `SHA256SUMS.txt` |
| `v4.73-发布包/研究报告/` | v4.61 → v4.73 共 11 篇逐版本研究报告（v4.67 已撤销、v4.71 试验加速表已回退，均不在包内） |
| `v4.73-发布包/预览/` | v4.63/64/66/69 界面预览 + v4.73 Peek LUT/胶片预览，共 8 张 PNG |
| `v4.73-发布包/校验/` | 卡内清单副本 + `发布包-SHA256.txt`（每文件 SHA-256） |
| `源码/NOVA-b527-v4.73/` | **最新 v4.73 完整源码（232 项）**：`src/`（含 `g9grain_arm_asm.h`）、`cn/`、`gen/`、`host/`、`test/`、`tools/`、`docs/`、`emu.py`、`AGENTS.md`、`DEVELOPERS.md`、`build.sh` |
| `源码/NOVA_CN-main/` | b527 基准活跃源码（`src/` C/汇编、`cn/` 中文引擎与字库链、`gen/` 资源生成、`host/`+`test/`+`emu.py` 模拟与测试、`tools/`、`docs/`、`sdk/`）与 `README.md` |
| `卡内文件/` | b527 基准卡内成品与 `SHA1SUMS.TXT` |
| `SHUTTER.WAV` | 可选自定义快门声示例 |
| `NAMES.TXT-示例` | `\LUTS\NAMES.TXT` 中文别名示例 |
| `逆向工具/port13/` | v1.2→v1.3 地址迁移/验证工具（不含 fwreloc.pkl 缓存） |
| `逆向工具/工作区脚本/` | 构建与固件分析脚本（含 `build_v13_b353.ps1`、`build_cn_v12.ps1`） |
| `逆向工具/回归测试/` | 照片核哈希基线、填充逐字节回归、USB 实时监视器 |
| `逆向工具/发布打包/` | 历史打包脚本与 `NAMES.TXT` |
| `验收报告/` | b527 验收报告、UI 配色/降噪锐度/PANA/LUT/壁纸专项报告、机内遥测 CSV |
| `安装说明.txt` | b527 基准安装步骤、卡根文件、校色/快门声/关机画面说明、验证点与回退 |
| `当前版本说明-20261219.txt` | b527 版本状态、最终构建结果与文档索引（权威） |
| `b527-更新说明.txt` / `b527-简短更新说明.txt` | b527 开发期更新记录（历史存档） |
| `源码与逆向工具说明.md` | 目录说明、从源码重建步骤与工具清单 |
| `NOVA-b527-v4.73-发布包-20261226.zip` | v4.73 完整发布包原版归档（7.8 MB） |
| `NOVA-b527-v4.70-发布包-20261226.zip` / `NOVA-b527-v4.68-发布包-20261225.zip` | 历史发布包归档 |
| `NOVA-b527-中文固件-发布包.zip` | b527 基准完整发布包（8.99 MB / 574 文件） |
| `MANIFEST-SHA256.txt` | b527 基准包 SHA-256 清单（573 项） |
| `MANIFEST-GITHUB-SHA256.txt` | 本 GitHub 仓库全量文件 SHA-256 清单 |

## 安装（已装过 NOVA 的机身）

**升级到最新 v4.73**：见上文「v4.73 安装、验证与注意事项」，或直接按 `v4.73-发布包/安装说明.txt` 与 `v4.73-发布包/README.txt` 执行。

**b527 基准安装**：

1. 把根目录 `卡内文件/` 全部 12 个文件复制到 FAT32 SD 卡根目录（与 `DCIM` 同级）覆盖同名文件；`NOVA.CFG`、`NOVALUTS.*` 保留不动。
2. 安全弹出读卡器后插回相机开机。`NOVA12.BIN` 与 `NOVA13.BIN` 可同时放，`GX80LDR.BIN` 按机身固件自动选择。
3. 可选素材：`SHUTTER.WAV` / `SHUTTER1..5.WAV`、`SPLASH.BIN`、`\LUTS\NAMES.TXT`（详见 `源码/NOVA_CN-main/docs/USER_GUIDE_CN.txt` 与 `安装说明.txt`）。
4. 纯原厂机身需先用原项目 Installer 完成一次加载器写入（见 `安装说明.txt` 第三节）。

## 验证

- **b527 基准**：ARM 重建 `NOVA12.BIN` / `NOVA13.BIN`：0 warnings，与卡内成品逐字节一致；`g9grain.o` 0 条 NEON。字库由 `cn/lang/zh.txt` 重生成与卡内一致；`zh_verify.py` 168 个代表字形 0 失配。`MANIFEST-SHA256.txt` 573 项、`卡内文件/SHA1SUMS.TXT` 12 项、卡内 `SHA256SUMS.txt` 12 项全部通过。
- **v4.70**：Unicorn Cortex-A7 18/18 + fused 24/24 逐字节对照 v4.69；模拟器 5 张 UI 截图一致；mkv13 0 unresolved；双版本 0 warnings。
- **v4.72 / v4.73**：v4.70 同脚本 51 次 look 扫描，v4.72 只进入预览初始 1 次未命中；v4.73 整页预热后 LUT 13 项 / 胶片组 26 项进入 Peek 0 次 SD 未命中；UI 5 页 + 2 张 Peek 截图与 v4.70 逐字节一致；双版本 0 warnings；mkv13 0 unresolved。
- **校验命令**：`sha256sum -c MANIFEST-GITHUB-SHA256.txt`（仓库全量）；`sha1sum -c v4.73-发布包/卡内文件/SHA1SUMS.TXT` 与 `sha256sum -c v4.73-发布包/卡内文件/SHA256SUMS.txt`（在卡根或 `v4.73-发布包/卡内文件/` 内执行）。
- 发布包不含 `out/`、`tools/port13/cache`、`__pycache__`、用户个人照片或解密固件。

## 已知限制与回退

- 屏显校色为近似实现，各轴强度与 GX9 真机不保证等值，硬件写入尚未逐项实机标定；异常时取电池重启，写回 b502 并删除 `NOVA.CFG` 中 `lcdc` 行，或删除整份 `NOVA.CFG`。
- `NR 0` 低于机身菜单 -5 下限，属实验性选项；升级后请检查降噪/锐度/颗粒三项（旧值按迁移表重新解释）。
- v4.70/v4.72/v4.73 的加速与预热优化**真机耗时尚未系统量测**，请以实机表现为准；Peek 预览中直接断电可能丢失最后一次预览选择。
- 临时回原厂界面：重命名或删除卡根 `GX80LDR.BIN` 后开机；恢复默认：`Tools → Reset NOVA settings` 或删除 `NOVA.CFG`。
- 社区定制固件，刷写风险自担；请先确认机身固件版本（v1.2 / v1.3）并备份卡内数据。

## 开源范围与许可

- **源码全部开源**：`源码/NOVA-b527-v4.73/`（最新 v4.73，含 Thumb-2 汇编热点与预览预热）、`源码/NOVA_CN-main/`（b527 基准）。
- **工具全部开源**：`逆向工具/`（地址迁移、构建、回归测试、打包）与源码包内 `tools/`、`gen/`、`host/`、`test/`、`emu.py`、`build.sh`、`cn/build-*.sh`。
- **文档与校验全部公开**：逐版本研究报告、界面预览、验收报告、SHA-1 / SHA-256 清单。
- 本仓库是最原版英文 [NOVA](https://github.com/frxncyyy/nova)（Copyright (c) 2026 frxncyyy and the NOVA contributors，MIT + Commons Clause）的中文定制分支；上游 Installer、NOVA Webcam 程序与解密后的 Panasonic 原厂固件不在此仓库，请从上游发布页获取。完整许可见 `源码/NOVA_CN-main/LICENSE` 与 `源码/NOVA-b527-v4.73/` 内对应文件；第三方字体、胶片源与 LUT 素材许可见各自 `LICENSE.txt` / `OFL.txt` / `SOURCES.txt`。
