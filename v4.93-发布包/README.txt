NOVA b527 v4.93 发布包（2026-12-28）
=====================================
当前版本：v4.93（GX80 / GX85 / GX7 Mark II；v1.3 only）
上一发布包：v4.73（2026-12-26）；本包累积 v4.74–v4.93 的改动。
一句话：v4.93 把照片菜单的两个 Photo Style 开关（Cinelike D / V、L.Monochrome D）改为始终开启，并把两条选项（连同其“照片风格”分组标题）从菜单移除；v4.92 让状态胶囊在胶片和 Live LUT 同时启用时同时显示两个名字；v4.91 修复长按 Fn2 / PLAY 直进 Peek 后快速切 LUT/胶片仍偶发卡顿；v4.90 去掉切换胶片/LUT 后误弹的 4.5 秒红色长条；v4.87 起 4K30 125M 可用（qid 0x25；4K150/200 禁用）；v4.88/v4.89 加固 Hidden quality 状态机并修复中文加载重试。

目录：
  卡内文件/      21 个要复制到 SD 卡根目录的文件（与 DCIM 同级；不含 NOVA.CFG、NOVA.RUN、NOVA12.BIN、NOVA.NEW）
  校验/          SHA1SUMS.TXT、SHA256SUMS.txt（卡内清单副本）+ 发布包-SHA256.txt
  源码/          NOVA-b527-v4.93-完整源码-20261228.zip
  研究报告/      v4.88–v4.93 的报告 + v4.61–v4.73 历史报告
  预览/          v4.93 照片页前后对照、v4.92 胶囊前后对照、v4.90 HUD note 前后对照 + v4.63–v4.73 预览
  发布说明.txt
  安装说明.txt
  README.txt     本文件

快速升级：
  - 从 v4.92 升级：覆盖 NOVA13.BIN + SHA1SUMS.TXT + SHA256SUMS.txt 即可（其余卡内数据包/文件不变）。
  - 从更早版本：把 卡内文件/ 全部 21 个文件复制到卡根覆盖同名（尤其 GX80LDR.BIN 2040 B、NOVA13.BIN、NOVAZH2.BIN）。
  - 不再携带 NOVA12.BIN（v1.2 已退役）；本包不含 NOVA.CFG（保留你自己的设置）、NOVA.NEW 和 NOVA.RUN（运行时文件）。
  - 完整文件清单/校验/回退见 安装说明.txt。

v4.93 重点：
  - NOVA13.BIN 583,012 B
    SHA1   0276f4dc935e532344757bd9fd28311d5cbac488
    SHA256 886700043ce924ed24ccbf2cfbeb056d7ad792f7a7c693818b64175580c5240c
  - 用户要求：“照片菜单中的两个照片风格全部默认开启，从菜单中移除选项，然后写卡”。
  - 照片页（Photo）原来在“照片风格”标题下有两条开关：
      * “照片风格中的 Cinelike D / V”（把相机隐藏的 Photo Style 8/9 加入相机自己的菜单）
      * “照片风格中的 L.Monochrome D”（把相机的 L.Monochrome 行换成 Panasonic L.Monochrome D 曲线）
    两条选项和“照片风格”分组标题现已删除；照片页直接从“照片细节”开始（页数 10 → 8）。
  - 两个设置现在始终为开（`cfg.cinelike=1`、`cfg.lmonod=1`，默认值），并且不再写入 NOVA.CFG；
    旧卡里的 `cinelike=0` / `lmonod=0` 会被当作未知键忽略，因此即使旧 CFG 里是 0 也按默认开启。
    下次保存后 CFG 中这两行会消失（120 行 → 118 行）。`PRESET_CFG` 里旧的两行也已删除。
  - 实现：src/pages.c 删两条菜单行与空分组、删只被 Cinelike 行用的 native_changed()；src/feat.c 从 CFG_ITEMS
    删除 X(lmonod,0,1)、X(cinelike,0,1)，在 feat_defaults() 设 cinelike=1、lmonod=1，并注明 img_effect_set()
    因 lmonod 常开而每轮启动为真（延迟 feat_apply_look() 安装 L.Monochrome D 行）；src/preset_cfg.h 删旧的两行。
    改动 3 文件 +15/−10。未改两个功能本身、画面效果、录制/Hidden quality/look/LUT 逻辑。
  - 生效说明：Cinelike 在启动 feat_apply_native() 中直接加入相机 Photo Style 菜单（p_cinelike(1)+
    pstyle_names_enable(1)）。L.Monochrome D 的安装沿用既有 fine_active() / !lrec 条件（需胶片或 Live LUT 激活，
    本卡 look=0/lut=79 有 Live LUT）；未改此门控。
  - 验证：verify PASS（free 35,516 B ≥30,000；gcap **9,152 B** ≥8,192，较 v4.92 的 8,192 多 960 B；
    far_end 0x7ffc40）；host 回归 22/22 ×2 轮 deterministic；mkv13 626/0 unresolved。旧 CFG lmonod=0/cinelike=0
    经 host 探针确认读入后为 1/1、p_cinelike(1) 被调用、Live LUT 下 LMONOD 安装被调用；保存后两键消失。
  - 截图：预览/ 下 `v4.93-photo-page-before-v4.92.png`（旧：照片风格标题 + 两条开关，均“关”，1/10）→
    `v4.93-photo-page-after-v4.93.png`（新：从“照片细节”开始，1/8）。
  - 写卡：**DD20-814C**（写前 v4.92）→ v4.93；**3F66-CBCA 未挂载，仍为 v4.90**。
  - v4.93 **未真机**；v4.91/v4.92 也仍待用户复测。

必须知道：
  - 仅支持 GX80/GX85/GX7 Mark II 的 v1.3；不支持 v1.2，不要使用旧 NOVA12.BIN。
  - **禁止 4K150 / 4K200（会卡死）；没有 4K24 125M；200M 仅原生 FHD ALL-Intra**。
  - 4K30 125M 曾用 v4.86 诊断版在真机录出 6.006 s / 3840×2160 / 29.97 / 114.42 Mbps / QFH（P1000221）；**机身回放仍未获用户确认**。
  - 用户已确认 v4.90 的 HUD note（长条红闪）问题在 3F66 上正常；完整矩阵、回放未全部确认。
  - 独立复审未发现 P0/P1 阻塞；仍有两项 P2 未修（v4.90 failure-path 提示、既存 pending LUT 丢失），详见 发布说明.txt「已知问题」。
  - 删掉 chip_after_sep 后，其它超宽单行 chip（例如 Synchro Scan + 胶片名）现在从末尾省略，不再只留尾部；正常 film+LUT 已由两段截断处理。sscan=0 的卡不受影响。
  - 旧 emu.py 中仍有两个已移除菜单标签的交互步骤，本轮未改/未运行；host 回归 22 例通过。
