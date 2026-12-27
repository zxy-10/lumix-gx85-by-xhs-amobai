#!/usr/bin/env python3
"""nova_usb_rw.py -- read/patch the camera's hidden-quality record-type table over USB.

This is an *experimental* diagnostic companion to nova_usb_diag.py.  It uses the
GX85/GX80 service interface 04da:2370 (read 0x5c, halfword read/write 0x9b/0x9c).

Quality table (v1.3, from the earlier NOVA research):
  base 0x01d790ec, 32 bytes/row, row+0 = id, row+0x1c = record type (1 = menu /
  listed quality, 2 = hidden).  The latest clip's media DB tail is written empty
  when the camera treats the recording as an unknown hidden row; a type of 1 may
  make the camera write a complete record.  This script lets us test that live:
      --table                 read and print the table (read-only)
      --watch-type ID         poll the type byte of ID
      --set-type ID 1         write type (needs --apply)
      --set-type ID 1 --apply
      --set-type ID 2 --apply restore the hidden row type
  Use only while a hidden quality is selected (e.g. 0x2c = FHD 60p 50M).
"""
from __future__ import annotations

import argparse
import sys
import time
from pathlib import Path

from nova_usb_diag import LibUSB, Reader

SERVICE = 0x80000000
QTABLE = 0x01D790EC
ROW = 32
TYPE_OFF = 0x1C
ACK = bytes.fromhex("0800ff01000000000000000000000000")


def word_packet(addr: int, value: int | None = None) -> bytes:
    p = bytearray(16)
    p[0] = 8
    p[2] = 0xFF
    p[3] = 0x9B if value is None else 0x9C
    p[4:8] = addr.to_bytes(4, "little")
    if value is not None:
        p[8:10] = (value & 0xFFFF).to_bytes(2, "little")
    p[14] = sum(p[1:14]) & 0xFF
    return bytes(p)


def exchange_word(usb, addr: int, value: int | None = None) -> int:
    usb.prepare(0)
    usb.bulk(0x01, word_packet(addr, value), 16)
    time.sleep(0.08)
    usb.prepare(1)
    if usb.bulk(0x82, None, 1) != b"\x08":
        raise RuntimeError("unexpected word response type")
    usb.prepare(1)
    r = usb.bulk(0x82, None, 16)
    if value is None:
        if r[:4] != b"\x08\x00\xff\x36":
            raise RuntimeError(f"unexpected word reply: {r.hex()}")
        return int.from_bytes(r[4:6], "little")
    if r != ACK:
        raise RuntimeError(f"write not acknowledged: {r.hex()}")
    return value & 0xFFFF


def read_table(usb):
    r = Reader(usb)
    data = r.read(QTABLE, 32 * ROW)
    rows = []
    for i in range(32):
        row = data[i * ROW:(i + 1) * ROW]
        rows.append((i, int.from_bytes(row[0:2], "little"), row[0x1C], row[0x08], row[0x0C],
                     int.from_bytes(row[0x14:0x18], "little"), row[0x18]))
    return rows


def find_row(rows, ident):
    hits = [x for x in rows if x[1] == ident]
    if len(hits) != 1:
        raise RuntimeError(f"id {ident:#x} found {len(hits)} times in the table")
    return hits[0]


def show_table(rows):
    print("row  addr        id   type enc fps  mbps audio")
    for i, ident, typ, enc, fps, mbps, audio in rows:
        if ident == 0 and all(x == 0 for x in rows[i][3:]):
            break
        print(f"{i:2d}  {QTABLE + i * ROW:08x}  {ident:#04x}  {typ:4d}  {enc:3d} {fps:3d}  {mbps:4d}  {audio:3d}")


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--apply", action="store_true", help="actually write the type byte (otherwise dry run)")
    ap.add_argument("--table", action="store_true", help="read and print the quality table")
    ap.add_argument("--watch-type", type=lambda s: int(s, 0), metavar="ID", help="poll the type byte of ID")
    ap.add_argument("--set-type", nargs=2, type=lambda s: int(s, 0), metavar=("ID", "TYPE"), help="set the record type")
    args = ap.parse_args()

    usb = LibUSB()
    try:
        usb.open(0x04DA, 0x2370)
        if args.watch_type is not None:
            ident = args.watch_type
            last = None
            print(f"watching type of id {ident:#x}; Ctrl+C to stop")
            while True:
                rows = read_table(usb)
                row = find_row(rows, ident)
                cur = (row[2],)
                if cur != last:
                    print(time.strftime("%H:%M:%S"), f"id={ident:#x} row={row[0]} type={row[2]}")
                    last = cur
                time.sleep(0.25)
        rows = read_table(usb)
        if args.table or args.set_type is None:
            show_table(rows)
        if args.set_type is not None:
            ident, want = args.set_type
            row = find_row(rows, ident)
            addr = QTABLE + row[0] * ROW + TYPE_OFF
            cur_word = int.from_bytes(Reader(usb).read(addr, 2), "little")
            print(f"id={ident:#x} row={row[0]} addr={addr:#010x} current type={cur_word & 0xff} want={want}")
            if want not in (0, 1, 2):
                print("type must be 0, 1 or 2", file=sys.stderr)
                return 2
            new_word = (cur_word & 0xFF00) | (want & 0xFF)
            if not args.apply:
                print("dry run: pass --apply to write")
                return 0
            exchange_word(usb, SERVICE + addr, new_word)
            time.sleep(0.1)
            back = int.from_bytes(Reader(usb).read(addr, 2), "little") & 0xff
            print(f"readback type={back} {'OK' if back == want else 'MISMATCH'}")
            return 0 if back == want else 1
        return 0
    except KeyboardInterrupt:
        return 0
    except Exception as e:
        print(f"error: {e}", file=sys.stderr)
        return 1
    finally:
        usb.close()


if __name__ == "__main__":
    raise SystemExit(main())
