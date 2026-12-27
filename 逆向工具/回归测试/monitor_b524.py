"""Read-only live trace of b524 g9grain progress, NOVA task and HUD write counters."""
import sys, time, struct, csv
sys.path.insert(0, r'D:/19426/MyDocuments/deepseek-harness/default-workspace')
import nova_usb_diag as d
out=open(r'D:/19426/MyDocuments/deepseek-harness/default-workspace/analysis_hud/b524_trace.csv','w',newline='')
w=csv.writer(out)
w.writerow(['t','ms','calls','processed','last_ticks','sessions','cfgkey','progress','seq','p_lo','p_hi','presents','composed','task_writes','hook_us_last','swaps','lock_fail','front_mismatch','packed'])
u=None; r=None
def rd(a,n): return bytes(r.read(a,n))
def reconnect():
    global u,r
    try:
        if u is not None: u.close()
    except Exception: pass
    u=None; r=None
    for _ in range(30):
        try:
            u=d.LibUSB(); u.open(d.VID,d.SERVICE_PID); r=d.Reader(u); return True
        except Exception:
            try:
                if u is not None:u.close()
            except Exception: pass
            u=None;r=None;time.sleep(.1)
    return False
t0=time.monotonic(); end=t0+300; last=None; reconnect()
try:
    while time.monotonic()<end:
        if r is None and not reconnect(): time.sleep(.2); continue
        r.pages.clear()
        try:
            st=struct.unpack('<9I',rd(0x008eaa28,36))
            p,seq=struct.unpack('<II',rd(0x008ec400,8))
            plo,phi=struct.unpack('<ii',rd(0x008ec450,8))
            hs=struct.unpack('<19I',rd(0x008ef4ac,76))
            swaps=hs[1]; lf=hs[17]; fm=hs[18]
            packed=struct.unpack('<I',rd(0x008ec40c,4))[0]
        except Exception as e:
            print(f'{time.monotonic()-t0:7.2f}s USB retry {str(e)[:45]}',flush=True)
            r=None; time.sleep(.05); continue
        rec=(st[0],st[1],st[5],st[6],st[7],p,seq,plo,phi,hs[0],hs[2],hs[6],hs[8],swaps,lf,fm,packed)
        if rec!=last:
            now=time.monotonic()-t0
            w.writerow([f'{time.time():.3f}',f'{now:.3f}',*rec]);out.flush()
            if last is None or rec[0:9]!=last[0:9] or rec[9]!=last[9] or rec[10]!=last[10] or rec[11]!=last[11] or rec[8]!=last[8]:
                print(f'{now:7.2f}s calls={st[0]} ok={st[1]} last={st[5]}ms prog={p} seq={seq} raw={plo}-{phi} presents={hs[0]} comp={hs[2]} writes={hs[6]} hookus={hs[8]} swaps={swaps} LF={lf} FM={fm}',flush=True)
            last=rec
        time.sleep(.05)
finally:
    out.close(); print('monitor end',flush=True)
