"""Repair hidden-quality MP4 playback marks for the PANA v3 marker.

The 2026-12-19 clips carry `02 'A?' 00 1e 00 03 00 32 <rate>` in moov/udta/PANA
(header 0x49).  The old firmware parser only accepted `1e 00 00 00`.
This offline helper rewrites only the PANA header byte, tag and (for 24.00p) rate byte.
It never touches the media payload.  Use --dry to inspect only.
"""
import argparse
from pathlib import Path


def locate(data):
    i = data.find(b"PANA")
    if i < 4:
        return None
    box = i - 4
    payload = i + 4
    if box + 8 > len(data) or int.from_bytes(data[box:box + 4], "big") < 8:
        return None
    b = data[payload:payload + 6144]
    for j in range(0, len(b) - 10):
        L = b[j]
        if not 1 <= L <= 3:
            continue
        ok = True
        for k in range(1, 4):
            c = b[j + k]
            if k <= L:
                ok = ok and (65 <= c <= 90 or 48 <= c <= 57)
            else:
                ok = ok and c == 0
        if ok and b[j + 4] == 0x1E and b[j + 5] == 0 and b[j + 7] == 0 and b[j + 6] in (0, 3):
            return {"box": box, "payload": payload, "hdr": b[0], "tag_at": payload + j,
                    "tag": b[j:j + 4], "marker": b[j + 4:j + 8], "tow": b[j + 8:j + 10],
                    "rate_at": payload + j + 9, "rate": b[j + 9]}
    return None


def plan(m):
    raw, rate = m["hdr"], m["rate"]
    is_pro = raw in (0x47, 0x4A, 0x49) or (m["tag"][0] == 2 and m["tag"][1] == ord("A"))
    if not is_pro:
        return None, "already consumer"
    hi = rate >> 4
    if hi >= 5:
        tag = bytes([3]) + b"M60"
    elif hi in (3, 4):
        tag = bytes([3]) + b"FHD"
    elif hi in (1, 2):
        tag = bytes([3]) + b"M24"
    else:
        raise ValueError(f"unknown rate class 0x{rate:02x}")
    target_h = 0x44 if raw == 0x47 else 0x48
    target_r = ((rate & 0x0F) | 0x10) if hi == 2 else rate
    return {"hdr": target_h, "tag": tag, "rate": target_r}, "repair"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("files", nargs="+")
    ap.add_argument("--dry", action="store_true")
    args = ap.parse_args()
    nchanged = 0
    for fn in args.files:
        p = Path(fn)
        with p.open("rb") as f:
            data = f.read(8 * 1024 * 1024)
        m = locate(data)
        if not m:
            print(p.name, "NO PANA v0/v3 rate marker")
            continue
        target, why = plan(m)
        print(p.name, "hdr", hex(m["hdr"]), "tag", m["tag"].hex(" "), "marker", m["marker"].hex(" "),
              "tow", m["tow"].hex(" "), "rate", hex(m["rate"]), why, end="")
        if target is None:
            print()
            continue
        print(" -> hdr", hex(target["hdr"]), "tag", target["tag"].hex(" "), "rate", hex(target["rate"]))
        if args.dry:
            continue
        with p.open("r+b") as f:
            if m["hdr"] != target["hdr"]:
                f.seek(m["payload"]); f.write(bytes([target["hdr"]]))
            if m["tag"] != target["tag"]:
                f.seek(m["tag_at"]); f.write(target["tag"])
            if m["rate"] != target["rate"]:
                f.seek(m["rate_at"]); f.write(bytes([target["rate"]]))
        with p.open("rb") as f:
            nd = f.read(8 * 1024 * 1024)
        mm = locate(nd)
        ok = mm and mm["hdr"] == target["hdr"] and mm["tag"] == target["tag"] and mm["rate"] == target["rate"]
        print("   readback", "OK" if ok else "MISMATCH", "header", hex(mm["hdr"]) if mm else None)
        if not ok:
            raise SystemExit("readback failed")
        nchanged += 1
    print("repaired", nchanged)


if __name__ == "__main__":
    main()
