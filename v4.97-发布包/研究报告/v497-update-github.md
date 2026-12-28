# v4.97 — 更新固件页删除二维码，改显示 GitHub 仓库

## 1. 用户要求

> “删除更新固件页面中的二维码，改为我的github仓库，https://github.com/zxy-10/lumix-gx85-by-xhs-amobai”

## 2. 改动（main `75edec9`，v4.96 → v4.97；5 文件 +16/−338）

- `src/menu.c`（+8/−29）：
  - 不再 `#include "update_qr.h"`。
  - `update_qr_draw()` 删除整段 360×360 二维码绘制（白卡、`uqr_nruns`/`uqr_runs`、行裁剪）；改为全宽显示：
    - `GITHUB`（F_XS、强调色）
    - `Firmware updates`（F_LG） / `固件更新`
    - `https://github.com/zxy-10/lumix-gx85-by-xhs-amobai`（F_MD；host 截图确认整条 URL 不截断）
    - `Open this link to check for updates.`（F_SM）/ `打开这个链接查看更新。`
    - `NOVA Chinese firmware`（F_XS，沿用已有“NOVA 中文固件”）。
  - 页面函数名/入口仍叫 `update_qr_draw` / `menu_update_qr`（菜单/菜单头调用不变），但页面不再含任何二维码。Back 按钮/Fn2 返回逻辑未变。
- `src/pages.c`：菜单项帮助从 `Scan with Xiaohongshu to follow the author for updates` 改为 `Open the GitHub repository for firmware updates`。
- `src/menu.h`：注释更新（仅注释）。
- `src/update_qr.h`：**删除**（18,302 B 源码，QR 1-bit RLE 数据；构建后 NOVA13 明显变小）。
- `cn/lang/zh.txt`：删除 6 条小红书/扫码译文（`XIAOHONGSHU`、`Follow for updates`、`Scan with Xiaohongshu`、`Follow for firmware updates`、`Updates on Xiaohongshu`、`Scan with Xiaohongshu to follow the author for updates`）；新增 3 条：`Firmware updates=固件更新`、`Open this link to check for updates.=打开这个链接查看更新。`、`Open the GitHub repository for firmware updates=打开 GitHub 仓库查看固件更新`。URL 与 `GITHUB` 不翻译，直接显示。
- 与 v4.96 一起看：本版还包含上一轮“导入说明去掉 3D LUT 行”的 6 行指南（`8b78484`）和卡上 `Blue night` 文件名/NAMES 修正（见 `v496-import-guide.md`、`work/v496-blue-night-fix/FIX-RECORD.md`）。

## 3. 验证（host sim，非真机）

- `NOVA13.BIN` **576,772 B / SHA1 `4b62384ad0c28e9b462ac5c6d380061083298fef` / SHA256 `e0f3332d371269ee83e2721de4fe5ca958d93db0bf02c67cff03bc08599e563a`**；`_end 0x900504`、free **41,724**、gcap **15,232**、far_end `0x7ffc40`；verify PASS；mkv13 626/0。删除 QR 资源后 NOVA13 比 v4.96 小 6,928 B、gcap +6,976 B。
- `NOVAZH2.BIN` **270,774 B / SHA1 `c8fea77bbe9bc42aff0c05e3b9cc4c214d90a002` / SHA256 `d2d5939a75555f6123bb01eb199cc8a2c2f809cb49dac0df9458143321568fb7`**（788 strings / 605 chars）；`NOVAZH.BIN` **751,530 B / SHA1 `a6e747f13e89fbf126c1393407abf388dc5c0de2`**。
- host 回归 `work/v497-host-regression`：22/22 PASS、两轮 deterministic True。
- “更新固件”页截图：`work/v497-update-test/shots/update-page.png`（720×480，host sim）。**注意**：host 的菜单里没有直接入口方便测试，截图用测试副本的临时 token `J` 调用 `menu_update_qr()` 后截图；该 token 只在 `work/v497-update-test/tree/host/sim.c`，不在发布源码。页面中文显示“固件更新 / 打开这个链接查看更新。/ NOVA 中文固件”，URL 完整；二维码已消失。
- 指南 6 行截图：`work/v496-guide-test/shots/guide-open.png`（v4.96，v4.97 指南未再改）；截图页显示 6 行、无 3D LUT 行。

## 4. 写卡（已写入 3F66-CBCA v4.97）

- 写前 G: 有卡：v4.96，根 **31** / 非根 **113**；`NOVA.CFG` 2,903 B `6cea31a8…`（`lut=74`；无 `lmonod`/`cinelike` 键，用户当前设置）、`LUTS\NAMES.TXT` 697 B `9f00a009…`（`BLUENITE=青橙`）、`LUTS\BLUENITE.CUB` 961,040 B `6e103f06…`；`NOVA13 69c77ab3…`、`NOVAZH2 6540f4d1…`、`NOVAZH a1949901…`；两清单 10/10。
- **23:38 写入 v4.97**（23:37–23:40 含前后全卡哈希）：只改 5 个根文件：
  - `NOVA13.BIN` 576,772 B `4b62384a…` / SHA256 `e0f3332d…`
  - `NOVAZH2.BIN` 270,774 B `c8fea77b…`
  - `NOVAZH.BIN` 751,530 B `a6e747f1…`
  - `SHA1SUMS.TXT` 541 B `c42e60a0a646d0bdb0a6daffe85bc87cae157be7`
  - `SHA256SUMS.txt` 781 B `a8732206e460ef41c1246e2db438cb4a78c9b8cc`
- 备份：**`card-backup-G-3F66CBCA-v497-before-20261228/`**（31 根 + 整个 `LUTS`，含修正后的 NAMES 与 BLUENITE.CUB）。写后根 **31** / 非根 **113**；`NOVA.CFG` 2,903 B `6cea31a8…`、NAMES、BLUENITE.CUB、LUT01..13 与媒体未动；`changed_nonroot=[]`；无 tmp/DBG；两清单 10/10；独立回读 = `work/v497-candidate/`；`after.json verification_ok=true errors=[]`。记录 `work/v497-card-write-G-3F66CBCA/{WRITE-RECORD.md,before.json,after.json,write-card.log}`；脚本 `work/film-repro/write_card_v497_G_3F66CBCA.py`。**卡上现为 v4.97**（此前的 v4.96 写入记录在 `work/v496-card-write-G-3F66CBCA/`）。
- Blue night 文件仍为 `BLUENITE=青橙` / `BLUENITE.CUB`，未被转换（用户可在相机里点“导入卡上 LUT”转换）。未自动写用户文件之外的其它改动。

## 5. 风险与遗留

- **v4.97 未真机**；页面 URL 用 F_MD 在 720×480 host 上显示完整；真机字体渲染/触摸 Back 待确认。
- 页面入口仍名 `update_qr_draw`/`menu_update_qr`；虽然源码文件名/注释已更新，但函数名保留以减小调用改动。
- 旧二维码资源 `update_qr.h` 已删；如果要恢复小红书二维码，需要从 git 历史取回（v4.96 及以前）。
- 4K150/200 禁试；无 4K24 125M；4K30 125M 机身回放未确认；F1/F2/F3、R3 等既有项未修。
