"""Read-only b525 trace: raw progress, HUD hidden reason, present/compose/task writes."""
import sys, time, struct, csv
sys.path.insert(0, r'D:/19426/MyDocuments/deepseek-harness/default-workspace')
import nova_usb_diag as d
out=open(r'D:/19426/MyDocuments/deepseek-harness/default-workspace/analysis_hud/b526_trace.csv','w',newline='')
w=csv.writer(out)
w.writerow(['t','ms','calls','processed','last_ticks','sessions','progress','seq','p_lo','p_hi','presents','composed','skip_hidden','task_writes','yields','hidden','swaps','lockfail','frontmis','ovl_draws'])
u=None; r=None
def rd(a,n): return bytes(r.read(a,n))
def reconnect():
    global u,r
    try:
        if u is not None: u.close()
    except Exception: pass
    u=None; r=None
    for _ in range(12):
        try:
            u=d.LibUSB(); u.open(d.VID,d.SERVICE_PID); r=d.Reader(u); return True
        except Exception:
            try:
                if u is not None:u.close()
            except Exception: pass
            u=None;r=None;time.sleep(.08)
    return False
t0=time.monotonic(); end=t0+300; last=None; reconnect()
try:
    while time.monotonic()<end:
        if r is None and not reconnect(): time.sleep(.1); continue
        r.pages.clear()
        try:
            st=struct.unpack('<8I',rd(0x008ea9e8,32))
            p,seq=struct.unpack('<II',rd(0x008ec3c0,8))
            plo,phi=struct.unpack('<ii',rd(0x008ec410,8))
            hs=struct.unpack('<19I',rd(0x008ef46c,76))
            oc=struct.unpack('<4I',rd(0x008fab5c,16))
        except Exception as e:
            print(f'{time.monotonic()-t0:7.2f}s USB retry {str(e)[:40]}',flush=True)
            r=None; time.sleep(.03); continue
        rec=(st[0],st[1],st[5],st[6],p,seq,plo,phi,hs[0],hs[2],hs[3],hs[6],hs[5],hs[12],hs[1],hs[17],hs[18],oc[3])
        if rec!=last:
            now=time.monotonic()-t0
            w.writerow([f'{time.time():.3f}',f'{now:.3f}',*rec]);out.flush()
            if last is None or rec[0]!=last[0] or rec[4]!=last[4] or rec[9]!=last[9] or rec[10]!=last[10] or rec[11]!=last[11] or rec[13]!=last[13] or rec[17]!=last[17]:
                print(f'{now:7.2f}s call={st[0]}/{st[1]} last={st[5]}ms p={p} seq={seq} raw={plo}-{phi} pres={hs[0]} comp={hs[2]} skipH={hs[3]} WR={hs[6]} hide={hs[12]} ovlDraw={oc[3]} tid={st[2]} oldpri={st[3]} api={st[4]:08x}',flush=True)
            last=rec
        time.sleep(.03)
finally:
    out.close(); print('monitor end',flush=True)

