#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""GX85 / GX80 / GX7MK2（日版） NOVA v5.41 一键刷完助手（Windows，全程离线）。

一次双击走完：
  1. 校验安装器成品、Zadig、松下官方 v1.3 固件，并把官方固件备到「下载」
  2. 等 SD 卡就绪
  3. 自动检测相机 USB 服务接口 04DA:2370；缺 WinUSB 时自动操作本地 Zadig 2.9
     （自动选中 04DA:2370、自动点 Install Driver 并确认驱动就绪），失败才退回手动
  4. 解锁工程模式（区域解锁）：只读调用安装器引擎 check 判断解锁状态，未解锁则一步步引导
     在相机上完成；解锁是一次性的，也是刷入固件的前提，未解锁不放行到刷机
  5. 启动上游中文安装器成品（NOVA-Installer.exe，未改一行），等窗口关闭并核对本次运行结果；
     若只读检查发现机身已经是项目固件，则跳过安装器直接写卡（要重刷/卸载可输入 I 打开安装器）
  6. 安装成功后自动把本版 v5.41 的 21 个文件写入 SD 卡、逐个校验，并安全弹出

Windows 装驱动必须管理员：流程开始会弹一次「用户账户控制」，点「是」后在新窗口继续。
刷机身本体是上游 EDTmagiclab/nova-zh-cn 1.1.1 成品；本助手只负责备齐文件、衔接驱动与最后写卡。
不联网、不改上游成品、不删照片和 NOVA.CFG。
已装过旧版 NOVA 只想升级：双击 一键更新固件.bat（= --update），只替换 SD 卡上的固件文件，
不刷机身、不连相机、不需要管理员，旧版文件先备份到卡内 NOVA-旧版备份\，NOVA.CFG 保留。
高级参数：--menu（菜单）、--update（一键更新固件）、--card-only（只写卡）、--logs（日志）、--help（帮助）。
"""
from __future__ import annotations

import ctypes
import hashlib
import io
import json
import os
import platform
import re
import shutil
import stat
import subprocess
import sys
import time
import traceback
import unicodedata
import zipfile
from ctypes import wintypes
from datetime import datetime, timedelta
from pathlib import Path
from typing import Optional

try:
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    sys.stderr.reconfigure(encoding="utf-8", errors="replace")
    sys.stdin.reconfigure(encoding="utf-8", errors="replace")
except Exception:
    pass

BASE = Path(__file__).resolve().parent           # 一键安装/（自包含）
ZIP_FILE = BASE / "NOVA-Installer-1.1.1-windows-x64.zip"
CARD_SRC = BASE / "卡内文件"
CARD_MANIFEST = BASE / "校验" / "发布包-SHA256.txt"
CARD_VERSION = "v5.41"

LOCAL = Path(os.environ.get("LOCALAPPDATA", str(Path.home() / "AppData" / "Local")))
EXTRACT_ROOT = LOCAL / "NOVA-GX85-Installer"
EXTRACT_DIR = EXTRACT_ROOT / "NOVA-Installer"
EXE = EXTRACT_DIR / "NOVA-Installer.exe"
BUNDLED_PY = EXTRACT_DIR / "engine" / "python" / "python.exe"
HELPER_LOG_DIR = EXTRACT_ROOT / "logs"

# 上游安装器把日志、进度和校准备份放在这里（见上游 EngineClient.cs 的 GX80_DATADIR）
UPSTREAM_DATA = LOCAL / "NOVA Installer"
UPSTREAM_LOGS = UPSTREAM_DATA / "logs"
PROGRESS_FILE = UPSTREAM_DATA / "state" / "progress.json"

ZADIG_EXE = BASE / "Zadig" / "zadig-2.9.exe"
OFFICIAL_FW_ZIP = BASE / "松下官方固件" / "GX85_V13.zip"

INSTALLER_SHA = "e065426ebadaea95293d3b68e4383ab80133cb9b52b0152362c47593c3ae1a52"
ZADIG_SHA = "4ecaa95df3da3621486a043aef8b3050b8bafe7c901402871e816229ef82039b"
OFFICIAL_ZIP_SHA = "08cc0abd0b9f52501877f51eb889195a96c9a4933cbce370d01fb69924400d34"
OFFICIAL_BIN_SHA = "febb489d449e4a1c24696c3004822a6a458dc8a60416e57f8475556b57b0a070"
OFFICIAL_BIN_SIZE = 75681792

# 安装器写入的上游 1.1.1 旧文件；写完归档到卡内 NOVA-旧版备份，不删除
LEGACY_FILES = [
    "NOVALANG.BIN", "NOVAZH.BIN", "THEME2UI.BIN", "THEMEDCW.BIN",
    "NOVA12.BIN", "NOVA-MANIFEST.json",
]
# 属于用户个人设置/运行时文件，绝不覆盖
KEEP_FILES = {"NOVA.CFG", "NOVA.RUN"}

DRIVER_SERVICES = {"winusb", "libusb0", "libusbk"}
CHUNK = 1 << 20
HELPER_LOG_PATH: Optional[Path] = None


WIDTH = 72
STEP_TOTAL = 6
_START = time.time()
_VT_OK = False
_ANSI_RE = re.compile(r"\x1b\[[0-9;]*m")
_TOKEN_COLORS = {"OK": "32", "!": "33", "X": "31", "提示": "33", "错误": "31"}
_TOKEN_RE = re.compile(r"\[(OK|!|X|提示|错误)\]")


def _enable_vt() -> bool:
    """为当前控制台开启 ANSI 颜色；输出被重定向或老系统时返回 False（保持纯文本）。"""
    if os.name != "nt":
        return False
    try:
        k = ctypes.windll.kernel32
        handle = k.GetStdHandle(-11)          # STD_OUTPUT_HANDLE
        mode = ctypes.c_uint32()
        if not k.GetConsoleMode(handle, ctypes.byref(mode)):
            return False
        return bool(k.SetConsoleMode(handle, mode.value | 0x0004))  # ENABLE_VIRTUAL_TERMINAL_PROCESSING
    except Exception:
        return False


def _paint(code: str, text: str) -> str:
    return f"\x1b[{code}m{text}\x1b[0m" if _VT_OK else text


def dwidth(text: str) -> int:
    """终端显示宽度：中文/全角按 2 列算。"""
    return sum(2 if unicodedata.east_asian_width(ch) in ("W", "F") else 1 for ch in text)


def pad(text: str, width: int) -> str:
    return text + " " * max(width - dwidth(text), 0)


def center(text: str, width: int = WIDTH) -> str:
    gap = max(width - dwidth(text), 0)
    left = gap // 2
    return " " * left + text + " " * (gap - left)


def _set_console_title(text: str) -> None:
    if os.name == "nt":
        try:
            ctypes.windll.kernel32.SetConsoleTitleW("NOVA GX85/GX80/GX7MK2 一键刷完 - " + text)
        except Exception:
            pass


def elapsed_text() -> str:
    sec = max(int(time.time() - _START), 0)
    return f"{sec} 秒" if sec < 60 else f"{sec // 60} 分 {sec % 60} 秒"


class Tee:
    """屏幕与日志双写：屏幕按状态上色，日志永远保存去掉颜色码的纯文本。"""

    def __init__(self, stream, fp, color: bool = False):
        self._stream = stream
        self._fp = fp
        self._color = color

    @classmethod
    def _plain(cls, data: str) -> str:
        return _ANSI_RE.sub("", data)

    def _screen(self, data: str) -> str:
        if not self._color:
            return self._plain(data)
        return _TOKEN_RE.sub(
            lambda m: f"\x1b[{_TOKEN_COLORS[m.group(1)]}m{m.group(0)}\x1b[0m", data
        )

    def write(self, data):
        text = str(data)
        try:
            self._stream.write(self._screen(text) if self._color else self._plain(text))
        except Exception:
            pass
        try:
            self._fp.write(self._plain(text))
            self._fp.flush()
        except Exception:
            pass
        return len(text)

    def flush(self):
        try:
            self._stream.flush()
        except Exception:
            pass
        try:
            self._fp.flush()
        except Exception:
            pass

    def isatty(self):
        fn = getattr(self._stream, "isatty", None)
        return bool(fn and fn())

    def __getattr__(self, name):
        return getattr(self._stream, name)


def setup_logging() -> None:
    global HELPER_LOG_PATH, _VT_OK
    _VT_OK = _enable_vt()
    try:
        HELPER_LOG_DIR.mkdir(parents=True, exist_ok=True)
        stamp = time.strftime("%Y%m%d-%H%M%S")
        path = HELPER_LOG_DIR / f"helper-{stamp}-{os.getpid()}.log"
        fp = open(path, "a", encoding="utf-8")
        try:
            admin = is_admin()
        except Exception:
            admin = False
        fp.write(
            f"=== {time.strftime('%Y-%m-%d %H:%M:%S')} | argv={sys.argv[1:]} | "
            f"admin={admin} | {platform.platform()} | python={platform.python_version()} ===\n"
        )
        sys.stdout = Tee(sys.stdout, fp, color=_VT_OK)
        sys.stderr = Tee(sys.stderr, fp, color=_VT_OK)
        HELPER_LOG_PATH = path
    except Exception:
        HELPER_LOG_PATH = None


def line(char: str = "-", n: int = WIDTH) -> None:
    print(char * n)


def title(text: str) -> None:
    bar = _paint("36", "=" * WIDTH)
    print(bar)
    print(_paint("1;36", center(text)))
    print(bar)


def section(num: int, name: str) -> None:
    """统一的步骤标题：空白 + 两条横线夹住 [n/5] 步骤名，同时更新窗口标题。"""
    _set_console_title(f"[{num}/{STEP_TOTAL}] {name}")
    bar = _paint("36", "-" * WIDTH)
    print()
    print(bar)
    print(_paint("1;36", f" [{num}/{STEP_TOTAL}] {name}"))
    print(bar)


def ask(prompt: str) -> str:
    try:
        return input(prompt).strip()
    except (EOFError, KeyboardInterrupt):
        print("\n已取消。")
        raise SystemExit(0)


def pause(msg: str = "\n按回车键关闭窗口...") -> None:
    try:
        ask(msg)
    except SystemExit:
        pass


def sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def sha256_file(path: Path) -> str:
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(CHUNK), b""):
            h.update(chunk)
    return h.hexdigest()


def parse_sha256sums(path: Path) -> dict:
    out = {}
    try:
        text = path.read_text(encoding="utf-8", errors="replace")
    except OSError:
        return out
    for raw in text.splitlines():
        m = re.match(r"^([0-9a-fA-F]{64})\s+\*?(.+?)\s*$", raw)
        if m:
            out[m.group(2).strip()] = m.group(1).lower()
    return out


# --------------------------------------------------------------------------- Windows 磁盘 / 卡


def get_drives() -> list:
    try:
        mask = ctypes.windll.kernel32.GetLogicalDrives()
    except Exception:
        return [f"{c}:\\" for c in "ABCDEFGHIJKLMNOPQRSTUVWXYZ" if os.path.exists(f"{c}:\\")]
    return [f"{chr(65 + i)}:\\" for i in range(26) if mask & (1 << i)]


def is_system_drive(root: str) -> bool:
    system = os.environ.get("SystemDrive", "C:").upper()
    return root[:2].upper() == system[:2]


def volume_label(drive: str) -> str:
    buf = ctypes.create_unicode_buffer(256)
    try:
        ctypes.windll.kernel32.GetVolumeInformationW(
            ctypes.c_wchar_p(drive), buf, 256, None, None, None, None, 0
        )
        return buf.value or "(无卷标)"
    except Exception:
        return "(未知)"


def free_space(drive: str) -> tuple:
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


def find_cards() -> list:
    """只认根目录下有 DCIM 的盘（相机格式化后的 SD 卡标志），且绝不选系统盘。"""
    cards = []
    for d in get_drives():
        if is_system_drive(d):
            continue
        try:
            if not (Path(d) / "DCIM").is_dir():
                continue
        except OSError:
            continue
        total, free = free_space(d)
        try:
            dtype = ctypes.windll.kernel32.GetDriveTypeW(ctypes.c_wchar_p(d))
        except Exception:
            dtype = 0
        cards.append({
            "drive": d,
            "label": volume_label(d),
            "total": total,
            "free": free,
            "removable": dtype == 2,
            "has_loader": (Path(d) / "GX80LDR.BIN").is_file(),
            "has_cfg": (Path(d) / "NOVA.CFG").is_file(),
        })
    return cards


def show_cards(cards: list) -> None:
    print(
        "   编号 " + pad("盘符", 4) + "  " + pad("类型", 6) + "  "
        + pad("卷标", 16) + "  " + pad("容量 / 剩余", 24) + "  状态"
    )
    print("  " + "-" * (WIDTH - 2))
    for i, c in enumerate(cards, 1):
        state = "已装过 NOVA" if c["has_loader"] else "未装 NOVA"
        if c["has_cfg"]:
            state += " · 有你的设置"
        kind = "可移动" if c.get("removable") else "固定盘"
        cap = f"{gb(c['total'])} / 剩 {gb(c['free'])}"
        print(
            f"   {i}.   {pad(c['drive'], 4)}  {pad(kind, 6)}  "
            f"{pad(c['label'][:16], 16)}  {pad(cap, 24)}  {state}"
        )


def pick_card(cards: list) -> Optional[dict]:
    show_cards(cards)
    while True:
        ans = ask(f"  请输入要写入的 SD 卡编号（1-{len(cards)}，输入 0 取消）：")
        if ans.isdigit():
            i = int(ans)
            if i == 0:
                return None
            if 1 <= i <= len(cards):
                c = cards[i - 1]
                print(f"  已选择：{c['drive']}（{c['label']}）")
                return c
        print("  输入不对，请重新输入。")


def removable_without_dcim() -> list:
    out = []
    try:
        for d in get_drives():
            if is_system_drive(d):
                continue
            dtype = ctypes.windll.kernel32.GetDriveTypeW(ctypes.c_wchar_p(d))
            if dtype == 2 and not (Path(d) / "DCIM").is_dir():  # DRIVE_REMOVABLE
                out.append(d)
    except Exception:
        pass
    return out


def wait_for_card(message: str, timeout: int = 180) -> Optional[dict]:
    if message:
        print("  " + message)
    print("  助手会自动检测 SD 卡，检测到就继续，不需要按键...")
    started = time.time()
    deadline = started + timeout
    next_note = started + 30
    warned_other = False
    while True:
        cards = find_cards()
        if cards:
            if len(cards) == 1 and cards[0]["removable"]:
                c = cards[0]
                print(f"  [OK] 找到 SD 卡：{c['drive']}（{c['label']}，{gb(c['total'])}）")
                return c
            if len(cards) == 1:
                print("  [!] 只检测到一个带 DCIM 的固定磁盘（不是可移动读卡器）。")
                print("      为防写错，请人工确认后再选。")
            return pick_card(cards)
        if not warned_other:
            others = removable_without_dcim()
            if others:
                print(f"  [!] 检测到可移动盘 {'、'.join(others)}，但根目录没有 DCIM 文件夹；")
                print("      可能还没在相机里格式化并拍过照（见指南第 2 步）。")
                warned_other = True
        now = time.time()
        if now >= next_note:
            next_note = now + 30
            print(f"  ... 仍在自动检测 SD 卡（已等 {int(now - started)} 秒）")
        if now >= deadline:
            ans = ask("\n  还没有检测到 SD 卡。按回车继续等，输入 Q 退出：").upper()
            if ans == "Q":
                return None
            deadline = time.time() + timeout
            next_note = time.time() + 30
        time.sleep(1)


def safe_eject(card: dict) -> bool:
    """写完卡后像上游安装器一样安全弹出；失败不报错，由调用方提示手动弹出。"""
    drive = card["drive"][:2]
    try:
        subprocess.run(
            ["powershell", "-NoProfile", "-NonInteractive", "-Command",
             f"(New-Object -comObject Shell.Application).Namespace(17).ParseName('{drive}').InvokeVerb('Eject')"],
            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=20,
        )
    except Exception:
        pass
    for _ in range(10):
        if not os.path.isdir(card["drive"]):
            return True
        time.sleep(0.5)
    return False


# --------------------------------------------------------------------------- 安装器解压


def extraction_ok() -> bool:
    required = [
        EXE,
        BUNDLED_PY,
        EXTRACT_DIR / "engine" / "gx80inst" / "__main__.py",
        EXTRACT_DIR / "engine" / "data" / "targets.json",
    ]
    if not all(p.is_file() for p in required):
        return False
    nova_dir = EXTRACT_DIR / "engine" / "data" / "nova"
    try:
        # 解压副本里的 NOVA 发布包可能是上游的 NOVA-1.1.1.zip，也可能已被换成 NOVA-5.41.0.zip
        return nova_dir.is_dir() and any(nova_dir.glob("NOVA-*.zip"))
    except OSError:
        return False


def ensure_extracted() -> bool:
    if extraction_ok():
        return True
    if not ZIP_FILE.is_file():
        print(f"  [X] 找不到安装包：{ZIP_FILE}")
        return False
    print("  首次使用：正在解压中文安装器到用户目录（约 80 MB，稍等）...")
    t0 = time.time()
    tmp = EXTRACT_ROOT / f".extract-{os.getpid()}"
    try:
        EXTRACT_ROOT.mkdir(parents=True, exist_ok=True)
        if tmp.exists():
            shutil.rmtree(tmp, ignore_errors=True)
        tmp.mkdir(parents=True)
        with zipfile.ZipFile(ZIP_FILE) as z:
            for name in z.namelist():
                parts = Path(name).parts
                if name.startswith("/") or name.startswith("\\") or ".." in parts:
                    raise zipfile.BadZipFile(f"压缩包内含非法路径：{name}")
            z.extractall(tmp)
        src = tmp / "NOVA-Installer"
        if not (src / "NOVA-Installer.exe").is_file() or not (src / "engine" / "python" / "python.exe").is_file():
            raise RuntimeError("解压后缺少安装器主程序或自带 Python")
        old = EXTRACT_ROOT / f".old-{os.getpid()}"
        if EXTRACT_DIR.exists():
            try:
                EXTRACT_DIR.replace(old)
            except OSError:
                shutil.rmtree(EXTRACT_DIR, ignore_errors=True)
        src.replace(EXTRACT_DIR)
        shutil.rmtree(old, ignore_errors=True)
        shutil.rmtree(tmp, ignore_errors=True)
    except Exception as e:
        shutil.rmtree(tmp, ignore_errors=True)
        print(f"  [X] 解压失败：{e}")
        print("      请检查 C 盘剩余空间，或重新完整下载仓库后再试。")
        return False
    if not extraction_ok():
        print("  [X] 解压后文件不完整，请检查磁盘空间后重试。")
        return False
    print(f"  解压完成，用时 {time.time() - t0:.1f} 秒。")
    return True


def _patch_installer_model_names() -> None:
    """给解压副本里的上游安装器补上按机身型号命名 SD 卡升级文件的逻辑。

    上游 1.1.1 的 targets.json 只记录了 DMC-GX80 / DMC-GX7MK2 的平台码：国行 DMC-GX85
    读不到 EEPROM 平台码时会回退成 GX80_V13.bin，但国行机身只认 GX85_V13.bin；日版机身
    若回报 DC- 前缀型号（DC-GX7MK2 / DC-GX85 / DC-GX80），上游型号白名单也会直接拒绝。
    这里只改解压到用户目录的副本（仓库里的上游 zip 原样不动，SHA-256 校验照旧）：
      1) targets.json：card_prefix_by_model 补齐 GX85_ 与 DC- 前缀别名（DC-GX85 -> GX85_、
         DC-GX7MK2 -> GX7M2、DC-GX80 -> GX80_）；firmware[].identity.models 追加同名别名
         （只是把同一副机身的型号字符串放宽，不改变平台码与闪写逻辑）；官方固件搜索路径按版本补 GX85 名称；
      2) targets.py：DMC-GX85 / DC-GX85 的平台码固定用 GX85_（即使 EEPROM 读到别的值也按 GX85 命名）。
    卡布局沿用上游逻辑：平台码 GX85_ 与 profile 自带 GX80_ 不同，安装器会自动按 single 布局整理卡根
    （除 DCIM 外移到 DCIM/NOVAHOLD/<时间>/，升级文件写 GX85_V13.bin）——这是上游在国行 GX85 上真机验证过的
    刷机路径；日版 GX7MK2（GX7M2）走上游原有的 single 布局与 GX7M2V13.bin 命名。
    旧版本助手曾在 card.py 里禁用过 GX85_ 的 single 布局，这里顺手还原成上游原样。
    """
    engine = EXTRACT_DIR / "engine"
    tj = engine / "data" / "targets.json"
    tp = engine / "gx80inst" / "targets.py"
    cp = engine / "gx80inst" / "card.py"
    try:
        if tj.is_file():
            data = json.loads(tj.read_text(encoding="utf-8"))
            prefixes = data.setdefault("card_prefix_by_model", {})
            changed = False
            for name, code in (("DMC-GX80", "GX80_"), ("DC-GX80", "GX80_"),
                               ("DMC-GX85", "GX85_"), ("DC-GX85", "GX85_"),
                               ("DMC-GX7MK2", "GX7M2"), ("DC-GX7MK2", "GX7M2")):
                if prefixes.get(name) != code:
                    prefixes[name] = code
                    changed = True
            for fw in data.get("firmware", []):
                ident = fw.get("identity") or {}
                models = ident.get("models")
                if isinstance(models, list):
                    for alias in ("DC-GX80", "DC-GX85", "DC-GX7MK2"):
                        if alias not in models:
                            models.append(alias)
                            changed = True
                o = fw.get("official_package") or {}
                search = o.get("search")
                if isinstance(search, list):
                    ver = str(fw.get("label", "")).replace(".", "") or "13"
                    want = (f"~/Downloads/GX85_V{ver}.bin", f"~/Downloads/GX85_V{ver}.zip")
                    for s in [s for s in search if s.startswith("~/Downloads/GX85_V") and s not in want]:
                        search.remove(s)      # 清掉旧版助手误加到别的固件版本里的条目
                        changed = True
                    for extra in want:
                        if extra not in search:
                            search.append(extra)
                            changed = True
            if changed:
                tmp = tj.with_name(tj.name + ".tmp")
                tmp.write_text(json.dumps(data, ensure_ascii=False, indent=1), encoding="utf-8", newline="\n")
                os.replace(tmp, tj)
        if tp.is_file():
            text = tp.read_text(encoding="utf-8")
            new = ('d.platform_code = ("GX85_" if model in ("DMC-GX85", "DC-GX85") '
                   'else (facts.platform_code or t.card_prefix(model) or ""))')
            olds = ('d.platform_code = facts.platform_code or t.card_prefix(model) or ""',
                    'd.platform_code = ("GX85_" if model == "DMC-GX85" '
                    'else (facts.platform_code or t.card_prefix(model) or ""))')
            if new not in text:
                for old in olds:
                    if old in text:
                        tmp = tp.with_name(tp.name + ".tmp")
                        tmp.write_text(text.replace(old, new, 1), encoding="utf-8", newline="\n")
                        os.replace(tmp, tp)
                        break
        if cp.is_file():
            text = cp.read_text(encoding="utf-8")
            old = 'if code != own_prefix and code != "GX85_":'
            if old in text:               # 撤销旧版助手禁用 GX85_ single 布局的改动，恢复上游原样
                tmp = cp.with_name(cp.name + ".tmp")
                tmp.write_text(text.replace(old, "if code != own_prefix:", 1), encoding="utf-8", newline="\n")
                os.replace(tmp, cp)
    except Exception as e:
        print(f"  [!] 安装器型号命名适配没应用成功（{e}）。")
        print("      如果相机提示找不到固件：把 SD 卡根目录的 GX80_V13.bin 复制改名为 GX85_V13.bin（国行 GX85）"
              "或 GX7M2V13.bin（日版 GX7MK2）再升级。")


# 上游 nova_card.py 对发布包清单里的文件名限制为相机可读的 8.3 名称
_NOVA_NAME_83_RE = re.compile(r"^[A-Z0-9_~!#$%&'()@^{}-]{1,8}(\.[A-Z0-9_~!#$%&'()@^{}-]{1,3})?$")


def _nova_release_version() -> str:
    """"v5.41" -> "5.41.0"（nova_card.py 清单要求 x.y.z 形式）。"""
    parts = CARD_VERSION.lstrip("vV").split(".")
    while len(parts) < 3:
        parts.append("0")
    return ".".join(parts[:3])


def _patch_installer_nova_release() -> None:
    """让安装器最后一步直接写本版 NOVA 卡内文件，而不是它自带的老版本 1.1.1。

    上游安装器最后一步用 nova_card.py 安装 data/nova/NOVA-1.1.1.zip（老版本卡内文件）。
    这里在解压副本里用 一键安装/卡内文件 现打一个符合 nova_card 清单规范的发布包
    （NOVA-MANIFEST.json：name=NOVA、format=1、version=5.41.0、firmware=1.2+1.3），
    替换掉 data/nova 里的老 zip —— 安装器装完卡上直接就是本版，不再依赖第 ⑥ 步兜底。
    只改解压到用户目录的副本，仓库里的上游 zip 原样不动。
    注意：nova_card 只接受 8.3 文件名，LUT 说明 txt / SHA256SUMS.txt 不进发布包（第 ⑥ 步照常写）。
    """
    nova_dir = EXTRACT_DIR / "engine" / "data" / "nova"
    if not nova_dir.is_dir():
        return
    try:
        payload, problems = card_payload()
        if problems or not payload:
            return
        version = _nova_release_version()
        zip_name = f"NOVA-{version}.zip"
        files = []
        entries = []
        for name, sha, src in payload:
            if not _NOVA_NAME_83_RE.match(name):
                continue
            data = src.read_bytes()
            files.append({"path": name, "sha256": sha, "size": len(data)})
            entries.append((name, data))
        if not any(f["path"] == "GX80LDR.BIN" for f in files):
            return
        files.sort(key=lambda f: f["path"])
        manifest = {
            "build_date": time.strftime("%Y-%m-%dT00:00:00Z", time.gmtime()),
            "files": files,
            "firmware": ["1.2", "1.3"],
            "format": 1,
            "loader_api_level": 1,
            "name": "NOVA",
            "version": version,
        }
        manifest_bytes = json.dumps(manifest, ensure_ascii=False, indent=2, sort_keys=True).encode("utf-8")
        buf = io.BytesIO()
        with zipfile.ZipFile(buf, "w", zipfile.ZIP_DEFLATED) as z:
            for name, data in [("NOVA-MANIFEST.json", manifest_bytes)] + entries:
                zi = zipfile.ZipInfo(name, date_time=(2026, 1, 1, 0, 0, 0))   # 固定时间戳，重复运行字节一致
                zi.compress_type = zipfile.ZIP_DEFLATED
                z.writestr(zi, data)
        zbytes = buf.getvalue()
        target = nova_dir / zip_name
        if not target.is_file() or target.read_bytes() != zbytes:
            tmp = target.with_name(target.name + ".tmp")
            tmp.write_bytes(zbytes)
            os.replace(tmp, target)
        digest = hashlib.sha256(zbytes).hexdigest()
        sha_path = nova_dir / (zip_name + ".sha256")
        sha_line = f"{digest}  {zip_name}\n"
        if not sha_path.is_file() or sha_path.read_text(encoding="utf-8", errors="replace") != sha_line:
            sha_path.write_text(sha_line, encoding="utf-8", newline="\n")
        # data/nova 只留这一份发布包，免得上游按“唯一 zip / 最新 mtime”挑到老的 NOVA-1.1.1.zip
        for p in list(nova_dir.glob("NOVA-*.zip")) + list(nova_dir.glob("NOVA-*.zip.sha256")):
            if p.name not in (zip_name, zip_name + ".sha256"):
                try:
                    p.unlink()
                except OSError:
                    pass
        print(f"  [OK] 安装器最后一步将直接写入本版 NOVA {version} 卡内文件（{len(files)} 个）")
    except Exception as e:
        print(f"  [!] 安装器发布包替换没成功（{e}），安装器最后会写它自带的老版本，")
        print("      助手第 ⑥ 步仍会把 v5.41 的 21 个文件补齐。")


# --------------------------------------------------------------------------- 卡内文件校验与写入


def card_payload() -> tuple:
    """从发布包校验清单读出 21 个卡内文件的官方 SHA-256，并逐个核对本地源文件。"""
    if not CARD_SRC.is_dir():
        return None, [f"缺少目录：{CARD_SRC}"]
    pkg = parse_sha256sums(CARD_MANIFEST)
    expected = {k[len("卡内文件/"):]: v for k, v in pkg.items() if k.startswith("卡内文件/")}
    if not expected:
        return None, [f"校验清单缺失或为空：{CARD_MANIFEST}"]
    problems = []
    present = {p.name for p in CARD_SRC.iterdir() if p.is_file()}
    for name in sorted(expected):
        p = CARD_SRC / name
        if not p.is_file():
            problems.append(f"缺少 卡内文件/{name}")
        elif sha256_file(p) != expected[name]:
            problems.append(f"校验不符 卡内文件/{name}")
    for name in sorted(present - set(expected)):
        problems.append(f"校验清单未列出的文件 卡内文件/{name}")
    if problems:
        return None, problems
    return [(name, expected[name], CARD_SRC / name) for name in sorted(expected)], []


def _is_upstream_readme(path: Path) -> bool:
    try:
        with open(path, "rb") as f:
            head = f.read(80)
        return bool(re.match(rb"^NOVA\s+\d+\.\d+", head))
    except OSError:
        return False


def _fsync_write(path: Path, data: bytes) -> None:
    with open(path, "wb") as f:
        f.write(data)
        f.flush()
        os.fsync(f.fileno())


def _atomic_copy(src: Path, dst: Path, expected: str) -> None:
    """先写临时文件并 fsync，校验通过后原子改名，最后再从目标读回核对。"""
    tmp = dst.with_name(dst.name + ".NOVATMP")
    try:
        if tmp.exists():
            try:
                tmp.unlink()
            except OSError:
                pass
        h = hashlib.sha256()
        with open(src, "rb") as fi, open(tmp, "wb") as fo:
            while True:
                chunk = fi.read(CHUNK)
                if not chunk:
                    break
                fo.write(chunk)
                h.update(chunk)
            fo.flush()
            os.fsync(fo.fileno())
        if h.hexdigest() != expected:
            raise OSError(f"源文件校验不符（{h.hexdigest()[:12]}…）")
        try:
            os.replace(tmp, dst)
        except PermissionError:
            try:
                os.chmod(dst, stat.S_IWRITE)
            except OSError:
                pass
            os.replace(tmp, dst)
    finally:
        try:
            if tmp.exists():
                tmp.unlink()
        except OSError:
            pass
    if sha256_file(dst) != expected:
        raise OSError("写入卡后读回校验不符（读卡器接触不良或卡有坏块）")


def write_card(card: dict, payload: list) -> bool:
    root = Path(card["drive"])
    if not root.is_dir():
        print(f"  [X] SD 卡 {card['drive']} 不见了，请重新插好后重试。")
        return False
    need = sum(src.stat().st_size for _, _, src in payload)

    # 写入前先实测写权限，尽早发现写保护
    probe = root / ".nova_write_test"
    try:
        _fsync_write(probe, b"NOVA")
        probe.unlink()
    except OSError as e:
        print(f"  [X] 无法写入 {card['drive']}：{e}")
        print("      SD 卡可能锁了写保护、已满，或读卡器只读；解除后重试。")
        return False

    total, free = free_space(card["drive"])
    if free and free < need * 2 + 16 * 1024 * 1024:
        print(f"  [!] 卡上剩余空间 {gb(free)}，可能不足。")
        print(f"      建议至少留 {gb(need * 2 + 16 * 1024 * 1024)}。")
        if ask("  仍要继续吗？输入 YES：").upper() != "YES":
            return False

    # 上游安装器会顺手写入 1.1.1 的旧文件，以及 v1.3-only 已退役的 NOVA12.BIN；移动到备份目录
    stale = []
    for name in LEGACY_FILES:
        p = root / name
        if p.is_file():
            stale.append(p)
    readme = root / "README.txt"
    if readme.is_file() and _is_upstream_readme(readme):
        stale.append(readme)
    if stale:
        bak = root / "NOVA-旧版备份" / time.strftime("%Y%m%d-%H%M%S")
        try:
            bak.mkdir(parents=True, exist_ok=True)
            for p in stale:
                shutil.move(str(p), str(bak / p.name))
            print(f"  已把上游旧文件 {len(stale)} 个归档到 NOVA-旧版备份\\{bak.name}（未删除）")
        except OSError as e:
            print(f"  [!] 归档旧文件失败（不影响写入）：{e}")

    print(f"  正在写入并校验 {len(payload)} 个文件（不会动照片、视频和 LUT）...")
    written = 0
    skipped = 0
    failed = []
    for name, expected, src in payload:
        if name in KEEP_FILES:
            continue
        dst = root / name
        try:
            if dst.is_file() and sha256_file(dst) == expected:
                skipped += 1
                continue
            _atomic_copy(src, dst, expected)
            written += 1
        except Exception as e:
            failed.append(name)
            print(f"  [X] {name} 写入失败：{e}")
    if failed:
        print(f"  [X] 有 {len(failed)} 个文件失败：{', '.join(failed)}")
        print("      可能是卡接触不良、坏块或写保护。")
        print("      重新插卡后运行 一键开始.bat --card-only 重试，或换一张卡。")
        return False

    print("  正在从卡上逐个复核 SHA-256 ...")
    bad = []
    for name, expected, _ in payload:
        try:
            if sha256_file(root / name) != expected:
                bad.append(name)
        except OSError:
            bad.append(name)
    if bad:
        print(f"  [X] 复核失败：{', '.join(bad)}。请重新插卡后再试，或换一张卡。")
        return False

    total_n = len(payload)
    if written == 0:
        print(f"  [OK] 卡上已经是 {CARD_VERSION}，{total_n}/{total_n} 个文件全部一致。")
    else:
        print(f"  [OK] 写入 {written} 个、无需重写 {skipped} 个；{total_n}/{total_n} 个文件全部校验通过。")
    return True


# --------------------------------------------------------------------------- USB 驱动


def usb_status() -> tuple:
    """返回 (状态, 原始行)。状态：ready / present（04DA:2370 在但驱动不对）/ other / absent / unknown。"""
    script = (
        "$ErrorActionPreference='SilentlyContinue';"
        "$d=Get-PnpDevice -PresentOnly | Where-Object { $_.InstanceId -like 'USB\\VID_04DA*' };"
        "if($d){foreach($x in @($d)){"
        "$svc=(Get-PnpDeviceProperty -InstanceId $x.InstanceId -KeyName 'DEVPKEY_Device_Service').Data;"
        "Write-Output ('{0}|{1}|{2}' -f $x.InstanceId,$x.Status,$svc)}}"
    )
    try:
        r = subprocess.run(
            ["powershell", "-NoProfile", "-NonInteractive", "-ExecutionPolicy", "Bypass", "-Command", script],
            capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=12,
        )
    except Exception:
        return "unknown", []
    if r.returncode != 0 and not (r.stdout or "").strip():
        return "unknown", []
    rows = []
    for raw in (r.stdout or "").splitlines():
        parts = raw.strip().split("|")
        if len(parts) >= 3 and "VID_04DA" in parts[0].upper():
            rows.append({"id": parts[0].strip(), "status": parts[1].strip(), "service": parts[2].strip()})
    target = [x for x in rows if "PID_2370" in x["id"].upper()]
    for x in target:
        if x["status"].upper() == "OK" and x["service"].lower() in DRIVER_SERVICES:
            return "ready", rows
    if target:
        return "present", rows
    if rows:
        return "other", rows
    return "absent", rows


# --------------------------------------------------------------------------- 管理员权限 / Zadig 自动装驱动

ZADIG_WORK = EXTRACT_ROOT / "zadig-work"
_ZID_COMBO = 1001        # IDC_DEVICELIST
_ZID_VID = 1002          # IDC_VID
_ZID_PID = 1003          # IDC_PID
_ZID_INSTALL = 1009      # IDC_INSTALL
_ZID_NOTIFY_TEXT = 1057  # IDC_NOTIFICATION_TEXT

_user32 = ctypes.WinDLL("user32", use_last_error=True)
_WNDENUMPROC = ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
_user32.SendMessageW.argtypes = [wintypes.HWND, wintypes.UINT, wintypes.WPARAM, wintypes.LPARAM]
_user32.SendMessageW.restype = ctypes.c_ssize_t
_user32.SendMessageTimeoutW.argtypes = [
    wintypes.HWND, wintypes.UINT, wintypes.WPARAM, wintypes.LPARAM,
    wintypes.UINT, wintypes.UINT, ctypes.POINTER(ctypes.c_ssize_t),
]
_user32.SendMessageTimeoutW.restype = ctypes.c_ssize_t
_user32.PostMessageW.argtypes = [wintypes.HWND, wintypes.UINT, wintypes.WPARAM, wintypes.LPARAM]
_user32.PostMessageW.restype = wintypes.BOOL
_user32.GetDlgItem.argtypes = [wintypes.HWND, ctypes.c_int]
_user32.GetDlgItem.restype = wintypes.HWND
_user32.GetDlgItemTextW.argtypes = [wintypes.HWND, ctypes.c_int, wintypes.LPWSTR, ctypes.c_int]
_user32.GetDlgItemTextW.restype = ctypes.c_int
_user32.GetClassNameW.argtypes = [wintypes.HWND, wintypes.LPWSTR, ctypes.c_int]
_user32.GetClassNameW.restype = ctypes.c_int
_user32.GetWindowThreadProcessId.argtypes = [wintypes.HWND, ctypes.POINTER(wintypes.DWORD)]
_user32.GetWindowThreadProcessId.restype = wintypes.DWORD
_user32.EnumWindows.argtypes = [_WNDENUMPROC, wintypes.LPARAM]
_user32.EnumWindows.restype = wintypes.BOOL
_user32.ShowWindow.argtypes = [wintypes.HWND, ctypes.c_int]
_user32.ShowWindow.restype = wintypes.BOOL
_user32.SetForegroundWindow.argtypes = [wintypes.HWND]
_user32.SetForegroundWindow.restype = wintypes.BOOL
_user32.IsWindow.argtypes = [wintypes.HWND]
_user32.IsWindow.restype = wintypes.BOOL

_WM_COMMAND = 0x0111
_WM_CLOSE = 0x0010
_WM_GETTEXT = 0x000D
_BM_CLICK = 0x00F5
_ERROR_TIMEOUT = 1460
_CB_GETCOUNT = 0x0146
_CB_GETCURSEL = 0x0147
_CB_GETLBTEXT = 0x0148
_CB_SETCURSEL = 0x014E
_CBN_SELCHANGE = 1
_BN_CLICKED = 0
_SW_HIDE = 0
_SW_SHOW = 5
_ZADIG_LIVE = {"proc": None, "main": 0}   # 自动失败后保留给手动兜底的同一个 Zadig 窗口


def is_admin() -> bool:
    try:
        return bool(ctypes.windll.shell32.IsUserAnAdmin())
    except Exception:
        return False


def relaunch_elevated(extra_args: list) -> bool:
    """用 UAC 提权在新窗口重新启动自己；用户点「是」并成功启动返回 True。"""
    try:
        shell32 = ctypes.windll.shell32
        shell32.ShellExecuteW.argtypes = [
            wintypes.HWND, wintypes.LPCWSTR, wintypes.LPCWSTR,
            wintypes.LPCWSTR, wintypes.LPCWSTR, ctypes.c_int,
        ]
        shell32.ShellExecuteW.restype = ctypes.c_void_p
        params = subprocess.list2cmdline([str(Path(__file__).resolve())] + list(extra_args))
        rc = shell32.ShellExecuteW(None, "runas", sys.executable, params, str(BASE), 1)
        return bool(rc) and int(rc) > 32
    except Exception:
        return False


def _zadig_windows(pid: int) -> list:
    out = []

    def _cb(hwnd, _lp):
        p = wintypes.DWORD(0)
        _user32.GetWindowThreadProcessId(hwnd, ctypes.byref(p))
        if p.value == pid:
            out.append(hwnd)
        return True

    _user32.EnumWindows(_WNDENUMPROC(_cb), 0)
    return out


def _class_of(hwnd) -> str:
    buf = ctypes.create_unicode_buffer(128)
    _user32.GetClassNameW(hwnd, buf, 128)
    return buf.value


def _item_text(hwnd, cid: int) -> str:
    """读取对话框控件的文本。

    不能用 GetDlgItemTextW：它读别的进程里的编辑框/静态框会返回空字符串，
    必须对控件窗口发 WM_GETTEXT（系统消息，跨进程时由系统负责搬运缓冲区）。
    """
    ctrl = _user32.GetDlgItem(hwnd, cid)
    if not ctrl:
        return ""
    buf = ctypes.create_unicode_buffer(512)
    ptr = ctypes.cast(buf, ctypes.c_void_p).value or 0
    res = ctypes.c_ssize_t(0)
    ctypes.set_last_error(0)
    ok = _user32.SendMessageTimeoutW(ctrl, _WM_GETTEXT, 512, ptr, 0x0002, 1200, ctypes.byref(res))
    if not ok and ctypes.get_last_error() == _ERROR_TIMEOUT:
        return ""
    return buf.value.strip()


def _post_msg(hwnd, msg: int, wp: int, lp: int) -> None:
    _user32.PostMessageW(hwnd, msg, wp, lp)


def _send_msg(hwnd, msg: int, wp: int, lp: int, timeout_ms: int = 1200):
    """同步发消息但带超时，防止对方弹着模态框时把自己卡死；只有真超时返回 None。

    0 是合法返回值（比如 CB_GETCURSEL 选中第 0 项、WM_COMMAND 处理成功），不能当成超时。
    """
    res = ctypes.c_ssize_t(0)
    ctypes.set_last_error(0)
    ok = _user32.SendMessageTimeoutW(hwnd, msg, wp, lp, 0x0002, timeout_ms, ctypes.byref(res))
    if not ok and ctypes.get_last_error() == _ERROR_TIMEOUT:
        return None
    return res.value


def _combo_text(combo, index: int) -> str:
    buf = ctypes.create_unicode_buffer(512)
    ptr = ctypes.cast(buf, ctypes.c_void_p).value
    _send_msg(combo, _CB_GETLBTEXT, index, ptr or 0)
    return buf.value.strip()


def _hide_window(hwnd) -> None:
    try:
        _user32.ShowWindow(hwnd, _SW_HIDE)
    except Exception:
        pass


def _dismiss_zadig_dialog(hwnd) -> None:
    """点掉 Zadig 的模态提示框：先隐藏避免闪屏，优先点 No/Close，绝不点 Yes。"""
    _hide_window(hwnd)
    for cid in (7, 2, 1):   # IDNO(Close/No) → IDCANCEL → IDOK
        btn = _user32.GetDlgItem(hwnd, cid)
        if btn:
            _post_msg(btn, _BM_CLICK, 0, 0)
            return
    _post_msg(hwnd, _WM_COMMAND, 2, 0)


def _prepare_zadig_work() -> None:
    """在工作目录写 zadig.ini：列出全部设备、默认 WinUSB、静默装证书、装完退出。"""
    ZADIG_WORK.mkdir(parents=True, exist_ok=True)
    # 驱动文件放纯 ASCII 的 ProgramData 路径，避免中文用户名/路径在 SetupAPI 里的坑
    # 注意：Zadig 的 ini 解析器不做反斜杠转义，这里写单反斜杠；目录先建好更稳
    drv_dir = r"C:\ProgramData\NOVA-GX85-Installer\zadig-driver"
    try:
        Path(drv_dir).mkdir(parents=True, exist_ok=True)
    except Exception:
        pass
    ini = (
        "[general]\r\n"
        "advanced_mode = true\r\n"
        "exit_on_success = true\r\n"
        "log_level = 0\r\n"
        "\r\n[device]\r\n"
        "list_all = true\r\n"
        "include_hubs = false\r\n"
        "trim_whitespaces = true\r\n"
        "\r\n[driver]\r\n"
        "default_driver = 0\r\n"
        "extract_only = false\r\n"
        f'default_dir = "{drv_dir}"\r\n'
        "\r\n[security]\r\n"
        "disable_cert_install_warning = true\r\n"
    )
    (ZADIG_WORK / "zadig.ini").write_text(ini, encoding="ascii", newline="")


def _close_other_zadig() -> None:
    """关掉之前残留的 Zadig 窗口，避免单实例互斥挡住自动安装。"""
    try:
        subprocess.run(
            ["taskkill", "/F", "/IM", ZADIG_EXE.name],
            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=10,
        )
    except Exception:
        pass


def _zadig_wait_main(proc, timeout: float) -> tuple:
    """等 Zadig 主窗口出现且设备列表已填充；返回 (main, combo)。"""
    deadline = time.time() + timeout
    main = 0
    combo = 0
    while time.time() < deadline:
        if proc.poll() is not None:
            return 0, 0
        for h in _zadig_windows(proc.pid):
            if h == main:
                continue
            c = _user32.GetDlgItem(h, _ZID_COMBO)
            if c and _class_of(h) == "#32770":
                main, combo = h, c
                _hide_window(h)     # 自动阶段在后台跑，不让窗口闪到屏幕上
                break
            if _class_of(h) == "#32770":
                _dismiss_zadig_dialog(h)
        if main:
            count = _send_msg(combo, _CB_GETCOUNT, 0, 0)
            if count:
                return main, combo
        time.sleep(0.3)
    return main, combo


def _zadig_find_camera(main, combo) -> list:
    """逐项选中下拉框并读 USB ID 输入框，找出所有 04DA:2370 的条目下标。"""
    count = _send_msg(combo, _CB_GETCOUNT, 0, 0) or 0
    found = []
    for i in range(int(count)):
        ok1 = _send_msg(combo, _CB_SETCURSEL, i, 0)
        ok2 = _send_msg(main, _WM_COMMAND, (_CBN_SELCHANGE << 16) | _ZID_COMBO, combo)
        time.sleep(0.06)
        if ok1 is None or ok2 is None:
            continue    # 被模态框挡住时消息会超时，跳过这一项，不拿旧的 VID/PID 误判
        if _send_msg(combo, _CB_GETCURSEL, 0, 0) != i:
            continue
        if (_item_text(main, _ZID_VID).upper() == "04DA"
                and _item_text(main, _ZID_PID).upper() == "2370"):
            found.append(i)
    return found


def _zadig_install_candidate(proc, main, combo, idx: int) -> tuple:
    """选中 idx 并点 Install Driver，轮询到驱动就绪或失败；返回 (结果, 提示文本列表)。"""
    notes = []
    ok1 = _send_msg(combo, _CB_SETCURSEL, idx, 0)
    ok2 = _send_msg(main, _WM_COMMAND, (_CBN_SELCHANGE << 16) | _ZID_COMBO, combo)
    time.sleep(0.15)
    if ok1 is None or ok2 is None or _send_msg(combo, _CB_GETCURSEL, 0, 0) != idx:
        return "skip", notes
    if (_item_text(main, _ZID_VID).upper() != "04DA"
            or _item_text(main, _ZID_PID).upper() != "2370"):
        return "skip", notes
    btn = _user32.GetDlgItem(main, _ZID_INSTALL) or 0
    _post_msg(main, _WM_COMMAND, (_BN_CLICKED << 16) | _ZID_INSTALL, btn)
    t_start = time.time()
    deadline = t_start + 150
    next_note = t_start + 15
    last_usb = 0.0
    ready = False
    saw_success = False
    failed = False
    while time.time() < deadline:
        for h in _zadig_windows(proc.pid):
            if h == main or _class_of(h) != "#32770":
                continue
            txt = _item_text(h, _ZID_NOTIFY_TEXT)
            if txt:
                notes.append(txt)
                low = txt.lower()
                if "successfully" in low:
                    saw_success = True
                elif "fail" in low or "cancel" in low or "error" in low:
                    failed = True
            _dismiss_zadig_dialog(h)   # 内部会先隐藏再点 Close
        if failed:
            break
        now = time.time()
        if now >= next_note:
            next_note = now + 15
            print(f"      ... 装驱动中（已等 {int(now - t_start)} 秒），请不要动相机和 USB 线")
        if now - last_usb >= (1.0 if saw_success else 2.0):
            last_usb = now
            st, _rows = usb_status()
            if st == "ready":
                ready = True
                break
        if proc.poll() is not None:
            st, _rows = usb_status()
            ready = st == "ready"
            break
        time.sleep(0.25)
    if not ready and not failed:
        st, _rows = usb_status()
        ready = st == "ready"
    if failed:
        return "failed", notes
    return ("installed" if ready else "failed"), notes


def _stop_zadig(proc) -> None:
    try:
        if proc.poll() is None:
            for h in _zadig_windows(proc.pid):
                if _class_of(h) == "#32770":
                    _dismiss_zadig_dialog(h)
                _post_msg(h, _WM_CLOSE, 0, 0)
            try:
                proc.wait(timeout=4)
            except Exception:
                proc.terminate()
                try:
                    proc.wait(timeout=3)
                except Exception:
                    pass
    except Exception:
        pass


def auto_install_driver() -> bool:
    """自动操作本地 Zadig 2.9：选 04DA:2370 → Install Driver → 确认 WinUSB 已就绪。

    整个自动阶段窗口都隐藏，不会在屏幕上反复弹；失败重试也在同一个窗口里完成。
    如果最终没成功但窗口仍然可用，就把这个窗口留给手动兜底（不关掉重开）。
    """
    if not is_admin():
        return False
    _close_other_zadig()
    try:
        _prepare_zadig_work()
        t0 = time.time()
        proc = subprocess.Popen([str(ZADIG_EXE)], cwd=str(ZADIG_WORK))
    except Exception as e:
        print(f"  [X] 启动本地 Zadig 失败：{e}")
        return False
    handover = False
    try:
        main, combo = _zadig_wait_main(proc, 20)
        if not main or not combo:
            print("  [X] Zadig 窗口或设备列表没有正常出现。")
            return False
        tried = {}
        found_camera = False
        for _round in range(8):
            for h in _zadig_windows(proc.pid):
                if h != main and _class_of(h) == "#32770":
                    _dismiss_zadig_dialog(h)
            matches = _zadig_find_camera(main, combo)
            if matches:
                found_camera = True
            nxt = next((i for i in matches if tried.get(i, 0) < 2), None)
            if nxt is None:
                if not tried:
                    print("  [X] Zadig 列表里没找到 USB ID 为 04DA 2370 的设备。")
                break
            tried[nxt] = tried.get(nxt, 0) + 1
            if tried[nxt] > 1:
                print("  没成功，1.5 秒后在同一个 Zadig 窗口里重试一次...")
                time.sleep(1.5)
            print(f"  已自动选中 04DA:2370（列表第 {nxt + 1} 项），正在点 Install Driver ...")
            result, notes = _zadig_install_candidate(proc, main, combo, nxt)
            for note in notes:
                print(f"      Zadig 提示：{note}")
            if result == "installed":
                print(f"  [OK] WinUSB 驱动已自动安装并确认就绪（用时 {time.time() - t0:.0f} 秒）。")
                return True
            if time.time() - t0 > 150:
                break
        print("  [X] 自动安装 WinUSB 没有成功。")
        if found_camera and proc.poll() is None and _user32.IsWindow(main):
            _ZADIG_LIVE["proc"] = proc
            _ZADIG_LIVE["main"] = main
            handover = True
            print("  已保留当前 Zadig 窗口，直接交给你手动完成（不会关掉重开）。")
        return False
    except Exception as e:
        print(f"  [X] 自动装驱动出错：{e}")
        return False
    finally:
        if not handover:
            _stop_zadig(proc)


def _open_zadig_manual() -> bool:
    """手动兜底：打开 Zadig 界面（已预置列出全部设备、默认 WinUSB）。

    自动阶段若已留下可用窗口，就直接把同一个窗口显示出来，不再启动新进程、不反复弹窗。
    """
    live_proc = _ZADIG_LIVE.get("proc")
    live_main = _ZADIG_LIVE.get("main") or 0
    if live_proc is not None and live_proc.poll() is None and live_main and _user32.IsWindow(live_main):
        _user32.ShowWindow(live_main, _SW_SHOW)
        try:
            _user32.SetForegroundWindow(live_main)
        except Exception:
            pass
        return True
    try:
        _prepare_zadig_work()
        if is_admin():
            _close_other_zadig()      # 清掉残留的 Zadig 进程，避免单实例互斥挡住新窗口
            proc = subprocess.Popen([str(ZADIG_EXE)], cwd=str(ZADIG_WORK))
            _ZADIG_LIVE["proc"] = proc
            _ZADIG_LIVE["main"] = 0
        else:
            os.startfile(str(ZADIG_EXE))   # 非管理员时交给系统弹 UAC
        return True
    except Exception as e:
        print(f"  [X] 无法打开 Zadig：{e}。请手动双击 {ZADIG_EXE}。")
        return False


def ensure_driver() -> bool:
    """自动轮询 USB 服务接口；缺驱动时用本地 Zadig 自动装 WinUSB，失败才退回手动。"""
    section(3, "相机连接与 WinUSB 驱动")
    _ZADIG_LIVE["proc"] = None
    _ZADIG_LIVE["main"] = 0
    auto_tried = False        # 自动装驱动只尝试一轮（重试在同一窗口内完成）
    manual_shown = False      # 手动兜底窗口只打开一次，不随设备重枚举反复弹
    last_state = None
    t_state = time.time()
    t_wait = t_state
    next_note = t_state + 30
    while True:
        state, _rows = usb_status()
        now = time.time()
        if state == "ready":
            live_proc = _ZADIG_LIVE.get("proc")
            if live_proc is not None and live_proc.poll() is None:
                _stop_zadig(live_proc)    # 驱动已就绪，收起助手自己开的 Zadig 窗口
                _ZADIG_LIVE["proc"] = None
                _ZADIG_LIVE["main"] = 0
            print("  [OK] 相机服务接口 04DA:2370 已就绪，WinUSB 驱动正常。")
            return True
        if state != last_state:
            last_state = state
            t_state = now
            next_note = now + 30
            if state == "absent":
                print("  [!] 还没检测到相机服务接口。请现在这样开机：")
                print("      转盘拨到 P → 关机 → 按住【回放 + AF/AE LOCK + 右方向键】开机")
                print("      （若无效可试【回放 + AF/AE LOCK + WB】；已解锁则正常开机）")
                print("      → 用原装数据线直插电脑（不要经过 Hub）。")
                print("      助手每 2 秒自动检测，不用按键；连上后下一步会引导一次性解锁工程模式。")
            elif state == "other":
                print("  [!] 检测到松下相机 USB，但不是服务接口：通常是没有按三键组合开机。")
                print("      请关机后按住【回放 + AF/AE LOCK + 右方向键】开机（或【回放 + AF/AE LOCK + WB】）；助手会自动重试。")
            elif state == "unknown":
                print("  [!] 暂时读不到 USB 状态，助手会继续重试；也可看指南第 4 步手动开 Zadig。")
            elif state == "present":
                print("  [!] 已找到相机服务接口 04DA:2370，但还没绑定 WinUSB 驱动。")
                if not auto_tried:
                    auto_tried = True
                    t_state = now
                    next_note = now + 30
                    if is_admin():
                        print("  正在自动装驱动：本地 Zadig 会在后台完成选设备与点 Install Driver，")
                        print("  窗口不会弹到屏幕上，你不用操作，稍等几十秒...")
                        if auto_install_driver():
                            continue    # 回到循环顶部确认 ready
                        print("  [!] 自动装驱动没有成功。")
                    else:
                        print("  [!] 当前不是管理员，无法自动装驱动；请在 Zadig 里手动点。")
                if not manual_shown:
                    manual_shown = True
                    if _open_zadig_manual():
                        print("      已在 Zadig 里准备好（List All Devices 已设好、默认驱动 WinUSB），请：")
                        print("        1) 下拉框选 USB ID 为 04DA 2370 的设备（可能叫 Lumix / GX80 / GX85 / GX7MK2）")
                        print("        2) 点 Install Driver，等它完成")
                        print("      装好后不用回黑窗口按键，助手会自动检测到并继续。")
                else:
                    print("      请继续在已打开的 Zadig 窗口里完成安装；助手不会重复弹窗，会自动检测。")
        if now >= next_note:
            next_note = now + 30
            waited = int(now - t_wait)
            if state == "absent":
                print(f"  ... 仍在等相机（已等 {waited} 秒）：请按三键组合开机（回放 + AF/AE LOCK + 右方向键/WB），USB 直插电脑。")
            elif state == "present":
                print(f"  ... 仍在等 WinUSB 驱动就绪（已等 {waited} 秒）...")
            elif state == "other":
                print(f"  ... 仍在等相机进入服务模式（已等 {waited} 秒）...")
            else:
                print(f"  ... 仍在检测 USB 状态（已等 {waited} 秒）...")
        wait_limit = 180 if state == "present" else 120
        if time.time() - t_state > wait_limit:
            ans = ask("\n  相机还没就绪。按回车继续等，输入 Q 退出：").upper()
            if ans == "Q":
                return False
            t_state = time.time()
            last_state = None
        time.sleep(1.2)


# --------------------------------------------------------------------------- 解锁工程模式（区域解锁）


def engine_camera_status(timeout: int = 60) -> dict:
    """只读调用上游安装器引擎的 check，解析机身状态（固件 / 区域解锁 / SD loader 测试）。

    返回 dict：firmware（installed / stock / other / None）、region（unlocked / locked / None）、
    loader（passed / failed / None）、raw（引擎输出）、error（None / timeout / 错误说明）。
    """
    st = {"firmware": None, "region": None, "loader": None, "raw": "", "error": None}
    engine_dir = EXTRACT_DIR / "engine"
    if not BUNDLED_PY.is_file():
        st["error"] = "缺少安装器引擎"
        return st
    env = dict(os.environ)
    env["PYTHONIOENCODING"] = "utf-8"
    env["PYTHONUTF8"] = "1"
    try:
        r = subprocess.run(
            [str(BUNDLED_PY), "-m", "gx80inst", "--lang", "en", "check"],
            cwd=str(engine_dir), capture_output=True, text=True,
            encoding="utf-8", errors="replace", timeout=timeout, env=env,
            creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0),
        )
    except subprocess.TimeoutExpired:
        st["error"] = "timeout"
        return st
    except Exception as e:
        st["error"] = str(e)
        return st
    out = (r.stdout or "") + "\n" + (r.stderr or "")
    st["raw"] = out
    if "firmware: project firmware installed" in out:
        st["firmware"] = "installed"
    elif "firmware: Panasonic firmware" in out:
        st["firmware"] = "stock"
    elif "firmware:" in out:
        st["firmware"] = "other"
    if "regional video restrictions: none" in out:
        st["region"] = "unlocked"
    elif "regional video restrictions: active" in out:
        st["region"] = "locked"
    elif "initial-settings state 0 " in out:
        st["region"] = "unlocked"
    elif "initial-settings state 1 " in out or "initial-settings state 2 " in out:
        st["region"] = "locked"
    if "SD loader test: passed" in out:
        st["loader"] = "passed"
    elif "SD loader test: FAILED" in out:
        st["loader"] = "failed"
    return st


def engine_check_region(timeout: int = 60) -> tuple:
    """只读调用上游安装器引擎的 check，判断区域视频限制是否已解除。

    返回 (state, raw)：unlocked（已解锁）/ locked（仍受限）/ unknown（读不到）/ timeout / error。
    """
    st = engine_camera_status(timeout)
    if st["error"] == "timeout":
        return "timeout", ""
    if st["error"]:
        return "error", st["error"]
    if st["region"]:
        return st["region"], st["raw"]
    return "unknown", st["raw"]


def _print_unlock_steps() -> None:
    print("  【工程模式解锁步骤（一次性，只做一次）】")
    print("    1. 相机先关机，模式转盘拨到 P 档。")
    print("    2. 保持关机，同时按住【AF/AE LOCK】+【回放】+【WB】三个键，")
    print("       然后拨动开机开关开机；屏幕亮起后松开所有按键。")
    print("    3. 按一下【回放】键。")
    print("    4. 同时按住【AF/AE LOCK】+【ISO】约 1～2 秒后松开。")
    print("    5. 拨动开关关机：屏幕出现黄色感叹号「!」就是解锁成功。")
    print("    6. 正常开机（不要按任何组合键），USB 线直插电脑。")
    print("  【说明】")
    print("    - 第 2 步若进不去服务界面，可改按【回放 + AF/AE LOCK + 右方向键】开机，其余步骤相同。")
    print("    - 解锁后关机闪黄色「!」、Setup 菜单多出 ROM BACKUP 都是正常现象；")
    print("      不要按 Fn1 + Fn2 开机，也不要在 ROM BACKUP 里执行任何写入项。")
    print("    - 解锁只解除区域/帧率限制，不刷固件；以后升级、重装都不需要再做。")


def ensure_region_unlocked() -> bool:
    """刷机前提：确认相机已解锁工程模式（区域视频限制已解除），未解锁则引导完成。"""
    section(4, "解锁工程模式（刷机前提，一次性）")
    print("  刷机前必须先解除区域限制：解锁后正常开机 USB 服务接口一直可用，")
    print("  PAL 机身也能用 4K 30p / 1080p 60p；这一步只读检测，不会改相机任何数据。")
    state, _raw = engine_check_region()
    if state not in ("unlocked", "locked"):
        for _ in range(3):
            time.sleep(2)
            state, _raw = engine_check_region()
            if state in ("unlocked", "locked"):
                break
    if state == "unlocked":
        print("  [OK] 工程模式已解锁：区域视频限制已解除（以后无需再操作）。")
        return True
    raw = _raw or ""
    if "NOT USABLE" in raw or "is not supported" in raw or "reports itself as" in raw:
        print("  [X] 安装器引擎拒绝了这台相机（机型或机身状态不在支持范围），助手不会继续：")
        for line in raw.splitlines():
            t = line.strip()
            if t.startswith(("PROBLEM", "model:")):
                print("      " + t)
        print("      支持机型：DMC-GX80 / DMC-GX85 / DMC-GX7MK2（日版，含 DC- 前缀别名）。")
        print("      请核对日志里的 model: 行；仍无法识别就把 --logs 里最新的日志发给作者。")
        return False
    if state not in ("locked",):
        print("  [!] 暂时读不到相机的解锁状态（相机可能刚断开或还没开机）。")
        print("      请确认相机已开机并连好 USB；助手会继续重试，也可以按下面步骤重新做一遍。")
    else:
        print("  [!] 当前相机还没有解锁工程模式（区域视频限制仍然生效）。")
    print()
    _print_unlock_steps()
    print()
    print("  现在请在相机上完成上面 1～6 步（相机保持连着 USB 即可，不用拔线）。")
    print("  完成后助手会自动识别，不用在本窗口按任何键。")
    t0 = time.time()
    last_note = t0
    while True:
        usb_state, _rows = usb_status()
        if usb_state == "ready":
            st, _raw = engine_check_region()
            if st == "unlocked":
                print("\n  [OK] 已检测到工程模式解锁完成：区域视频限制已解除。")
                print("       以后正常开机 USB 服务接口一直可用，刷机和以后升级都省事。")
                return True
        now = time.time()
        if now - last_note >= 20:
            last_note = now
            if usb_state != "ready":
                print("  ... 等待相机重新连上（做完第 6 步：正常开机、不要按组合键、USB 直插电脑）...")
            else:
                print("  ... 仍检测到区域限制未解除：请按 1～6 步完整做一遍，")
                print("      关键是第 5 步关机时要看到屏幕闪出黄色感叹号「!」。")
        if now - t0 > 300:
            ans = ask("\n  还没检测到解锁完成。按回车继续等，输入 Q 退出：").upper()
            if ans == "Q":
                return False
            t0 = time.time()
            last_note = t0
        time.sleep(2)


# --------------------------------------------------------------------------- 上游安装器


def latest_engine_log_since(t0: datetime) -> Optional[Path]:
    if not UPSTREAM_LOGS.is_dir():
        return None
    candidates = []
    for p in UPSTREAM_LOGS.glob("*.log"):
        try:
            st = p.stat()
            if st.st_mtime >= t0.timestamp() - 2:
                candidates.append((st.st_mtime, p))
        except OSError:
            pass
    return max(candidates, key=lambda x: x[0])[1] if candidates else None


def install_outcome(t0: datetime) -> tuple:
    """核对本次运行结果：installed / removed / failed。以 progress.json 为准，日志兜底。"""
    try:
        data = json.loads(PROGRESS_FILE.read_text(encoding="utf-8"))
        last = data.get("_last") or {}
        ts = datetime.fromisoformat(str(last.get("time", "")))
        fresh = ts >= t0 - timedelta(seconds=10)
        if fresh and last.get("done") and last.get("step") == "installation complete":
            return "installed", "progress"
        if fresh and last.get("step") == "nova removed":
            return "removed", "progress"
    except Exception:
        pass
    log = latest_engine_log_since(t0)
    if log is not None:
        try:
            text = log.read_text(encoding="utf-8", errors="replace")
        except OSError:
            text = ""
        if "region / video restrictions" in text:
            return "installed", "log"
        if "nova removed" in text or "NOVA was removed" in text:
            return "removed", "log"
    return "failed", None


def _print_cold_start_banner() -> None:
    """安装器进入「最后一次重启」界面时，在助手窗口里给出明确的冷启动操作清单。"""
    bar = _paint("33;1", "!" * WIDTH)
    print()
    print(bar)
    print(_paint("33;1", "  安装器已到「最后一次重启」—— 现在按顺序做，别急着点继续！"))
    print("    1. 拔掉相机 USB 线（安装器窗口先别关）")
    print("    2. 把 SD 卡从电脑读卡器取出，插回相机")
    print("    3. 相机开机，等 5～10 秒正常进入拍摄画面")
    print("    4. 用 USB 线把相机接回电脑，等 2～3 秒")
    print("    5. 回到安装器窗口，点「继续 / OK」")
    print(_paint("33", "  说明：安装器刚往卡里写了 24 字节测试文件，相机必须重新上电读一次；"))
    print(_paint("33", "        卡刚就绪 2 秒内就点继续，相机会读不到新文件，测试仍会 FAILED。"))
    print(bar)
    sys.stdout.flush()


def _watch_installer_log(log_path: Optional[Path], offset: int, seen: set) -> int:
    """边运行边看安装器日志：到「最后一次重启」界面时在助手窗口打印冷启动清单。"""
    if log_path is None or not log_path.is_file():
        return offset
    try:
        size = log_path.stat().st_size
        if size <= offset:
            return offset
        with open(log_path, "r", encoding="utf-8", errors="replace") as f:
            f.seek(offset)
            chunk = f.read()
            offset = f.tell()
    except OSError:
        return offset
    for ln in chunk.splitlines():
        if "最后一次重启" in ln:
            if "cold-start" not in seen:
                seen.add("cold-start")
                _print_cold_start_banner()
        elif "loader-test" in ln and "loader-test" not in seen:
            seen.add("loader-test")
            print("  [提示] 本次安装器只做 SD 加载器测试：会重写 GX80LDR.BIN 测试文件，")
            print("         接着出现「最后一次重启」时，按助手提示做一次冷启动即可。", flush=True)
    return offset


def run_installer_gui() -> bool:
    section(5, "启动上游中文安装器（刷机身）")
    if not extraction_ok():
        print("  [X] 安装器文件不完整，请重新双击 一键开始.bat。")
        return False
    _patch_installer_model_names()    # 按 GX85 / DC-GX85 / GX80 / GX7MK2（含 DC- 前缀）自动命名卡上升级文件
    _patch_installer_nova_release()   # 安装器最后一步直接写本版 v5.41 卡内文件，而不是自带的老版本 1.1.1
    print("  安装器窗口马上弹出，请按窗口里的中文提示走完 5 个阶段：")
    print("  Connect → Back up → Update 1 → Update 2 → Finish")
    print("  看到 All done 后关闭安装器窗口；助手会自动核对结果并继续，")
    print("  不用在本窗口按任何键。")
    print("  三点注意：① 选 SD 卡时选相机里那张（看容量/卷标）；")
    print("            ② 安装器说卡已就绪/已弹出后，等 2～3 秒再拔卡（刚写完就拔可能没落盘）；")
    print("            ③ 出现「最后一次重启」界面时：先拔 USB → 卡插回相机 → 相机开机等 5～10 秒")
    print("               → 再接 USB → 最后才点安装器的继续（点太快相机会读不到测试文件）。")
    t0 = datetime.now()
    try:
        proc = subprocess.Popen([str(EXE)], cwd=str(EXTRACT_DIR))
    except Exception as e:
        print(f"  [X] 启动安装器失败：{e}")
        return False
    log_path = None
    log_offset = 0
    seen: set = set()
    while proc.poll() is None:
        if log_path is None:
            log_path = latest_engine_log_since(t0)
        log_offset = _watch_installer_log(log_path, log_offset, seen)
        time.sleep(0.5)
    print("  安装器窗口已关闭，正在核对安装结果...")
    outcome, _src = install_outcome(t0)
    if outcome == "installed":
        print("  [OK] 安装器已成功完成。")
        return True
    if outcome == "removed":
        print("\n  [提示] 你在安装器里选择了 Remove NOVA（卸载），")
        print("         这次不会写 v5.41 卡内文件。")
        print("         机身已按安装器提示恢复原厂固件；SD 卡请按提示处理。")
        return False
    print("  [X] 安装器没有走到最后（可能中途取消、报错或窗口被提前关闭）。")
    print("      为安全起见，这次不会写 SD 卡。")
    print("      若安装器报 SD loader test FAILED / final check failed：")
    print("        · 多半是「最后一次重启」时没做冷启动（拔 USB → 卡插回相机 → 开机等 5～10 秒")
    print("          → 再接 USB → 最后才点继续），或卡刚就绪 2 秒内就拔卡写入没落盘；")
    print("        · 机身若已刷好（NOVA 装过），不用再跑安装器：重新双击 一键开始.bat，")
    print("          助手会检测到机身已刷好并跳过安装器，直接写卡。")
    print("      按安装器里的提示处理后重新双击 一键开始.bat 即可；")
    print("      已刷好的部分不会重复刷，安装器会自动接着做。")
    log = latest_engine_log_since(t0)
    if log is not None:
        print(f"      本次安装器日志：{log}")
    return False


# --------------------------------------------------------------------------- 文件检查


def preflight() -> Optional[list]:
    """校验本地必备文件并把官方固件备到「下载」；通过返回卡内文件列表，失败返回 None。"""
    section(1, "检查安装文件")
    t0 = time.time()
    errors = []

    def check_file(path: Path, expected: str, label: str) -> bool:
        if not path.is_file():
            errors.append(f"缺少{label}：{path}")
            return False
        h = sha256_file(path)
        if h != expected:
            errors.append(f"{label} 校验不符（文件损坏或被改动）：{path.name}")
            return False
        print(f"  [OK] {label}")
        return True

    check_file(ZIP_FILE, INSTALLER_SHA, "中文安装器 1.1.1 成品")
    check_file(ZADIG_EXE, ZADIG_SHA, "Zadig 2.9 驱动工具")
    if check_file(OFFICIAL_FW_ZIP, OFFICIAL_ZIP_SHA, "松下官方固件 v1.3 压缩包"):
        try:
            with zipfile.ZipFile(OFFICIAL_FW_ZIP) as z:
                data = z.read("GX85_V13.bin")
            if len(data) != OFFICIAL_BIN_SIZE or sha256_bytes(data) != OFFICIAL_BIN_SHA:
                errors.append("官方固件内部 GX85_V13.bin 校验不符")
            else:
                downloads = Path.home() / "Downloads"   # 上游安装器按 ~/Downloads/GX80_V13.bin 查找
                dst = downloads / "GX80_V13.bin"
                need = True
                if dst.is_file() and dst.stat().st_size == len(data):
                    try:
                        need = sha256_file(dst) != OFFICIAL_BIN_SHA
                    except OSError:
                        need = True
                if need:
                    downloads.mkdir(parents=True, exist_ok=True)
                    tmp = dst.with_name(dst.name + ".tmp")
                    _fsync_write(tmp, data)
                    os.replace(tmp, dst)
                print(f"  [OK] 官方固件已备好：{dst}")
                # 上游安装器按 search 顺序找官方固件，~/Downloads/GX80_V13.zip 排在 .bin 前面；
                # 那里若有一个坏的/旧版本的 zip，安装器会直接报错而不是改用我们备好的 .bin，这里先提醒（不删用户文件）。
                zpath = downloads / "GX80_V13.zip"
                if zpath.is_file():
                    ok_zip = False
                    try:
                        with zipfile.ZipFile(zpath) as z:
                            for zn in z.namelist():
                                if zn.upper().endswith(".BIN") and \
                                        hashlib.sha256(z.read(zn)).hexdigest() == OFFICIAL_BIN_SHA:
                                    ok_zip = True
                                    break
                    except Exception:
                        ok_zip = False
                    if not ok_zip:
                        print(f"  [!] 发现 {zpath} 不是可用的松下官方 v1.3 包（安装器会优先读它并报错）；")
                        print("      请手动把它改名或移到别处后再运行（助手不会删你的文件）。")
        except Exception as e:
            errors.append(f"官方固件处理失败：{e}")

    payload, problems = card_payload()
    if problems:
        errors.extend(problems)
    else:
        print(f"  [OK] {CARD_VERSION} 卡内 {len(payload)} 个文件与校验清单一致")

    if errors:
        print("\n  [X] 文件检查未通过：")
        for e in errors:
            print("      - " + e)
        print("      请重新完整下载整个仓库（不要只下载单个文件），")
        print("      再双击 一键开始.bat。")
        return None
    print(f"  [OK] 文件检查全部通过（用时 {time.time() - t0:.1f} 秒）")
    return payload


# --------------------------------------------------------------------------- 流程


def run_all() -> bool:
    """默认一条龙：文件检查 → 等卡 → 驱动 → 上游安装器 → 自动写 v5.41。"""
    _set_console_title("准备中")
    title("GX85 / GX80 / GX7MK2 · NOVA v5.41 一键刷完")
    print("  全程离线，共 6 步：")
    print("    ① 检查文件  ② 准备 SD 卡  ③ 相机与驱动  ④ 解锁工程模式  ⑤ 刷机身  ⑥ 写卡")
    print("  解锁工程模式（区域解锁）是刷机前提，只做一次；机身由上游中文安装器刷写，")
    print("  装完自动写入本版 v5.41 卡内 21 个文件。")
    print("  机身如果已经刷过 NOVA：助手会检测到并跳过 ⑤ 刷机身，直接写卡（要重刷/卸载可输入 I）。")
    print("  四条红线：")
    print("    1. 电池充满；刷机中绝不断电、拔电池、关机、拔 USB 线。")
    print("    2. 相机问「是否更新固件」时，等电脑提示开始更新后再点「是」。")
    print("    3. 选 SD 卡时看清盘符和卷标，不要选系统盘。")
    print("    4. 不要按 Fn1 + Fn2 开机（工厂校准）；解锁后关机闪黄色感叹号、")
    print("       Setup 里多出 ROM BACKUP 都是正常现象，别在 ROM BACKUP 里执行写入项。")

    payload = preflight()
    if payload is None:
        return False
    if not ensure_extracted():
        return False

    section(2, "准备 SD 卡")
    card = wait_for_card("请把 SD 卡（在相机里格式化并拍过一张照）插入电脑读卡器。", timeout=120)
    if card is None:
        print("  [X] 没有 SD 卡，已退出。插好卡后重新双击 一键开始.bat 即可。")
        return False

    if not ensure_driver():
        print("  [X] 相机还没就绪，已退出。插好相机后重新双击 一键开始.bat 即可。")
        return False

    if not ensure_region_unlocked():
        print("  [X] 工程模式尚未解锁，已停在刷机前（不会改动机身）。")
        print("      解锁完成后重新双击 一键开始.bat 即可继续，已解锁的相机会直接跳过这一步。")
        return False

    skipped_installer = False
    cam = engine_camera_status()
    if cam["firmware"] == "installed":
        section(5, "刷机身（检查：机身已刷好，跳过安装器）")
        print("  [OK] 相机机身已经是项目固件（NOVA 已刷入），不需要再运行安装器。")
        if cam["loader"] == "failed":
            print("  [提示] 此时安装器会显示 SD loader test: FAILED —— 这是假警报：")
            print("         卡根放的是 NOVA 正式引导文件 GX80LDR.BIN（2040 字节），不是")
            print("         安装器要的 24 字节测试探针；机身和 SD 加载钩子其实都正常。")
        print("  本次跳过安装器，直接进入第 ⑥ 步把卡上的 NOVA 文件写齐。")
        ans = ask("  直接回车 = 跳过安装器写卡；输入 I 回车 = 重新打开安装器（重刷机身 / 卸载 NOVA）：")
        if ans.strip().upper() == "I":
            if not run_installer_gui():
                return False
        else:
            skipped_installer = True
    else:
        if not run_installer_gui():
            return False

    section(6, f"写入 {CARD_VERSION} 卡内文件")
    if skipped_installer:
        if not (Path(card["drive"]) / "DCIM").is_dir():
            card = wait_for_card("请把 SD 卡插回电脑读卡器。", timeout=180)
    else:
        card = wait_for_card(
            "安装器最后一步会自动把 SD 卡安全弹出。\n  "
            "请把 SD 卡从电脑拔出，等 2 秒再插回读卡器（如果盘符还在就不用动）。",
            timeout=300,
        )
    if card is None:
        print("  [X] 没检测到 SD 卡，暂未写入 v5.41。")
        print("      重新插卡后运行 一键开始.bat --card-only 即可补写，不用重刷机身。")
        return False
    if not write_card(card, payload):
        print("      修好后运行 一键开始.bat --card-only 可以重试，不用重刷机身。")
        return False

    if safe_eject(card):
        print("  [OK] SD 卡已安全弹出：拔下插回相机，开机即可。")
    else:
        print("  [!] 请手动安全弹出 SD 卡（任务栏 U 盘图标 → 弹出），再插回相机。")
    bar = _paint("32;1", "=" * WIDTH)
    print()
    print(bar)
    print(_paint("32;1", center("全部完成！")))
    print(center("插回 SD 卡 → 相机开机，看到中文菜单和 v5.41 手感就是装好了"))
    print(_paint("2", center(f"总用时 {elapsed_text()}")))
    print(bar)
    _set_console_title("全部完成")
    return True


def run_unlock_only() -> bool:
    """只引导解锁工程模式（不刷机、不写卡）。"""
    _set_console_title("只解锁工程模式")
    title("只解锁工程模式（一次性，不刷机、不写卡）")
    print("  这个模式只检查并引导在相机上完成区域解锁，不运行安装器、不写 SD 卡。")
    print("  需要相机以服务模式开机（转盘 P 档，按住【回放 + AF/AE LOCK + 右方向键】开机）")
    print("  并用 USB 线直插电脑。")
    if not ensure_extracted():
        return False
    if not ensure_driver():
        print("  [X] 相机还没就绪，已退出。")
        return False
    return ensure_region_unlocked()


def run_card_only() -> bool:
    _set_console_title("只写 SD 卡")
    title(f"只写 SD 卡 · NOVA {CARD_VERSION}（以后升级 / 补写）")
    payload, problems = card_payload()
    if problems:
        print("\n  [X] 卡内文件检查未通过：")
        for e in problems:
            print("      - " + e)
        print("      请重新完整下载仓库。")
        return False
    print(f"  [OK] {CARD_VERSION} 卡内 {len(payload)} 个文件与校验清单一致。")
    print("  这个模式不需要连接相机、不需要运行安装器、不会碰机身固件。")
    card = wait_for_card("请把 SD 卡插入电脑读卡器。", timeout=180)
    if card is None:
        print("  [X] 没有 SD 卡，已退出。")
        return False
    if not write_card(card, payload):
        return False
    if safe_eject(card):
        print("  [OK] SD 卡已安全弹出：拔下插回相机，开机即可。")
    else:
        print("  [!] 请手动安全弹出 SD 卡，再插回相机。")
    _set_console_title("写卡完成")
    return True


def _card_nova_state(root: Path, payload: list) -> dict:
    """只读检查 SD 卡上现有 NOVA 文件：是否装过、旧版版本号、与 v5.41 的差异。"""
    state = {"has_nova": False, "manifest_version": "", "same": 0, "differ": [], "missing": []}
    try:
        for mark in ("GX80LDR.BIN", "NOVA13.BIN", "NOVA12.BIN"):
            if (root / mark).is_file():
                state["has_nova"] = True
                break
    except OSError:
        pass
    mf = root / "NOVA-MANIFEST.json"
    if mf.is_file():
        try:
            data = json.loads(mf.read_text(encoding="utf-8", errors="replace"))
            ver = data.get("version")
            if ver:
                state["manifest_version"] = str(ver)
        except Exception:
            pass
    for name, expected, _ in payload:
        p = root / name
        try:
            if not p.is_file():
                state["missing"].append(name)
            elif sha256_file(p) == expected:
                state["same"] += 1
            else:
                state["differ"].append(name)
        except OSError:
            state["differ"].append(name)
    return state


def _backup_card_files(root: Path, names: list, tag: str = "升级前旧版") -> Optional[Path]:
    """把即将被覆盖的旧版 NOVA 文件移到 NOVA-旧版备份/<时间>-<tag>/，不删除。"""
    existing = []
    for n in names:
        p = root / n
        try:
            if p.is_file():
                existing.append(p)
        except OSError:
            pass
    if not existing:
        return None
    bak = root / "NOVA-旧版备份" / (time.strftime("%Y%m%d-%H%M%S") + "-" + tag)
    try:
        bak.mkdir(parents=True, exist_ok=True)
        for p in existing:
            shutil.move(str(p), str(bak / p.name))
        return bak
    except OSError as e:
        print(f"  [!] 备份旧版文件失败（不影响更新）：{e}")
        return None


def run_update() -> bool:
    """已装过旧版 NOVA 的用户：只把 SD 卡上的固件文件更新到 v5.41（不刷机身、不连相机）。"""
    _set_console_title("一键更新固件")
    title(f"一键更新固件 · 升级到 NOVA {CARD_VERSION}")
    print("  适用于：相机已经装过旧版 NOVA，只想升级到最新固件。")
    print("  只替换 SD 卡上的固件文件：不刷机身、不连相机、不用管理员权限；")
    print("  照片、视频、你自己的 LUT 和 NOVA.CFG 设置都不动；")
    print("  旧版固件文件会先备份到卡内 NOVA-旧版备份\\，不删除。")
    print("  注意：机身固件必须已经是 v1.3，且之前用完整流程装过 NOVA；")
    print("        从没装过 NOVA（或机身还是 1.2）请改用 一键开始.bat。")
    payload, problems = card_payload()
    if problems:
        print("\n  [X] 卡内文件检查未通过：")
        for e in problems:
            print("      - " + e)
        print("      请重新完整下载仓库。")
        return False
    print(f"  [OK] {CARD_VERSION} 卡内 {len(payload)} 个文件与校验清单一致。")
    card = wait_for_card("请把相机里那张 SD 卡插入电脑读卡器（不要格式化）。", timeout=180)
    if card is None:
        print("  [X] 没有 SD 卡，已退出。")
        return False
    root = Path(card["drive"])
    st = _card_nova_state(root, payload)
    total_n = len(payload)
    if not st["differ"] and not st["missing"]:
        print(f"  [OK] 这张卡上已经是 {CARD_VERSION}，{total_n}/{total_n} 个文件全部一致，无需更新。")
        if safe_eject(card):
            print("  [OK] SD 卡已安全弹出：拔下插回相机即可。")
        else:
            print("  [!] 请手动安全弹出 SD 卡，再插回相机。")
        _set_console_title("已是最新")
        return True
    if st["has_nova"]:
        ver = st["manifest_version"]
        ver_txt = f"（版本 {ver}）" if ver else ""
        print(f"  [OK] 检测到卡上是旧版 NOVA{ver_txt}：{st['same']} 个文件一致，"
              f"{len(st['differ'])} 个需更新，{len(st['missing'])} 个需补写。")
        if st["differ"]:
            shown = "、".join(st["differ"][:8])
            more = " 等" if len(st["differ"]) > 8 else ""
            print(f"      需更新：{shown}{more}")
    else:
        print("  [!] 这张卡根目录没检测到 NOVA 文件（GX80LDR.BIN / NOVA13.BIN）。")
        print("      机身从没装过 NOVA 时，只写卡是不会生效的——请改用 一键开始.bat 完整安装。")
        print("      如果机身已装好 NOVA、只是换了张新卡，可以继续写卡。")
        if ask("  仍要继续把 v5.41 写入这张卡吗？输入 YES 继续，直接回车取消：").upper() != "YES":
            print("  已取消，没有写卡。")
            return False
    bak = _backup_card_files(root, st["differ"])
    if bak is not None:
        print(f"  旧版文件 {len(st['differ'])} 个已备份到 NOVA-旧版备份\\{bak.name}\\（未删除）")
    if not write_card(card, payload):
        return False
    if safe_eject(card):
        print("  [OK] SD 卡已安全弹出：拔下插回相机，开机即可。")
    else:
        print("  [!] 请手动安全弹出 SD 卡，再插回相机。")
    bar = _paint("32;1", "=" * WIDTH)
    print()
    print(bar)
    print(_paint("32;1", center(f"更新完成！已升级到 NOVA {CARD_VERSION}")))
    print(center("插回 SD 卡 → 相机开机即可，机身固件不用重刷"))
    print(center("如果开机还是旧版界面：确认插的是这张卡；从没装过 NOVA 请用 一键开始.bat"))
    print(_paint("2", center(f"总用时 {elapsed_text()}")))
    print(bar)
    _set_console_title("更新完成")
    return True


def show_logs() -> None:
    title("日志与反馈")
    print(f"  助手日志：{HELPER_LOG_DIR}")
    print(f"  安装器日志：{UPSTREAM_LOGS}")
    logs = []
    for d in (UPSTREAM_LOGS, HELPER_LOG_DIR):
        if d.is_dir():
            for p in d.glob("*.log"):
                if p.is_file():
                    logs.append(p)
    logs.sort(key=lambda p: p.stat().st_mtime, reverse=True)
    if logs:
        print("\n  最近 10 个日志（新 → 旧）：")
        for p in logs[:10]:
            stamp = time.strftime("%Y-%m-%d %H:%M", time.localtime(p.stat().st_mtime))
            where = "助手" if p.parent == HELPER_LOG_DIR else "安装器"
            print(f"    [{where}] {stamp}  {p.name}")
    else:
        print("\n  还没有日志（说明还没运行过安装）。")
    print("\n  出问题先看《小白操作指南.md》最后一节「常见报错对照表」。")
    if ask("\n  打开日志目录吗？（y/N）：").lower() == "y":
        target = logs[0].parent if logs else UPSTREAM_DATA
        try:
            target.mkdir(parents=True, exist_ok=True)
            os.startfile(str(target))
        except Exception as e:
            print(f"  打不开目录：{e}")


def install_flow() -> Optional[bool]:
    """完整流程入口。不是管理员时先弹一次 UAC 提权重启自己；返回 None 表示已交给新窗口。"""
    if is_admin():
        return run_all()
    print()
    print(_paint("33;1", "  需要一次管理员授权（Windows 装 WinUSB 驱动必需）"))
    print("  " + "-" * 56)
    print("  马上会弹出「用户账户控制」窗口，请在弹窗里点「是」。")
    print("  授权后助手会在新窗口里继续，本窗口随即关闭。", flush=True)
    if relaunch_elevated(["--install"]):
        print("  [OK] 已在新窗口以管理员身份继续。")
        return None
    print("  [X] 没有拿到管理员权限（UAC 被取消或失败）。")
    print("      请重新双击 一键开始.bat，并在弹窗里点「是」；")
    print("      或右键 一键开始.bat →「以管理员身份运行」。")
    return False


def menu() -> None:
    title("GX85 / GX80 / GX7MK2 · NOVA 中文安装助手（高级菜单）")
    while True:
        print("\n  请选择要做的事：")
        print("    1  开始完整安装 / 重装 / 卸载（默认一条龙，推荐）")
        print("    2  更新固件 / 只写 SD 卡（已装旧版升级到 v5.41，或补写；不连相机）")
        print("    3  只解锁工程模式（刷机前一次性，不刷机不写卡）")
        print("    4  查看排障日志")
        print("    0  退出")
        print()
        choice = ask("  输入编号回车：")
        try:
            if choice == "1":
                res = install_flow()
                if res is None:
                    print("  已交给管理员窗口继续，本窗口可以关闭。")
                    return
            elif choice == "2":
                run_card_only()
            elif choice == "3":
                run_unlock_only()
            elif choice == "4":
                show_logs()
            elif choice == "0":
                return
            else:
                print("  输入不对，请输入 0~4。")
                continue
        except SystemExit:
            return
        except Exception as e:
            print(f"  [X] 出了点问题：{e}")
            if HELPER_LOG_PATH:
                print(f"      日志：{HELPER_LOG_PATH}")
        pause("\n  按回车返回菜单...")


USAGE = """用法（一般直接双击 一键开始.bat 即可）：

  一键开始.bat              一键完整流程（推荐）：体检 → 装驱动 → 解锁工程模式 → 刷机身 → 写卡
  一键更新固件.bat          已装旧版 NOVA：只把 SD 卡上的固件文件更新到 v5.41（不刷机身、不连相机、不需管理员）
  一键开始.bat --update     同上（一键更新固件）
  一键开始.bat --card-only  只写 v5.41 到 SD 卡（升级 / 补写，不连相机、不需管理员）
  一键开始.bat --unlock     只解锁工程模式（刷机前一次性，不刷机不写卡）
  一键开始.bat --menu       高级菜单
  一键开始.bat --logs       查看日志目录
  一键开始.bat --help       显示本帮助

流程共 6 步、全程离线；解锁工程模式是刷机前提，只做一次；机身已刷好 NOVA 时自动跳过刷机身、直接写卡
（要重刷/卸载在提示处输入 I 打开安装器）；安装器到「最后一次重启」时按助手提示做一次冷启动。
中途出错或取消不会写卡，重新双击即可接着做。"""


def main() -> None:
    args = [a.lower() for a in sys.argv[1:]]
    if "--help" in args or "-h" in args:
        print(USAGE)
        return
    setup_logging()
    try:
        if "--menu" in args:
            menu()
        elif "--update" in args:
            run_update()
            pause()
        elif "--card-only" in args:
            run_card_only()
            pause()
        elif "--unlock" in args:
            run_unlock_only()
            pause()
        elif "--logs" in args:
            show_logs()
            pause()
        elif "--install" in args:
            run_all()
            pause()
        else:
            if install_flow() is not None:
                pause()
    except SystemExit:
        return
    except KeyboardInterrupt:
        print("\n已取消。已写入的文件不会损坏；需要时重新双击 一键开始.bat。")
        return
    except Exception as e:
        print(f"\n  [X] 出了点问题：{e}")
        print("      请截图本窗口，连同日志一起反馈；详细堆栈已写入日志。")
        if HELPER_LOG_PATH:
            print(f"      助手日志：{HELPER_LOG_PATH}")
        try:
            with open(str(HELPER_LOG_PATH or os.devnull), "a", encoding="utf-8") as f:
                f.write("\n" + traceback.format_exc())
        except Exception:
            pass
        pause()


if __name__ == "__main__":
    main()
