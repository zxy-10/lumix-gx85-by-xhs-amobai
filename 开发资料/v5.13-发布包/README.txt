NOVA b527 v5.13 发布包（2026-12-30）
=====================================
当前版本：v5.13（GX80 / GX85 / GX7 Mark II；v1.3 only）
上一版发布包：v5.12（已写入 G: DD20-814C，尚未真机验证；**v5.13 已写入当前 G: 58C1-0C1D（2026-12-30 17:16:25–17:16:26，见 研究报告/v513-write-record.md），尚未真机验证**。v5.11/v5.10/v5.09/v5.08/v5.07 已写卡；v5.06、v5.04 未写卡；v5.03 只写卡、未生成发布包；v5.05、v5.02、v5.01、v4.98 也保留作回退）。
一句话：v5.13 修正开机强制 MP4 的启动时机、重试与失败回落，并修复隐藏画质在开机时被清回默认及保存过慢的问题；Video 页末尾“开机强制 MP4”开关与界面不变，不改编码器/码率表、LUT/胶片算法，不新增字符串/汉字。

目录：
  卡内文件/      21 个要复制到 SD 卡根目录的文件（与 DCIM 同级；不含 NOVA.CFG、NOVA.RUN、NOVA.NEW、NOVA12.BIN）
  校验/          SHA1SUMS.TXT、SHA256SUMS.txt（卡内清单副本）+ 发布包-SHA256.txt
  源码/          NOVA-b527-v5.13-完整源码-20261230.zip（main 6d227f8 clean）
  研究报告/      v5.13 开机强制 MP4/隐藏画质持久化报告、写卡记录；v5.12 开机强制 MP4 报告、写卡记录；v5.11 波轮双向切换修复报告、写卡记录；v5.10 回退 v5.05 + 首页两行提示报告、写卡记录；v5.09 构建策略回归报告、写卡记录（历史，v5.10 已回退）；v5.08 预览卡顿/按键堆积根因与修复报告、写卡记录（真机仍卡顿，被 v5.09 取代）；v5.07 红线修正报告、写卡记录；v5.06 内存换性能报告（未写卡、已被取代）；v5.05 胶囊渐显/渐隐与红色提示修复报告、独立审查报告、写卡记录；v5.04 六部门审计与修复报告、胶囊评估；v5.03 Open Gate/隐藏画质/码率/写卡报告，以及 v5.02 及历史报告
  预览/          v5.12 Video > Force MP4 at boot（中文/英文）截图（界面与 v5.13 相同）；v5.10 主页面 Live LUT 两行提示（中文/英文）截图，以及 v5.02/v4.99 及历史截图
  发布说明.txt
  安装说明.txt
  README.txt     本文件

快速升级：
  - 从 v5.12 升级：覆盖 NOVA13.BIN + SHA1SUMS.TXT + SHA256SUMS.txt（NOVAZH2 未变，LUT/NOVALUTS 不变；v5.12 是上一版）。
  - 从 v5.11 或更早：覆盖 NOVA13.BIN + NOVAZH2.BIN + SHA1SUMS.TXT + SHA256SUMS.txt（NOVA13 含 v5.11 波轮修复、v5.12 开机强制 MP4 与 v5.13 修正；NOVAZH2 需要 v5.12 字库，新增“开机强制 MP4”菜单标签；v5.10 及更早还由 NOVA13 带来 v5.11 波轮修复）；卡内文件不全时把 卡内文件/ 全部 21 个文件复制到卡根覆盖同名。
  - 本包不含 NOVA.CFG（保留你自己的设置）、NOVA.RUN、NOVA.NEW 和 NOVA12.BIN。
  - 升级前请先备份卡根原有 NOVA13.BIN、NOVAZH2.BIN 与两份清单。

v5.13（当前版本，已写卡 G: 58C1-0C1D；未真机）重点：
  - NOVA13.BIN 579,940 B
    SHA1   eda5a3c4b7ccfb5e40a24e63cdb6693c26ce7f16
    SHA256 eb65bcd205a35f274e47edab483b8b47629089f7ca63d35e8ff0dca745dba9be
  - NOVAZH2.BIN 272,386 B（与 v5.12 相同；797 strings / 608 chars / 6 fonts）
    SHA1   b4b8bb7aacc1759c608e2901b219d6241ff1cc45
    SHA256 9968af0cdebf2fd29dcc5e32b0e3070f8d88aded69665f4c834dfbfcbf566078
  - 范围：相对 v5.12（main f326a59）1 个提交 6d227f8（最终 main 6d227f8 clean），只改 src/feat.c、src/feat.h（+103/−57）。
  - 用户报告：“开机强制mp4有时候不生效，而且每次开机隐藏画质都会变成默认，不会保留关机前的设置”。
  - 根因：v5.12 只在 feat_boot_apply 的早期时刻读一次 S+0x15c，相机稍后才加载成 AVCHD 时会错过强制；强制成功后不再复核；强制失败时调用 feat_apply_video 而格式仍是 AVCHD，该函数会把 cfg.vq 清掉，之后自动保存 vq=0，导致每次开机隐藏画质回默认。另有保存窗口：菜单打开时旧路径要等 2.5 s，快关机可能没写盘。
  - 修复：只要 mp4boot 为 On 且不在录制，每次开机都武装 guard；等拍摄界面就绪（0x01d6dbd4=1）、NOVA 菜单关闭、非录制后先等 1 秒，在 12 秒窗口内每 1.5 秒用相机画质设置器重试 AVCHD→MP4；成功后继续观察 4 秒，若又回到 AVCHD 会重新强制。只处理格式 0；1/6/7 等其它模式不改。窗口到期仍未到 MP4 时保留 cfg.vq/Open Gate/4K 24p 的意图，等以后到达 MP4 再恢复视频功能，不再走清 vq 的失败回落。
  - 保存：cfg.vq 变化时绕过 250/500 ms 序列化节流；菜单打开时 NOVA.NEW 的静止窗口从 2.5 s 缩短为 250 ms，菜单关闭立即尝试完整保存；其它设置仍为 2.5 s。250 ms 内硬断电仍可能丢失最后一次变化。
  - 行为变化：开关 On 时，开机后 12 秒 guard 窗口内手动切 AVCHD 会被改回 MP4（v5.12 只做一次，手动改回后本次开机保持）；窗口结束后手动切 AVCHD 保持到下次开机。想保留 AVCHD 请把 Video 页末尾开关设为 Off；Off 时若相机是 AVCHD，隐藏画质无法应用。
  - 验证：clean main 6d227f8 构建通过（mkv13 626/0）；verify_v13.py PASS；host 动效 17/17（work/v513-anim-test；test_boot_forces_mp4 扩展 late_avchd、revert、fail_keeps_vq、quick_save）；host 回归 22/22 ×2 PASS（work/v513-host-regression/REPORT.md）；UI 与 v5.12 相同，沿用 v5.12 baseline；host 不能执行 ARM 画质设置器，未真机。
  - 内存账：NOVA13 579,916 → 579,940 B（+24）；_end 0x901dc4；free 35,388 B；gcap 8,512 B（≥8,192，余量 320 B）；far_free 960 B；CN_POOLB 14,528 B；NOVAZH2 272,386 B 未变。
  - 卡：v5.13 已写入当前 G: 58C1-0C1D（2026-12-30 17:16:25–17:16:26；写前 v5.12；写前卡根 23 文件已全部备份到 `work/v513-card-write-G-58C10C1D/backup-before/`；仅写 NOVA13.BIN + 两份清单，NOVAZH2 未写；写后卡根 23 文件、20 个非目标根文件逐字节未变、清单 10/10、无临时文件；见 研究报告/v513-write-record.md），尚未真机。写前 NOVA.CFG 的 vq=0（隐藏画质已丢失）；升级后需先重新选择一次隐藏画质。
  - 风险/回退：升级只需写 NOVA13.BIN + SHA1SUMS.TXT + SHA256SUMS.txt（NOVAZH2/LUT/NOVALUTS 不变）。回退 v5.12：NOVA13 579,916 B / SHA1 0afd44c0… + NOVAZH2 272,386 B / b4b8bb7a… 及对应清单。
  - 报告：v513-boot-mp4-persistence.md；v512-boot-mp4.md、v512-write-record.md；v511-dial-preview.md、v511-write-record.md；v510-home-hints.md、v510-write-record.md 等。

v5.12（上一版，已写卡）重点：
  - NOVA13.BIN 579,916 B
    SHA1   0afd44c04bf20d0c70543c31df5d5a31ddfc4033
    SHA256 6fb791573acf4521095573602b0f7b69aa806813e6cc7b4e2d0cdc816748813e
  - NOVAZH2.BIN 272,386 B（v5.11 272,364；新增一条中文菜单标签，无新汉字）
    SHA1   b4b8bb7aacc1759c608e2901b219d6241ff1cc45
    SHA256 9968af0cdebf2fd29dcc5e32b0e3070f8d88aded69665f4c834dfbfcbf566078
  - 范围：相对 v5.11（main 091ec97）1 个提交 f326a59（最终 main f326a59 clean），改 src/feat.c、src/feat.h、src/pages.c、cn/lang/zh.txt、cn/src/cn.c（+99/−4）。
  - 新功能：开机后在拍摄界面就绪约 1 秒检查一次；若相机 Rec Format=AVCHD（S+0x15c=0），通过相机自己的画质设置器 0x36c134（v1.3 重写为 0x36c214）设置一个原厂 MP4 qid。设置器由 qid 推导 Rec Format 并执行相机应用链，不直接改 S+0x15c。只处理格式 0（AVCHD）；已是 MP4 或为其他相机模式（1/6/7）时不改。
  - 画质与保护：优先沿用相机保存的 MP4 qid（S+0x1db，需在原厂 MP4 列表 0x1d2100c 中），否则用 0x25（4K 30p），再否则列表首项。NOVA 菜单打开、录制中不做；最多 3 次、每次间隔 2 秒。若启动时推迟了 Open Gate / 4K 24p / Hidden quality，等 MP4 生效后再按原逻辑恢复；失败时走旧逻辑。
  - 开关：Video 页末尾新增 Force MP4 at boot（中文“开机强制 MP4”），默认 On；NOVA.CFG 新键 mp4boot（缺省/非法按 1）。设为 Off 即保留相机自己的 Rec Format。相机内手动选 AVCHD 后本次开机不会回改，下次开机若开关仍 On 才会再次强制。
  - 验证：clean main f326a59 构建通过（mkv13 626/0）；verify_v13.py PASS；host 动效 17/17（work/v512-anim-test，新增 test_boot_forces_mp4）；host 回归 22/22×2 PASS（work/v512-host-regression/REPORT.md）；Video 页新增一行使 t2 基线仅右侧页数/滚动条区域变化 264 px，已更新 v5.12 baseline；其余 t1/t3/t4 不变；未真机。
  - 内存账：NOVA13 578,708 → 579,916 B（+1,208）；CN_POOLB 15,872 → 14,528 B（−1,344）；_end 0x901dc4；free 35,324 → 35,388 B（+64）；gcap 8,512 B（≥8,192，余量 320 B）；far_free 960 B；NOVAZH2 272,364 → 272,386 B（796→797 strings，608 chars 不变）。
  - 真机：**v5.12 已写入 G: DD20-814C（2026-12-30 13:49–13:50；见 研究报告/v512-write-record.md），尚未真机验证**。写前卡上为 v5.11；写前根 25 文件完整备份至 `work/v512-card-write-G-DD20814C/backup-before/`；写后根 25 文件、21 个非目标根文件逐字节未变、清单 10/10、无临时文件。上一版 v5.11 已写入 G: 3F66-CBCA（2026-12-30 13:10–13:11，见 研究报告/v511-write-record.md），尚未真机。
  - 风险/回退：强制只针对 AVCHD，且只在开机时做一次；若相机拒绝设置器，重试 3 次后放弃（按旧逻辑处理）。相机 Rec Format 与 Rec Quality 绑定，从 AVCHD 切到 MP4 时会采用上述 MP4 画质；手动改回 AVCHD 本次开机不再回改。回退 v5.11：NOVA13 578,708 B / de9d4db4… + NOVAZH2 272,364 B / 20dc6173… 及对应清单。
  - 报告：v512-boot-mp4.md、v512-write-record.md；v511-dial-preview.md、v511-write-record.md；v510-home-hints.md、v510-write-record.md；v509-build-regression.md、v509-write-record.md；v508-preview-stutter.md、v508-write-record.md；v507-performance-redline.md、v507-write-record.md；v506-memory-performance.md（历史）等。

v5.11（更早版本，已写卡）重点：
  - NOVA13.BIN 578,708 B
    SHA1   de9d4db42a2109c10171ee80ea3aab12dd0fb0b4
    SHA256 a27da4683f3fca22d517e0d79f536f01360874a2b02c04873af6f420f082e80a
  - NOVAZH2.BIN 272,364 B（与 v5.10 相同）
    SHA1   20dc6173c8273c4ae00034b9520527bdecaeb883
    SHA256 f0085ee41685a94e69e2b6988410455d8d5ea5fd2f1c866a3d6b683afa97d5f3
  - 范围：相对 v5.10（main 69753da）1 个提交 091ec97，仅改 src/fw.c、src/menu.c、src/menu.h（+15/−4）；首页提示、字库、构建选项/预取池未动。
  - 根因：fw.c 的 key_after() 对所有紧凑预览把波轮映射成 K_RIGHT/K_LEFT；在胶片架/Live LUT 的 key_peek() 里 K_RIGHT 是“微调”（并退出紧凑预览），所以向下拨轮进入微调，只有向上（K_LEFT）能选上一项。
  - 修复：新增 menu_compact_list()（仅紧凑胶片架/Live LUT 为真）和 menu_dial_key(d)：这两个列表 d>0→K_DOWN、d<0→K_UP；其它紧凑设置页仍 d>0→K_RIGHT、d<0→K_LEFT（改值）；非紧凑页面不变。fw.c 调用 menu_dial_key(d)；物理方向键含义不变（Right 仍是微调）。
  - 验证：clean main 091ec97 构建通过（mkv13 626/0）；verify_v13.py PASS；新增 host 用例 test_preview_dial_steps_both_ways（host `+`/`-` token 调用同一 menu_dial_key；LUT 打开当前项后 +/− 仍保持 compact=1；胶片选择 0→1→0 且 compact 始终 1）；host 动效 16/16 PASS（work/v511-anim-test）；host 回归 22/22 ×2 PASS（work/v511-host-regression/REPORT.md）；未真机。
  - 内存账：NOVA13 578,644 → 578,708 B（+64）；_end 0x901dc4 → 0x901e04；free 35,388 → 35,324 B；gcap 8,576 → 8,512 B（≥8,192，余量 320 B）；far_free 960 B；NOVAZH2 未变。
  - 真机：**v5.11 已写入 G: 3F66-CBCA（2026-12-30 13:10–13:11；见 研究报告/v511-write-record.md），尚未真机验证**。写前卡上为 v5.10（写前根 30 文件完整备份至 `work/v511-card-write-G-3F66CBCA/backup-before/`；写后根 30 文件、27 个非目标根文件逐字节未变、清单 10/10、无临时文件；NOVAZH2 未重写，与包一致）。
  - 风险/回退：仅改变波轮在紧凑胶片/LUT 预览的映射；物理左右键与其它页面不变。回退 v5.10：NOVA13 578,644 B / b9a74a73…（或写前备份 `work/v510-card-write-G-3F66CBCA/backup-before/`）。
  - 报告：v511-dial-preview.md、v511-write-record.md；v510-home-hints.md、v510-write-record.md；v509-build-regression.md、v509-write-record.md；v508-preview-stutter.md、v508-write-record.md；v507-performance-redline.md、v507-write-record.md；v506-memory-performance.md（历史）等。

v5.10（更早版本，已写卡）重点：
  - NOVA13.BIN 578,644 B
    SHA1   b9a74a738e40eebbad36ac97d22040d7e93fc783
    SHA256 1e57d2886f2465f4920418825d1dd0282bb453aedb8335af31dd815579e0e57a
  - NOVAZH2.BIN 272,364 B（v5.05–v5.09 为 271,882 B；新增“册”字与两条翻译）
    SHA1   20dc6173c8273c4ae00034b9520527bdecaeb883
    SHA256 f0085ee41685a94e69e2b6988410455d8d5ea5fd2f1c866a3d6b683afa97d5f3
  - 范围：本版固件代码回到 v5.05（main 4180c8f）；提交 566fca3（整体回退） + 69753da（首页两行提示），最终 main 69753da clean。相对 v5.05 只改 cn/lang/zh.txt、cn/src/cn.c、src/menu.c（+12/−2）；cn/build-map.sh 与 v5.05 相同（全源模块 -O3，仅 natmenu/CN 模块 -Os）。
  - 首页提示：在 484×160 的 Live LUT 板块状态行下方加两行 F_XS 小字：“长按相册进入胶片预览” / “长按 Fn2 进入 LUT 预览”；英文源串 “Hold PLAY for film preview” / “Hold Fn2 for Live LUT preview”。提示字符串加入 F_XS 预热表，进入首页前预取汉字。
  - 中文：新增翻译两条、汉字“册”（DengXian 回退字形）；NOVAZH2 796 strings / 608 chars。
  - 内存账：NOVA13 578,484 → 578,644 B（+160 B，提示代码）；CN_POOLB 16,384 → 15,872 B（−512 B，为提示代码/新字让出 gcap）；_end 0x901dc4；free 35,068 → 35,388 B（+320）；gcap 8,320 → 8,576 B（≥8,192，余量 384 B）；far_free 960 B。
  - 验证：clean main 69753da 构建通过（mkv13 626/0）；verify_v13.py PASS；host 动效 15/15 PASS（work/v510-anim-test；v5.08 的 0 读卡用例已移除，因为回到 v5.05 基线）；host 回归 22/22 ×2 PASS（work/v510-host-regression/REPORT.md）；首页中/英文截图已核对（预览/v510-home-zh.png、v510-home-en.png）；未真机。
  - 重要：v5.06–v5.09 的 `-Os` 变化、21 KB/336 池、v5.08 预览预热/取消 QBATCH 均不在 v5.10 固件中；本包中这些版本的报告与写卡记录仅作历史保留。
  - 真机：**v5.10 已写入 G: 3F66-CBCA（2026-12-30 13:00–13:01；见 研究报告/v510-write-record.md），尚未真机验证**。写前卡上为 v5.09（写前根 30 文件完整备份至 `work/v510-card-write-G-3F66CBCA/backup-before/`；写后根 30 文件、26 个非目标根文件逐字节未变、清单 10/10、无临时文件）。
  - 风险/回退：相对 v5.05，只多两行首页提示、多一个汉字/两条翻译、预取池少 512 B；固件行为与 v5.05 一致。回退 v5.09：NOVA13 578,932 B / ead7618f… + NOVAZH2 271,882 B / 29384570…；回退 v5.05：NOVA13 578,484 B / 9f1da39c…。
  - 后续：v5.11 修复紧凑胶片/LUT 预览的波轮双向切换（v5.10 的首页提示保留）。
  - 报告：v510-home-hints.md、v510-write-record.md；v509-build-regression.md、v509-write-record.md；v508-preview-stutter.md、v508-write-record.md；v507-performance-redline.md、v507-write-record.md；v506-memory-performance.md（历史）等。

v5.09（上一版，已写卡，被 v5.10 回退）重点：
  - NOVA13.BIN 578,932 B
    SHA1   ead7618fea217b075c8b65ad7d749017b24bb8f4
    SHA256 669ba0f8b7e76b94330e6f4acf530a159034824a100c42a1ead5b47edd049080
  - NOVAZH2.BIN 271,882 B（与 v5.08 相同）
    SHA1   2938457033e8099ee0fac2c5efa573640722cb15
    SHA256 e81fb3c6b7d9d590eee1dd5c94a2055cc53f34368d0dcb5fb32fd3c817ff937c
  - 范围：相对 v5.08（main 4b90556）1 个提交 726dfd9，仅改 cn/build-map.sh（删除 expo/g9_camset/g9_rating/g9_folder 的 -Os 规则）与 cn/src/cn.c（CN_POOLB 21504→15872、CN_POOLN 336→256）；净 +2/−3。
  - 根因（版本对照）：用户实测 v5.05 不卡顿；git diff 4180c8f..02aa89c 只有上述两个文件变化——v5.06 引入、v5.07 保留的 4 模块 -Os 与 21 KB 预取池。expo 在 feat_tick 的 150 ms 慢循环里被调用（c24_poll/sscan_poll/ecm_poll），g9_camset 也被 feat/fw/ovl 相关路径引用；v5.08 的读卡/批处理修复没有消除这次回归。
  - 修复：全部源模块恢复 -O3（与 v5.05 相同；仅 natmenu 与 CN 模块 -Os）；预取池回到 15,872 B/256（v5.05 为 16,384 B/256，少 512 B，用以为全 -O3 保住 gcap ≥8,192）；保留 v5.08 四文件预览修复。
  - 内存账：NOVA13 572,596 → 578,932 B（+6,336）；_end 0x901e84 → 0x901ec4；free 35,196 → 35,132 B（−64）；gcap 8,448 → 8,384 B（≥8,192，余量 192 B）；far_free 960 B；NOVAZH2 未变。相对 v5.05：NOVA13 +448 B（v5.08 预览代码）、池 −512 B、free +64 B、gcap +64 B。
  - 验证：clean main 726dfd9 构建通过（mkv13 626/0）；verify_v13.py RESULT: PASS；host 动效 16/16 PASS（work/v509-anim-test，含预览步骤 0 读卡用例）；host 回归 22/22 ×2 PASS（work/v509-host-regression/REPORT.md）；未真机。
  - 真机：**v5.09 已写入 G: 3F66-CBCA（2026-12-30 12:48–12:49；见 研究报告/v509-write-record.md），尚未真机验证**。写前卡上为 v5.08（写前根 30 文件完整备份至 `work/v509-card-write-G-3F66CBCA/backup-before/`；写后根 30 文件、26 个非目标根文件逐字节未变、清单 10/10、无临时文件）。若 v5.09 仍卡顿，下一步将把 v5.08 的四文件预览代码也回退到 v5.05 精确源码（代码/布局与 v5.05 完全一致），再逐项恢复。
  - 风险/回退：全 -O3 使 NOVA13 比 v5.08 大 6,336 B、可用 RAM 少 64 B；预取池比 v5.05 少 512 B（仍 256 项目录，约少 8 个字形）。回退 v5.08：用写前备份 `work/v509-card-write-G-3F66CBCA/backup-before/` 或 v5.08 包（NOVA13 572,596 B / b13ee9f6…）；回退 v5.05：NOVA13 578,484 B / 9f1da39c…。
  - 后续：用户要求回退到 v5.05；v5.10 已回到 v5.05 固件基线（v5.09 的 -O3 构建策略虽然保留，但 v5.08 的预览代码、15.5 KB 池等不再包含；以 v5.10 章节为准）。
  - 报告：v509-build-regression.md、v509-write-record.md；v508-preview-stutter.md、v508-write-record.md；v507-performance-redline.md、v507-write-record.md；v506-memory-performance.md（历史）等。

v5.08（上一版，已写卡，仍有卡顿）重点：
  - NOVA13.BIN 572,596 B
    SHA1   b13ee9f6f6e2c6c1d50dc809c1f6b05fc977da3c
    SHA256 b4363604d62bd7ec3f28ac21bbd26d51c8e2d89e793dd7b877e868dc71b44d43
  - NOVAZH2.BIN 271,882 B（与 v5.07 相同）
    SHA1   2938457033e8099ee0fac2c5efa573640722cb15
    SHA256 e81fb3c6b7d9d590eee1dd5c94a2055cc53f34368d0dcb5fb32fd3c817ff937c
  - 范围：相对 v5.07（main 02aa89c）1 个提交 4b90556，仅改 src/fw.c、src/menu.c、src/menu.h、src/feat.c（+53/−27）；-O3 清单与 21 KB/336 中文预取池未动。
  - 根因：从完整 LUT 页/胶片架按 DISP / Try live 进入实时预览走 peek_enter()，没有执行 preview_peek_warm_list()；随后每个 LUT/胶片步骤都在切帧内读卡（LUT14.GX3… / NOVALUTS.BIN）。V-Log base 卡 LUT 的预载被直接跳过；preview_prefetch_tick 又因 look_pending/80 ms 门禁在连点期间不会运行。读卡帧阻塞主循环，约 100 Hz 的按键扫描把后续按压排入 32 项队列；旧 QBATCH 还在普通页允许一帧 drain 最多 4 个方向键，恢复时就像积压后一次性触发。
  - 修复：所有预览入口统一预热当前列表（最多 41 项，当前项最后预热，另加叠加所需的一张表）；V-Log base 卡 LUT 也建立 base-1 缓存；连点帧也预取下一项；删除 QBATCH/menu_tap_batch，每帧最多一个普通键（长按重复仍由 arrow_queued 限制为一个待处理）。
  - 内存账：NOVA13 572,148 → 572,596 B（+448 B）；_end 0x901cc4 → 0x901e84；free 35,644 → 35,196 B；gcap 8,896 → 8,448 B（≥8,192，余量 256 B）；far_free 960 B；无新增堆/帧缓冲/大静态数组。
  - 验证：clean main 4b90556 构建通过（mkv13 626/0）；verify_v13.py RESULT: PASS；host 动效 16/16 PASS（work/v508-anim-test，新增 test_preview_steps_do_not_read_card）；host 回归 22/22 ×2 PASS（work/v508-host-regression/REPORT.md）；未真机。
  - 真机：**v5.08 已写入 G: 3F66-CBCA（2026-12-30 12:32–12:33；见 研究报告/v508-write-record.md），尚未真机验证**。写前卡上为 v5.07（写前根 30 文件，完整备份 30 个根文件至 `work/v508-card-write-G-3F66CBCA/backup-before/`；写后根 30 文件、26 个非目标根文件逐字节未变、清单 10/10、无临时文件）。v5.04/v5.06 未写卡；v5.03 已写卡 DD20-814C。
  - 风险/回退：从完整页 DISP/Try live 进入预览时首帧前同步预热（最多约 41 张表；胶片架常见 20–26 张），进入可能有一次停顿，换来切换过程不再读卡。取消 QBATCH 后若仍有其他慢帧，按键按一帧一个顺序追赶，不会合并跳步。回退 v5.07：用写前备份 `work/v508-card-write-G-3F66CBCA/backup-before/` 或 v5.07 包（NOVA13 572,148 B / SHA1 8d68179141ff2e24375e74ee30cff0e4cc44242a；NOVAZH2 不变）。
  - 后续：v5.08 写入卡后用户真机仍报告卡顿，并指出 v5.05 不卡顿；v5.09 据此恢复 v5.05 全 -O3 构建策略。
  - 报告：v508-preview-stutter.md、v508-write-record.md；v507-performance-redline.md、v507-write-record.md；v506-memory-performance.md（历史）等。

v5.07（上一版，已写卡）重点：
  - NOVA13.BIN 572,148 B
    SHA1   8d68179141ff2e24375e74ee30cff0e4cc44242a
    SHA256 51c90bebd7c2b82e00446487ade135bff2c703e4172ebd40df547c4a59af6efa
  - NOVAZH2.BIN 271,882 B（与 v5.05/v5.06 相同）
    SHA1   2938457033e8099ee0fac2c5efa573640722cb15
    SHA256 e81fb3c6b7d9d590eee1dd5c94a2055cc53f34368d0dcb5fb32fd3c817ff937c
  - 范围：相对 v5.06（main 1264fd0）1 个提交 02aa89c，仅改 cn/build-map.sh（冷门 -Os 列表 13→4）与 cn/src/cn.c（CN_POOLB/CN_POOLN 两行）；相对 v5.05（4180c8f）合计仍是构建选项与预取池两处。
  - 红线：LUT/胶片实时预览与菜单连续切换涉及的模块全部保持/恢复 -O3：lutc、cube、pstyle、filmdb、peaking、lcdcal、shutsnd、opengate、g9_fnx、feat、menu、pages、looks、gfx、ui、can、fw、g9grain、hud、ovl、g9menu 等。仅 4 个非交互 IO/后处理模块 -Os：expo（视频后处理/曝光修复）、g9_camset（快照文件 IO；自动保存 cs_auto_tick 自 v4.42 起 cs_ok=-1 直接返回）、g9_rating（评分/文件 IO）、g9_folder（文件夹操作，当前无菜单调用路径）。
  - 中文预取池：CN_POOLB 16384→21504（+5,120 B）、CN_POOLN 256→336（+640 B），共 +5,760 B BSS；不新增堆、帧缓冲或栈数组；CN_WARMN 仍 256。仍比 v5.05 基线多预取 80 项/5 KB，但小于 v5.06 的 32 KB/512（v5.06 依赖红线模块 -Os）。
  - 内存账：NOVA13.BIN 578,484 → 572,148 B（相对 v5.05 省 6,336 B）；_end 0x901cc4；free 35,644 B（相对 v5.05 +576 B，≥30,000）；gcap 8,896 B（相对 v5.05 +576 B，≥8,192，余量 704 B）；far_free 960 B 不变。
  - 验证：clean main 02aa89c 构建通过（mkv13 626/0）；verify_v13.py RESULT: PASS；host 动效 15/15 PASS；22 例既有回归 ×2 PASS；未真机。
  - 红线保证方式：本次没有真机逐帧基准；保证来自“这些模块编译选项与 v5.05 完全一致（-O3）、算法/数据不变”，而不是性能实测数字。只把非逐帧/非菜单切换路径的 4 个 IO/后处理模块改用 -Os。真机仍建议做 LUT/胶片快速切换、长按值键、多次单击回归测试。
  - 风险/回退：4 个 -Os 模块仅影响视频后处理/曝光修复、卡片快照 IO、评分 IO、文件夹操作；如异常可回退 v5.05（NOVA13 578,484 B / SHA1 9f1da39c…）。
  - 真机：**v5.07 已写入 G: 3F66-CBCA（2026-12-30 12:04 左右；见 研究报告/v507-write-record.md），尚未真机验证**。写前卡上为 v5.05（写前根 30 文件；完整备份 30 个根文件至 `work/v507-card-write-G-3F66CBCA/backup-before/`）；v5.06 未写卡、已被 v5.07 取代；v5.04 未写卡；v5.03 已写卡 DD20-814C（00:37:44），用户随后确认新视频与当前使用正常。
  - 报告：v507-performance-redline.md、v507-write-record.md；v506-memory-performance.md（历史）；v505-capsule-fade.md、v505-review.md、v505-write-record.md 等。

v5.05（上一版，已写卡）重点：
  - NOVA13.BIN 578,484 B / SHA1 9f1da39c9ce5248f3bd0d00c6636b66ecc84a588 / SHA256 c4063a10cada7a7644b5e94db58ce7bdd169334649daef31a8886c48edad8296；NOVAZH2.BIN 271,882 B（与 v5.04 相同）；相对 v5.04（main 5a67e6a）2 个提交 b4d20fa、4180c8f，仅改 src/feat.c、src/feat.h（净 +36/-16）。
  - 取景界面普通状态胶囊与临时 note 横幅渐显/渐隐（32 步，约 220–230 ms；复用已有 sprite/band 与 chip_alpha，不新增帧缓冲/堆，新增约 92 B 静态状态；启动胶囊保持 0.5 s 淡出；菜单/TV/系统 UI 隐藏仍硬切）。
  - “clip marked playable”成功提示改用绿色 T.ok（RGB 95,211,141），失败提示仍用橙红 T.warn（RGB 255,122,69）；提示 4 秒并渐入渐出。
  - 验证：verify PASS；host 动效 15/15；回归 22/22×2；独立评审 APPROVE（Medium/Low 已在 4180c8f 修复）；v5.05 已写入 G: 3F66-CBCA（见 v505-write-record.md），尚未真机验证。
  - 报告：v505-capsule-fade.md、v505-review.md、v505-write-record.md。
