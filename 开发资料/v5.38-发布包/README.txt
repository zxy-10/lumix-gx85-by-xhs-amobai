NOVA b527 v5.38 发布包（2027-01-01）
=====================================
当前版本：v5.38（GX80 / GX85 / GX7 Mark II；v1.3 only）
上一版发布包：v5.14（2026-12-31；132 文件）。v5.15–v5.37 未单独生成发布包，全部改动已累计进 v5.38。
当前卡：v5.38 已写入 G: 58C1-0C1D（2027-01-01 14:07:44 写入；独立回读 14:07:56 通过；写前 v5.37）。写卡记录见 研究报告/v538-write-record-G-58C10C1D.md。
真机反馈：用户 2027-01-01 确认 v5.38 连续快速切换不再卡顿。除该点外，其余功能未逐项真机回归（主机测试证据见下）。
一句话：v5.38 是 v5.14 之后累计 v5.15–v5.38 的稳定化发布；相对 v5.14，卡内只有 NOVA13.BIN 与两份清单变化，NOVAZH2 / NOVALUTS / LUT01–11 / GX80LDR / SHUTTER 等 18 个文件逐字节相同。

目录：
  卡内文件/      21 个要复制到 SD 卡根目录的文件（与 DCIM 同级；不含 NOVA.CFG、NOVA.RUN、NOVA.NEW、NOVA12.BIN、NOVACS01.BIN）
  校验/          SHA1SUMS.TXT、SHA256SUMS.txt（卡内清单副本）+ 发布包-SHA256.txt（190 条，覆盖包内除自己外的全部 190 个文件）
  源码/          NOVA-b527-v5.38-完整源码-20270101.zip（main HEAD 2990304 clean；代码 c62db57；235 个 tracked 文件）
  研究报告/      106 篇：v514 包 60 篇历史报告 + v5.15–v5.38 的 25 篇审计 + 20 份写卡记录 + v538-department-audit.md
  预览/          57 张：v514 包 44 张历史截图 + 13 张 v5.15–v5.38 界面/预览截图
  发布说明.txt
  安装说明.txt
  README.txt     本文件
包内共 191 个文件（3 份根文档 + 21 卡内 + 3 校验 + 1 源码 zip + 106 报告 + 57 预览）；发布包-SHA256.txt 共 190 条。

快速升级：
  - 从 v5.14–v5.37 任一版本升级：只需覆盖 NOVA13.BIN + SHA1SUMS.TXT + SHA256SUMS.txt 三个文件。
    * NOVAZH2.BIN、NOVALUTS.BIN、NOVALUTS.IDX、LUT01.GX3–LUT11.GX3、GX80LDR.BIN、SHUTTER.WAV、LUT07-11-说明.txt*、LUT中文名-对照表.txt 等 18 个卡内文件自 v5.14 起逐字节未变。
    * 清单仍为 10 项；覆盖后用 校验/SHA1SUMS.TXT 或 SHA256SUMS.txt 核对卡根 10 个文件（10/10）。
  - 从 v5.13 或更早：把「卡内文件」目录 21 个文件全部复制到卡根覆盖同名；先备份卡根旧 NOVA13.BIN、NOVAZH2.BIN、SHA1SUMS.TXT、SHA256SUMS.txt。
  - 本包不含 NOVA.CFG（保留你自己的设置）、NOVA.RUN、NOVA.NEW、NOVA12.BIN。
  - 升级前请备份卡根原 NOVA13.BIN、NOVAZH2.BIN 与两份清单；保留 NOVA.CFG、DCIM 与自己的 LUT/LUTS。
  - *包内「卡内文件/LUT07-11-说明.txt」已更新旧的语言包 SHA1/大小说明（仅该说明文本，见 发布说明「已知限制」）；它不在两份清单的 10 项内，不影响固件/清单校验。
  - 从 v5.15 之前的老版本升级时，旧配置自动迁移：旧内置 LUMIX look ID 59..70 的 cfg.look 回到 0（无胶片/相机风格）、对应收藏位清除并丢弃对应 looktune；旧自定义 LOOK ID 71..82 搬到 59..70。相机原生 Photo Style/L.Monochrome D/Live LUT/V-Log 等功能保留（详见 发布说明 v5.15）。

v5.38（当前版本，已写卡 G: 58C1-0C1D；用户真机反馈连点不卡顿）重点：
  - NOVA13.BIN 577,872 B
    SHA1   b51b7644cdccf5bed24324f64e4af04cc6964c89
    SHA256 876e2813bc14f5fd4ddc65f44a3718086ad4ec15934dc94ac76594dd1ad81061
  - NOVAZH2.BIN 272,386 B（自 v5.14 未变；797 strings / 608 chars / 6 fonts）
    SHA1   b4b8bb7aacc1759c608e2901b219d6241ff1cc45
    SHA256 9968af0cdebf2fd29dcc5e32b0e3070f8d88aded69665f4c834dfbfcbf566078
  - NOVALUTS.BIN 159,272 B  SHA1 e307c3d5ca7cdba3fa7a6f408dd4dddf790c02fa
  - NOVALUTS.IDX   1,448 B  SHA1 e48a9b4b0bd6a37ad2dcb4cc0d919a7e3f4a41fe
  - SHA1SUMS.TXT   531 B    SHA1 59223626b79892424a88085f8ec2745a3a2a99cd
  - SHA256SUMS.txt 771 B    SHA1 b08f36d3e3bb20457359db3aac12c19c39b8f3f9
  - 代码/构建：code main c62db5735f9facc22895c30af6d17fd41f7aec4d（v5.38 final，含初版 8c9241a），当前 HEAD 2990304（仅 AGENTS.md 文档 1 行替换，代码树与 c62db57 相同）；clean 构建 0 warnings、mkv13 627/0 unresolved、verify_v13 PASS。
  - 内存：_end 0x9019fc；free 36,356 B（门槛 30,000）；gcap 9,536 B（门槛 8,192，余量 1,344 B）；far_free 960 B；CN 预取池 15,360 B。
    相对 v5.37：NOVA13 +304 B（577,568→577,872），free/gcap −384 B（36,740→36,356 / 9,920→9,536）。
  - v5.38 修复：v5.37 后仍“偶发连点堆积爆发”——固定 100 ms 单步窗只合并 <100 ms；人手快速连点通常 132–363 ms 一拍，旧版每拍都起一次 apply（10 连点 10 次）。现在距上一拍 ≤400 ms 进入 burst，静默窗 = 上次间隔 +60 ms（160–400 ms clamp），手停后一次提交；距上一拍 >400 ms 的孤立单点仍按 100 ms。
    * host 10 连点：66/99 ms → 1 次；132–363 ms 实测旧 10 → 新 2（首拍 + 最终）；396 ms 新版 2（旧版未测）；429 ms → 10 次；693 ms 孤立单点仍各 100 ms。
  - 保留 v5.37：look_t0 与 now 的有符号比较（修复 unsigned 下溢导致静默窗在按下同 tick 失效）；nova_held_arrows() 按住方向键不提交、松手后一次提交。
  - 保留 v5.36：预览首步完整 base 安装消除（保留 base 缓存并用 pstyle_nova_base_intact() 校验 24 个 Photo Style 行指针；相机原生改动则回退完整恢复）；compact 胶片/LUT 面板恢复半透明黑底 RGBA(8,12,20,196)（仅底板；g_fill_empty 直写预乘字，与 g_fill 逐像素一致）。
  - 验证：host 动效 22/22（既有套件，不含新 burst）；host 回归 22/22 ×2 deterministic（HEAD c62db57、dirty False）；CN 探针 PASS；键盘 fuzz 120 seeds 0 stale；连点专项探针见 work/v538-probes/VERIFY.txt 与 研究报告/v538-rapid-tap-burst.md。
  - 卡：2027-01-01 14:07:44 写入 G: 58C1-0C1D（FAT32，卷序列 58C1-0C1D，写前 v5.37，23 根）；写前 23 根完整备份 `work/v538-card-write-G-58C10C1D/backup-before/`；仅写 NOVA13.BIN + SHA1SUMS.TXT + SHA256SUMS.txt；写后根 23、20 非目标逐字节未变、清单 10/10、无 TMP/NOVA.NEW；独立回读 14:07:56 PASS（23 项）。写前 NOVA.CFG 1,503 B `c5f96e3d…`（look=48/theme=6/theme_ver=1/lut=75/vq=2/mp4boot=1）与 NOVA.RUN `6380393b…` 原样保留；见 研究报告/v538-write-record-G-58C10C1D.md。
  - 真机：用户确认 v5.38 连续快速切换不再卡顿；其余未逐项真机回归。
  - 回退到 v5.37：用 `work/v538-card-write-G-58C10C1D/backup-before/` 的 23 根恢复，或 v5.37 NOVA13 577,568 B / SHA1 176ec10d3cd28b61e5718764dec795d9e0c102ea / SHA256 23d0eab4068829987c770ce4a9d83d7d3048c45db18c5a3dab19a795efaabae2 + v5.37 两份清单（SHA1 4e56e435… 531 B / 729a9bd2… 771 B；见写卡记录）。回退到 v5.14：使用 v5.14 发布包覆盖 NOVA13.BIN 与清单（NOVAZH2/NOVALUTS/LUT 未变）。
  - 报告：v538-rapid-tap-burst.md、v538-write-record-G-58C10C1D.md、v538-department-audit.md；v537/v536/… 全部历史报告在 研究报告/。

v5.15–v5.38 累计变化（相对 v5.14；每版详情与证据见 研究报告/ 对应审计）：
  - v5.15：从 NOVA 中彻底删除 LUMIX 分类与 12 个 tone-only 内置 look（n_filmdb 70→58、n_looks 70→58），旧配置自动迁移；相机原生功能、LUT/V-Log 引擎不变。
  - v5.16–v5.24：预览预取/字形与表缓存内存再分配；UI 编辑式面板试验→回退；线条化轻量界面；g_rframe 方角化；全方角；六板块首屏与选项预热。v5.18 重型装饰在 v5.19 撤回，v5.24 的预览 cache 改动在真机卡顿后 v5.25 回退到 v5.23 基线。
  - v5.25–v5.29：无框化轻量界面；compact 预览从半透明底改为线条框/渐变字/青蓝暖砂配色/单行底栏；赞赏码压缩；gcap 回收。
  - v5.30–v5.32：compact 预览脏区修复、纯 trailing 防抖初版、首次预热批量读；面板收窄到 208 px；NOVA 主页去掉顶部状态条，6 板块吃满高度。
  - v5.33–v5.38：胶片/LUT 预览快速切换专项——纯 trailing 防抖（v5.33）；同类 stale/延迟 apply 审计与修复（v5.34）；静默窗 140→100 ms（v5.35）；首步完整 base 安装消除 + 半透明黑底恢复（v5.36）；look_t0 无符号下溢修复 + 按住方向键松手后提交（v5.37）；人手快速连点自适应 burst 合并（v5.38，用户真机确认不卡顿）。
  - 保持不变：相机本体 Photo Style/拍摄/曝光/视频逻辑（除既有 v5.13 MP4 guard/隐藏画质持久化）、全部 58 个保留胶片数据、所有 LUT 与 NOVALUTS/NOVALUTS.IDX、NOVAZH2 字库、配置键迁移兼容。

从 v5.14 带来但首次进入发布包的关键行为提醒：
  - LUMIX 分类/12 个旧内置风格已从 NOVA 删除（仅 NOVA；相机原生 Photo Style 保留）；旧 look ID 59..70 会回到无胶片/相机风格，旧自定义 LOOK 71..82 重新编号 59..70，收藏/微调同步迁移。
  - 开机 Rec Format 强制 MP4 与隐藏画质持久化逻辑（v5.12/v5.13）继续存在；设置保存在 NOVA.CFG，v5.15 后 cfgreg 升为 7。
  - compact 实时预览（长按 PLAY/Fn1 胶片、Fn2 Live LUT，或菜单内 DISP/Try live）现在是左侧面板 + 半透明黑底/线条框；快速连点/按住/单点行为见上。
  - 源码/开发说明：源码包仅含 main tracked 文件（235 项），不含 out/、work/、decrypted_* 或相机固件提取资源；离开 GX80_ROOT 无法独立构建（既有约定）。源码树内 docs/USER_GUIDE_CN.txt 等旧文档为历史资料，安装/使用以本包三份根文档为准。测试工具（verify_v13.py、host-patches、release 脚本）在开发者工作区 work/nova-team/tools 与 work/film-repro，不随源码 zip 分发。

已知限制与审计遗留（不阻塞发布；详细见 研究报告/v538-department-audit.md）：
  - 真机证据目前仅用户对 v5.38「连续快速切换不卡顿」的确认；其余功能未逐项真机回归，host 测试与真机不同。
  - v5.38 自适应 burst：间隔 >400 ms 的慢连点不合并；停手后最终画面约 160–400 ms 才追上（按最后节奏）；33/99 ms 等极快节奏仍 1 次，132–396 ms 通常 2 次（首拍 + 最终），因为首拍保留 100 ms 单点响应。
  - 核心审计记录 3 个 Medium 边界（v5.38 代码未改，留待下一版候选）：(M1) 无胶片 Live LUT 的 table-only 第一分支未受 base 校验失败阻挡（既有，条件性）；(M2) burst 在 363–400 ms 档位的抖动余量小、间隔忽长忽短可能提前 flush；(M3) look_last_arm/look_burst 跨 preview/全屏菜单残留，400 ms 内重进预览的首步可能多等。另 (L2) pstyle_nova_base_intact() 只校验 PS_A 指针，不校验 family/其它槽；关菜单后改相机原生 Photo Style 的边界仍需真机回归。
  - UI 审计未发现 High/Medium UI 回归；compact footer（288..320）当前静态是维护假设；仓库内旧 host/sim.c 不能按自身注释构建，实际测试用 work/nova-team/tools/host-patches。
  - 包内「LUT07-11-说明.txt」已修正为当前语言包（NOVAZH2 272,386 B / b4b8bb7a…；不再列已不用于 v1.3 卡的 NOVAZH.BIN）；它不参与 10 项清单，卡上旧说明文本未改（本次只生成发布包，未再次写卡）。
  - 发布包源码快照保留既有历史文档/工具路径（如 USER_GUIDE_CN 的 v1.2 描述、TEAM.md 的本地路径）；仅随源码参考，非安装依据。
  - v1.3-only；不使用 4K150/200、4K24 125M；码率为 VBR 目标上限；开机 MP4 强制窗口约 12 s；隐藏画质写入有 250 ms 左右窗口；4K30 125M 机身回放仍非本轮新增验证项。

校验方法：
  1. 卡内清单：按 校验/SHA1SUMS.TXT 或 校验/SHA256SUMS.txt 对 卡内文件/ 的 10 个条目复核（应 10/10）。
  2. 发布包：按 校验/发布包-SHA256.txt（190 条，相对包根路径）逐条复核 190/190；行数 +1 = 包内实际文件数 191。
  3. 外层 zip：NOVA-b527-v5.38-发布包-20270101.zip（191 项，目录前缀 NOVA-b527-v5.38-发布包-20270101/）；同目录 .zip.sha256.txt 给出 zip 的 SHA256。
  4. 源码 zip：NOVA-b527-v5.38-完整源码-20270101.zip 内 235 个 tracked 文件，无 .git/out/work/媒体/缓存。

报告索引：
  v5.38：v538-rapid-tap-burst.md（连点自适应）、v538-write-record-G-58C10C1D.md（写卡）、v538-department-audit.md（本次四部门发布前审计）、v537-quiet-underflow-held-release.md、v536-preview-base-cache-backdrop.md、v535-quiet-100ms.md、v534-audit-fixes.md、v533-preview-shelf-smooth.md 等。
  完整列表：研究报告/（106 篇）；截图：预览/（57 张）。
