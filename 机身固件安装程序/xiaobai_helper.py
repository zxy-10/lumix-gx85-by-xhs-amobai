#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""GX85 / GX80 NOVA 小白助手（Windows）。

只做三件事，全部中文提示：
  1. 体检：校验安装包、找松下官方固件、找 SD 卡、查 USB 服务连接
  2. 启动中文版 NOVA Installer
  3. 装完后把本仓库最新发布包（当前 v4.93）卡内文件安全写入 SD 卡并逐个校验 SHA-256

不联网、不下载任何程序、不自动刷机身、不删用户照片和 NOVA.CFG。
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
# 优先写最新发布包；旧包保留作为回退
CARD_SOURCES = [
    ("v4.93", REPO / "v4.93-发布包" / "卡内文件"),
    ("v4.92", REPO / "v4.92-发布包" / "卡内文件"),
    ("v4.73", REPO / "v4.73-发布包" / "卡内文件"),
]
CARD_VERSION, CARD_SRC = next(
    ((v, p) for v, p in CARD_SOURCES if p.is_dir()), ("未找到", None)
)

LOCAL = Path(os.environ.get("LOCALAPPDATA", str(Path.home() / "AppData" / "Local")))
EXTRACT_ROOT = LOCAL / "NOVA-GX85-Installer"
EXTRACT_DIR = EXTRACT_ROOT / "NOVA-Installer"
EXE = EXTRACT_DIR / "NOVA-Installer.exe"
LOG_DIR = LOCAL / "NOVA Installer"

INSTALLER_SHA = "e065426ebadaea95293d3b68e4383ab80133cb9b52b0152362c47593c3ae1a52"
CARD11_SHA = "5c6c0bf49b81287211b88107d53007292cfb6e01b8f827dd7f58c3d7b8619f12"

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


def check_firmware() -> None:
    print("\n【2】松下官方固件文件（安装器会向你索要，必须原版）")
    downloads = Path.home() / "Downloads"
    names = [
        "GX80_V13.zip", "GX80_V13.bin", "GX85_V13.zip", "GX85_V13.bin",
        "GX80_V12.bin", "GX85_V12.bin", "GX7M2V13.bin",
    ]
    found = [n for n in names if (downloads / n).is_file()]
    if found:
        for n in found:
            print(f"  [OK] Downloads 里找到：{n}")
    else:
        print("  [!] Downloads 里还没找到官方固件。先去松下官网下载：")
        print("      https://av.jpn.support.panasonic.com/support/global/cs/dsc/download/fts/dl/gx80_gx85.html")
        print("      固件 1.3：GX80 下 GX80_V13.zip，GX85 下 GX85_V13.zip")
        print("      下载后不要改文件名，直接放进「下载」文件夹，安装器会自动找到。")


def check_cards() -> list[dict]:
    print("\n【3】SD 卡")
    cards = find_cards()
    show_cards(cards)
    return cards


def check_usb() -> None:
    print("\n【4】相机 USB 服务连接（04DA:2370）")
    try:
        out = subprocess.check_output(
            ["powershell", "-NoProfile", "-Command",
             "(Get-PnpDevice -PresentOnly | Where-Object { $_.DeviceID -match 'VID_04DA&PID_2370' } | Measure-Object).Count"],
            text=True, timeout=8, stderr=subprocess.DEVNULL,
        ).strip()
        if out.isdigit() and int(out) > 0:
            print("  [OK] 已检测到相机服务接口 04DA:2370。")
            return
    except Exception:
        pass
    print("  [!] 暂时没检测到。二选一：")
    print("      A. 推荐：先做一次区域解锁（见《小白操作指南.md》第 3 步），之后正常开机就能连。")
    print("      B. 临时服务模式：转盘拨到 P，同时按住 回放 + AF/AE LOCK + 右方向键 开机。")
    print("      然后装 Zadig 给 04DA 2370 装 WinUSB 驱动（见指南第 4 步）。")


def menu_check() -> None:
    title("安装前体检")
    check_installer()
    check_firmware()
    check_cards()
    check_usb()
    print("\n体检结束。全部打 [OK] 后再启动安装器。")


def menu_launch() -> None:
    title("启动中文版机身安装器")
    check_installer()
    if not ensure_extracted():
        return
    if not EXE.is_file():
        print("  [X] 安装器主程序缺失。")
        return
    print("\n  即将启动 NOVA-Installer.exe（中文界面）。")
    print("  提醒：刷写过程中相机绝对不能断电、拔电池或关机！")
    ans = ask("  已经准备好满电电池和 USB 线了吗？输入 YES 启动：").upper()
    if ans != "YES":
        print("  已取消。")
        return
    print("  已启动安装器窗口。请回到桌面按中文提示一步步操作；")
    print(f"  装完最后一屏显示 All done 后，回到本助手选【3】把 {CARD_VERSION} 写进 SD 卡。")
    try:
        subprocess.Popen([str(EXE)], cwd=str(EXTRACT_DIR))
    except Exception as e:
        print(f"  [X] 启动失败：{e}")


def menu_write_card() -> None:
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
    if CARD_VERSION in ("v4.92", "v4.93"):
        print(f"  注意：{CARD_VERSION} 仅支持机身固件 v1.3，不再携带 NOVA12.BIN；")
        print("        卡根残留的旧 NOVA12.BIN 会自动移入备份目录。")
    print("  你的照片、视频、LUTS 文件夹不会被删除或覆盖。")
    need = sum(p.stat().st_size for p in files)
    cards = find_cards()
    show_cards(cards)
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


def main() -> None:
    title("GX85 / GX80 · NOVA 中文安装小白助手")
    print("  本助手不联网、不自动刷机身、不删除照片。所有关键步骤都要你确认。")
    while True:
        print("\n  请选择要做的事：")
        print("    [1] 安装前体检（查安装包、官方固件、SD 卡、USB 连接）")
        print("    [2] 启动中文版机身安装器（首次刷机）")
        print(f"    [3] 装完后：把 {CARD_VERSION} 写进 SD 卡并校验  <<< 最容易漏的一步")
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


if __name__ == "__main__":
    main()
