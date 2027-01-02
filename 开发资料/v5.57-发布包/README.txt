NOVA b527 v5.57 发布包（2027-01-02）
=====================================
当前版本：v5.57（GX80 / GX85 / GX7 Mark II；v1.3 only）
上一发布包：v5.55（2027-01-02；213 文件）。

本包在 v5.55 基础上只改 **Live LUT 的 Movie（`LUT05.GX3`，界面中文“电影”）** 的肤色表现，并同步诊断版本号到 557：
  - 用户反馈旧 Movie 拍肤色“太黑太红”；v5.56 先加入暖色中等色度肤色保护并提高中间调，压红去暖；用户实测后反馈“有点偏暗，偏绿”。
  - v5.57 在旧 v5.55 Movie 表上重新拟合：提亮更多、保留更多红/黄暖色。参数 `L=125, KB=.24, KR=.43, EXP=1.9`（v5.56 为 `L=100, KB=.40, KR=.65, EXP=2.0`），额外样本权重 1.5，并加入亮绿锚点。最终用户确认 **“非常好”**。
  - 模拟肤色（8-bit RGB，旧 v5.55 → v5.56 → **v5.57**，R/G）：
      * light (217,170,150)： (245,190,149) 1.29 → (222,204,175) 1.09 → **(234,202,167) 1.16**
      * medium (190,135,110)： (233,120,78) 1.94 → (198,153,117) 1.29 → **(222,154,112) 1.44**
      * tan (160,110,85)： (198,71,46) 2.80 → (179,114,88) 1.57 → **(204,119,90) 1.71**
      * dark (110,72,55)： (95,28,15) 3.38 → (131,108,95) 1.21 → **(161,123,108) 1.31**
      * deep (90,60,45)： (53,15,8) 3.49 → (102,92,84) 1.11 → **(128,108,99) 1.19**
  - 非肤色保持旧 Movie 风格：植被、蓝天、青绿、橙/红/黄/品红/紫、中性灰等测试锚点相对旧表最大变化约 6/255；纯绿、青、灰阶基本不变。
  - **只改 LUT05 与诊断版本 557**：不改 v5.55 的任何功能代码；v5.54 的视频 Auto ISO 6400 上限、v5.55 的视频 M AUTO ISO 与 M 档曝光补偿全部保留。`NOVA.AED/AEG` 版本 555→557，AEG 仍 440 B。`NOVAZH2`、NOVALUTS、LUT01–04/06–11、卡上用户 LUT14 均未改。

当前卡（打包时）：
- **3F66-CBCA（测试卡；发布打包时未挂载）**：v5.57 于 2027-01-02 20:29:38–20:29:39 写入 4 个目标（NOVA13、LUT05、两份清单），独立回读 **47/47 PASS**；用户随后确认“非常好”。CFG 1,522 B **`fd041144…`**（`lut=79 / lutname=Movie`、`vq=2`、`ecm=1`、`g9_isohiv=16`；用户测试时从 `lut=82/FujiNC` 改选为 Movie，保留未动）；`NOVA.AED/AES/AET/AEG`、NOVA.RUN、DCIM 23 个文件（含 P1000407/P1000408.MP4）保留；写前 27 根文件备份在 `work/v557-card-write-G-3F66CBCA/backup-before/`。写前版本为 v5.56（20:23:14–15 写卡，47/47；记录在工作区 `v556-card-write-G-3F66CBCA/`）。
- **G: 58C1-0C1D（LUMIX FAT32；旧卡）**：20:35:31 写入，独立回读 **36/36 PASS**。写前 root 23（21 卡内 + NOVA.CFG 1,725 B `d96568fc…` + NOVA.RUN），旧 NOVA13 580,488 B `5f484202…`、旧 NOVAZH2 272,386 B `b4b8bb7a…`、旧 LUT05 `a0c00ca0…`；本次覆盖 **NOVA13 + NOVAZH2 + LUT05 + SHA1SUMS.TXT + SHA256SUMS.txt**。root 仍 23，CFG（`lut=0`、`vq=1`、`ecm=1`、`g9_isolo=1`、`g9_isohi=22`）/RUN、目录和 112 个非根文件（DCIM 42 个）全部保留。
- **H: DD20-814C（LUMIX exFAT；v5.55 卡）**：20:35:32 写入，独立回读 **37/37 PASS**。写前 root 27（21 卡内 + CFG/RUN/AED/AES/AEG + 用户 `LUT14.GX3`）；写前 NOVA13 `c2afcd3b…`（v5.55）、NOVAZH2 已是 `cee6935c…`；本次覆盖 **NOVA13 + LUT05 + SHA1SUMS.TXT + SHA256SUMS.txt**。root 仍 27，`NOVA.CFG` 1,624 B `c7210dd9…`（`lut=76 / lutname=Film`、`vq=2`、`ecm=1`、`g9_isohiv=16`）、`LUT14.GX3` `696b9c8d…`、`NOVA.AED/AES/AEG`（写前 version 555）与 91 个非根文件（DCIM 7 个）全部保留。**H 仍是 Film，要在机内 Live LUT 选 Movie 才能看到新肤色。**
- 三张卡的写卡记录与独立回读分别在 `work/v556-card-write-G-3F66CBCA/`、`work/v557-card-write-G-3F66CBCA/`、`work/v557-two-card-write/card-G-58C10C1D/`、`.../card-H-DD20814C/`；本包 `研究报告/` 收录 4 份写卡记录。G/H 只是写卡回读，未单独相机实拍；NOVA13/LUT05 字节与用户确认的 3F66 卡完全相同。

一句话：v5.57 = v5.55 + **Live LUT05 Movie 肤色提亮回暖**（用户确认“非常好”）；其余功能不变。

目录：
  卡内文件/      21 个要复制到 SD 卡根目录的文件（与 DCIM 同级；不含 NOVA.CFG、NOVA.RUN、NOVA.NEW、NOVA12.BIN、NOVACS01.BIN、NOVA.AED/AES/AET/AEG、用户 LUT14）
  校验/          SHA1SUMS.TXT、SHA256SUMS.txt（卡内清单副本）+ 发布包-SHA256.txt（217 条，覆盖包内除自己外的全部 217 个文件）
  源码/          NOVA-b527-v5.57-完整源码-20270102.zip（main HEAD 44c5a6c7a3e2785fc696854f097d46f30b6c04cd clean；235 个 tracked 文件；代码提交 6e2a0c9e29910940597599d11833aacdc39842c3）
  研究报告/      133 篇：v5.55 包 128 篇 + 本次新增 5 篇（v557-movie-skin.md、v556-write-record-G-3F66CBCA.md、v557-write-record-G-3F66CBCA.md、v557-write-record-G-58C10C1D.md、v557-write-record-H-DD20814C.md）
  预览/          57 张：v5.43 包预览原样（历史 UI 截图，未重拍；不含 v5.44+ Auto ISO 菜单或 v5.57 Movie 色块对比截图）

包内共 218 个文件（3 份根文档 + 21 卡内 + 3 校验 + 1 源码 zip + 133 报告 + 57 预览）；发布包-SHA256.txt 共 217 条；行数 + 1 = 实际文件数 218。

安装（无需刷机工具）：
  - 推荐先备份卡根旧固件、NOVA.CFG 与清单，再把 `卡内文件/` 的 21 个文件复制到卡根覆盖同名文件（保留 NOVA.CFG、NOVA.RUN、NOVA.AED/AES/AET/AEG、LUT14 等非发布文件）。
  - **从 v5.55 升级**：只需覆盖 **NOVA13.BIN + LUT05.GX3 + SHA1SUMS.TXT + SHA256SUMS.txt** 四个文件（NOVAZH2 及其余 17 个卡内文件自 v5.55 起逐字节未变）。
  - **从 v5.43–v5.54 升级**：覆盖上面四个 + **NOVAZH2.BIN** 五个文件（v5.54 起的新字库）。
  - **从更旧卡（如本次 G）升级**：覆盖 **NOVA13.BIN + NOVAZH2.BIN + LUT05.GX3 + SHA1SUMS.TXT + SHA256SUMS.txt** 五个文件；最稳妥是直接覆盖包内全部 21 个卡内文件。
  - 不需要改 CFG；v5.57 不新增 CFG 键。选 **Live LUT → Movie（电影）** 看新肤色（H 原设置是 Film，G 是 `lut=0`）。插回相机开机后，`NOVA.AED/AEG` 由 v5.57 更新到 version **557**。

v5.57（当前版本；已写 3F66-CBCA 并由用户确认“非常好”；发布时写入 G/H）重点：
  - NOVA13.BIN **584,160 B**，SHA1 **7d77c16f78397652b997e879cc14347030dde5bf**，SHA256 **befb5a5d00417c6636f1e6acdc15bd0da8faaeb2dc5b45687703791742bfc7f0**。
  - LUT05.GX3 **2,203 B**，name `Movie`，SHA1 **846be5e422587db38604ad9296e67066f3d84abf**，SHA256 **98bd4c311f8bba56defc90ece7d923a71958cd5f98246507c34939c67e29847f**；旧 v5.55 Movie `a0c00ca0…` 在 `work/movie-lut-opt/LUT05.Movie-v555.GX3` 及各卡 backup-before 中。
  - 卡内清单（10 项 ×2，LF）：SHA1SUMS.TXT 531 B **`a8b45f31c1e2da24b6cb3986237d76319d6d1f09`**；SHA256SUMS.txt 771 B **`83f270ed0e4ddc2d78097344f18f99e4519da8c4`**（NOVA13 新哈希，其余 9 项与 v5.55 相同；LUT05 不在清单 10 项内）。
  - 代码/构建：代码提交 `6e2a0c9e29910940597599d11833aacdc39842c3`（v5.57；父 `212c7cf` v5.56；祖父 `414c65c` v5.55；2 文件 `src/preset_lut.h`、`src/g9menu.c`）；文档提交 `44c5a6c7a3e2785fc696854f097d46f30b6c04cd`（当前 HEAD；父 6e2a0c9）。`cn/build-map.sh` v1.3 release；mkv13 **640 address literals / 0 unresolved**；`_end 0x901afc`，free **36,100 B**，far_end `0x7ffc40`，gcap **8,832 B**；`verify_v13.py` **PASS**。
  - LUT 验证：`verify_movie_lut.py` **21/21 PASS**（seed index 4、其余 5 seed、卡上 LUT05、NOVA13 内嵌、肤色阈值、非肤色容差）；`src/preset_lut.h` 6 个 seed 均 2203 B、共 13,218 B，其余 5 块与 LUT01–04/06 卡上字节一致；NOVA13 含完整新 LUT05、不含旧 v5.55/v5.56 LUT05。
  - host：g9_ae 单元 **28/28**；动画/UI **25/25 PASS**（v5.55 基线静帧）；锐度/迁移 **PASS**；未运行 emu。
  - 写卡：3F66-CBCA v5.56 20:23:14–15（47/47，用户反馈“有点偏暗，偏绿”）→ v5.57 20:29:38–39（47/47，用户确认“非常好”）；G: 58C1-0C1D 20:35:31（36/36，root 23，旧卡升级 NOVAZH2）；H: DD20-814C 20:35:32（37/37，root 27，v5.55 升级）。三卡均保留 CFG/RUN/诊断/媒体；G/H 未单独实拍。

v5.55 摘要（上一版本，2027-01-02；本包保留其行为）：v5.55（代码 `414c65c`，文档 `a92d636`）解锁 Creative Video M 档相机 ISO 菜单的 **AUTO**（v1.3 `0x361bdc` 2 字节 NOP，仅视频 M），并在慢循环补 `ecm_set(cfg.ecm,0); ecm_poll();` 恢复 **M 档曝光补偿**；用户确认“功能正常”。保留 v5.54 的 **视频 Auto ISO 上限 6400**（菜单 17 项；照片 200–25600 不变；旧 CFG `g9_isohiv>=17` 归一到 16）。v5.55 发布包 213 文件。

已知限制（重要）：
  - **肤色调整是主观观感**；上述 R/G、亮度是合成 RGB 色块通过 9³ 表插值得到，不能替代真实人像。最终依据是用户在 3F66 卡上的“非常好”。G/H 与 3F66 同一固件和 LUT，但未单独相机实拍。
  - v5.57 **只改 Movie LUT05**；其他 LUT、胶片架 look 与 v5.55 功能未改。非肤色锚点最大残差约 6/255，未穷举所有色彩边界。
  - **视频 ISO 实际最大 6400**（相机视频端硬限制）；v5.54 已移除 >6400 的视频菜单项，v5.55/v5.57 均未改。v5.55 的 AUTO 菜单与 EC-in-M 已真机验证，v5.57 未改这些代码。
  - 旧 CFG 的 `g9_isohiv>=17` 自动归一为 16；G 的旧 CFG 没有 `g9_isohiv` 键，原样保留（v5.57 启动后按默认处理）；H 的 `g9_isohiv=16` 保留。
  - 预览为 v5.43 包历史截图（57 张，未重拍），不含 v5.57 LUT 色块对比或 v5.44+ Auto ISO 菜单截图；色块对比见工作区 `work/movie-lut-opt/movie_skin_before_after_v557.png`。

验证：
  1. 本包 `校验/发布包-SHA256.txt` 共 **217 条**；在包根目录逐条核对 217/217。
  2. 外层 zip：`NOVA-b527-v5.57-发布包-20270102.zip`（218 项，前缀 `NOVA-b527-v5.57-发布包-20270102/`）；同目录 `.zip.sha256.txt` 给出 zip 的 SHA256。
  3. 源码 zip：`NOVA-b527-v5.57-完整源码-20270102.zip` 内 235 个 tracked 文件（HEAD `44c5a6c7a3e2785fc696854f097d46f30b6c04cd`；代码提交 `6e2a0c9e29910940597599d11833aacdc39842c3`），无 `.git/out/work/`、媒体或缓存。
  4. 独立解压校验脚本：`work/film-repro/verify_release_v557.py`；结果见 `work/v557-release/VERIFY.txt`。

报告索引（133 篇 = v5.55 包 128 篇 + 本次新增 5 篇）：
  - v557-movie-skin.md：v5.57 完整审计（v5.56→v5.57 参数、肤色/非肤色数据、LUT 生成/验证、构建、三卡写卡与回退）。
  - v556-write-record-G-3F66CBCA.md：v5.56 试验写卡（20:23:14–15，47/47；用户反馈“有点偏暗，偏绿”）。
  - v557-write-record-G-3F66CBCA.md：v5.57 最终测试写卡（20:29:38–39，47/47；用户确认“非常好”）。
  - v557-write-record-G-58C10C1D.md：G 旧卡写卡（20:35:31，36/36；NOVA13/NOVAZH2/LUT05/两清单；root 23）。
  - v557-write-record-H-DD20814C.md：H v5.55 卡写卡（20:35:32，37/37；NOVA13/LUT05/两清单；root 27；LUT14/CFG/诊断保留）。
  - 原有 128 篇为 v5.55 包报告（v4.61–v5.55 各阶段审计/写卡记录，含 v555 审计、v555 最终写卡、v554 等），原样保留。
