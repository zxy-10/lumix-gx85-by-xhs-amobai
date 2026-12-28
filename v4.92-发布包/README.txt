NOVA b527 v4.92 发布包（2026-12-28）
=====================================
当前版本：v4.92（GX80 / GX85 / GX7 Mark II；v1.3 only）
上一发布包：v4.73（2026-12-26）；本包累积 v4.74–v4.92 的改动。
一句话：v4.92 让状态胶囊在胶片和 Live LUT 同时启用时同时显示两个名字（超长时两边各自用省略号收窄，而不是丢掉胶片名）；v4.91 修复长按 Fn2 / PLAY 直接进 Peek 后快速切 LUT/胶片仍偶发卡顿；v4.90 去掉切换胶片/LUT 后误弹的 4.5 秒红色长条；v4.87 起 4K30 125M 可用（qid 0x25；4K150/200 禁用）；v4.88/v4.89 加固 Hidden quality 状态机并修复中文加载重试。

目录：
  卡内文件/      21 个要复制到 SD 卡根目录的文件（与 DCIM 同级；不含 NOVA.CFG、NOVA.RUN、NOVA12.BIN）
  校验/          SHA1SUMS.TXT、SHA256SUMS.txt（卡内清单副本）+ 发布包-SHA256.txt
  源码/          NOVA-b527-v4.92-完整源码-20261228.zip
  研究报告/      v4.88–v4.92 的报告 + v4.61–v4.73 历史报告
  预览/          v4.92 胶囊前后对照、v4.90 HUD note 前后对照 + v4.63–v4.73 预览
  发布说明.txt
  安装说明.txt
  README.txt     本文件

快速升级：
  - 从 v4.91 升级：覆盖 NOVA13.BIN + SHA1SUMS.TXT + SHA256SUMS.txt 即可（其余卡内数据包/文件不变）。
  - 从更早版本：把 卡内文件/ 全部 21 个文件复制到卡根覆盖同名（尤其 GX80LDR.BIN 2040 B、NOVA13.BIN、NOVAZH2.BIN）。
  - 不再携带 NOVA12.BIN（v1.2 已退役）；本包不含 NOVA.CFG（保留你自己的设置）和 NOVA.RUN（运行时文件）。
  - 完整文件清单/校验/回退见 安装说明.txt。

v4.92 重点：
  - NOVA13.BIN 583,756 B
    SHA1   f82ee7de45bd2fb5a517d4e52a185ca914919de7
    SHA256 0f25a98cdaa0affa3e1311dfd93907180c12483e5f695b7206e5d2159ee6eb69
  - 用户要求：“lut和胶片同时使用时，胶囊应该要同时显示”。修复前：176px 状态胶囊在完整 `胶片 · LUT 名` 超过 144px 时，会只保留 ` · ` 后的 LUT 名（例如 Portrait 400 NC + 电影 → 只显示 `LUT 电影`）。
  - 修复：feat_chip_text() 在同时启用且完整文本 >144px 时，把胶片名和 LUT 名各自按可用宽度截断加省略号，再合成 `胶片… · LUT 名…`（各占一半；一边更短时余量给另一边；中文 LUT 名按翻译后宽度计算）。短组合（如 `Cine 500T · LUT Movie`）保持原样、不截断。
  - 实现：src/feat.c（组合/截断）、src/gfx.c/h（g_fit 导出复用原 fit 截断函数）；feat_draw_chip 删除“只保留尾部”的 chip_after_sep 回退。改动 3 文件 +25/−19。
  - 验证：verify PASS（free 34,556 B ≥30,000；gcap **8,192** 恰好等于下限 8,192；far_end 0x7ffc40）；host 回归 22/22 ×2 轮 deterministic；mkv13 626/0 unresolved。**gcap 余量 0**，后续再加代码需先腾内存。
  - 截图：`work/v492-chip-test/both-long.png`（v4.91 → 只 `LUT Movie`）→ `both-long-v492c.png`（v4.92 → `Portrait 400… · LUT 电影`）。见 预览/。
  - 写卡：**DD20-814C**（写前 v4.91）→ v4.92；**3F66-CBCA 未挂载，仍为 v4.90**。v4.92 **未真机**；v4.91 也待用户复测。

必须知道：
  - 仅支持 GX80/GX85/GX7 Mark II 的 v1.3；不支持 v1.2，不要使用旧 NOVA12.BIN。
  - **禁止 4K150 / 4K200（会卡死）；没有 4K24 125M；200M 仅原生 FHD ALL-Intra**。
  - 4K30 125M 曾用 v4.86 诊断版在真机录出 6.006 s / 3840×2160 / 29.97 / 114.42 Mbps / QFH（P1000221）；**机身回放仍未获用户确认**。
  - 用户已确认 v4.90 的 HUD note（长条红闪）问题在 3F66 上正常；完整矩阵、回放未全部确认。
  - 独立复审未发现 P0/P1 阻塞；仍有两项 P2 未修（v4.90 failure-path 提示、既存 pending LUT 丢失），详见 发布说明.txt「已知问题」。
  - 删掉 chip_after_sep 后，其它超宽单行 chip（例如 Synchro Scan + 胶片名）现在从末尾省略，不再只留尾部；正常 film+LUT 已由两段截断处理。sscan=0 的卡不受影响。
