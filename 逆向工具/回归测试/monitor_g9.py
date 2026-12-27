"""Read-only live sampler for the installed b515 g9grain counters (04da:2370)."""
import sys, time, struct, csv
sys.path.insert(0, r'D:/19426/MyDocuments/deepseek-harness/default-workspace')
import nova_usb_diag as d
out = open(r'D:/19426/MyDocuments/deepseek-harness/default-workspace/analysis_hud/g9_live_samples.csv', 'w', newline='')
w = csv.writer(out)
w.writerow(['t','ms','calls','processed','hold','nonrough','skip','last_ticks','sessions','cfgkey','seed','progress','seq','packed','size','glow','hal','stamp'])
u = None; r = None
def rd(a, n):
    return bytes(r.read(a, n))
t0 = time.monotonic(); last = None; end = t0 + 300
def reconnect():
    global u, r
    try:
        if u is not None: u.close()
    except Exception:
        pass
    u = None; r = None
    for _ in range(20):
        try:
            u=d.LibUSB(); u.open(d.VID,d.SERVICE_PID); r=d.Reader(u); return True
        except Exception:
            try:
                if u is not None: u.close()
            except Exception: pass
            u=None; r=None; time.sleep(0.1)
    return False
reconnect()
try:
    while time.monotonic() < end:
        if r is None and not reconnect():
            time.sleep(0.25); continue
        r.pages.clear()                         # camera RAM is live: never reuse the previous 1 KiB page
        try:
            st = struct.unpack('<9I', rd(0x008eace8, 36))
            prog, seq = struct.unpack('<Ii', rd(0x008ec6c0, 8))
            packed = struct.unpack('<I', rd(0x008ec6cc,4))[0]
            vals = struct.unpack('<iiiii', rd(0x0088aa88,4) + rd(0x008ec6b4,4) + rd(0x0088aa9c,4) + rd(0x008ec6b8,4) + rd(0x008ec6bc,4))
            size, glow, chroma, stamp, hal = vals
        except Exception as e:
            print(f'{time.monotonic()-t0:7.2f}s USB retry: {str(e)[:70]}', flush=True)
            try:
                if u is not None: u.close()
            except Exception: pass
            u=None; r=None; time.sleep(0.15); continue
        rec = (*st, prog, seq, packed, size, glow, hal, stamp)
        if rec != last:
            now=time.monotonic()-t0
            w.writerow([f'{time.time():.3f}',f'{now:.3f}',*rec]); out.flush()
            print(f'{now:8.3f}s calls={st[0]} ok={st[1]} last={st[5]}ms sessions={st[6]} cfg={st[7]:#x} prog={prog} seq={seq} size={size} glow={glow} stamp={stamp} hal={hal}', flush=True)
            last=rec
        time.sleep(0.10)
finally:
    out.close(); print('monitor end', flush=True)
