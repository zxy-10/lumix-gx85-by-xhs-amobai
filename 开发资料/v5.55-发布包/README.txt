NOVA b527 v5.55 发布包（2027-01-02）
=====================================
当前版本：v5.55（GX80 / GX85 / GX7 Mark II；v1.3 only）
上一发布包：v5.54（2027-01-02；211 文件）。

本包在 v5.54 基础上增加 **Creative Video（创意视频）M 档 Auto ISO** 并恢复 **M 档曝光补偿**：
  - 相机原生 ISO 菜单在 Creative Video M 下原本只列手动 ISO；固件 ISO 列表可见性谓词把 AUTO 项隐藏了（仅视频 M 命中）。v5.55 用 2 字节 NOP 解锁该可见性（v1.2 `0x361afc` / v1.3 `0x361bdc`），相机 ISO 菜单现在提供 **AUTO**；手动 ISO 和 i.ISO 的处理不变。
  - 修复 NOVA 的 M 档曝光补偿启用链：`cfg.ecm=1` 之前只存盘，`feat_apply_ecm()` 已无调用者，导致 `ecm_poll()` 从未设置 EC 能力位。`feat.c` 慢循环现在在 `ecm_poll()` 前调用 `ecm_set(cfg.ecm,0)`，静态 M / 视频 M 的曝光补偿能力恢复（相机 EC 在 Auto ISO 下可改变 ISO/画面亮度）。
  - **真机结果**：用户测试 v5.55 后确认 **“功能正常”**（视频 M 的 Auto ISO 与曝光补偿均正常）。`NOVA.AEG/AED` 版本号升为 **555**；用户测试后卡上 `NOVA.AEG`（19:32:20 快照）为 version 555、hook_calls=1275、last_in_b6=0x500、min/max=0x4f4/0x500、`sb+0xb6=0x600`（v5.54 条件式视频上限钩子仍在工作）。
  - v5.55 **不改变** v5.54 的视频 Auto ISO 上限 6400（相机视频硬上限）、菜单封顶、照片 200–25600 列表、CFG 键或字库。

当前卡（打包时）：`G:` LUMIX **FAT32**，卷序列号 **3F66-CBCA**；v5.55 已写入（测试写卡 19:27:29–19:27:30，最终刷新 19:34:57；最终刷新 3 个目标按相同字节重写，哈希变化 0）。root 27 = 21 卡内 + `NOVA.CFG` 1,523 B **`15d9106f…`**（`vq=2`、`ecm=1`、`g9_isohiv=16`；用户测试只把 `vq` 从 1 改为 2，保留不动）+ `NOVA.RUN` 6 B `6380393b…` + `NOVA.AED` 64 B + `NOVA.AES` 64 B + `NOVA.AET` 152 B + `NOVA.AEG` 440 B（version 555）。用户测试新录像 `P1000407.MP4`（19:29:12，1920×1080 59.94p，21.52 s，约 104 Mbps）留在 `DCIM/100_PANA/`，未动。
- 最终写卡仅 3 个目标（NOVA13.BIN、SHA1SUMS.TXT、SHA256SUMS.txt）；NOVAZH2、CFG、RUN、AED/AES/AET/AEG、LUT、媒体、目录保持原样；24 个非目标根文件逐字节未变。最终刷新前 27 个根文件备份在 `work/v555-final-card-write-G-3F66CBCA/backup-before/`（含用户 CFG vq=2、诊断与测试后状态）；v5.54 测试前备份在 `work/v555-card-write-G-3F66CBCA/backup-before/`（CFG `b9729c8e…`）。
- 独立回读：最终刷新 **37/37 PASS**（19:35:18，`work/v555-final-card-write-G-3F66CBCA/INDEPENDENT-VERIFY.txt`）；测试写卡 36/36 PASS（19:27:48）。
- 说明：`NOVA.AET` 为 v5.51 遗留 152 B 旧诊断，不再更新；`NOVA.AEG` 为每 250 ms 更新的 440 B 快照；`NOVA.AED/AES` 为启动诊断/状态文本。`NOVA.CFG` 的 `vq=2` 是用户本次测试时的设置（隐藏画质），不是发布必需值。

一句话：v5.55 = v5.54 的 6400 视频 Auto ISO 上限 + 视频 M 的 **AUTO 菜单解锁与原生 Auto ISO** + **M 档曝光补偿启用**；真机验证通过。

目录：
  卡内文件/      21 个要复制到 SD 卡根目录的文件（与 DCIM 同级；不含 NOVA.CFG、NOVA.RUN、NOVA.NEW、NOVA12.BIN、NOVACS01.BIN、NOVA.AED/AES/AET/AEG）
  校验/          SHA1SUMS.TXT、SHA256SUMS.txt（卡内清单副本）+ 发布包-SHA256.txt（212 条，覆盖包内除自己外的全部 212 个文件）
  源码/          NOVA-b527-v5.55-完整源码-20270102.zip（main HEAD a92d6362201dea93a4f62838b07c58456754bc04 clean；235 个 tracked 文件；代码提交 414c65c3ed97dce458e4fe2963350539c4897dfc）
  研究报告/      128 篇：v5.54 包 126 篇 + 本次新增 2 篇（v555-video-m-auto-iso.md、v555-write-record-G-3F66CBCA.md）
  预览/          57 张：v5.43 包预览原样（历史 UI 截图，未重拍；不含 v5.44+ 视频 Auto ISO 行或 v5.55 视频 M AUTO 菜单截图）
  发布说明.txt
  安装说明.txt
  README.txt     本文件
包内共 213 个文件（3 份根文档 + 21 卡内 + 3 校验 + 1 源码 zip + 128 报告 + 57 预览）；发布包-SHA256.txt 共 212 条；行数 + 1 = 实际文件数 213。

快速升级：
  - **从 v5.54 升级**：只需覆盖 **NOVA13.BIN + SHA1SUMS.TXT + SHA256SUMS.txt** 三个文件（NOVAZH2 及其余 18 个卡内文件自 v5.54 起逐字节未变）。升级前先备份卡根旧固件与清单。
  - **从 v5.43–v5.53 升级**：覆盖 NOVA13.BIN + NOVAZH2.BIN + SHA1SUMS.TXT + SHA256SUMS.txt 四个文件（v5.54 的 NOVAZH2 因帮助文案更新已重建）。
  - **从 v5.14–v5.42 升级**：同样覆盖上述四个文件；若卡内文件不全，把「卡内文件」21 个全部覆盖同名。
  - **从 v5.13 或更早**：把「卡内文件」目录 21 个文件全部复制到卡根覆盖同名。
  - 本包不含 NOVA.CFG（保留你自己的设置）、NOVA.RUN、NOVA.NEW、NOVA12.BIN；保留 NOVA.CFG、DCIM 与自己的 LUT/LUTS。
  - 包内 `LUT07-11-说明.txt` 沿用自 v5.43（文末仍标注 v5.38 时的 NOVAZH2 哈希 b4b8bb7a…），不在两份清单的 10 项内，不影响校验；当前 NOVAZH2 为 273,674 B / SHA1 cee6935cc1fed0fa7db5b0df053f744619ab025d。为保持卡上其它文件不变，本次没有改这份说明。
  - 从 v5.54 升级不需要重新配置：`g9_isohiv=16`/`ecm=1` 保留；v5.55 不新增 CFG 键。`ecm=1` 时 M 档曝光补偿启用；若 CFG 中 `ecm=0` 则保持关闭（当前卡 ecm=1，未改）。

v5.55（当前版本；已写卡 G: 3F66-CBCA；真机验证通过）重点：
  - NOVA13.BIN **584,160 B**
    SHA1   **c2afcd3bed3903777cfed3aae645357c6f4acbaa**
    SHA256 **5c79923d0825f83fd3f93dbd8f4b96c25f6850de7198d6430cfbffef8795725c**
  - NOVAZH2.BIN 273,674 B（未改；610 chars / 6 fonts / 799 strings）
    SHA1   cee6935cc1fed0fa7db5b0df053f744619ab025d
    SHA256 d8411c3ac7ffaca71d81ea5431c05e99d1bc7fde8343f1c37b802764b554b327
  - NOVALUTS.BIN 159,272 B  SHA1 e307c3d5ca7cdba3fa7a6f408dd4dddf790c02fa
  - NOVALUTS.IDX   1,448 B  SHA1 e48a9b4b0bd6a37ad2dcb4cc0d919a7e3f4a41fe
  - SHA1SUMS.TXT   531 B    SHA1 6cf7c04516aad67fa8f3b50fe264a843c2d42240
    SHA256 6339e23197ff55e9ae59b0e38042cbee22450e67e5f09e901189b9e511a4fd2b
  - SHA256SUMS.txt 771 B    SHA1 5a63f46ec537787cdf76d1a23d2735601b464807
    SHA256 cf65cb92ca5d0112cdb91848b726e1cf63b6f2b9326b231351a10d3fe3bb0495
  - 代码/构建：代码提交 `414c65c3ed97dce458e4fe2963350539c4897dfc`（v5.55；父 `fd5e5a0` v5.54；3 文件 +21/−3）；文档提交 `a92d6362201dea93a4f62838b07c58456754bc04`（v5.55 验证记录，当前 HEAD；父 414c65c3ed97dce458e4fe2963350539c4897dfc）。最终 HEAD 构建：mkv13 **640 address literals / 0 unresolved**、`verify_v13.py` **PASS**；`V13_REWRITE.tsv` 确认 `src/expo.c 0x361afc → 0x361bdc`（addr:patch，函数 hash-matched）；`_end 0x901afc`、free **36,100 B**（门槛 30,000）、gcap **8,832 B**（门槛 8,192）、far_free 960 B。
  - 机制 1（视频 M AUTO 菜单）：固件 ISO 列表可见性谓词 `0x361a8e`（v1.3 `0x361b6e`；被列表构建器 `0x207efc` 调用）在 M 分支里对 ISO 项 id 0（AUTO）读取 `CAP_REC[6]&1`；全部 Creative Video 记录该位为 1（静态为 0），只有视频 M 走到 `bne 0x361aea` 把 AUTO 隐藏。NOP `0x361afc`（v1.3 `0x361bdc`）的 `bne`（`f5 d1`→`00 bf`），AUTO 落入与视频 P/A/S 相同的 generic 路径；静态 M bit0=0、其它模式不走该分支；id 1（i.ISO）与所有手动项不动。
  - 机制 2（M 档 EC）：`feat_apply_ecm()` 失去调用者使 `ecm_on=0`；`feat.c` 慢循环在 `ecm_poll()` 前补 `ecm_set(cfg.ecm,0)`。`cfg.ecm=1` 时 `ecm_poll()` 对 M 记录设置 `CAP_REC[6] bit4` 并调用 EC setter；视频 M 与静态 M 同记录结构。
  - 诊断：`NOVA.AED`/`NOVA.AEG` 版本号 554→**555**，其余格式不变；`NOVA.AEG` 仍为 440 B（每 ≤250 ms），AEG 的 v5.54 条件式 6400 上限钩子保留（卡上 19:32:20 快照：version 555、hook_calls=1275、last_in_b6=0x500、min/max=0x4f4/0x500、`sb+0xb6=0x600`）。
  - 验证：host g9_ae 单元源未变（v5.54 28/28）；动画/UI **25/25 PASS**；锐度/迁移 **PASS**；`git diff --check` 0 问题。未运行 emu。
  - 写卡：测试写卡 19:27:29–19:27:30（3 目标；独立回读 19:27:48 36/36 PASS）；最终刷新 19:34:57（3 目标按相同字节重写，0 哈希变化；独立回读 19:35:18 37/37 PASS）；CFG 15d9106f 保留 `vq=2`/`ecm=1`/`g9_isohiv=16`。
  - 真机：用户确认 **“功能正常”**（视频 M AUTO ISO + 曝光补偿）。

v5.54 摘要（上一版本，2027-01-02；已包含在本包）：视频 Auto ISO 上限从原生 3200 解锁到相机视频可用最高 **6400**；亮处自然回落（v5.53 实测 250/6400），用户确认“亮处暗处都正常了”；25600 设定下 NOVA.AEG 目标到 0x800 但录像元数据仍 6400，确认相机视频端硬上限 6400；v5.54 把视频上限菜单封顶 6400（17 项），旧 CFG `g9_isohiv>=17` 归一到 16，帮助说明更新、NOVAZH2 重建。详见 `研究报告/v554-video-auto-iso-final.md`、`v554-write-record-G-3F66CBCA.md`。v5.55 保留上述行为。

已知限制（重要）：
  - **视频 ISO 实际上限 6400**：相机视频端硬限制；v5.54 起视频 Auto ISO 上限菜单不再提供 8000–25600。v5.55 在此基础上只增加视频 M 的 AUTO 项；请勿尝试 >6400 视频。
  - **M 档曝光补偿**：依赖 `cfg.ecm=1`（本卡与默认都是 1）；若 CFG 为 `ecm=0` 则保持关闭。EC 在 Auto ISO 下通过改变 ISO/曝光生效；相机内 ISO Limit Set 仍必须为 OFF 才不受其上限影响。
  - 视频下限 `sl` 补丁仍为实验性共享补丁，可能影响其他自动模式；若视频上限高于照片上限，照片路径 Auto ISO 上限也可能被抬高（v5.47 起共享表行为，帮助已说明；v5.54 视频最高 6400）。
  - 旧 CFG `g9_isohiv>=17` 仍自动归一为 16（6400）；界面不显示 >6400。
  - 诊断文件 NOVA.AEG/AET/AED/AES 非固件必需，可保留可删除；NOVA.AET 为 v5.51 遗留不再更新。
  - 其它既有边界：仅 v1.3；禁止 4K150/200；无 4K24 125M；码率 VBR 目标上限；开机强制 MP4 约 12 秒窗口；隐藏画质约 250 ms 窗口；CN 预取池 15,360 B。
  - 预览为 v5.43 包历史截图（57 张，未重拍），不含 v5.55 视频 M AUTO 菜单或 v5.44+ Auto ISO 菜单截图；不能替代真机界面核对。
  - 源码包只含 main tracked 源码（235 项，HEAD a92d6362201dea93a4f62838b07c58456754bc04 / 代码 414c65c3ed97dce458e4fe2963350539c4897dfc），不含 out/、work/、decrypted_* 或相机 ROM，离开 GX80_ROOT 不能独立构建；源码树内旧文档/工具个人路径仅作历史参考，以本包根文档为准。

校验方法：
  1. 卡内清单：按 校验/SHA1SUMS.TXT 或 校验/SHA256SUMS.txt 对 卡内文件/ 的 10 个条目复核（应 10/10）。
  2. 发布包：按 校验/发布包-SHA256.txt（212 条，相对包根路径）逐条复核 212/212；行数 +1 = 包内实际文件数 213。
  3. 外层 zip：NOVA-b527-v5.55-发布包-20270102.zip（213 项，目录前缀 NOVA-b527-v5.55-发布包-20270102/）；同目录 .zip.sha256.txt 给出 zip 的 SHA256。
  4. 源码 zip：NOVA-b527-v5.55-完整源码-20270102.zip 内 235 个 tracked 文件（HEAD a92d6362201dea93a4f62838b07c58456754bc04；代码提交 414c65c3ed97dce458e4fe2963350539c4897dfc），无 .git/out/work/媒体/缓存。

报告索引（128 篇 = v5.54 包 126 篇 + 本次新增 2 篇）：
  新增 2 篇：
    v555-video-m-auto-iso.md
    v555-write-record-G-3F66CBCA.md
  原有 126 篇为 v5.54 包报告（v4.61–v5.54 各阶段审计/写卡记录，含 v544–v548 视频 ISO 阶段审计、v554 最终审计、v554 写卡记录），原样保留。
  本次写卡脚本/证据：`work/film-repro/write_card_v555_G_3F66CBCA.py`、`verify_card_write_v555.py`、`write_card_v555_final_G_3F66CBCA.py`、`verify_card_write_v555_final.py`、`work/v555-card-write-G-3F66CBCA/`、`work/v555-final-card-write-G-3F66CBCA/`；发布包生成/解压校验脚本：`work/film-repro/make_release_v555.py`、`work/film-repro/verify_release_v555.py`。
