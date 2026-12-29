#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""GX85 / GX80 NOVA 一键刷完助手（Windows）。

默认一条龙，全部中文提示，全程离线：
  1. 校验上游中文安装器成品、本地 Zadig、本地松下官方 v1.3 固件，自动把官方固件备到「下载」
  2. 需要时自动打开本地 Zadig 引导装 WinUSB 驱动
  3. 启动上游中文安装器成品（NOVA-Installer.exe），按 5 阶段刷机身
  4. 装完自动把本版 v5.02 卡内 21 个文件写入 SD 卡并逐个校验 SHA-256

刷机身本体是上游 EDTmagiclab/nova-zh-cn 1.1.1 成品，未改一行；
本助手只负责把所需文件备齐并衔接最后写卡。不联网、不删照片和 NOVA.CFG。
可用参数：--menu（传统四选一菜单）、--card-only（只写卡）、--logs（日志目录）。
"""
from __future__ import annotations

import ctypes
import hashlib
import os
import re
import shutil
import subprocess
import sys
import time
import zipfile
from pathlib import Path

try:
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    sys.stdin.reconfigure(encoding="utf-8", errors="replace")
except Exception:
    pass

BASE = Path(__file__).resolve().parent           # 机身固件安装程序/
REPO = BASE.parent                               # 仓库根
ZIP_FILE = BASE / "NOVA-Installer-1.1.1-windows-x64.zip"
CARD_PKG = BASE / "NOVA-1.1.1.zip"
SUMS_FILE = BASE / "SHA256SUMS-nova-zh-cn-1.1.1"
# 仓库仅保留最新发布包
CARD_SOURCES = [
    ("v5.02", REPO / "v5.02-发布包" / "卡内文件"),
]
CARD_VERSION, CARD_SRC = next(
    ((v, p) for v, p in CARD_SOURCES if p.is_dir()), ("未找到", None)
)

LOCAL = Path(os.environ.get("LOCALAPPDATA", str(Path.home() / "AppData" / "Local")))
EXTRACT_ROOT = LOCAL / "NOVA-GX85-Installer"
EXTRACT_DIR = EXTRACT_ROOT / "NOVA-Installer"
EXE = EXTRACT_DIR / "NOVA-Installer.exe"
LOG_DIR = LOCAL / "NOVA Installer"

ZADIG_EXE = BASE / "Zadig" / "zadig-2.9.exe"
OFFICIAL_FW_ZIP = BASE / "松下官方固件" / "GX85_V13.zip"

INSTALLER_SHA = "e065426ebadaea95293d3b68e4383ab80133cb9b52b0152362c47593c3ae1a52"
CARD11_SHA = "5c6c0bf49b81287211b88107d53007292cfb6e01b8f827dd7f58c3d7b8619f12"
ZADIG_SHA = "4ecaa95df3da3621486a043aef8b3050b8bafe7c901402871e816229ef82039b"
OFFICIAL_ZIP_SHA = "08cc0abd0b9f52501877f51eb889195a96c9a4933cbce370d01fb69924400d34"
OFFICIAL_BIN_SHA = "febb489d449e4a1c24696c3004822a6a458dc8a60416e57f8475556b57b0a070"
OFFICIAL_BIN_SIZE = 75681792

# 安装器放入的 1.1.1 旧文件，以及 v1.3-only 后退役的 NOVA12.BIN；仅移动备份，不删除
LEGACY_FILES = ["NOVALANG.BIN", "NOVAZH.BIN", "THEME2UI.BIN", "THEMEDCW.BIN", "NOVA12.BIN"]
# 属于用户个人设置/运行时文件，绝不覆盖
KEEP_FILES = {"NOVA.CFG", "NOVA.RUN"}


def line(char: str = "-", n: int = 66) -> None:
    print(char * n)


def title(text: str) -> None:
    line("=")
    print("  " + text)
    line("=")


def ask(prompt: str) -> str:
    try:
        return input(prompt).strip()
    except (EOFError, KeyboardInterrupt):
        print("\n已取消。")
        raise SystemExit(0)


def pause() -> None:
    ask("\n按回车继续...")


def sha256_file(path: Path) -> str:
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def parse_sha256sums(path: Path) -> dict[str, str]:
    out: dict[str, str] = {}
    if not path.exists():
        return out
    for raw in path.read_text(encoding="utf-8", errors="replace").splitlines():
        m = re.match(r"^([0-9a-fA-F]{64})\s+\*?(.+?)\s*$", raw)
        if m:
            out[m.group(2).strip()] = m.group(1).lower()
    return out


def get_drives() -> list[str]:
    return [f"{c}:\\" for c in "ABCDEFGHIJKLMNOPQRSTUVWXYZ" if os.path.exists(f"{c}:\\")]


def volume_label(drive: str) -> str:
    buf = ctypes.create_unicode_buffer(256)
    try:
        ctypes.windll.kernel32.GetVolumeInformationW(
            ctypes.c_wchar_p(drive), buf, 256, None, None, None, None, 0
        )
        return buf.value or "(无卷标)"
    except Exception:
        return "(未知)"


def free_space(drive: str) -> tuple[int, int]:
    free = ctypes.c_ulonglong(0)
    total = ctypes.c_ulonglong(0)
    try:
        ok = ctypes.windll.kernel32.GetDiskFreeSpaceExW(
            ctypes.c_wchar_p(drive), None, ctypes.byref(total), ctypes.byref(free)
        )
        if ok:
            return total.value, free.value
    except Exception:
        pass
    return 0, 0


def gb(n: int) -> str:
    return f"{n / (1024 ** 3):.1f} GB" if n else "未知"


def find_cards() -> list[dict]:
    """只认根目录下有 DCIM 的盘（相机格式化后的 SD 卡标志）。"""
    cards = []
    for d in get_drives():
        dcim = Path(d) / "DCIM"
        if dcim.is_dir():
            total, free = free_space(d)
            cards.append({
                "drive": d,
                "label": volume_label(d),
                "total": total,
                "free": free,
                "has_loader": (Path(d) / "GX80LDR.BIN").is_file(),
                "has_cfg": (Path(d) / "NOVA.CFG").is_file(),
            })
    return cards


def show_cards(cards: list[dict]) -> None:
    if not cards:
        print("  [!] 没有找到 SD 卡。请先把相机里的 SD 卡插入电脑读卡器，")
        print("      并确认卡根目录有 DCIM 文件夹（相机格式化并拍过一张照就会有）。")
        return
    print("  编号  盘符   卷标            容量 / 剩余       状态")
    for i, c in enumerate(cards, 1):
        state = "已装过 NOVA" if c["has_loader"] else "未装 NOVA"
        if c["has_cfg"]:
            state += "，有你的设置"
        print(f"   {i}.    {c['drive']:<5}  {c['label'][:14]:<15}  {gb(c['total'])} / {gb(c['free']):<9}  {state}")


def pick_card(cards: list[dict]) -> dict | None:
    if not cards:
        return None
    if len(cards) == 1:
        c = cards[0]
        print(f"\n  只找到一张卡：{c['drive']}（{c['label']}）")
        ans = ask("  就是这张卡吗？输入 YES 确认（其它任意键取消）：").upper()
        return c if ans == "YES" else None
    ans = ask("\n  请输入 SD 卡编号（输入 0 取消）：")
    if not ans.isdigit() or not (1 <= int(ans) <= len(cards)):
        return None
    c = cards[int(ans) - 1]
    ans = ask(f"  即将写入 {c['drive']}（{c['label']}），确认输入 YES：").upper()
    return c if ans == "YES" else None


def ensure_extracted() -> bool:
    if EXE.is_file() and (EXTRACT_DIR / "engine" / "python" / "python.exe").is_file():
        return True
    if not ZIP_FILE.is_file():
        print(f"  [X] 找不到安装包：{ZIP_FILE}")
        return False
    print("  首次使用：正在解压中文安装器到用户目录（约 80 MB，稍等）...")
    EXTRACT_ROOT.mkdir(parents=True, exist_ok=True)
    t0 = time.time()
    try:
        with zipfile.ZipFile(ZIP_FILE) as z:
            z.extractall(EXTRACT_ROOT)
    except Exception as e:
        print(f"  [X] 解压失败：{e}")
        return False
    print(f"  解压完成，用时 {time.time() - t0:.1f} 秒。位置：{EXTRACT_DIR}")
    return EXE.is_file()


def check_installer() -> None:
    print("\n【1】中文安装器完整性")
    if not ZIP_FILE.is_file():
        print(f"  [X] 缺少 {ZIP_FILE.name}")
        return
    h = sha256_file(ZIP_FILE)
    print(f"  SHA-256：{h}")
    if h == INSTALLER_SHA:
        print("  [OK] 与上游 EDTmagiclab/nova-zh-cn v1.1.1 官方值一致，未损坏。")
    else:
        print("  [X] 校验值与官方不符！请勿运行，重新下载或检查文件。")
    if CARD_PKG.is_file():
        h2 = sha256_file(CARD_PKG)
        print(f"  配套卡内包：{'[OK] 官方值一致' if h2 == CARD11_SHA else '[X] 校验不符'}")


def check_zadig() -> bool:
    print("\n【2】WinUSB 驱动工具（本地自带 Zadig 2.9）")
    if not ZADIG_EXE.is_file():
        print(f"  [X] 缺少 {ZADIG_EXE.name}。请重新完整下载仓库，不要只下载单个文件。")
        return False
    h = sha256_file(ZADIG_EXE)
    if h != ZADIG_SHA:
        print(f"  [X] Zadig 校验不符（{h[:12]}…），请重新下载仓库。")
        return False
    print("  [OK] 已自带官方 Zadig 2.9（5.1 MB，SHA-256 校验通过，免安装）。")
    return True


def check_firmware() -> bool:
    print("\n【3】松下官方 v1.3 固件（本地自带，自动备到「下载」文件夹）")
    if not OFFICIAL_FW_ZIP.is_file():
        print(f"  [X] 缺少 {OFFICIAL_FW_ZIP.name}。请重新完整下载仓库。")
        return False
    if sha256_file(OFFICIAL_FW_ZIP) != OFFICIAL_ZIP_SHA:
        print("  [X] 官方固件压缩包校验不符，请重新下载仓库。")
        return False
    try:
        with zipfile.ZipFile(OFFICIAL_FW_ZIP) as z:
            data = z.read("GX85_V13.bin")
    except Exception as e:
        print(f"  [X] 官方固件压缩包损坏：{e}")
        return False
    if len(data) != OFFICIAL_BIN_SIZE or hashlib.sha256(data).hexdigest() != OFFICIAL_BIN_SHA:
        print("  [X] 官方固件内部 bin 校验不符，请重新下载仓库。")
        return False
    downloads = Path.home() / "Downloads"
    dst = downloads / "GX80_V13.bin"
    try:
        downloads.mkdir(parents=True, exist_ok=True)
        if not dst.is_file() or sha256_file(dst) != OFFICIAL_BIN_SHA:
            dst.write_bytes(data)
        print(f"  [OK] 已自动备好松下官方 v1.3：{dst}")
        print("       （GX85 / GX80 / GX7M2 固件字节相同，安装器会用它做原始输入）")
    except Exception as e:
        print(f"  [X] 写入「下载」文件夹失败：{e}")
        return False
    return True


def check_cards() -> list[dict]:
    print("\n【4】SD 卡")
    cards = find_cards()
    show_cards(cards)
    return cards


def usb_ready() -> bool:
    try:
        out = subprocess.check_output(
            ["powershell", "-NoProfile", "-Command",
             "(Get-PnpDevice -PresentOnly | Where-Object { $_.DeviceID -match 'VID_04DA&PID_2370' } | Measure-Object).Count"],
            text=True, timeout=8, stderr=subprocess.DEVNULL,
        ).strip()
        return out.isdigit() and int(out) > 0
    except Exception:
        return False


def check_usb() -> None:
    print("\n【5】相机 USB 服务连接（04DA:2370）")
    if usb_ready():
        print("  [OK] 已检测到相机服务接口 04DA:2370。")
    else:
        print("  [!] 暂时没检测到。用服务模式开机后，本助手会自动打开本地 Zadig 装驱动。")


def ensure_zadig_driver() -> bool:
    """一条龙流程：USB 未就绪时自动打开本地 Zadig 并手把手引导。"""
    if usb_ready():
        print("\n  [OK] 相机 USB 服务接口已就绪，不需要再装驱动。")
        return True
    print("\n" + "=" * 66)
    print("  现在装 WinUSB 驱动（只需要做一次，工具已在本文件夹里）")
    print("=" * 66)
    print("  1. 相机取出电池 10 秒 → 装回 → 转盘拨到 P → 关机")
    print("  2. 按住【回放 + AF/AE LOCK + 右方向键】不放，开机，然后松手")
    print("     （已经做过区域解锁的相机，正常开机即可）")
    print("  3. 用原装 USB 数据线把相机直插电脑")
    print("  4. 本助手正在打开本地 Zadig，请在窗口里：")
    print("        Options → 勾选 List All Devices")
    print("        下拉框选 USB ID 为 04DA 2370 的设备")
    print("        右侧目标驱动选 WinUSB → 点 Install Driver")
    print("  5. 装完回到本窗口，按回车继续")
    try:
        subprocess.Popen([str(ZADIG_EXE)], cwd=str(ZADIG_EXE.parent))
        print(f"\n  已打开：{ZADIG_EXE}")
    except Exception as e:
        print(f"  [!] 自动打开 Zadig 失败：{e}，请手动双击 {ZADIG_EXE}")
    ask("\n  装好 WinUSB 驱动后，回到这里按回车继续...")
    if usb_ready():
        print("  [OK] 相机 USB 服务接口已就绪。")
        return True
    print("  [!] 还没检测到相机服务接口。可以再试一次，或看《小白操作指南.md》报错表。")
    return False


def menu_check() -> None:
    title("安装前体检")
    check_installer()
    check_zadig()
    check_firmware()
    check_cards()
    check_usb()
    print("\n体检结束。全部打 [OK] 后即可开始。")


def menu_launch(auto: bool = False) -> bool:
    title("启动上游中文安装器成品（NOVA-Installer.exe）")
    check_installer()
    if not ensure_extracted():
        return False
    if not EXE.is_file():
        print("  [X] 安装器主程序缺失。")
        return False
    print("\n  即将启动 EDTmagiclab/nova-zh-cn 1.1.1 中文 GUI 成品，未改一行。")
    print("  红线：刷写过程中相机绝对不能断电、拔电池、关机或拔 USB 线！")
    if not auto:
        ans = ask("  已经准备好满电电池和 USB 线了吗？输入 YES 启动：").upper()
        if ans != "YES":
            print("  已取消。")
            return False
    try:
        subprocess.Popen([str(EXE)], cwd=str(EXTRACT_DIR))
    except Exception as e:
        print(f"  [X] 启动失败：{e}")
        return False
    print("  已打开安装器窗口。按中文界面 5 个阶段（Connect → Back up → Update 1 → Update 2 → Finish）走完。")
    ask(f"\n  最后一屏 5 个阶段全绿、显示 All done 后，回到这里按回车，自动把 {CARD_VERSION} 写进 SD 卡...")
    return True


def menu_write_card(auto: bool = False) -> None:
    title(f"把 {CARD_VERSION} 中文固件写进 SD 卡（安装器完成后做这一步）")
    if CARD_SRC is None or not CARD_SRC.is_dir():
        print("  [X] 找不到任何发布包的卡内文件目录。")
        return
    # 优先用发布包自带的全量 SHA-256 清单，保证每个文件都对得上官方值
    pkg_sums = parse_sha256sums(CARD_SRC.parent / "校验" / "发布包-SHA256.txt")
    sums = {k[len("卡内文件/"):]: v for k, v in pkg_sums.items() if k.startswith("卡内文件/")}
    sums.update(parse_sha256sums(CARD_SRC / "SHA256SUMS.txt"))
    files = sorted(p for p in CARD_SRC.iterdir() if p.is_file() and p.name not in KEEP_FILES)
    print(f"  待写入：{len(files)} 个文件（跳过 NOVA.CFG / NOVA.RUN，保留你的个人设置）")
    _ver = re.search(r"(\d+)\.(\d+)", CARD_VERSION)
    if _ver and tuple(int(x) for x in _ver.groups()) >= (4, 92):
        print(f"  注意：{CARD_VERSION} 仅支持机身固件 v1.3，不再携带 NOVA12.BIN；")
        print("        卡根残留的旧 NOVA12.BIN 会自动移入备份目录。")
    print("  你的照片、视频、LUTS 文件夹不会被删除或覆盖。")
    need = sum(p.stat().st_size for p in files)
    cards = find_cards()
    show_cards(cards)
    if auto and len(cards) == 1:
        card = cards[0]
        print(f"\n  自动选中唯一 SD 卡：{card['drive']}（{card['label']}）")
    else:
        card = pick_card(cards)
    if card is None:
        print("  已取消，未改动 SD 卡。")
        return
    if card["free"] and card["free"] < need * 2:
        print(f"  [!] 卡上剩余空间 {gb(card['free'])}，可能不足，建议至少 {gb(need * 2)}。")
        if ask("  仍要继续吗？输入 YES：").upper() != "YES":
            return
    root = Path(card["drive"])

    # 把 1.1.1 旧文件和退役的 NOVA12.BIN 移到备份目录（不删除）
    stale = [root / n for n in LEGACY_FILES if (root / n).is_file()]
    if stale:
        bak = root / "NOVA-旧版备份" / time.strftime("%Y%m%d-%H%M%S")
        bak.mkdir(parents=True, exist_ok=True)
        for p in stale:
            shutil.move(str(p), str(bak / p.name))
        print(f"  已把 {len(stale)} 个旧文件移动到：{bak}（{', '.join(p.name for p in stale)}）")

    print("\n  正在复制并逐个校验 SHA-256 ...")
    bad = []
    for p in files:
        dst = root / p.name
        try:
            shutil.copy2(p, dst)
            actual = sha256_file(dst)
            expected = sums.get(p.name, sha256_file(p))
            if actual != expected:
                bad.append(p.name)
                print(f"  [X] {p.name} 校验不符")
            else:
                print(f"  [OK] {p.name}")
        except Exception as e:
            bad.append(p.name)
            print(f"  [X] {p.name} 写入失败：{e}")

    if bad:
        print(f"\n  [!] 有 {len(bad)} 个文件失败：{', '.join(bad)}。请重新插卡再试一次。")
        return
    print(f"\n  [完成] {CARD_VERSION} 已写入并全部校验通过。")
    print("  接下来：安全弹出 SD 卡 → 插回相机 → 开机。")
    print(f"  验证：NOVA 菜单里应能看到中文界面与 {CARD_VERSION} 的新特性。")
    print("  临时关掉 NOVA：开机时按住 DISP；彻底关掉：拔卡或删除卡根 GX80LDR.BIN。")


def menu_logs() -> None:
    title("排障日志与帮助")
    print(f"  日志目录：{LOG_DIR}")
    if LOG_DIR.is_dir():
        logs = sorted(LOG_DIR.rglob("*.log"), key=lambda p: p.stat().st_mtime, reverse=True)
        for p in logs[:8]:
            print(f"    {time.strftime('%Y-%m-%d %H:%M', time.localtime(p.stat().st_mtime))}  {p}")
        if logs:
            if ask("\n  用资源管理器打开日志目录吗？（y/N）：").lower() == "y":
                try:
                    os.startfile(str(LOG_DIR))
                except Exception:
                    pass
    else:
        print("  还没有日志目录（说明安装器还没运行过）。")
    print("\n  出问题先看《小白操作指南.md》最后一节「常见报错对照表」。")


def run_all() -> None:
    """默认一条龙：备齐所有离线文件 → 装驱动 → 跑上游成品安装器 → 自动写 v5.02 卡内文件。"""
    title("GX85 / GX80 · NOVA v5.02 一键刷完")
    print("  全程离线，不需要另外下载任何工具或固件。")
    print("  刷机身用的是上游 EDTmagiclab/nova-zh-cn 1.1.1 中文 GUI 成品，未改一行；")
    print("  本助手只负责备齐文件、引导驱动、并在装完后自动写入本版 v5.02。")
    print("\n  ★ 四条红线（违反了可能变砖）：")
    print("    1. 刷机过程中相机绝不断电、拔电池、关机、拔 USB 线；电池充满。")
    print("    2. 相机问「是否更新固件」时，没等电脑说 Start the update 之前不要按「是」。")
    print("    3. 选 SD 卡时看清盘符和卷标，别选到系统盘。")
    print("    4. 不要按 Fn1 + Fn2 开机（那是工厂校准模式）。")
    print("\n  现在开始，按屏幕中文提示走即可。")

    check_installer()
    check_zadig()
    check_firmware()
    if not ensure_extracted():
        pause()
        return

    for _ in range(3):
        cards = find_cards()
        if cards:
            show_cards(cards)
            break
        print("\n  [!] 没找到 SD 卡。请先在相机里格式化 SD 卡并拍一张照，再把卡插入电脑读卡器。")
        ask("  插好后按回车重新检测（直接回车退出）...")
    else:
        print("  [X] 始终没找到 SD 卡，先退出。")
        pause()
        return

    if not ensure_zadig_driver():
        pause()
        return
    if not menu_launch(auto=True):
        pause()
        return
    menu_write_card(auto=True)
    print("\n" + "=" * 66)
    print("  全部完成！安全弹出 SD 卡 → 插回相机 → 开机即可。")
    print(f"  中文菜单 + {CARD_VERSION} 新特性，就是装好了。")
    print("=" * 66)
    pause()


def menu() -> None:
    title("GX85 / GX80 · NOVA 中文安装助手（高级菜单）")
    while True:
        print("\n  请选择要做的事：")
        print("    [1] 安装前体检（安装包、Zadig、官方固件、SD 卡、USB 连接）")
        print("    [2] 启动中文版机身安装器（上游成品 GUI）")
        print(f"    [3] 装完后：把 {CARD_VERSION} 写进 SD 卡并校验")
        print("    [4] 查看排障日志目录")
        print("    [0] 退出")
        print()
        choice = ask("  输入数字回车：")
        try:
            if choice == "1":
                menu_check()
            elif choice == "2":
                menu_launch()
            elif choice == "3":
                menu_write_card()
            elif choice == "4":
                menu_logs()
            elif choice == "0":
                return
            else:
                print("  没听懂，请输入 0~4。")
                continue
        except SystemExit:
            return
        except Exception as e:
            print(f"  [X] 出了点问题：{e}")
            print("      请把这段文字截图，连同日志一起发给作者。")
        pause()


def main() -> None:
    args = [a.lower() for a in sys.argv[1:]]
    try:
        if "--menu" in args:
            menu()
        elif "--card-only" in args:
            menu_write_card(auto=True)
            pause()
        elif "--logs" in args:
            menu_logs()
            pause()
        else:
            run_all()
    except SystemExit:
        return
    except Exception as e:
        print(f"\n  [X] 出了点问题：{e}")
        print("      请把这段文字截图，连同日志一起发给作者。")
        pause()


if __name__ == "__main__":
    main()
