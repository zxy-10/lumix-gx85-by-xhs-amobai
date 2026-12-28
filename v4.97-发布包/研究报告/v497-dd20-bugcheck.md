# v4.97 写前 bug 检查与 DD20-814C 写卡（2026-12-28 23:55）

用户要求：“检查有无bug再写卡”。本次检查针对 v4.96（导入说明去 3D LUT 行）和 v4.97（更新固件页去二维码→GitHub）；检查期间发现 G: 挂载的卡已经从 3F66-CBCA 换成 **DD20-814C**，故最终写入对象是 DD20-814C（v4.94 → v4.97）。

## 1. 检查方法与结果

- **构建/门禁（v4.97 main `75edec9`）**：`verify_v13.py` RESULT PASS；NOVA13 **576,772 B / SHA1 `4b62384ad0c28e9b462ac5c6d380061083298fef` / SHA256 `e0f3332d371269ee83e2721de4fe5ca958d93db0bf02c67cff03bc08599e563a`**；`_end 0x900504`、free 41,724、gcap 15,232；mkv13 626/0；host 回归 **22/22 PASS、两轮 deterministic True**。
- **v4.96 指南**：`import_guide_lines[]` 6 项、循环 6、`cn_warm(...,6)`，没有越界；host 截图 6 行完整、3D LUT 行已消失，页面返回正常。**没有发现 bug。**
- **v4.97 二维码删除**：
  - `grep` 全源码：`update_qr.h`、`XIAOHONGSHU`、`Xiaohongshu`、`Follow for updates`、`Scan with` 均无残留；`src/update_qr.h` 已删除；构建成功，host 22/22。
  - 更新页 host 截图：无二维码，F_MD 下整条 GitHub URL 完整无截断；中文“固件更新 / 打开这个链接查看更新。/ NOVA 中文固件”正常。**没有发现 bug。**
  - zh.txt 删 6 条旧小红书译文、加 3 条新译文；`mkzh`/`mkzh3` 成功，NOVAZH2 788 strings/605 chars；新增字符串的字符都在字库中。
  - 已知仅为命名遗留：函数/入口仍名 `update_qr_draw`/`menu_update_qr`（调用不变，不影响功能）；转换页的技术提示仍保留 3D LUT 说明（用户只要求去指南页那一行）。
- **Blue night（前一卡 3F66-CBCA 的用户文件，不在当前 DD20 卡上）**：
  - `cube_name_ok()` 接受 1-8 位 ASCII 字母/数字 + `.CUB`；`BLUENITE.CUB` 合法；导入器用 8 字符 basename 写 GX3 header；NAMES 解析只认半角 `=`；`青`/`橙` 两字的 glyph 均在当前 NOVAZH2 中（605 字）。未发现逻辑 bug。
  - `BLUENITE.CUB` 尚未在相机里导入（文件名/NAMES 修正已保留）。
- **目标卡兼容性（DD20-814C）**：
  - 该卡 v4.94 根 24、无 `NOVAZH.BIN`、有 `NOVA.NEW` / `NOVA.CFG` / `NOVA.RUN`；NOVAZH2 独立加载。用该卡的完整副本（不复制媒体，保留 NOVA.NEW、无 NOVAZH.BIN）跑 v4.97 host sim：正常启动，`cfg.look=29 cfg.lut=0 n_luts=85 card_luts=11`，中文界面正常渲染。**没有发现必须 NOVAZH.BIN 的 bug**，因此未向卡添加 NOVAZH.BIN。
  - 写前清单 10/10；卡原有 LF / `*` 格式保留，写后仍 10/10（`SHA1SUMS.TXT` 531 B、`SHA256SUMS.txt` 771 B；与发布包的 CRLF / 两空格副本仅格式不同、哈希内容一致）。

## 2. DD20-814C 写入（23:55）

- 写前：root **24** / nonroot **116**；NOVA13 583,572 B `2e298371…`（v4.94）、NOVAZH2 271,926 B `ae66b1ca…`；无 NOVAZH.BIN；`NOVA.CFG` 1,993 B `0b19de5a…`；`NOVA.NEW` 1,993 B `ee2666cc…`；`LUTS\NAMES.TXT` 663 B `a2e3247c…`；无 tmp/DBG。
- 写入 4 个根文件：NOVA13 **576,772 B `4b62384a…`**、NOVAZH2 **270,774 B `c8fea77b…`**、`SHA1SUMS.TXT` 531 B `c60ed28e…`、`SHA256SUMS.txt` 771 B `d7732300…`。**没有加 NOVAZH.BIN**。
- 备份 **`card-backup-G-DD20814C-v497-before-20261228/`**（24 根 + 整个 LUTS）。
- 写后：root 24 / nonroot 116；只有上述 4 个根文件改变；`NOVA.CFG`、`NOVA.NEW`、`NOVA.RUN`、NAMES 与备份逐字节一致；无 tmp/DBG；两清单 10/10；`after.json verification_ok=true errors=[] changed_root=['NOVA13.BIN','NOVAZH2.BIN','SHA1SUMS.TXT','SHA256SUMS.txt'] changed_nonroot=[]`。
- 记录 `work/v497-card-write-G-DD20814C/{WRITE-RECORD.md,before.json,after.json,write-card.log}`；脚本 `work/film-repro/write_card_v497_G_DD20814C.py`。卡上现为 **v4.97**。
- 备注：3F66-CBCA 先前已在 23:38 写入 v4.97（记录 `work/v497-card-write-G-3F66CBCA/`），当前未挂载；本卡上没有 Blue night 文件。

## 3. 已知遗留（非本轮引入，未修）

- v4.97 未真机；更新页 URL 字号、触摸 Back、菜单帮助真机显示待确认。
- 既有 F1/F2/F3、R3 等 task-18 风险；4K150/200 禁试、无 4K24 125M、4K30 125M 机身回放未确认。
- `BLUENITE.CUB` 尚未导入；需在 3F66-CBCA 上由相机导入，当前插的是 DD20-814C。
