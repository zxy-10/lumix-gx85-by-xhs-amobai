"""Add active source, reverse-engineering tools and acceptance evidence to the b527 release package."""
from pathlib import Path
import shutil, zipfile, hashlib, sys, time

DESK = Path(r'D:\19426\桌面')
WORK = Path(r'D:\19426\MyDocuments\deepseek-harness\default-workspace')
MAIN = DESK / 'NOVA_CN-main'
dst = DESK / 'NOVA-b527-中文固件-发布包'
if not (dst / '卡内文件' / 'NOVA13.BIN').exists():
    raise SystemExit('先运行 opt/mkpkg_b527.py 生成卡包目录')

def ignore_source(d, names):
    p = Path(d)
    try:
        rel = p.relative_to(MAIN)
    except ValueError:
        rel = Path('.')
    drop = set()
    for n in names:
        if n in ('__pycache__', '.pytest_cache', '.mypy_cache') or n.endswith('.pyc'):
            drop.add(n)
    if rel == Path('.'):
        drop.update(('out', 'tmp'))
    if rel == Path('tools') / 'port13':
        drop.add('cache')                    # 47 MB 可重建定位缓存，不是源码
    return drop

def copy_tree(src, out):
    if out.exists():
        shutil.rmtree(out)
    out.parent.mkdir(parents=True, exist_ok=True)
    shutil.copytree(src, out, ignore=ignore_source, copy_function=shutil.copy2)

# 1. complete active project sources (no build outputs, temp trees or caches)
src_root = dst / '源码' / 'NOVA_CN-main'
if src_root.parent.exists():
    shutil.rmtree(src_root.parent)
copy_tree(MAIN, src_root)

# 2. reverse-engineering tools
tools_root = dst / '逆向工具'
if tools_root.exists():
    shutil.rmtree(tools_root)
(tools_root / 'port13').parent.mkdir(parents=True, exist_ok=True)
shutil.copytree(MAIN / 'tools' / 'port13', tools_root / 'port13', ignore=ignore_source, copy_function=shutil.copy2)

ws = tools_root / '工作区脚本'
ws.mkdir(parents=True)
for p in sorted(WORK.iterdir()):
    if p.is_file() and (p.suffix == '.py' or p.name == 'build_v13_b353.ps1'):
        shutil.copy2(p, ws / p.name)

ev = tools_root / '回归测试'
ev.mkdir(parents=True)
ah = WORK / 'analysis_hud'
for p in sorted(ah.iterdir()):
    if p.is_file() and (p.suffix in ('.py', '.c', '.h') or p.name in (
            'bench_baseline.txt', 'g9_live_samples.csv', 'b524_trace.csv', 'b525_trace.csv',
            'b526_trace.csv', 'b527_trace.csv', 'analyzer_all.txt')):
        shutil.copy2(p, ev / p.name)

pk = tools_root / '发布打包'
pk.mkdir(parents=True)
for p in sorted((WORK / 'opt').glob('mkpkg_b5*.py')):
    shutil.copy2(p, pk / p.name)
for name in ('NAMES.TXT', 'add_source_tools_b527.py'):
    p = WORK / 'opt' / name
    if p.exists():
        shutil.copy2(p, pk / name)

# 3. acceptance evidence
rep = dst / '验收报告'
rep.mkdir(exist_ok=True)
for p in (DESK / 'NOVA-b527-验收报告.md',):
    if p.exists():
        shutil.copy2(p, rep / p.name)
tele = rep / '机内遥测'
tele.mkdir(exist_ok=True)
for name in ('b524_trace.csv', 'b525_trace.csv', 'b526_trace.csv', 'b527_trace.csv'):
    p = ah / name
    if p.exists():
        shutil.copy2(p, tele / name)

# 4. human-readable scope / build / tool notes
readme = '''NOVA b527 发布包：源码与逆向工具说明
====================================

本发布包同时包含可直接写卡的成品、完整源码、逆向/构建/回归工具和验收证据。

目录
----
卡内文件/                 可直接复制到 SD 卡根目录的 b527 文件（含 SHA1SUMS.TXT）
源码/NOVA_CN-main/        当前活跃源码快照（v1.3，b527 修复后的状态）
逆向工具/port13/          v1.2→v1.3 固件地址迁移/验证工具集（不带 47MB 缓存）
逆向工具/工作区脚本/      本次开发/定位实际使用的构建与固件分析脚本（Python + PowerShell）
逆向工具/回归测试/        照片核哈希对照、填充逐字节测试、USB 实时监视器等
逆向工具/发布打包/        本发布包的打包脚本（b5xx 历史脚本为参考）
验收报告/                 b527 验收报告与 b524–b527 机内遥测原始 CSV

源码状态
--------
- 活跃模块：src/ 下的 C/汇编源码，中文支持在 cn/，资源生成在 gen/，测试在 test/，说明在 docs/。
- 本次最终版本 b527：10% 十格进度条；渲染 worker 直接调用 ovl_progress_pump() 刷新进度 HUD。
- b527 同时包含 b520 的 LCD 校色/菜单修复、b518 的 UTF-8 截断/空列表防御修复、b517 的柔光/光晕融合填充。
- 照片核仍是 b514 标量算法，无 NEON；g9grain 的 NEON 试验只存在于历史备份，不在活跃源码里。
- src 是 v1.2 地址文本，构建 v1.3 时由 tools/port13/mkv13.py 生成 out/v13/tree 再编译；不要直接拿 src 编 v1.3。
- 原始工程没有 git 元数据；本包是 2026-12-18 的完整工作快照。
- opt_removed_dead_src_b518/ 保留 b518 移出 src 的 minihud/g9_night/natmenu 历史源码（不参与构建）。
- 未包含 out/（约 86MB 编译产物）、tmp/（历史补丁/备份）、tools/port13/cache（47MB 可重建缓存）、
  __pycache__、照片样张、固件 dump、历史整卡备份。它们不是源码或工具；缓存可用工具 --rebuild 重建。

从源码重建 b527
---------------
环境：Windows、PowerShell、Python 3.12；LLVM clang/lld/llvm-objcopy/llvm-nm；GX80 固件根目录（只读）
例（按本机原路径；换机器请改路径）：
  $env:PYTHONUTF8=1
  $env:GX80_ROOT='D:\\19426\\桌面\\gx85'
  $env:NOVA_MAIN='D:\\19426\\桌面\\NOVA_CN-main'
  python tools\\port13\\mkv13.py $env:NOVA_MAIN $env:NOVA_MAIN\\out\\v13\\tree
  powershell -File build_v13_b353.ps1
  生成 out/cn/cam13/GX80LDR_nova.BIN；中文资源需另由 cn/tools/mkzh.py、mkzh3.py 生成。
修复版 build_v13_b353.ps1 在工作区脚本/；编译脚本使用 NOVA_MAIN 和 GX80_ROOT 环境变量。

逆向工具说明
------------
port13：
  fwreloc.py           v1.2→v1.3 地址迁移，按函数哈希/邻近字节/字面量给证据，不猜地址
  extract_addrs.py     扫描源码与 SDK 中全部固件字面量并分类
  mkv13.py             生成带 v1.3 地址和 sdk13/gx80.h 的构建树
  static_checks.py     模拟器无关的补丁点/调用/表/内存映射静态检查
  addrmap_v12_v13.tsv  逐地址映射与证据表；manual_v13.tsv 为人工核验例外
  mkmap.py, mkemu13.py, mk13env.py, matrix.py, bindiff2.py, changes13.py, fndiff.py 等见 port13/README.md
  （原 cache/fwreloc.pkl 未随包分发；需要时按 README 从固件重建。）

工作区脚本：
  build_v13_b353.ps1   本次实际构建脚本（clang/lld 参数、模块表、资源与镜像检查）
  nova_usb_diag.py     相机服务接口 04da:2370 只读内存/统计采样
  nova_usb_rw.py       相机服务接口读写辅助
  dis_*.py, find_worker.py, fwstrings.py, fwtrefs.py, fwtags*.py, fwqids.py, pb2*.py 等固件逆向辅助脚本
  其它历史脚本覆盖开发中定位、图像比较、文件头修复、LUT 生成等；部分依赖未随包的 dump/照片/旧版本，
  默认路径为作者工作区绝对路径，换环境时需先改路径。它们是开发工具，不是固件运行依赖。

回归测试：
  test_fill_exact.py / test_fill_edges.py  融合填充 vs 原始复制+核的逐字节回归
  bench_exact.py + bench_baseline.txt       14组照片核输出哈希基线
  g9ghost_b515.c, g9ghost_fill.c           主机回归壳（含 G9G_HOST fwdl 桩）
  monitor_b524.py … monitor_b526.py        USB 实时读取进度、HUD 写入计数、调度诊断
  b524_trace.csv … b527_trace.csv          对应机内遥测证据
  （DLL/obj/反汇编缓存/样张未随包；可用 clang/llvm-objdump 重建。）

验收报告：
  验收报告/NOVA-b527-验收报告.md 记录根因、机内证据、修复、照片回归和回退点。
  卡内文件校验以 卡内文件/SHA1SUMS.TXT 为准；全包文件 SHA256 见 MANIFEST-SHA256.txt。
'''
(dst / '源码与逆向工具说明.md').write_text(readme, encoding='utf-8-sig', newline='\r\n')

# 5. manifest of everything else
manifest = dst / 'MANIFEST-SHA256.txt'
if manifest.exists():
    manifest.unlink()
rows = []
for p in sorted(dst.rglob('*')):
    if p.is_file():
        h = hashlib.sha256()
        with open(p, 'rb') as f:
            for b in iter(lambda: f.read(1 << 20), b''):
                h.update(b)
        rows.append(f'{h.hexdigest()}  {p.relative_to(dst).as_posix()}')
manifest.write_text('\n'.join(rows) + '\n', encoding='utf-8', newline='\n')

# 6. zip the complete directory
old_zip = dst.parent / (dst.name + '.zip')
if old_zip.exists():
    shutil.copy2(old_zip, WORK / 'opt' / 'NOVA-b527-cardonly-backup.zip')
tmp = old_zip.with_suffix('.zip.tmp')
if tmp.exists():
    tmp.unlink()
with zipfile.ZipFile(tmp, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for dp, dn, fn in __import__('os').walk(dst):
        dn.sort(); fn.sort()
        for f in fn:
            p = Path(dp) / f
            z.write(p, p.relative_to(dst.parent).as_posix())
tmp.replace(old_zip)

def sha256(p):
    h = hashlib.sha256()
    with open(p, 'rb') as f:
        for b in iter(lambda: f.read(1 << 20), b''):
            h.update(b)
    return h.hexdigest()

files = [p for p in dst.rglob('*') if p.is_file()]
print('FILES', len(files), 'UNCOMPRESSED', sum(p.stat().st_size for p in files))
print('SOURCE_FILES', len([p for p in src_root.rglob('*') if p.is_file()]))
print('ZIP', old_zip.stat().st_size, sha256(old_zip))
print('MANIFEST', manifest.stat().st_size, sha256(manifest))
print('zip_test', zipfile.ZipFile(old_zip).testzip())
