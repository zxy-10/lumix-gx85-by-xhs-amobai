# 机身固件安装程序（汉化版 · NOVA Installer 1.1.1）

本目录整合**现成的中文版 NOVA 机身固件安装器**，用于首次把松下 Lumix DMC-GX80 / GX85 / GX7 Mark II 的机身准备成可运行 NOVA 的状态。直接取自 GitHub 开源项目 [`EDTmagiclab/nova-zh-cn`](https://github.com/EDTmagiclab/nova-zh-cn) 的 **v1.1.1** 发布（`2026-12-05`，提交 `4c136bf`），上游为 [`frxncyyy/nova`](https://github.com/frxncyyy/nova)。未修改任何字节，SHA-256 与上游 `SHA256SUMS` 完全一致。

> **一句话定位**：本仓库的 `v4.93-发布包/卡内文件/`（当前最新，v1.3 only）与历史 `v4.73-发布包/卡内文件/` 是 SD 卡载荷（拔卡即回原厂）；**本目录的安装器是唯一需要给机身刷写固件的一次性 Windows 程序**。已经装过 NOVA 的机身无需再跑本安装器，直接覆盖卡内文件即可升级。

## 小白入口（不懂技术就从这里开始）

Windows 下**双击 `一键开始.bat`**，按中文菜单操作即可，零依赖（首次自动解压安装包并使用其自带 Python）：

- `一键开始.bat` — 双击启动助手；自动解压安装器到 `%LOCALAPPDATA%\NOVA-GX85-Installer`，不污染仓库
- `xiaobai_helper.py` — 助手本体：① 安装前体检（校验安装包、找官方固件/SD 卡/USB 服务接口）② 启动中文安装器 ③ 装完后自动把最新发布包（当前 v4.93，21 项）写进 SD 卡并按官方清单逐个校验 SHA-256、保留 `NOVA.CFG`/`NOVA.RUN`、旧版残留与退役的 `NOVA12.BIN` 只备份不删除 ④ 打开排障日志目录
- `小白操作指南.md` — **零基础逐步手册**：准备清单、查版本/下官方固件、格式化卡、区域解锁按键、Zadig 装 WinUSB、安装器 5 阶段「电脑 / 相机」对照表、常见报错对照表与四条红线

---

## 1. 它到底改了机身什么

安装器通过 USB 服务连接（`04DA:2370`）与相机通信，要求你提供松下官方固件文件（`GX80_V12.bin` 或 `GX80_V13.bin` / `GX80_V13.zip`，逐字节校验，程序不分发松下固件），在机身里做**三处最小改动**：

1. 机身接受以 NOVA 项目公钥签名的固件文件（替代松下公钥）；
2. 开机时若 SD 卡根目录存在 `GX80LDR.BIN`，则执行它（即 NOVA 入口）；
3. 其他不动。

首屏可选择 **Remove NOVA**，把松下原厂固件刷回去并关闭上述公钥改动。整个过程机身固件共重写 2 次（卸载写 1 次）。安装完之后日常更新 NOVA 只换 SD 卡文件，不再需要电脑。

## 2. 汉化范围

- 中文/英文双语，默认跟随 Windows 系统 UI 语言；可用 `NOVA_LANG=zh` 或命令行 `--lang zh` 强制中文，`en` 强制英文。
- 中文覆盖 GUI 引导全流程：连接相机、备份、刷写、冷启动、各屏幕、提问、结果、帮助文本；Python 文本引擎同样由 `gx80inst/i18n_zh.py` 提供中文翻译表。
- 进度 Details 面板中含文件名与路径的进度行保持英文，便于报错时与上游对照；程序写出的日志文件始终为英文。
- 字库只收简体中文用字。把机身语言切成繁中/日文时，固件内标题会显示问号——外挂语言是简体中文。
- 只打了 **Windows x64** 安装器包；macOS / Linux 用户请到上游 Release 取对应平台包，本目录的 `NOVA-1.1.1.zip` 卡内中文包跨平台通用。

## 3. 目录内容

| 路径 | 说明 |
| --- | --- |
| `NOVA-Installer-1.1.1-windows-x64.zip` | 中文 GUI 安装器完整便携包（80,137,123 B），解压双击 `NOVA-Installer/NOVA-Installer.exe` |
| `NOVA-1.1.1.zip` | 安装器内嵌的配套卡内中文固件包（2,132,623 B，与安装器内 `engine/data/nova/NOVA-1.1.1.zip` 逐字节一致） |
| `SHA256SUMS-nova-zh-cn-1.1.1.txt` | 上游 v1.1.1 官方校验和原件 |
| `源码/installer/` | 安装器 Python 引擎完整源码：`gx80inst/`（含 `i18n_zh.py` 中文翻译表、`flow.py`、`camera.py`、`card.py`、`engine.py`）、`data/targets.json`、`project/`、`tests/`、`udev/`、`licenses/` |
| `源码/app/` | Avalonia GUI 完整源码（C# / XAML，含中文字符串） |
| `源码/tools-release/` | 发布打包与卡内辅助脚本（`build_installers.py`、`make_release.py`、`nova_card.py` 等） |
| `源码/docs/` `源码/developer/INSTALLER.md` | 首次安装指南、语言说明、区域解锁、排障、安装器开发文档 |
| `源码/LICENSE` `源码/README.md` | 上游许可证与项目说明 |

## 4. 与本仓库 v4.93（及历史 v4.73）的配合顺序（关键）

安装器内嵌的是上游 **NOVA 1.1.1** 卡内包（`GX80LDR.BIN` 2008 B），**不是本仓库的 v4.93**（`GX80LDR.BIN` 2040 B）。两者 `loader_api_level` 同为 1，机身侧准备一次通用，但卡内载荷不同。

**首次安装的正确顺序**：

1. 按 `源码/docs/installation-first-time.md` 准备：满电电池、USB 数据线、相机内格式化且拍过一张照片的 SD 卡（≥1 GB）、读卡器，以及松下官方 `GX80_V12.bin` / `GX80_V13.bin`（放 Downloads 目录，安装器会自动找到）。
2. Windows 需先给相机服务连接 `USB 04DA:2370` 安装 WinUSB 驱动（安装器不会自动装；见指南 Windows 一节）。SmartScreen 提示未知发布者时选「更多信息 → 仍要运行」。
3. 运行 `NOVA-Installer.exe`，按中文引导完成机身准备与 Remove NOVA 之外的全部步骤。
4. **装完之后，用本仓库 `v4.93-发布包/卡内文件/` 的 21 个文件完整覆盖 SD 卡根目录**（含本版自己的 `GX80LDR.BIN`、`NOVA13.BIN`、`NOVAZH2.BIN`、`NOVALUTS.BIN` 等）；`NOVA.CFG`、`NOVA.RUN`、`LUTS/` 保留不动。v4.93 为 **v1.3 only**，不再携带 `NOVA12.BIN`，卡上残留的旧 `NOVA12.BIN` 会被助手移入 `NOVA-旧版备份/`。不要停在 1.1.1，否则没有本版的流畅度优化与中文菜单改动。
5. 按 `v4.93-发布包/安装说明.txt` 验证。临时关闭 NOVA：开机时按住 `DISP`；彻底回原厂界面：拔卡或删除卡根 `GX80LDR.BIN`；彻底卸载机身改动：重新运行安装器选 **Remove NOVA**。

**支持范围**：GX80 / GX85 / GX7 Mark II，机身固件 1.2 / 1.3，任意地区（含日版 `GX7M2` 平台码自动适配）；其他版本请先官方升级到 1.3。仅在上游作者自己的欧版 EG GX80 上做过实机验证。

## 5. 风险（必须看）

- 机身刷写期间**绝对不能断电、拔电池或关机**，否则可能彻底无法开机，且目前没有不返厂修复的办法。安装器只在相机报告满电时启动。
- 安装后机身接受**任何**用 NOVA 项目公钥签名的固件；该公钥是公开的，任何人都能制作。只从可信来源取文件并核对 SHA-256。
- 首屏 **Remove NOVA** 可恢复松下原厂固件与公钥校验；该回退同样会重写机身固件一次，风险相同。
- 这是非官方社区修改，无担保，与松下无关，可能导致保修失效。

## 6. 来源、校验与许可

- 上游中文安装器：<https://github.com/EDTmagiclab/nova-zh-cn> · Release v1.1.1 · 提交 `4c136bfecdc73be770314261c2940ab47129cbda`
- 最上游 NOVA：<https://github.com/frxncyyy/nova>
- 官方发布校验（已逐字节核对通过）：

```text
e065426ebadaea95293d3b68e4383ab80133cb9b52b0152362c47593c3ae1a52  NOVA-Installer-1.1.1-windows-x64.zip
5c6c0bf49b81287211b88107d53007292cfb6e01b8f827dd7f58c3d7b8619f12  NOVA-1.1.1.zip
```

- 许可：NOVA 与安装器采用 **MIT + Commons Clause**（可自由使用与分享，不得销售），见 `源码/LICENSE`；第三方组件清单见安装包内 `THIRD-PARTY-NOTICES.txt` 与 `engine/licenses/THIRD-PARTY-NOTICES.txt`。松下官方固件未包含在本仓库，请从松下支持页下载。
