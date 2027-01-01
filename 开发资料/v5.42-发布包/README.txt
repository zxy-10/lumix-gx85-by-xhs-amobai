NOVA b527 v5.42 发布包（2027-01-01）
=====================================
当前版本：v5.42（GX80 / GX85 / GX7 Mark II；v1.3 only）
上一版发布包：v5.41（2027-01-01；198 文件）。v5.42 新增微调页触屏上下滑动；v5.41 包已包含 v5.40+v5.41，v5.15–v5.41 的改动均已包含在本包。
当前卡（打包时）：`G:` **3F66-CBCA** 已挂载并为 v5.42（2027-01-01 18:09:12–18:09:13 从 v5.41 写入；独立回读 18:09:19 通过 48/48；root 23 = 21 卡内 + 相机 `NOVA.CFG` 1,482 B + `NOVA.RUN`；写前 23 根备份 `work/v542-card-write-G-3F66CBCA/backup-before/`）。`58C1-0C1D` 与 `DD20-814C` 也已在 18:05:04–18:05:05 写为 v5.42（两卡独立回读 18:05:35 通过 57/57；root 23 / 24；仅 3 目标变化，CFG/RUN 与 H 的 LUT14.GX3 等原样；写前备份 `work/v542-two-card-write/card-*/backup-before/`）；打包时未挂载。写卡记录见 研究报告/v542-write-record-G-3F66CBCA.md、v542-two-card-write-record.md。
真机反馈：v5.38 曾由用户确认连续快速切换“不卡顿”；**v5.40 写卡后用户反馈“快速切换滤镜时还是有严重迟钝，前几个版本都是瞬间变化的”**，v5.41 据此移除快速连点合并；**v5.41 写卡后用户反馈“微调页面不能触屏上下滑动”**，v5.42 据此修复。**v5.42 尚未真机验证**。
一句话：v5.42 在 v5.41（实时 LUT / 胶片预览每步立即 apply）基础上修复**微调页面触屏上下滑动**：删除 `drag_mode()` 中对微调页的旧 `M_NONE` 特例（原以为“7 行刚好放得下”，实际 10 行），让 10 行页面像其它设置页一样可触摸滚到 `Halation`、`Tone tuner`、`Colour mixer`。外观、布局、字体、数据包未变。
相对 v5.14，卡内仍只有 NOVA13.BIN 与两份清单变化，NOVAZH2 / NOVALUTS / LUT01–11 / GX80LDR / SHUTTER 等 18 个文件逐字节相同。

目录：
  卡内文件/      21 个要复制到 SD 卡根目录的文件（与 DCIM 同级；不含 NOVA.CFG、NOVA.RUN、NOVA.NEW、NOVA12.BIN、NOVACS01.BIN）
  校验/          SHA1SUMS.TXT、SHA256SUMS.txt（卡内清单副本）+ 发布包-SHA256.txt（200 条，覆盖包内除自己外的全部 200 个文件）
  源码/          NOVA-b527-v5.42-完整源码-20270101.zip（main HEAD 17711e6 clean；235 个 tracked 文件）
  研究报告/      116 篇：v5.41 包 113 篇 + v5.42 的 1 篇审计 + 2 篇写卡记录（v542-two-card、v542-G-3F66CBCA）
  预览/          57 张：v5.41 包预览原样（v5.42 无布局/外观变化，未新增截图）
  发布说明.txt
  安装说明.txt
  README.txt     本文件
包内共 201 个文件（3 份根文档 + 21 卡内 + 3 校验 + 1 源码 zip + 116 报告 + 57 预览）；发布包-SHA256.txt 共 200 条。

快速升级：
  - 从 v5.14–v5.41 任一版本升级：只需覆盖 NOVA13.BIN + SHA1SUMS.TXT + SHA256SUMS.txt 三个文件。
    * NOVAZH2.BIN、NOVALUTS.BIN、NOVALUTS.IDX、LUT01.GX3–LUT11.GX3、GX80LDR.BIN、SHUTTER.WAV、LUT07-11-说明.txt、LUT中文名-对照表.txt 等 18 个卡内文件自 v5.14 起逐字节未变。
    * 清单仍为 10 项；覆盖后用 校验/SHA1SUMS.TXT 或 SHA256SUMS.txt 核对卡根 10 个文件（10/10）。
  - 从 v5.13 或更早：把「卡内文件」目录 21 个文件全部复制到卡根覆盖同名；先备份卡根旧 NOVA13.BIN、NOVAZH2.BIN、SHA1SUMS.TXT、SHA256SUMS.txt。
  - 本包不含 NOVA.CFG（保留你自己的设置）、NOVA.RUN、NOVA.NEW、NOVA12.BIN。
  - 升级前请备份卡根原 NOVA13.BIN、NOVAZH2.BIN 与两份清单；保留 NOVA.CFG、DCIM 与自己的 LUT/LUTS。
  - 包内「卡内文件/LUT07-11-说明.txt」已是更正后的当前语言包说明（仅 NOVAZH2.BIN 272,386 B / SHA1 b4b8bb7aacc1759c608e2901b219d6241ff1cc45）；它不在两份清单的 10 项内，不影响固件/清单校验。
  - 从 v5.38 或更早升级到 v5.39+ 时的既有迁移：旧内置 LUMIX look ID 59..70 的 cfg.look 回到 0、对应收藏位清除并丢弃对应 looktune；旧自定义 LOOK ID 71..82 搬到 59..70。41 值 per-film 微调的新 11 项只有当前胶卷继承旧平坦配置，其它旧胶卷从默认开始（详见 发布说明 v5.39）；升级后建议在需要光晕等效果的胶卷上重新确认一次。

v5.42（当前版本；已写卡 3F66-CBCA、58C1-0C1D、DD20-814C；未真机）重点：
  - NOVA13.BIN **580,480 B**
    SHA1   **fb3f09d8959fbfec7e9d80877bd8156d64538228**
    SHA256 **f4954fb9a05ec68f89fb9d26947ef21754f3feeba2757571fe92520c5a5ccece**
  - NOVAZH2.BIN 272,386 B（自 v5.14 未变；797 strings / 608 chars / 6 fonts）
    SHA1   b4b8bb7aacc1759c608e2901b219d6241ff1cc45
    SHA256 9968af0cdebf2fd29dcc5e32b0e3070f8d88aded69665f4c834dfbfcbf566078
  - NOVALUTS.BIN 159,272 B  SHA1 e307c3d5ca7cdba3fa7a6f408dd4dddf790c02fa
  - NOVALUTS.IDX   1,448 B  SHA1 e48a9b4b0bd6a37ad2dcb4cc0d919a7e3f4a41fe
  - SHA1SUMS.TXT   531 B    SHA1 30e8906938d69645d15639556ae360f592500262
  - SHA256SUMS.txt 771 B    SHA1 b2f5613862fc43b1dcf28a57585b3bee39a947cf
  - 代码/构建：code main 17711e604b53fd488ac2abc17b61b98f822f6418（v5.42；父 529f62d v5.41；祖父 847a627 v5.40）；clean 构建（-Werror -Wall）0 warnings、mkv13 627/0 unresolved、verify_v13 PASS。仅 src/menu.c、AGENTS.md 两文件改动。
  - 内存：_end 0x900a3c；free 40,388 B（门槛 30,000）；gcap 13,568 B（门槛 8,192，余量 5,376）；far_free 960 B；CN 预取池 15,360 B。
    相对 v5.41：NOVA13 −32 B（580,512→580,480），free/gcap +64 B（40,324→40,388 / 13,504→13,568），_end −0x40（0x900a7c→0x900a3c）。NOVAZH2/NOVALUTS/IDX 未变。
  - v5.42：用户反馈“微调页面不能触屏上下滑动”。微调页 10 行 = 7 行视口 + 滚动条（最大滚动 144 px），键盘/滚动条已能滚，但 drag_mode() 仍保留 b496 的 `SECT_FINETUNE → M_NONE` 特例，把触屏拖动全部拦截。修复：删除该特例，微调页走通用 `M_SCROLL`（跟手、fling/回弹、`sync_list_hits` 行命中同步）；左缘返回、横向拖动、行点击、键盘与 apply 路径不变。Host 对照：上拖选中行 `hly 86→-58`、列表像素差 0→35,879；回拖到顶 86；慢拖 120 px 停 -34；滚动后点 Halation `sel 4→7`；**36/36 PASS**。
  - v5.41（上一版）：快速连点不再合并，每次松键后下一 tick 立即 apply；10 连点 66–396 ms 由 2→10 次 flush、每次距按键 33 ms；**按住方向键仍等松手一次提交**。
  - 验证：host 回归 22/22 ×2 deterministic（clean 17711e6、dirty False）；host 动效 23/23（新增 `test_finetune_touch_scroll`）；触屏滚动对照探针 36/36 PASS；键盘 fuzz 120 seeds 0 stale；CN 字形探针未重跑（无 UI 字符串/布局改动，gcap 13,568）。
  - 写卡：3F66-CBCA 18:09:12–18:09:13 v5.41 → v5.42（回读 18:09:19 48/48）；58C1-0C1D 与 DD20-814C 18:05:04–18:05:05 v5.41 → v5.42（回读 18:05:35 57/57）。三张卡均仅 3 目标变化，CFG/RUN 与 H 的 LUT14.GX3 等原样保留。
  - 取舍：触屏滚动只从列表可见行区域内起手（与其它设置页一致）；右侧预览面板/列表下空白起手不滚；左缘 36 px 内横向拖动仍是返回；v5.41 的每次点击 apply 与按住松手提交规则不变。**未真机**。

v5.39–v5.41 累计变化（v5.41 发布包已包含；v5.42 保留）：
  - v5.41：移除 v5.38 burst 与 v5.40 队列/post-apply 门；快速连点每步立即提交；134/134 host 探针；写 3F66-CBCA 17:36:59–17:37:00（48/48），58C1-0C1D/DD20-814C 17:42:57–17:42:58（55/55）。
  - v5.40：实时 LUT / 胶片预览的孤立单步松键下一 tick 立即提交；胶片/Live LUT On/Off 开关同轮提交；保留 v5.38 burst；加入队列门/post-apply guard。147/147 host 探针；写 3F66-CBCA 17:22:42–17:22:44，回读 41/41；随后用户反馈快速切换滤镜仍严重迟钝。
  - v5.39：每胶卷全部 Fine-tune 41 项独立（Halation/HDF/色粒/颗粒 Tone/日期印章等 11 项补入 look_tune；旧 CFG 兼容；looktune.0 持久化）；详见 发布说明 v5.39 与 研究报告/v539-per-film-finetune.md。

已知限制（重要）：
  - **真机范围**：v5.38 曾确认连续快速切换不卡顿；v5.40 写卡后实测快速切换滤镜仍严重迟钝；v5.41 修复该调度；v5.42 针对用户反馈的微调页触屏滑动失效修复。**v5.42 尚未真机验证**。host 探针不能替代相机测试。
  - **v5.42 触屏滚动边界**：只在列表可见行区域内起手拖动才滚动；右侧预览面板、列表下方空白起手不滚；左缘 36 px 内横向拖动仍是返回；拖动超过 10 px 才进入 scroll（不误触发行点击）。滚动后点击命中已同步。
  - **v5.41 调度取舍**：每次离散点击都 apply（10 连点 10 次）；若某次 apply 慢于点击间隔，按键会排队并在 apply 后逐帧追上（旧“堆积”风险回归）。若“快速切换”指**按住方向键连续滚**，画面仍只在松手后更新（v5.37 规则）。
  - **v5.40/v5.41/v5.42 未改 apply 路径**：无胶片 Live LUT / 胶片 On/Off 仍可能 full apply；相邻胶卷 tone/mixer/colour 不同时 base_sig_same() 可失败走 full-base。旧 v5.38 审计 M1/L2 未改（M2/M3 随 burst 移除失效）。详见 v540/v541/v542 审计。
  - **v5.39 迁移语义**：升级后只有当前正在用的胶卷继承旧平坦配置里的新 11 项；其它旧胶卷新字段从默认开始。如之前给某卷单独开过电影卷光晕，请在升级后在该卷重新设置一次。
  - **配置容量**：NOVA_SCRATCH 6144 B；41 值记录最长约 150 B，约可存 29 条满长或 40 余条典型记录（实测 23 条全非默认记录、CFG 3,528 B）。调很多胶卷时较后编号的记录可能不写入（不会越界）。
  - **卡 LOOK 的既有 gating**：自定义 LOOKnn.GXL（ID 59..70）的 grain/色粒/颗粒Tone/日期印章仍受旧 fine_active 限制（Halation/HDF 可用）；当前卡无 LOOKnn.GXL，不影响内置 58 胶卷。
  - 仅支持 v1.3；禁止 4K150/200；没有 4K24 125M；4K30 125M 机身回放仍未获最终确认。码率是 VBR 目标上限，不保证固定值。
  - 开机强制 MP4 仅对 Rec Format=AVCHD、开关 On 时生效，窗口约 12 秒（成功后观察 4 秒）；隐藏画质写入约 250 ms；进入实时预览首次预热可能停顿一次。
  - CN 字形探针未在 v5.40/v5.41/v5.42 重跑；键盘 fuzz 120 seeds 已重跑（0 stale）；gcap 13,568。
  - 源码包只含 main tracked 源码（235 项），不含 out/、work/、decrypted_* 或相机 ROM，离开 GX80_ROOT 不能独立构建；源码树旧文档/工具个人路径仅作历史参考，以本包根文档为准。

校验方法：
  1. 卡内清单：按 校验/SHA1SUMS.TXT 或 校验/SHA256SUMS.txt 对 卡内文件/ 的 10 个条目复核（应 10/10）。
  2. 发布包：按 校验/发布包-SHA256.txt（200 条，相对包根路径）逐条复核 200/200；行数 +1 = 包内实际文件数 201。
  3. 外层 zip：NOVA-b527-v5.42-发布包-20270101.zip（201 项，目录前缀 NOVA-b527-v5.42-发布包-20270101/）；同目录 .zip.sha256.txt 给出 zip 的 SHA256。
  4. 源码 zip：NOVA-b527-v5.42-完整源码-20270101.zip 内 235 个 tracked 文件，无 .git/out/work/媒体/缓存。

报告索引：
  v5.42：v542-finetune-touch-scroll.md（微调页触屏滚动根因/修复/36 项对照/写卡）、v542-write-record-G-3F66CBCA.md（3F66 18:09 写卡与回读 48/48）、v542-two-card-write-record.md（58C1/DD20 18:05 双卡直写与 57/57）。
  v5.41：v541-per-tap-immediate.md（移除 burst、每步立即应用、134 项对照）、v541-write-record-G-3F66CBCA.md（3F66 写卡与回读 48/48）、v541-two-card-write-record.md（58C1/DD20 双卡直写与 55/55）。
  v5.40：v540-instant-preview.md（松键即时/开关同轮、147 项探针、队列与 post-apply 门）、v540-write-record-G-3F66CBCA.md（3F66 写卡与回读 41/41）。
  v5.39：v539-per-film-finetune.md、v539-write-record-G-58C10C1D.md 及 v5.38 及更早报告。
  完整列表：研究报告/（116 篇）；截图：预览/（57 张）。
