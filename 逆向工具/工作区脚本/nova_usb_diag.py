#!/usr/bin/env python3
"""nova_usb_diag.py -- read NOVA / camera live state over the GX85 service USB interface.

Read-only.  Connects to the Panasonic service interface 04da:2370 (vendor interface,
bulk OUT 0x01 / bulk IN 0x82, command 0x5c = absolute 1 KiB RAM read), then decodes
NOVA's diagnostics (c24_fix_dbg, fhd_fix_dbg, c24_fix_path, vq_dbg, vq_trace,
nova_boot) and the v1.3 camera state bytes (UI screen, recording flags, recording
quality id, menu quality id).

Requirements
  * GX85 / GX80 running NOVA v1.3 (symbol file must match the firmware on the card).
  * Camera USB service interface 04da:2370 visible.  On a stock camera hold
    PLAYBACK + AF/AE LOCK + RIGHT while switching on; after the region unlock it is
    normally visible on every power-on.
  * Windows: the 04da:2370 interface needs WinUSB (Zadig), as for NOVA-Installer.
  * libusb-1.0 (the NOVA-Installer engine carries one; set GX80_LIBUSB to override).

Usage
  python nova_usb_diag.py --list
  python nova_usb_diag.py --sym nova_payload.sym --once
  python nova_usb_diag.py --sym nova_payload.sym --watch 0.25
  python nova_usb_diag.py --sym nova_payload.sym --read 0x00899ac4 32

The --watch mode prints a line only when one of the watched fields changes.  Use it
while recording / stopping / pressing PLAY to see whether the PANA fixer ran.
"""
from __future__ import annotations

import argparse
import ctypes as C
import ctypes.util
import os
import re
import sys
import time
from pathlib import Path

VID = 0x04DA
SERVICE_PID = 0x2370
SERVICE = 0x80000000

# --------------------------------------------------------------------------- libusb
U8, U16 = C.c_uint8, C.c_uint16


class Device(C.Structure):
    _fields_ = [
        ("length", U8), ("type", U8), ("usb", U16), ("cls", U8), ("sub", U8),
        ("protocol", U8), ("packet0", U8), ("vid", U16), ("pid", U16),
        ("release", U16), ("manufacturer", U8), ("product", U8),
        ("serial", U8), ("configurations", U8),
    ]


class Endpoint(C.Structure):
    _fields_ = [
        ("length", U8), ("type", U8), ("address", U8), ("attributes", U8),
        ("packet", U16), ("interval", U8), ("refresh", U8), ("synch", U8),
        ("extra", C.c_void_p), ("extra_length", C.c_int),
    ]


class Alternate(C.Structure):
    _fields_ = [
        ("length", U8), ("type", U8), ("number", U8), ("alternate", U8),
        ("count", U8), ("cls", U8), ("sub", U8), ("protocol", U8),
        ("string", U8), ("endpoint", C.POINTER(Endpoint)),
        ("extra", C.c_void_p), ("extra_length", C.c_int),
    ]


class Interface(C.Structure):
    _fields_ = [("alternate", C.POINTER(Alternate)), ("count", C.c_int)]


class Configuration(C.Structure):
    _fields_ = [
        ("length", U8), ("type", U8), ("total", U16), ("count", U8),
        ("value", U8), ("string", U8), ("attributes", U8), ("power", U8),
        ("interface", C.POINTER(Interface)), ("extra", C.c_void_p),
        ("extra_length", C.c_int),
    ]


def _libusb_candidates():
    env = os.environ.get("GX80_LIBUSB")
    if env:
        yield Path(env)
    here = Path(__file__).resolve().parent
    for p in (here / "libusb-1.0.dll", here / "libusb-1.0.dylib",
              Path(r"D:\19426\桌面\gx85\NOVA-Installer\engine\libusb\libusb-1.0.dll"),
              Path(r"C:\Program Files\NOVA-Installer\engine\libusb\libusb-1.0.dll")):
        yield p
    for name in ("usb-1.0", "libusb-1.0"):
        try:
            p = ctypes.util.find_library(name)
            if p:
                yield Path(p)
        except Exception:
            pass
    for name in ("libusb-1.0.so.0", "libusb-1.0.dll", "libusb-1.0.dylib"):
        yield Path(name)


def load_libusb():
    errors = []
    for p in _libusb_candidates():
        try:
            return C.CDLL(str(p))
        except OSError as e:
            errors.append(f"{p}: {e}")
    raise RuntimeError("libusb-1.0 not found; set GX80_LIBUSB to libusb-1.0.dll. Tried:\n  " +
                       "\n  ".join(errors[-5:]))


class LibUSB:
    def __init__(self):
        self.lib = load_libusb()
        self.ctx = C.c_void_p()
        self.handle = C.c_void_p()
        self.devices = C.POINTER(C.c_void_p)()
        self.claimed = False
        self._devlist_n = 0

    def fn(self, name, restype, argtypes):
        f = getattr(self.lib, name)
        f.restype = restype
        f.argtypes = argtypes
        return f

    def check(self, label, rc):
        if rc < 0:
            hints = {-3: "access denied (close other camera software / check WinUSB driver)",
                     -4: "camera disconnected or asleep",
                     -6: "another program is using the interface",
                     -7: "USB timeout"}
            raise RuntimeError(f"{label}: libusb {rc} ({hints.get(rc, 'error')})")
        return rc

    def enumerate(self):
        self.check("libusb_init", self.fn("libusb_init", C.c_int,
                                           [C.POINTER(C.c_void_p)])(C.byref(self.ctx)))
        self._devlist_n = self.check(
            "libusb_get_device_list",
            self.fn("libusb_get_device_list", C.c_ssize_t,
                    [C.c_void_p, C.POINTER(C.POINTER(C.c_void_p))])(
                self.ctx, C.byref(self.devices)))
        get = self.fn("libusb_get_device_descriptor", C.c_int,
                      [C.c_void_p, C.POINTER(Device)])
        out = []
        for i in range(self._devlist_n):
            d = Device()
            if get(self.devices[i], C.byref(d)) == 0:
                out.append((self.devices[i], d.vid, d.pid))
        return out

    def open(self, vid, pid, verbose=False):
        devs = self.enumerate()
        match = [(dev, v, p) for dev, v, p in devs if (v, p) == (vid, pid)]
        if not match:
            pans = sorted({(v, p) for _, v, p in devs if v == vid})
            raise RuntimeError(
                f"device {vid:04x}:{pid:04x} not found"
                + (f" (Panasonic devices present: {', '.join(f'{v:04x}:{p:04x}' for v, p in pans)})" if pans else ""))
        if len(match) != 1:
            raise RuntimeError(f"expected exactly one {vid:04x}:{pid:04x}, found {len(match)}")
        device, _, _ = match[0]
        cfg = C.POINTER(Configuration)()
        self.check("libusb_get_config_descriptor",
                   self.fn("libusb_get_config_descriptor", C.c_int,
                           [C.c_void_p, U8, C.POINTER(C.POINTER(Configuration))])(
                       device, 0, C.byref(cfg)))
        try:
            c = cfg.contents
            if (c.count, c.interface[0].count) != (1, 1):
                raise RuntimeError("unsupported USB configuration")
            a = c.interface[0].alternate[0]
            if verbose:
                print(f"interface {a.number}/{a.alternate} class={a.cls:02x} sub={a.sub:02x} protocol={a.protocol:02x}")
                for i in range(a.count):
                    e = a.endpoint[i]
                    print(f"  endpoint 0x{e.address:02x} type={e.attributes & 3} packet={e.packet}")
        finally:
            self.fn("libusb_free_config_descriptor", None,
                    [C.POINTER(Configuration)])(cfg)
        self.check("libusb_open",
                   self.fn("libusb_open", C.c_int,
                           [C.c_void_p, C.POINTER(C.c_void_p)])(device, C.byref(self.handle)))
        self.check("libusb_claim_interface",
                   self.fn("libusb_claim_interface", C.c_int,
                           [C.c_void_p, C.c_int])(self.handle, 0))
        self.claimed = True

    def prepare(self, index):
        rc = self.check("control transfer",
                        self.fn("libusb_control_transfer", C.c_int,
                                [C.c_void_p, U8, U8, U16, U16, C.c_void_p, U16, C.c_uint])(
                            self.handle, 0x40, 0, 0, index, None, 0, 1500))
        if rc != 0:
            raise RuntimeError(f"unexpected control reply length {rc}")

    def bulk(self, endpoint, data, size):
        buf = (U8 * size)()
        if data is not None:
            buf[:] = data
        actual = C.c_int()
        self.check("bulk transfer",
                   self.fn("libusb_bulk_transfer", C.c_int,
                           [C.c_void_p, U8, C.c_void_p, C.c_int, C.POINTER(C.c_int), C.c_uint])(
                       self.handle, endpoint, buf, size, C.byref(actual), 1500))
        if actual.value != size:
            raise RuntimeError(f"short bulk transfer: {actual.value}/{size}")
        return bytes(buf)

    def exchange(self, request, response_type, response_size, delay=0.05):
        self.prepare(0)
        self.bulk(0x01, request, len(request))
        time.sleep(delay)
        self.prepare(1)
        if self.bulk(0x82, None, 1) != bytes([response_type]):
            raise RuntimeError("unexpected service response type")
        self.prepare(1)
        return self.bulk(0x82, None, response_size)

    def close(self):
        if self.handle:
            if self.claimed:
                self.fn("libusb_release_interface", C.c_int,
                        [C.c_void_p, C.c_int])(self.handle, 0)
            self.fn("libusb_close", None, [C.c_void_p])(self.handle)
        if self.devices and self._devlist_n:
            self.fn("libusb_free_device_list", None,
                    [C.POINTER(C.c_void_p), C.c_int])(self.devices, 1)
        if self.ctx:
            self.fn("libusb_exit", None, [C.c_void_p])(self.ctx)


def checksum(data: bytes) -> int:
    return sum(data[1:-2]) & 0xFF


def read_packet(address: int) -> bytes:
    if address & 1023 or not 0 <= address < 0xFFFFFC00:
        raise ValueError(f"address {address:#x} must be 1 KiB aligned")
    p = bytearray(1030)
    p[:4] = b"\x01\0\xff\x5c"
    C.c_uint32.from_buffer(p, 4).value = address
    C.c_uint32.from_buffer(p, 8).value = address + 1024
    p[-2] = checksum(p)
    return bytes(p)


def check_reply(data: bytes) -> bytes:
    if len(data) != 1030:
        raise ValueError(f"short reply: {len(data)}")
    if data[:4] != b"\x01\0\xff\x05":
        raise ValueError(f"unexpected reply header: {data[:4].hex()}")
    if data[-1] != 0 or data[-2] != checksum(data):
        raise ValueError("reply checksum/terminator mismatch")
    return data[4:-2]


class Reader:
    def __init__(self, usb):
        self.usb = usb
        self.pages = {}

    def page(self, cam_addr):
        page = (SERVICE + cam_addr) & ~0x3FF
        if page not in self.pages:
            self.pages[page] = check_reply(self.usb.exchange(read_packet(page), 1, 1030, 0.05))
        return self.pages[page]

    def read(self, cam_addr, n):
        out = bytearray()
        pos = cam_addr
        while n > 0:
            base = (SERVICE + pos) & ~0x3FF
            off = (SERVICE + pos) & 0x3FF
            d = self.page(pos)
            take = min(n, 1024 - off)
            out += d[off:off + take]
            pos += take
            n -= take
        return bytes(out)

    def u32(self, a): return int.from_bytes(self.read(a, 4), "little")
    def i32(self, a): return int.from_bytes(self.read(a, 4), "little", signed=True)
    def u16(self, a): return int.from_bytes(self.read(a, 2), "little")
    def u8(self, a): return self.read(a, 1)[0]
    def cstr(self, a, n):
        return self.read(a, n).split(b"\0", 1)[0].decode("utf-8", "replace")


# --------------------------------------------------------------------------- symbols
def load_sym(path):
    sym = {}
    for line in open(path, encoding="utf-8", errors="replace"):
        m = re.match(r"^([0-9a-fA-F]+)\s+\S\s+(\S+)\s*$", line.strip())
        if m:
            sym[m.group(2)] = int(m.group(1), 16)
    return sym


def default_sym():
    here = Path(__file__).resolve().parent
    for p in (here / "nova_payload.sym", here / "nova_payload-b357.sym",
              Path(r"D:\19426\桌面\NOVA_CN-main\out\cn\cam13\nova_payload.sym")):
        if p.exists():
            return p
    return None


FIX_FIELDS = ["last_id", "r-1", "r0", "r1", "r-2", "r2", "final", "attempts"]
FIX_RC = {1: "fixed", 2: "already consumer", 0: "not ours", 4: "not our clip", -1: "bad folder suffix",
          -2: "open failed", -3: "no PANA tag", -4: "no PANA box", -5: "write open failed",
          -6: "write failed", -7: "buffer/too big"}
STAGE = {0: "NONE", 1: "ENTRY", 2: "WAIT", 3: "INIT", 4: "RUNNING", 5: "READY", 8: "SKIPPED", 9: "SAFE", 10: "WRONGFW"}
QID = {0x2a: "60p 200M", 0x2d: "30p 200M", 0x34: "24p 200M", 0x2b: "60p 100M",
       0x2e: "30p 100M", 0x35: "24p 100M", 0x2c: "60p 50M", 0x2f: "30p 50M"}

# GX80/GX85 v1.3 camera state addresses (from the relocated source tree)
UI_APP = 0x01d6dbd4
UI_SCREEN = 0x01d6dba0
ST_S2 = 0x01f5d0c8
S_BASE = 0x01f600c8


def snapshot(reader, sym):
    s = {}
    for name, size in (("c24_fix_dbg", 32), ("fhd_fix_dbg", 24), ("vq_dbg", 32), ("vq_trace", 32),
                       ("c24_fixed", 40), ("c24_fix_path", 40), ("nova_boot", 52)):
        if name in sym:
            s[name] = reader.read(sym[name], size)
    if "c24_fix_off" in sym:
        s["c24_fix_off"] = reader.i32(sym["c24_fix_off"])
    if "vq_want" in sym:
        s["vq_want"] = reader.u8(sym["vq_want"])
    if "vq_trace_tick.last" in sym:
        s["vq_tt_last"] = reader.u32(sym["vq_trace_tick.last"])
    if "vq_trace_tick.pend" in sym:
        s["vq_tt_pend"] = reader.u32(sym["vq_trace_tick.pend"])
    s["ui_app"] = reader.u32(UI_APP)
    s["ui_screen"] = reader.u16(UI_SCREEN)
    s["rec_3d1"] = reader.u8(ST_S2 + 0x3d1)
    s["rec_8f7"] = reader.u8(ST_S2 + 0x8f7)
    s["rec_qid"] = reader.u8(ST_S2 + 0x8f5)
    s["menu_qid"] = reader.u8(S_BASE + 0x1db)
    s["rec_format"] = reader.u8(S_BASE + 0x15c)
    s["mode"] = reader.u8(ST_S2 + 0x348)
    return s


def i32s(b): return [int.from_bytes(b[i:i + 4], "little", signed=True) for i in range(0, len(b), 4)]
def u32s(b): return [int.from_bytes(b[i:i + 4], "little") for i in range(0, len(b), 4)]
def cstr(b): return b.split(b"\0", 1)[0].decode("utf-8", "replace")


def fmt_snapshot(s):
    lines = []
    fix = i32s(s.get("c24_fix_dbg", b"\0" * 32))
    lines.append("c24_fix_dbg: " + " ".join(
        f"{n}={v}" + (f"({FIX_RC.get(v, '')})" if FIX_RC.get(v) else "") for n, v in zip(FIX_FIELDS, fix)))
    lines.append(f"c24_fix_path={cstr(s.get('c24_fix_path', b''))!r}  c24_fixed={cstr(s.get('c24_fixed', b''))!r}")
    lines.append(f"c24_fix_off={s.get('c24_fix_off')}  fhd_fix_dbg={i32s(s.get('fhd_fix_dbg', bytes(24)))}")
    vq = i32s(s.get("vq_dbg", b"\0" * 32))
    lines.append(f"vq_dbg={vq}  qv_flags={vq[6]:#x}  qv_on={bool(vq[6] & 1)}")
    lines.append(f"vq_trace={u32s(s.get('vq_trace', bytes(32)))}  vq_want={s.get('vq_want')!r}"
                 + (f" ({QID.get(s.get('vq_want'), '?')})" if s.get('vq_want') in QID else ""))
    if "nova_boot" in s:
        nb = u32s(s["nova_boot"])
        lines.append(f"nova_boot: stage={nb[1]} ({STAGE.get(nb[1], '?')})  polls={nb[8]}  why={nb[9]:#x}  skipped={nb[10]}  safe={nb[11]}")
    lines.append(f"camera: ui_app={s['ui_app']} ui_screen={s['ui_screen']:#06x} rec_flags=({s['rec_3d1']},{s['rec_8f7']})"
                 f" rec_qid={s['rec_qid']:#04x} menu_qid={s['menu_qid']:#04x} rec_format={s['rec_format']} mode={s['mode']:#04x}")
    if s['rec_qid'] in QID or s['menu_qid'] in QID:
        lines.append(f"quality: rec={QID.get(s['rec_qid'], '?')}  menu={QID.get(s['menu_qid'], '?')}")
    return "\n".join(lines)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--sym", help="nova_payload.sym matching the firmware on the card")
    ap.add_argument("--list", action="store_true", help="enumerate Panasonic USB devices and exit")
    ap.add_argument("--once", action="store_true", help="read and print one snapshot (default)")
    ap.add_argument("--watch", type=float, metavar="SEC", help="poll every SEC seconds; print changes only")
    ap.add_argument("--read", nargs=2, metavar=("ADDR", "LEN"), help="raw read of camera RAM (read-only)")
    args = ap.parse_args()

    usb = LibUSB()
    try:
        if args.list:
            devs = usb.enumerate()
            pans = [(v, p) for _, v, p in devs if v == VID]
            if not pans:
                print("no Panasonic USB device (04da:xxxx) connected")
            else:
                for v, p in sorted(set(pans)):
                    print(f"{v:04x}:{p:04x}" + ("  <-- service interface" if p == SERVICE_PID else ""))
            return 0
        usb.open(VID, SERVICE_PID)
        print("connected 04da:2370")
        if args.read:
            r = Reader(usb)
            addr, n = int(args.read[0], 0), int(args.read[1], 0)
            data = r.read(addr, n)
            for off in range(0, len(data), 16):
                c = data[off:off + 16]
                asc = "".join(chr(x) if 32 <= x < 127 else "." for x in c)
                print(f"{addr + off:08x}  {c.hex(' '):<47}  {asc}")
            return 0

        sym_path = Path(args.sym) if args.sym else default_sym()
        if not sym_path or not sym_path.exists():
            print("no symbol file (pass --sym nova_payload.sym)", file=sys.stderr)
            return 2
        sym = load_sym(sym_path)
        missing = [n for n in ("c24_fix_dbg", "fhd_fix_dbg", "c24_fix_off", "c24_fixed", "c24_fix_path",
                               "vq_dbg", "vq_trace", "vq_want", "nova_boot") if n not in sym]
        if missing:
            print(f"warning: symbol file lacks: {', '.join(missing)}", file=sys.stderr)
        reader = Reader(usb)
        if args.watch:
            last = None
            print(f"watching every {args.watch:g}s (Ctrl+C to stop); recording -> stop -> PLAY now")
            while True:
                reader.pages.clear()                 # re-read RAM each poll (pages are a per-snapshot cache)
                cur = snapshot(reader, sym)
                key = tuple(sorted((k, v if not isinstance(v, bytes) else v.hex()) for k, v in cur.items()))
                if key != last:
                    print(time.strftime("%H:%M:%S"), fmt_snapshot(cur))
                    last = key
                time.sleep(args.watch)
        else:
            print("symbols:", sym_path)
            print(fmt_snapshot(snapshot(reader, sym)))
        return 0
    except KeyboardInterrupt:
        return 0
    except Exception as e:
        print(f"error: {e}", file=sys.stderr)
        if not args.list:
            print("\nCamera not found? Check: camera ON, USB cable connected; the service interface is 04da:2370.\n"
                  "On a stock camera: power off, hold PLAYBACK + AF/AE LOCK + RIGHT while powering on.\n"
                  "Windows: bind WinUSB to 04DA:2370 with Zadig (as NOVA-Installer requires).\n"
                  "Close other camera programs and try again.", file=sys.stderr)
        return 1
    finally:
        usb.close()


if __name__ == "__main__":
    raise SystemExit(main())
