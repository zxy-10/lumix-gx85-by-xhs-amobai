NOVA b527 v5.02 发布包（2026-12-29）
=====================================
当前版本：v5.02（GX80 / GX85 / GX7 Mark II；v1.3 only）
上一版发布包：v5.01（保留作回退；v4.99 与 v5.00 已废弃/被取代）。
一句话：v5.02 优化菜单动效与左右键交互——设置页选中高亮平滑滑动、切换开关不再产生额外整屏尾帧，并修复 Fine-tune（微调）页颗粒强度、高光扩散 HDF、日期水印等选项用左右方向键快速单击时的卡顿。

目录：
  卡内文件/      21 个要复制到 SD 卡根目录的文件（与 DCIM 同级；不含 NOVA.CFG、NOVA.RUN、NOVA.NEW、NOVA12.BIN）
  校验/          SHA1SUMS.TXT、SHA256SUMS.txt（卡内清单副本）+ 发布包-SHA256.txt
  源码/          NOVA-b527-v5.02-完整源码-20261229.zip（main c4572e4 clean）
  研究报告/      v5.02 两份审计（动效/快速值键）、v5.02 写卡记录，以及 v5.01 及历史报告
  预览/          v5.02 微调页日期水印（切换前/后）预览，以及 v4.99 及历史截图
  发布说明.txt
  安装说明.txt
  README.txt     本文件

快速升级：
  - 从 v5.01 升级：只覆盖 NOVA13.BIN + SHA1SUMS.TXT + SHA256SUMS.txt（NOVAZH2 与 LUT 表相同）。
  - 从 v5.02 初版候选（fd02561d…）升级：只覆盖 NOVA13.BIN + 两份清单。
  - 从 v4.98 或更早：覆盖 NOVA13.BIN + NOVAZH2.BIN + SHA1SUMS.TXT + SHA256SUMS.txt；
    更早版本或卡内文件不全时，把 卡内文件/ 全部 21 个文件复制到卡根覆盖同名。
  - 本包不含 NOVA.CFG（保留你自己的设置）、NOVA.RUN、NOVA.NEW 和 NOVA12.BIN。
  - 升级前请先备份卡根原有 NOVA13.BIN、NOVAZH2.BIN 与两份清单。

v5.02 重点：
  - NOVA13.BIN 577,420 B
    SHA1   67665af15139fece5b68f694356c77a183d64efc
    SHA256 a6d4e14ed5745a69f1c6fe0dd6dfd9d787ccc7fbdde66135546c299172cc8620
  - 范围：相对 v5.01 只改 `src/menu.c`（+153/−27，8 个提交；main c4572e4 由 feat/smooth-animation fast-forward 合入）；字库、LUT、原生 trampoline 均未改。
  - 高亮滑动：设置页上下移动光标时选中高亮用 700/105 弹簧平滑滑动；首帧仍立即更新计数、选中文字、预览/帮助，之后只重画高亮旧/新位置的带（约 2–3 条），不再有整屏尾帧。仅 SC_PAGE 生效；首页、Live LUT、切页、选择器、菜单开合保持即时；跨多行/滚动/覆盖层/其它动画直接落位。
  - 开关/值变化：移除从未被绘制代码读取的 knob[] 死弹簧；开关值变化首帧立即完整显示，之后只有 Toast 的 2 条带；值变化仍只重画选中行 + 预览大值。
  - 快速左右键卡顿（用户反馈）：Fine-tune 页颗粒强度 / 高光扩散 HDF / 日期水印快速左右单击卡顿，慢点稍好。
      * 根因：高亮弹簧视觉约 160–200 ms 已到位，但旧的“仍在动”判定等待 400–460 ms 的不可见内部尾动；期间按左右会触发 hl_cancel → 整帧重画（10 条带）。Grain/HDF/Date stamp 为 FL_LOCAL 选项，值变本身只重画行+预览（4/3/4 条带）。
      * 修复：弹簧距目标 ≤2 px 即视为落位（消除不可见尾动）；仅 SC_PAGE 上 FL_LOCAL 选项的纯 Left/Right 采用局部取消，并合并旧高亮条/当前条一起擦除重画（不整帧）；非 FL_LOCAL 值（如 Menu background 主题）仍整屏，Dial 仍是导航；SET/PLAY/触摸等仍先落位并整帧一次。
  - 验证：verify PASS；mkv13 626/0；host 动效/带预算 15/15；host 既有回归 22/22 ×2（clean main c4572e4，两轮一致）；_end 0x901a84、free 36,220 B、gcap 9,728 B（门槛 8,192，余量 1,536）、far_free 960。未运行 emulator boot/natm。
  - 真机：v5.02 尚未真机确认（只做了 host 模拟/条带与像素断言）；建议按 安装说明.txt 第三节做一次验证。手感不佳可用 v5.01 发布包回退。
  - 评审：动效初版独立评审 Request changes（Live LUT 误滑、无动画位变化被遮罩），修复后复测；快速值键评审 Request changes（非 FL_LOCAL 值+同帧导航漏画、Dial 被误当值键），修复后定向复核 confirmed。详见 研究报告/ 两份 v5.02 报告。
  - 写卡：开发过程中最终候选 67665af1… 曾写入 3F66-CBCA（记录见研究报告/）；但生成本发布包时读到的 G: 与写卡记录不一致（NOVA13 为 v5.01 c10a39e8…、NOVAZH.BIN 不存在、NOVA.CFG/NOVA.NEW 大小变化等），本次生成发布包不改卡。升级前请先备份并按 安装说明.txt 复制文件。

必须知道：
  - 仅支持 GX80/GX85/GX7 Mark II 的 v1.3；不支持 v1.2，不要使用旧 NOVA12.BIN。
  - **禁止 4K150 / 4K200（会卡死）；没有 4K24 125M；200M 仅原生 FHD ALL-Intra**。
  - 帮助文字/更新页仍是“固件更新”，未写 WiFi 传图内容；菜单名“更新固件及WiFi传图”保留自 v4.99（只改名称）。
  - 用户 LUT 不在本包 21 个卡内文件中；本包不覆盖 NOVA.CFG、LUT、LUTS/NAMES、媒体。
  - 动效只作用于设置页光标高亮；整屏转场、选择器/弹层动画未做。同一行连按值键仍会更新该行与预览大值（Grain 4 / HDF 3 / Date stamp 4 条带），属固定成本。

完整历史与已知问题见 发布说明.txt、安装说明.txt 与 研究报告/。
