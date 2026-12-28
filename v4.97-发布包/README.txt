NOVA b527 v4.97 发布包（2026-12-29）
=====================================
当前版本：v4.97（GX80 / GX85 / GX7 Mark II；v1.3 only）
上一发布包：v4.73（2026-12-26）；本包累积 v4.74–v4.97 的改动。
一句话：v4.97 删除“更新固件”页的二维码，改为显示作者的 GitHub 仓库 `https://github.com/zxy-10/lumix-gx85-by-xhs-amobai`；v4.96 把实时 LUT 顶栏“导入说明”的 3D LUT 解释行去掉（现 6 行）；v4.95 曾把说明页改成小白 7 行并清掉转换页的硬件 9×9×9 技术提示。v4.94 导入说明按钮 + `.CUB` 弹窗；v4.93 照片页 Photo Style 常开并移除；v4.92 双名胶囊；v4.91 直进 Peek 预热；v4.90 去 HUD note。
  本包为 2026-12-29 重新生成：v4.97 固件/中文包字节与 2026-12-28 包相同，更新了写卡状态、bug 检查/青橙 LUT12 写卡记录与预览。

目录：
  卡内文件/      21 个要复制到 SD 卡根目录的文件（与 DCIM 同级；不含 NOVA.CFG、NOVA.RUN、NOVA.NEW、NOVA12.BIN）
  校验/          SHA1SUMS.TXT、SHA256SUMS.txt（卡内清单副本）+ 发布包-SHA256.txt
  源码/          NOVA-b527-v4.97-完整源码-20261229.zip
  研究报告/      v4.88–v4.97 的报告（含 DD20 bug 检查、青橙 LUT12 写卡记录）+ v4.61–v4.73 历史报告
  预览/          v4.97 六行导入说明与 GitHub 更新页（深/浅主题）、v4.95 导入说明前后对照与转换页、v4.94 导入说明/弹窗、v4.93 照片页前后对照、v4.92 胶囊前后对照、v4.90 HUD note 前后对照 + 历史
  发布说明.txt
  安装说明.txt
  README.txt     本文件

快速升级：
  - 从 v4.95（或卡上 v4.96）升级：覆盖 NOVA13.BIN + NOVAZH2.BIN + SHA1SUMS.TXT + SHA256SUMS.txt（4 个；v4.96/v4.97 改了指南/更新页与主中文包 NOVAZH2；NOVAZH.BIN 不随包分发，写卡流程会同时更新它）。
  - 从 v4.94 或更早：把 卡内文件/ 全部 21 个文件复制到卡根覆盖同名（尤其 GX80LDR.BIN 2040 B、NOVA13.BIN、NOVAZH2.BIN）。
  - 不再携带 NOVA12.BIN（v1.2 已退役）；本包不含 NOVA.CFG（保留你自己的设置）、NOVA.NEW 和 NOVA.RUN（运行时文件）。
  - 完整文件清单/校验/回退见 安装说明.txt。

v4.97 重点：
  - NOVA13.BIN 576,772 B
    SHA1   4b62384ad0c28e9b462ac5c6d380061083298fef
    SHA256 e0f3332d371269ee83e2721de4fe5ca958d93db0bf02c67cff03bc08599e563a
  - “更新固件”页不再画二维码：删除 360×360 QR 绘制和 `src/update_qr.h`（QR 1-bit RLE 数据，源码 18,302 B），固件比 v4.96 小 6,928 B。
    页面改为全宽显示：
      GITHUB
      Firmware updates / 固件更新
      https://github.com/zxy-10/lumix-gx85-by-xhs-amobai
      Open this link to check for updates. / 打开这个链接查看更新。
      NOVA Chinese firmware / NOVA 中文固件
    “Update firmware”菜单项帮助改为“Open the GitHub repository for firmware updates / 打开 GitHub 仓库查看固件更新”；
    删除 XIAOHONGSHU / 小红书扫码 / 关注作者获取更新等 6 条译文。
  - v4.96（本包已含）：实时 LUT 顶栏“导入说明”去掉“3D LUT = 调色滤镜……”那一行，现为 6 行：
      1. 1) 把 .CUB 复制到卡的 LUTS 文件夹，例如 CP200.CUB。
      2. 文件名：1-8 位英文/数字；不是 .cube。
      3. 2) 在本页点“导入卡上 LUT”，再点“是，继续”。
      4. 3) 转完后在下面列表点新 LUT 就能用。原 .CUB 会删除，先备份！
      5. 中文名：用记事本打开 LUTS\NAMES.TXT，加一行 CP200=中文名，保存重启。
      6. 等号左边写 LUT 英文名（如 CP200），不是 LUT13 槽位号。
    说明页打开/返回逻辑不变；转换页的技术提示未改。
  - 中文包：NOVAZH2.BIN 270,774 B SHA1 c8fea77bbe9bc42aff0c05e3b9cc4c214d90a002（788 strings / 605 chars）；
    NOVAZH.BIN 751,530 B SHA1 a6e747f13e89fbf126c1393407abf388dc5c0de2。
  - 门禁：verify PASS（free 41,724 B ≥30,000；gcap 15,232 B ≥8,192；far_end 0x7ffc40）；host 回归 22/22 ×2 轮 deterministic；
    mkv13 626/0 unresolved。v4.97 改动 5 文件 +16/−338（menu.c +8/−29、menu.h +1/−1、pages.c +1/−1、zh.txt +6/−12、
    update_qr.h 删除 295 行）；v4.96 指南去掉一行：1 文件 +3/−4。
  - 预览：`v4.97-import-guide-6-lines.png`（6 行指南）、`v4.97-update-page-github.png`（GitHub 更新页）、
    `v4.95-guide-before-v4.94.png` / `v4.95-guide-after-v4.95.png`（旧 7 行对照）、`v4.95-live-lut-guide-button.png`、
    `v4.95-converter-page.png`、`v4.97-update-page-github-light.png`（DD20 浅色主题）。
  - **写卡状态（截至 2026-12-29 00:10）**：
      * **3F66-CBCA**：23:38 已写 v4.97（v4.96 → v4.97；写前根 31 / 非根 113；`NOVA.CFG` 2,903 B、`LUTS\NAMES.TXT` 697 B、`BLUENITE.CUB` 未动；
        备份 `card-backup-G-3F66CBCA-v497-before-20261228/`（31 根 + 整个 LUTS）；只改 NOVA13/NOVAZH/NOVAZH2 + 两清单，10/10；`after.json verification_ok=true`）。
      * **DD20-814C**：23:55 已写 v4.97（v4.94 → v4.97；写前根 24 / 非根 116，无 NOVAZH.BIN、有 NOVA.NEW；`NOVA.CFG` 1,993 B、`NOVA.NEW` 1,993 B、`LUTS\NAMES.TXT` 663 B 未动；
        备份 `card-backup-G-DD20814C-v497-before-20261228/`；只改 NOVA13/NOVAZH2 + 两清单，10/10；`after.json verification_ok=true`）。
      * **DD20 另加青橙 LUT（00:10）**：新增根 `LUT12.GX3`（2,203 B，GX3 header `BLUENITE`，由用户 `Blue night.CUB` 以 `--fit` 转 9×9×9），
        `LUTS\NAMES.TXT` 追加 `BLUENITE=青橙`（663→679 B）；备份 `card-backup-G-DD20814C-BLUENITE-LUT12-before-20261229/`。**该 LUT 不在本包 21 个卡内文件中。**
      * 写前 bug 检查未见阻塞 bug；记录见 研究报告/v497-dd20-bugcheck.md、v497-bluenite-lut12-dd20.md。**v4.97 未真机**。

必须知道：
  - 仅支持 GX80/GX85/GX7 Mark II 的 v1.3；不支持 v1.2，不要使用旧 NOVA12.BIN。
  - **禁止 4K150 / 4K200（会卡死）；没有 4K24 125M；200M 仅原生 FHD ALL-Intra**。
  - 4K30 125M 曾用 v4.86 诊断版在真机录出 6.006 s / 3840×2160 / 29.97 / 114.42 Mbps / QFH（P1000221）；**机身回放仍未获用户确认**。
  - 用户已确认 v4.90 的 HUD note（长条红闪）问题在 3F66 上正常；完整矩阵、回放未全部确认。
  - 独立复审未发现 P0/P1 阻塞；仍有两项 P2 未修（v4.90 failure-path 提示、既存 pending LUT 丢失），详见 发布说明.txt「已知问题」。
  - 旧 emu.py 中两个已移除菜单标签的交互步骤未改/未运行；host 22 例回归通过。
