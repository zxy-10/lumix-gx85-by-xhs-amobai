NOVA b527 v5.05 发布包（2026-12-30）
=====================================
当前版本：v5.05（GX80 / GX85 / GX7 Mark II；v1.3 only）
上一版发布包：v5.04（v5.03 只写卡、未生成发布包；v5.02、v5.01、v4.98 也保留作回退）。
一句话：v5.05 在 v5.04 六部门审计修复的基础上，新增取景界面胶囊与临时 note 横幅的渐显/渐隐（约 220–230 ms，复用现有 sprite 与 alpha 函数，不新增帧缓冲/堆，仅约 92 B 静态状态），并修复拍摄高码率视频后“clip marked playable”成功提示误用警告橙红色的问题（现为绿色成功色，失败提示仍为橙红）。不改编码器/码率表、Open Gate 参数、回放逻辑、LUT、菜单动效。本包包含 v5.04 与 v5.03 的全部改动。

目录：
  卡内文件/      21 个要复制到 SD 卡根目录的文件（与 DCIM 同级；不含 NOVA.CFG、NOVA.RUN、NOVA.NEW、NOVA12.BIN）
  校验/          SHA1SUMS.TXT、SHA256SUMS.txt（卡内清单副本）+ 发布包-SHA256.txt
  源码/          NOVA-b527-v5.05-完整源码-20261230.zip（main 4180c8f clean）
  研究报告/      v5.05 胶囊渐显/渐隐与红色提示修复报告、独立审查报告、写卡记录；v5.04 六部门审计与修复报告、胶囊评估；v5.03 Open Gate/隐藏画质/码率/写卡报告，以及 v5.02 及历史报告
  预览/          v5.02 微调页日期水印（切换前/后）预览，以及 v4.99 及历史截图
  发布说明.txt
  安装说明.txt
  README.txt     本文件

快速升级：
  - 从 v5.04 升级：覆盖 NOVA13.BIN + SHA1SUMS.TXT + SHA256SUMS.txt（NOVAZH2 与 LUT/NOVALUTS 不变）。
  - 从 v5.03 升级：覆盖 NOVA13.BIN + NOVAZH2.BIN + SHA1SUMS.TXT + SHA256SUMS.txt（NOVAZH2 因 v5.04 补 5 条中文而更新）。
  - 从 v5.02 或更早：覆盖 NOVA13.BIN + NOVAZH2.BIN + SHA1SUMS.TXT + SHA256SUMS.txt；卡内文件不全时把 卡内文件/ 全部 21 个文件复制到卡根覆盖同名。
  - 本包不含 NOVA.CFG（保留你自己的设置）、NOVA.RUN、NOVA.NEW 和 NOVA12.BIN。
  - 升级前请先备份卡根原有 NOVA13.BIN、NOVAZH2.BIN 与两份清单。

v5.05 重点：
  - NOVA13.BIN 578,484 B
    SHA1   9f1da39c9ce5248f3bd0d00c6636b66ecc84a588
    SHA256 c4063a10cada7a7644b5e94db58ce7bdd169334649daef31a8886c48edad8296
  - NOVAZH2.BIN 271,882 B（与 v5.04 相同）
    SHA1   2938457033e8099ee0fac2c5efa573640722cb15
    SHA256 e81fb3c6b7d9d590eee1dd5c94a2055cc53f34368d0dcb5fb32fd3c817ff937c
  - 范围：相对 v5.04（main 5a67e6a）2 个提交 b4d20fa、4180c8f，仅改 src/feat.c 与 src/feat.h（净 +36/-16）；编码器/码率表、Open Gate 输出参数、回放修复、LUT、菜单动效、中文语言包未改。
  - 胶囊渐显/渐隐：
      * 取景界面普通状态胶囊（LOOK/LUT/胶片、sscan 状态）304×24：出现时 32 步渐入、消失时 32 步渐出，约 220–230 ms；alpha 255 后不再因 alpha 变化重绘。
      * 临时 note 横幅（640×48，菜单关闭时的提示条）同样渐入/渐出；note 结束后先让 note 淡出，再允许普通胶囊淡入。
      * 启动胶囊（NOVA ready）沿用原有 0.5 s 淡出；boot/progress 抢占时硬切，菜单/TV/系统 UI 隐藏仍硬切（ovl_tick 仅在取景时运行）。
      * 复用已有 304×24 sprite（29,184 B BSS）、640×48 note band 缓冲与 chip_alpha()；不新增帧缓冲、sprite 或堆分配；新增静态状态约 92 B（note_a、chip_hold[80]、chip_a）。
  - “可播放”提示颜色修复：
      * 拍完高码率视频回到拍摄界面，文件修复成功提示“clip marked playable: <文件名>”原先走 feat_note()，note 横幅圆点用 T.warn=RGB(255,122,69) 橙红，看起来像告警红闪。
      * v5.05 成功路径改走 feat_note_ok()，圆点用 T.ok=RGB(95,211,141) 绿色；失败提示“clip playback mark FAILED: ...”仍用 T.warn 橙红。提示仍显示 4 秒并带渐显/渐出。
  - 验证：clean main 4180c8f 构建通过；verify_v13.py `RESULT: PASS`；host 动效 15/15 PASS；22 例既有回归 ×2 PASS；mkv13 626/0；`_end 0x901f04`、free 35,068 B（≥30,000）、gcap 8,320 B（≥8,192，余量 128 B）、far_free 960；NOVAZH2 271,882 B（794 strings/607 chars/6 fonts，need 26,846 B，NZH2 3642 glyph 检查通过）。
  - 专门 fade/颜色探针（仅临时 host 副本，不改仓库）：note 成功 alpha 0→32→64→…→255，到期后 223→191→…→31→0，成功圆点 RGB(95,211,141)；失败圆点 RGB(255,122,69)；普通胶囊 alpha 0→32→…→255、223→…→0。
  - 评审：独立只读审查 v505-reviewer 首轮 APPROVE（无 blocker/high），其 Medium（过期 note 重播渐出）与 2 项 Low 已在 4180c8f 修复并重测，详见 研究报告/v505-review.md。
  - 真机：**v5.05 已写入 G: 3F66CBCA（2026-12-30 01:39 左右；见 研究报告/v505-write-record.md），尚未真机验证**。v5.04 未写卡；v5.03 已写卡 DD20-814C（00:37:44；见 研究报告/v503-write-record.md），用户随后确认新视频与当前使用正常。升级后建议按 安装说明.txt 第三节验收。
  - 写卡：本发布包生成后已按用户“写卡”指示写入当前 G: **3F66CBCA**（写前卡上为 v5.02：NOVA13 577,420 B / 67665af1…、NOVAZH2 271,196 B / 3828063d…；写前完整备份 31 个根文件到 `work/v505-card-write-G-3F66CBCA/backup-before-full/`；写后根 31 文件、27 个非目标根文件未变、清单 10/10、无临时文件残留）。写入 NOVA13、NOVAZH2、SHA1SUMS.TXT、SHA256SUMS.txt 共 4 个文件。本次未写 DD20-814C（仍 v5.03）；详见 研究报告/v505-write-record.md。
  - 报告：v505-capsule-fade.md、v505-review.md、v504-department-audit.md、v504-capsule-fade.md、v504-review.md、v503-video-open-gate.md、v503-video-bitrate-check.md、v503-write-record.md 等。

v5.04 重点（本包已包含其全部改动，上一开发版）：
  - NOVA13.BIN 578,388 B，SHA1 b615fb9057b65cf7362da0390bef82f531a25538，SHA256 48f7f24174af96d60639b8be89497fc5c71971f8ce6ace56458125842ea85cf6；NOVAZH2 271,882 B（同 v5.05）。
  - 相对 v5.03（main f0df05f）两个提交 6f961d3、5a67e6a，改 7 个文件（src/expo.c、src/feat.c、src/g9_camset.c、src/g9grain.c、src/menu.c、src/opengate.c、cn/lang/zh.txt，+64/−36）。
  - 修复：录制窗口保护（p_recording_ext 覆盖快门已按、录像未置位窗口，menu item_blocked / 视频动作 / Open Gate / 4K 24p 任务 / 配置刷新）；卡片胶片快照删除 rec_busy() 守卫；高亮滑行中拨盘 K_DIAL 落位/局部取消；配置回写双失败（NOVA.NEW 截断清理、旧 CFG 保留、保留已校验 NEW）；Grain 尺寸；Open Gate 清除 Hidden/4K24 时弹提示；补 5 条中文。独立审查 v504-reviewer 首轮 2 High，修复后复核 Approve。
  - 六部门全量审计：P0 0；详细与未修遗留（toast 可见期间同页非值状态不重绘 P1、QBATCH 连击、部分 P2/Low、测试缺口）见 研究报告/v504-department-audit.md。

v5.03 重点（本包已包含其全部改动，上一开发版）：
  - Open Gate 与隐藏画质 / 4K 24p 冲突：不再静默清除，改为明确提示；录制中或条件未满足时延迟处理并保留用户意图；重复提示强制显示。
  - 新视频码率审计：P1000258 4K30 125M（116.96 Mbps，QP 均值 14.77）、P1000259 FHD 60p 200M（155.42 Mbps，QP 20 占 609/630）、P1000260 FHD 30p 200M（83.71 Mbps，QP 20 占 314/315）均为 VBR/QP 下限正常结果；P1000262 FHD 50M（47.95 Mbps）为另一模式。未改编码器/码率表。
  - P1000260 未修复 pro 混合文件由相机开机 sweep 自动修复；拍完视频请等几秒再关机/拔卡。详见 研究报告/v503-video-bitrate-check.md。

必须知道：
  - 仅支持 GX80/GX85/GX7 Mark II 的 v1.3；不支持 v1.2，不要使用旧 NOVA12.BIN。
  - **禁止 4K150 / 4K200（会卡死）；没有 4K24 125M；200M 仅原生 FHD ALL-Intra**。
  - 码率是 VBR（峰值/目标上限），低细节场景受 QP 下限 20 限制可能远低于标称；30p 帧数为 60p 一半，同帧大小下码率约一半，比较请同场景。
  - 帮助文字/更新页仍是“固件更新”，未写 WiFi 传图内容；菜单名“更新固件及WiFi传图”保留自 v4.99（只改名称）。
  - 用户 LUT 不在本包 21 个卡内文件中；本包不覆盖 NOVA.CFG、LUT、LUTS/NAMES、媒体。
  - v5.05 未普通胶囊/note 的菜单、TV、系统 UI 抢占做渐变（仍硬切）；gcap 余量 128 B，后续改动需重新过 verify。
  - 未修遗留：toast 可见期间同页非值状态变化不重绘（P1）、QBATCH 连击、部分 P2/Low 及测试缺口，详见 研究报告/v504-department-audit.md。

完整历史与已知问题见 发布说明.txt、安装说明.txt 与 研究报告/。
