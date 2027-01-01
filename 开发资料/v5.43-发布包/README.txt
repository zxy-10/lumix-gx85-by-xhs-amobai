NOVA b527 v5.43 发布包（2027-01-01）
=====================================
当前版本：v5.43（GX80 / GX85 / GX7 Mark II；v1.3 only）
上一版发布包：v5.42（2027-01-01；201 文件）。v5.43 修复电影卷光晕无红色（彩色照片被误判为黑白）；v5.42 包已包含 v5.15–v5.42 的改动（v5.39–v5.42 的触屏滚动与实时预览改进见下文）。
当前卡（打包时）：`G:` **58C1-0C1D**（FAT32）与 `H:` **DD20-814C**（exFAT）已挂载并为 v5.43（2027-01-01 19:39:29–19:39:30 从 v5.42 写入；独立回读 19:39:45 通过 57/57；G root 23 = 21 卡内 + 相机 `NOVA.CFG` 1,725 B `d96568fc…` + `NOVA.RUN`；H root 24 = 21 卡内 + `LUT14.GX3` 2,203 B + `NOVA.CFG` 3,287 B + `NOVA.RUN`；仅 3 目标变化，CFG/RUN 与 LUT14 原样）。`3F66-CBCA` 也已在 19:35:15–19:35:16 从 v5.42 写为 v5.43（独立回读 19:35:38 通过 34/34；root 23 = 21 卡内 + 相机 `NOVA.CFG` 1,482 B + `NOVA.RUN`；写前备份 `work/v543-card-write-G-3F66CBCA/backup-before/`）；打包时未挂载。写卡记录见 研究报告/v543-write-record-G-3F66CBCA.md、v543-two-card-write-record.md。
真机反馈：v5.38 曾由用户确认连续快速切换“不卡顿”；v5.40 写卡后用户反馈“快速切换滤镜时还是有严重迟钝，前几个版本都是瞬间变化的”，v5.41 据此修复；v5.41 写卡后用户反馈“微调页面不能触屏上下滑动”，v5.42 据此修复。**v5.42 写卡后用户反馈“电影卷光晕变成白色了 / 完全没有一点红色了 / 完全没有红边”**，v5.43 据此修复。**v5.43 尚未真机验证**。
一句话：v5.43 修复 v4.93 起潜伏的**彩色照片被误判为黑白**：`cfg.lmonod` 是常开的“安装 L.Monochrome D 行”开关，但 `grain_apply()` 仍把它当成“当前照片是黑白”的提示，`probe_bw_chroma()` 于是对每一张 JPEG 返回 1，halation 只加亮度 Y、不加红色 Cb/Cr，光晕变成白色。修复后只对“确有启用中的胶片且 Colour=Off”预判黑白，原生黑白 Photo Style 仍由色度采样判断。**外观、布局、字体、数据包未变；用户无需改设置。**
相对 v5.14，卡内仍只有 NOVA13.BIN 与两份清单变化，NOVAZH2 / NOVALUTS / LUT01–11 / GX80LDR / SHUTTER 等 18 个文件逐字节相同。

目录：
  卡内文件/      21 个要复制到 SD 卡根目录的文件（与 DCIM 同级；不含 NOVA.CFG、NOVA.RUN、NOVA.NEW、NOVA12.BIN、NOVACS01.BIN）
  校验/          SHA1SUMS.TXT、SHA256SUMS.txt（卡内清单副本）+ 发布包-SHA256.txt（203 条，覆盖包内除自己外的全部 203 个文件）
  源码/          NOVA-b527-v5.43-完整源码-20270101.zip（main HEAD b85b917 clean；235 个 tracked 文件）
  研究报告/      119 篇：v5.42 包 116 篇 + v5.43 的 1 篇审计 + 2 篇写卡记录（v543-two-card、v543-G-3F66CBCA）
  预览/          57 张：v5.42 包预览原样（v5.43 无布局/外观变化，未新增截图）
  发布说明.txt
  安装说明.txt
  README.txt     本文件
包内共 204 个文件（3 份根文档 + 21 卡内 + 3 校验 + 1 源码 zip + 119 报告 + 57 预览）；发布包-SHA256.txt 共 203 条。

快速升级：
  - 从 v5.14–v5.42 任一版本升级：只需覆盖 NOVA13.BIN + SHA1SUMS.TXT + SHA256SUMS.txt 三个文件。
    * NOVAZH2.BIN、NOVALUTS.BIN、NOVALUTS.IDX、LUT01.GX3–LUT11.GX3、GX80LDR.BIN、SHUTTER.WAV、LUT07-11-说明.txt、LUT中文名-对照表.txt 等 18 个卡内文件自 v5.14 起逐字节未变。
    * 清单仍为 10 项；覆盖后用 校验/SHA1SUMS.TXT 或 SHA256SUMS.txt 核对卡根 10 个文件（10/10）。
  - 从 v5.13 或更早：把「卡内文件」目录 21 个文件全部复制到卡根覆盖同名；先备份卡根旧 NOVA13.BIN、NOVAZH2.BIN、SHA1SUMS.TXT、SHA256SUMS.txt。
  - 本包不含 NOVA.CFG（保留你自己的设置）、NOVA.RUN、NOVA.NEW、NOVA12.BIN。
  - 升级前请备份卡根原 NOVA13.BIN、NOVAZH2.BIN 与两份清单；保留 NOVA.CFG、DCIM 与自己的 LUT/LUTS。
  - 包内「卡内文件/LUT07-11-说明.txt」已是更正后的当前语言包说明（仅 NOVAZH2.BIN 272,386 B / SHA1 b4b8bb7aacc1759c608e2901b219d6241ff1cc45）；它不在两份清单的 10 项内，不影响固件/清单校验。
  - 从 v5.38 或更早升级到 v5.39+ 时的既有迁移：旧内置 LUMIX look ID 59..70 的 cfg.look 回到 0、对应收藏位清除并丢弃对应 looktune；旧自定义 LOOK ID 71..82 搬到 59..70。41 值 per-film 微调的新 11 项只有当前胶卷继承旧平坦配置，其它旧胶卷从默认开始（详见 发布说明 v5.39）；升级后建议在需要光晕等效果的胶卷上重新确认一次。
  - v5.43 不修改设置键、looktune 格式或默认值：升级后你现有的 `NOVA.CFG`（含 halation=1、深红、HDF=0）保持原样，不用重新设置。

v5.43（当前版本；已写卡 3F66-CBCA、58C1-0C1D、DD20-814C；未真机）重点：
  - NOVA13.BIN **580,488 B**
    SHA1   **5f484202d1169053769d98178a6ed68d0a545b52**
    SHA256 **f1fcb2b2d4071e320a628bc05f8e62d63fbb54a3b38ebfebb4c09479be6c0e02**
  - NOVAZH2.BIN 272,386 B（自 v5.14 未变；797 strings / 608 chars / 6 fonts）
    SHA1   b4b8bb7aacc1759c608e2901b219d6241ff1cc45
    SHA256 9968af0cdebf2fd29dcc5e32b0e3070f8d88aded69665f4c834dfbfcbf566078
  - NOVALUTS.BIN 159,272 B  SHA1 e307c3d5ca7cdba3fa7a6f408dd4dddf790c02fa
  - NOVALUTS.IDX   1,448 B  SHA1 e48a9b4b0bd6a37ad2dcb4cc0d919a7e3f4a41fe
  - SHA1SUMS.TXT   531 B    SHA1 c7b4d48fa4221c0196e77ea3dc911aadf2bb4b37
  - SHA256SUMS.txt 771 B    SHA1 8438d89a80618e15168faf00e70b255b18895baf
  - 代码/构建：code main b85b91755b71eff7f8636f76f42e47958749aa30（v5.43；父 17711e6 v5.42；祖父 529f62d v5.41）；clean 构建（-Werror -Wall）0 warnings、mkv13 627/0 unresolved、verify_v13 PASS。仅 src/feat.c、AGENTS.md 两文件改动。
  - 内存：_end 0x900a7c；free 40,324 B（门槛 30,000）；gcap 13,504 B（门槛 8,192，余量 5,312）；far_free 960 B；CN 预取池 15,360 B。
    相对 v5.42：NOVA13 +8 B（580,480→580,488），free/gcap −64 B（40,388→40,324 / 13,568→13,504），_end +0x40（0x900a3c→0x900a7c）。NOVAZH2/NOVALUTS/IDX 未变。
  - v5.43：用户反馈“电影卷光晕变成白色了”“完全没有一点红色了”“完全没有红边”。卡上设置正确保存（look=9、halation=1、hal_a3=1、hal_r3=1、hal_d3=1、hal_c3=0 深红、hdf=0、lcdc0..14=0）但仍无红边。根因：v4.93 起 cfg.lmonod 恒为 1 且不再持久化（永开的 L.Monochrome D 行安装开关），`grain_apply()` 的 `g9g_cfg_bw_hint = (cfg.lmonod || !cfg.look_colour)` 于是对彩色照片也为 1；`probe_bw_chroma()` 直接返回黑白，halation 走 luma-only 分支，只加亮度、无 Cb/Cr 红色。修复：`g9g_cfg_bw_hint = (cfg.look > 0 && cfg.look <= look_count() && !cfg.look_colour) ? 1 : 0;`（仅正在用的黑白胶片预判黑白；原生黑白 Photo Style 仍由色度采样判断）。同一误判也跳过了 Colour grain（用户当前关，随修复恢复）。
  - v5.43 证据：host 基线（v5.42 + host-only BWHINT 探针）用用户保存配置 `bw=1` → v5.43 `bw=0`；真黑白胶片保持 1、无胶片 1→0。合成 640×480 fmt=0 Deep-red 探针：彩色路径 ΔR/G/B=23.487/5.511/3.075（ΔCr 最大 +61、ΔCb 最小 −29）；旧 luma-only 路径 RGB 增量均为 23.494、色度不变。`halation-colour-vs-luma.png` 可直观看到红晕 vs 白晕。探针 26/26 PASS。
  - 验证：host 回归 22/22 ×2 deterministic（clean b85b917、dirty False）；host 动效 24/24（新增 `test_halation_colour_bw_hint`，各 3 个 BWHINT 场景通过）；halation 探针 26/26 PASS；未重跑 CN 字形探针与键盘 fuzz（无 UI 字符串/布局/输入改动；verify 797 strings/608 chars/need 26942 B/gcap 13,504，NOVAZH2 3648/3648 OK）。
  - 写卡：3F66-CBCA 19:35:15–19:35:16 v5.42 → v5.43（回读 19:35:38 34/34，root 23 含 CFG 1,482 B/RUN）；58C1-0C1D 与 DD20-814C 19:39:29–19:39:30 v5.42 → v5.43（回读 19:39:45 57/57；root 23 / 24；CFG/RUN/LUT14 原样）。三张卡均仅 3 目标变化。**未真机**。
  - 取舍/边界：不改 halation 算法、菜单、UI、持久化格式或 L.Monochrome D 安装路径；用户无需改设置，直接用 v5.43 重拍 JPEG 确认红边。`probe_bw_chroma` 仍会对顶部色度均匀的黑白/疑似黑白画面走 luma-only；用户原图顶部 8×8 色度采样实算为彩色，修复后走彩色路径。若真机仍无红边，需要新照片与 raw dumps 再查。

v5.42（上一版，2027-01-01；已包含在 v5.42 发布包）重点：
  - 微调页面支持触屏上下滑动：删除 drag_mode() 的旧 SECT_FINETUNE→M_NONE 特例，10 行页面走通用 M_SCROLL；v5.42 触屏滚动对照 36/36 PASS；host 回归 22/22、动效 23/23；NOVA13 580,480 B `fb3f09d8…`。详见 研究报告/v542-finetune-touch-scroll.md。

v5.39–v5.41 累计变化（v5.41 发布包已包含；v5.42/v5.43 保留）：
  - v5.41：移除 v5.38 burst 与 v5.40 队列/post-apply 门；快速连点每步立即提交；134/134 host 探针；CPU 调度规则保留。
  - v5.40：实时 LUT / 胶片预览的孤立单步松键下一 tick 立即提交；胶片/Live LUT On/Off 开关同轮提交；保留 v5.38 burst；加入队列门/post-apply guard。147/147 host 探针。
  - v5.39：每胶卷全部 Fine-tune 41 项独立（Halation/HDF/色粒/颗粒 Tone/日期印章等 11 项补入 look_tune；旧 CFG 兼容；looktune.0 持久化）；详见 发布说明 v5.39 与 研究报告/v539-per-film-finetune.md。

已知限制（重要）：
  - **真机范围**：v5.38 曾确认连续快速切换不卡顿；v5.40 写卡后实测快速切换滤镜仍严重迟钝；v5.41 修复该调度；v5.42 修复微调页触屏滑动；v5.43 修复电影卷光晕无红色。**v5.43 尚未真机验证**，需用户用 v5.43 重拍一张新 JPEG 确认红边；host/合成探针不能替代相机测试。
  - **v5.43 光晕判定边界**：修复只取消 `cfg.lmonod` 常开对黑白判定的误伤；真正黑白胶片（Colour off）与原生单色 Photo Style 仍不叠加红/橙色度；`probe_bw_chroma` 采样顶部 8×8 色度，若画面顶部完全无色差可能判为黑白（用户原图不属此情况）。修复前拍摄的照片/已写入的 JPEG 不会重算。
  - **v5.42 触屏滚动边界**：只在列表可见行区域内起手拖动才滚动；右侧预览面板、列表下方空白起手不滚；左缘 36 px 内横向拖动仍是返回；拖动超过 10 px 才进入 scroll。滚动后点击命中已同步。
  - **v5.41 调度取舍**：每次离散点击都 apply（10 连点 10 次）；若某次 apply 慢于点击间隔，按键会排队并在 apply 后逐帧追上。若“快速切换”指**按住方向键连续滚**，画面仍只在松手后更新（v5.37 规则）。
  - **v5.40/v5.41/v5.42/v5.43 未改 apply 路径**：无胶片 Live LUT / 胶片 On/Off 仍可能 full apply；相邻胶卷 tone/mixer/colour 不同时 base_sig_same() 可失败走 full-base。旧 v5.38 审计 M1/L2 未改（M2/M3 随 burst 移除失效）。详见 v540/v541/v542/v543 审计。
  - **v5.39 迁移语义**：升级后只有当前正在用的胶卷继承旧平坦配置里的新 11 项；其它旧胶卷新字段从默认开始。如之前给某卷单独开过电影卷光晕，请在升级后在该卷重新设置一次。
  - **配置容量**：NOVA_SCRATCH 6144 B；41 值记录最长约 150 B，约可存 29 条满长或 40 余条典型记录（实测 23 条全非默认记录、CFG 3,528 B）。调很多胶卷时较后编号的记录可能不写入（不会越界）。
  - **卡 LOOK 的既有 gating**：自定义 LOOKnn.GXL（ID 59..70）的 grain/色粒/颗粒Tone/日期印章仍受旧 fine_active 限制（Halation/HDF 可用）；当前卡无 LOOKnn.GXL，不影响内置 58 胶卷。
  - 仅支持 v1.3；禁止 4K150/200；没有 4K24 125M；4K30 125M 机身回放仍未获最终确认。码率是 VBR 目标上限，不保证固定值。
  - 开机强制 MP4 仅对 Rec Format=AVCHD、开关 On 时生效，窗口约 12 秒（成功后观察 4 秒）；隐藏画质写入约 250 ms；进入实时预览首次预热可能停顿一次。
  - CN 字形探针与键盘 fuzz 未在 v5.43 重跑（无 UI 字符串/布局/输入改动；verify gcap 13,504）。v5.42 时曾跑键盘 fuzz 120 seeds，0 stale。
  - 源码包只含 main tracked 源码（235 项），不含 out/、work/、decrypted_* 或相机 ROM，离开 GX80_ROOT 不能独立构建；源码树旧文档/工具个人路径仅作历史参考，以本包根文档为准。

校验方法：
  1. 卡内清单：按 校验/SHA1SUMS.TXT 或 校验/SHA256SUMS.txt 对 卡内文件/ 的 10 个条目复核（应 10/10）。
  2. 发布包：按 校验/发布包-SHA256.txt（203 条，相对包根路径）逐条复核 203/203；行数 +1 = 包内实际文件数 204。
  3. 外层 zip：NOVA-b527-v5.43-发布包-20270101.zip（204 项，目录前缀 NOVA-b527-v5.43-发布包-20270101/）；同目录 .zip.sha256.txt 给出 zip 的 SHA256。
  4. 源码 zip：NOVA-b527-v5.43-完整源码-20270101.zip 内 235 个 tracked 文件，无 .git/out/work/媒体/缓存。

报告索引：
  v5.43：v543-halation-colour.md（电影卷光晕变白/无红边根因、修复、host 对照与三张卡写卡）、v543-write-record-G-3F66CBCA.md（3F66 19:35 写卡与回读 34/34）、v543-two-card-write-record.md（58C1/DD20 19:39 双卡直写与 57/57）。
  v5.42：v542-finetune-touch-scroll.md（微调页触屏滚动根因/修复/36 项对照/写卡）、v542-write-record-G-3F66CBCA.md（3F66 18:09 写卡与回读 48/48）、v542-two-card-write-record.md（58C1/DD20 18:05 双卡直写与 57/57）。
  v5.41：v541-per-tap-immediate.md（移除 burst、每步立即应用、134 项对照）、v541-write-record-G-3F66CBCA.md（3F66 写卡与回读 48/48）、v541-two-card-write-record.md（58C1/DD20 双卡直写与 55/55）。
  v5.40：v540-instant-preview.md（松键即时/开关同轮、147 项探针、队列与 post-apply 门）、v540-write-record-G-3F66CBCA.md（3F66 写卡与回读 41/41）。
  v5.39：v539-per-film-finetune.md、v539-write-record-G-58C10C1D.md 及 v5.38 及更早报告。
  完整列表：研究报告/（119 篇）；截图：预览/（57 张）。
