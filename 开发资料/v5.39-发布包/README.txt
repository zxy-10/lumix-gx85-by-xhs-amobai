NOVA b527 v5.39 发布包（2027-01-01）
=====================================
当前版本：v5.39（GX80 / GX85 / GX7 Mark II；v1.3 only）
上一版发布包：v5.38（2027-01-01；191 文件）。v5.15–v5.37 未单独生成发布包，已包含在 v5.38；本包在 v5.38 基础上新增 v5.39。
当前卡：v5.39 已写入 G: 58C1-0C1D（2027-01-01 16:27:38–16:27:40 写入；独立回读 16:28:13 通过 40/40；写前 v5.38）。写卡记录见 研究报告/v539-write-record-G-58C10C1D.md。打包时 G: 未挂载，包内以写卡/回读记录为准。
真机反馈：v5.38 曾由用户 2027-01-01 确认连续快速切换“不卡顿”；**v5.39 尚未真机验证**（主机测试证据见下）。
一句话：v5.39 是 v5.38 之后的 Fine-tune 归属修复——每个胶卷各自保存全部微调项（Strength/WB/色调/混色/颗粒/色粒/颗粒 Tone/HDF/电影卷光晕 5 项/日期印章 3 项）；切换胶卷不再继承上一胶卷的光晕等微调，切回会恢复。外观、布局、字体、数据包未变。
相对 v5.14，卡内仍只有 NOVA13.BIN 与两份清单变化，NOVAZH2 / NOVALUTS / LUT01–11 / GX80LDR / SHUTTER 等 18 个文件逐字节相同。

目录：
  卡内文件/      21 个要复制到 SD 卡根目录的文件（与 DCIM 同级；不含 NOVA.CFG、NOVA.RUN、NOVA.NEW、NOVA12.BIN、NOVACS01.BIN）
  校验/          SHA1SUMS.TXT、SHA256SUMS.txt（卡内清单副本）+ 发布包-SHA256.txt（192 条，覆盖包内除自己外的全部 192 个文件）
  源码/          NOVA-b527-v5.39-完整源码-20270101.zip（main HEAD 131ae0f clean；235 个 tracked 文件）
  研究报告/      108 篇：v514 包 60 篇历史报告 + v5.15–v5.38 的 25 篇审计 + 20 份写卡记录 + v538-department-audit.md + v539-per-film-finetune.md + v539-write-record-G-58C10C1D.md
  预览/          57 张：v514 包 44 张历史截图 + 13 张 v5.15–v5.38 界面/预览截图（v5.39 无界面变化，未新增截图）
  发布说明.txt
  安装说明.txt
  README.txt     本文件
包内共 193 个文件（3 份根文档 + 21 卡内 + 3 校验 + 1 源码 zip + 108 报告 + 57 预览）；发布包-SHA256.txt 共 192 条。

快速升级：
  - 从 v5.14–v5.38 任一版本升级：只需覆盖 NOVA13.BIN + SHA1SUMS.TXT + SHA256SUMS.txt 三个文件。
    * NOVAZH2.BIN、NOVALUTS.BIN、NOVALUTS.IDX、LUT01.GX3–LUT11.GX3、GX80LDR.BIN、SHUTTER.WAV、LUT07-11-说明.txt、LUT中文名-对照表.txt 等 18 个卡内文件自 v5.14 起逐字节未变。
    * 清单仍为 10 项；覆盖后用 校验/SHA1SUMS.TXT 或 SHA256SUMS.txt 核对卡根 10 个文件（10/10）。
  - 从 v5.13 或更早：把「卡内文件」目录 21 个文件全部复制到卡根覆盖同名；先备份卡根旧 NOVA13.BIN、NOVAZH2.BIN、SHA1SUMS.TXT、SHA256SUMS.txt。
  - 本包不含 NOVA.CFG（保留你自己的设置）、NOVA.RUN、NOVA.NEW、NOVA12.BIN。
  - 升级前请备份卡根原 NOVA13.BIN、NOVAZH2.BIN 与两份清单；保留 NOVA.CFG、DCIM 与自己的 LUT/LUTS。
  - 包内「卡内文件/LUT07-11-说明.txt」已是更正后的当前语言包说明（仅 NOVAZH2.BIN 272,386 B / SHA1 b4b8bb7aacc1759c608e2901b219d6241ff1cc45）；它不在两份清单的 10 项内，不影响固件/清单校验。
  - 从 v5.15 之前的老版本升级时，旧配置自动迁移：旧内置 LUMIX look ID 59..70 的 cfg.look 回到 0（无胶片/相机风格）、对应收藏位清除并丢弃对应 looktune；旧自定义 LOOK ID 71..82 搬到 59..70。相机原生 Photo Style/L.Monochrome D/Live LUT/V-Log 等功能保留（详见 发布说明 v5.15）。

v5.39（当前版本，已写卡 G: 58C1-0C1D；未真机）重点：
  - NOVA13.BIN **580,800 B**
    SHA1   **185948aeb2baf4ebeb8b6b30121f343526914b6b**
    SHA256 **53ec20be6d38068c4cd1f704f167ba85b882591d0ffbfb5788bd15d73a0f1a0c**
  - NOVAZH2.BIN 272,386 B（自 v5.14 未变；797 strings / 608 chars / 6 fonts）
    SHA1   b4b8bb7aacc1759c608e2901b219d6241ff1cc45
    SHA256 9968af0cdebf2fd29dcc5e32b0e3070f8d88aded69665f4c834dfbfcbf566078
  - NOVALUTS.BIN 159,272 B  SHA1 e307c3d5ca7cdba3fa7a6f408dd4dddf790c02fa
  - NOVALUTS.IDX   1,448 B  SHA1 e48a9b4b0bd6a37ad2dcb4cc0d919a7e3f4a41fe
  - SHA1SUMS.TXT   531 B    SHA1 096c96d5cdbdfcd1fab25c5645a65eafe6dfadb0
  - SHA256SUMS.txt 771 B    SHA1 da8894ba9291d32ac1b2e2c258bcc6285825fdbe
  - 代码/构建：code main 131ae0f2b3c513c10d8e21d9ca1202fe91068a97（v5.39，仅 src/feat.c、src/feat.h；父 2990304）；clean 构建（-Werror -Wall）0 warnings、mkv13 627/0 unresolved、verify_v13 PASS。
  - 内存：_end 0x900b7c；free 40,068 B（门槛 30,000）；gcap 13,248 B（门槛 8,192，余量 5,056）；far_free 960 B；CN 预取池 15,360 B。
    相对 v5.38：NOVA13 +2,928 B（577,872→580,800），_end −0xE80（3,712 B），free/gcap +3,712 B（36,356→40,068 / 9,536→13,248）。NOVAZH2/NOVALUTS/IDX 未变。
  - v5.39 修复：原 look_tune 只有 30 int，Halation 5 项/HDF/Colour grain/Grain tone/Date stamp 3 项仍是全局；胶片 A 开光晕后切 B 会继承。现在 look_tune 是 41 个 signed char 的每胶卷记录（新增 11 项），切换时保存/加载整份；无胶片/纯 LUT 槽也独立持久化（looktune.0）。旧 30 值记录仍可读；升级时当前胶卷继承平坦 cfg 的新 11 项，其它旧胶卷新字段从默认开始（避免旧全局效果继续串用）。
  - 取舍：Date stamp/颜色/格式也按胶卷保存（Fine-tune 页除 Look 选择外全项 per-film）；Video 的 Embed detail/sharpness（texture）保持全局；Look 选择本身不变。
  - 验证：host 回归 22/22 ×2 deterministic（clean HEAD 131ae0f、dirty False）；host 动效 22/22（沿用 v5.38 截图 baseline）；fine-tune 专项探针 80/80 PASS（work/v539-probes/VERIFY.txt；报告 研究报告/v539-per-film-finetune.md）。CN 字形探针/键盘 fuzz 未重跑（本改动无 UI 字符串/布局/输入变更；gcap 反升）。
  - 写卡：2027-01-01 16:27:38–16:27:40 写入 G: 58C1-0C1D；写前 v5.38；24 根完整备份 work/v539-card-write-G-58C10C1D/backup-before/；仅 NOVA13 + SHA1SUMS.TXT + SHA256SUMS.txt 变化，21 个非目标（含 CFG/RUN/NEW）逐字节未变；独立回读 16:28:13 40/40 PASS。写前 CFG 1,562 B（look=0/theme=6）、待保存 NOVA.NEW 1,563 B（look=51）原样保留、未合并。
  - 写卡记录：研究报告/v539-write-record-G-58C10C1D.md；审计：v539-per-film-finetune.md。

v5.15–v5.38 累计变化（相对 v5.14；每版详情与证据见 研究报告/ 对应审计）：
  - v5.15：彻底删除 LUMIX 分类与 12 个内置 tone look（ID 59..70；n_looks 70→58；自定义 LOOK 71..82→59..70，收藏/微调同步迁移）。
  - v5.16：预览预热用释放内存优化中文预取池（15,360 B）与预览表缓存；LUT/胶片预览切换不再反复读卡。
  - v5.17–v5.22：编辑式说明面板/固定修改标记/精简页头 → 回退右侧说明 → 更明显视觉刷新 → 回退重型刷新 → 无框线条 UI → 全方角（删圆角栅格，所有填充/边框方角）。
  - v5.23–v5.24：六板块首屏字形空闲预取；初始选中行选项预热、池扩 16,000 B（写 58C1 后用户反馈又卡，回退 v5.23）。
  - v5.25–v5.29：无框化、动态页码、渐变字、精简（删捐赠页）、性能回退；v5.28 预览期暂停 stills 颗粒。
  - v5.30–v5.34：compact 脏区/预热/收窄（PK_W 236→208）、胶片快切 trailing-only、首次预热批量读、同类 stale/延迟 apply 审计修复。
  - v5.33–v5.38：胶片/LUT 预览快速切换专项——纯 trailing 防抖（v5.33）；同类 stale/延迟 apply 审计与修复（v5.34）；静默窗 140→100 ms（v5.35）；首步完整 base 安装消除 + 半透明黑底恢复（v5.36）；look_t0 无符号下溢修复 + 按住方向键松手后提交（v5.37）；人手快速连点自适应 burst 合并（v5.38，用户真机确认不卡顿）。
  - v5.39：Fine-tune 全部项目按胶卷独立（Halation/HDF/色粒/颗粒 Tone/日期印章等 11 项补入 look_tune；旧 CFG 兼容；looktune.0 持久化）。**未真机。**

已知限制（重要）：
  - **真机范围**：目前仅用户确认 v5.38 连续快速切换不卡顿；v5.39 每个胶卷微调独立、旧 CFG 迁移及所有新字段均未真机验证。host 测试不能替代相机测试。
  - **v5.39 迁移语义**：升级后只有当前正在用的胶卷继承旧平坦配置里的新 11 项（光晕/HDF/色粒/颗粒Tone/日期印章）；其它旧胶卷保留旧字段，但新字段从默认开始。如之前给某卷单独开过电影卷光晕，请在升级后在该卷上重新设置一次。
  - **配置容量**：NOVA_SCRATCH 6144 B；41 值记录最长约 150 B，实际约可存 29 条满长或 40 余条典型记录（实测 23 条全非默认记录、CFG 3,528 B 正常）。调很多胶卷时较后编号的记录可能不写入（既有容量限制，不会越界；旧 30-int 也受同限）。需要时请清理不需要的旧微调记录。
  - **卡 LOOK 的既有 gating**：自定义 LOOKnn.GXL（ID 59..70）的 grain/色粒/颗粒Tone/日期印章仍受旧 fine_active 限制（Halation/HDF 可用）；当前卡无 LOOKnn.GXL，不影响内置 58 胶卷。
  - **v5.38 审计遗留（未改）**：M1 无胶片 Live LUT 的 table-only 第一分支未受 base 校验失败阻挡（既有，条件性）；M2 burst 363–400 ms 档位抖动余量小；M3 look_last_arm/look_burst 跨 preview/全屏菜单残留，400 ms 内重进首步可能多等；L2 base 校验只查 PS_A 行指针（不查 family/B/C/D/内容）。详见 研究报告/v538-department-audit.md。
  - v5.38 自适应 burst：停手后约 160–400 ms 追上；>400 ms 慢连点不合并；132–396 ms 通常 2 次 apply（首拍 + 最终）；33/99 ms 极快节奏 1 次。
  - 仅支持 v1.3；禁止 4K150/200；没有 4K24 125M；4K30 125M 机身回放仍未获最终确认。码率是 VBR 目标上限，不保证固定值。
  - 开机强制 MP4 仅对 Rec Format=AVCHD、开关 On 时生效，窗口约 12 秒（成功后观察 4 秒），窗口内手动切 AVCHD 会被改回；想保持 AVCHD 请将开关 Off。隐藏画质写入在菜单关闭后约 250 ms 内完成；选完马上硬断电可能丢失最后一次设置。
  - 进入实时预览首次预热会同步读表，可能有一次停顿；切换过程不读卡（v5.33–v5.38 已分批/预热，体感因卡而异）。
  - CN 字形探针/键盘 fuzz 未在 v5.39 重跑；本改动无 UI 字符串/布局/输入变更，gcap 由 9,536 提升到 13,248。
  - 源码包只含 main tracked 源码（235 项），不含 out/、work/、decrypted_* 或相机 ROM，离开 GX80_ROOT 不能独立构建；源码树内旧文档/工具个人路径仅作历史参考，以本包根文档为准。

校验方法：
  1. 卡内清单：按 校验/SHA1SUMS.TXT 或 校验/SHA256SUMS.txt 对 卡内文件/ 的 10 个条目复核（应 10/10）。
  2. 发布包：按 校验/发布包-SHA256.txt（192 条，相对包根路径）逐条复核 192/192；行数 +1 = 包内实际文件数 193。
  3. 外层 zip：NOVA-b527-v5.39-发布包-20270101.zip（193 项，目录前缀 NOVA-b527-v5.39-发布包-20270101/）；同目录 .zip.sha256.txt 给出 zip 的 SHA256。
  4. 源码 zip：NOVA-b527-v5.39-完整源码-20270101.zip 内 235 个 tracked 文件，无 .git/out/work/媒体/缓存。

报告索引：
  v5.39：v539-per-film-finetune.md（每胶卷全部 Fine-tune 独立的实现/迁移/80 项探针/内存/限制）、v539-write-record-G-58C10C1D.md（v5.39 写卡记录与独立回读 40/40）。
  v5.38：v538-rapid-tap-burst.md、v538-write-record-G-58C10C1D.md、v538-department-audit.md、v537-quiet-underflow-held-release.md、v536-preview-base-cache-backdrop.md、v535-quiet-100ms.md、v534-audit-fixes.md、v533-preview-shelf-smooth.md 等。
  完整列表：研究报告/（108 篇）；截图：预览/（57 张）。
