import difflib, hashlib, os, shutil, zipfile

DESK = r'D:\19426\桌面'
NAME = 'NOVA-b373-中文固件-发布包'
ROOT = os.path.join(DESK, NAME)
CARD = os.path.join(ROOT, '卡内文件')
PREV = os.path.join(DESK, 'NOVA-b352-中文固件-发布包', '卡内文件')
SRC = r'D:\19426\桌面\NOVA_CN-main\out\cn\cam13\GX80LDR_nova.BIN'
ZH = r'D:\19426\桌面\NOVA_CN-main\out\NOVAZH.BIN'
ZH2 = r'D:\19426\桌面\NOVA_CN-main\out\NOVAZH2.BIN'
SHUTTER = os.path.join(DESK, 'SHUTTER.WAV')
BAK352 = r'D:\19426\桌面\NOVA_CN-main\tmp\b353-premerge'
BAK352B = r'D:\19426\桌面\NOVA_CN-main\tmp\b354-premerge'
BASE = r'D:\19426\桌面\NOVA-b333-源码与固件-转交版\源代码'
MAIN = r'D:\19426\桌面\NOVA_CN-main'

def sha1(p):
    h = hashlib.sha1()
    with open(p, 'rb') as f:
        for b in iter(lambda: f.read(1 << 20), b''):
            h.update(b)
    return h.hexdigest()

def write_txt(p, text):
    with open(p, 'w', encoding='utf-8-sig', newline='\r\n') as f:
        f.write(text)

if os.path.isdir(ROOT):
    shutil.rmtree(ROOT)
os.makedirs(CARD)

plan = [
    (os.path.join(PREV, 'GX80LDR.BIN'), 'GX80LDR.BIN'),
    (SRC, 'NOVA13.BIN'),
    (os.path.join(PREV, 'NOVALANG.BIN'), 'NOVALANG.BIN'),
    (ZH, 'NOVAZH.BIN'),
    (ZH2, 'NOVAZH2.BIN'),
    (os.path.join(PREV, 'NOVALUTS.BIN'), 'NOVALUTS.BIN'),
    (os.path.join(PREV, 'NOVALUTS.IDX'), 'NOVALUTS.IDX'),
]
rows = []
for src, dst in plan:
    shutil.copy2(src, os.path.join(CARD, dst))
    p = os.path.join(CARD, dst)
    rows.append((sha1(p), os.path.getsize(p), dst))

card_sum = ''.join('%s  %s\n' % (h, n) for h, s, n in rows)
write_txt(os.path.join(CARD, 'SHA1SUMS.TXT'), card_sum)
write_txt(os.path.join(ROOT, 'SHA1SUMS.TXT'),
          card_sum + '\n（上面 7 行就是「卡内文件」的校验值，与卡根同名文件逐一对应）\n')
shutil.copy2(SHUTTER, os.path.join(ROOT, 'SHUTTER.WAV'))

README = """NOVA 中文固件 b373  安装说明
================================

一、卡里要放哪些文件（全部放在卡根目录，不要放进任何文件夹）

    GX80LDR.BIN      引导器，2,048 字节
    NOVA13.BIN       固件本体（这一版：527,132 字节）
    NOVALANG.BIN     界面语言包
    NOVAZH.BIN       中文语言/字库（与 b371 相同：1,093,022 字节）
    NOVAZH2.BIN      中文点阵字库（与 b370 相同：375,348 字节）
    NOVALUTS.BIN     LUT 数据
    NOVALUTS.IDX     LUT 索引
    SHUTTER.WAV      自定义快门音（可删，删了就用相机原厂声）

  「卡内文件」文件夹里就是这 7 个固件文件，直接全选复制到卡根即可；
  SHUTTER.WAV 单独放在发布包根目录，想用就一起复制到卡根。

二、怎么装

  1. 关机，取出内存卡，用读卡器插到电脑；
  2. 把「卡内文件」里的 7 个文件覆盖到卡根（提示替换选「是」）；
  3. 弹出卡，装回相机，开机 —— 开机画面出现即表示已加载；
  4. 卡根会生成 NOVA.RUN / NOVA.CFG 等文件，属正常。

三、校验（可选）

  卡根 SHA1SUMS.TXT 里 7 行就是上面 7 个文件的 SHA1，可用
  certutil -hashfile G:\\NOVA13.BIN SHA1 之类的方式逐个核对。

四、回退

  本次只改 NOVA13.BIN（审计修复：颗粒改原地，A/Ac 不动）；回退 b372：
    b372: NOVA13.BIN 527,196 B 2e206648bbd41d33ece0fe5543bebc4adc04f54e
    NOVAZH.BIN 不变（1,093,022 B 9ff823c73fdb353ada62d9d755062ea4f200a740）
          NOVAZH2.BIN 375,348 B aa8dc9d03a7c3254e0717515559aa2333f9a3ca7
  若回退到 b358 或更早，字库也一起换回（见相应安装说明）。
  NOVALANG / NOVALUTS / IDX / GX80LDR 不用动。
"""

NOTE = """b373：审计修复（颗粒原地，A/Ac 不再被改写）
==================================================

一、发现并修复
  · b370 起“先光晕后颗粒”的路径把颗粒结果写进相机传入的 A/Ac，再拷回 D/Dc。
    A/Ac 是相机输入缓冲；改写它们有风险，而且多了一次整带拷贝。
  · b373 改为：D/Dc 先接收带光晕的源；色度颗粒用这份带光晕的亮度、在 Dc 原地做；
    亮度颗粒在 D 原地做。A/Ac 保持相机原样。
  · 和 b372 的原路径输出逐字节一致（主机用同一组图验证 Y/C 全部相等），
    同时少一次整带写回/拷贝。

二、没有改的东西
  · 带间接缝修复（b372）、光晕三档 250/400/600、光晕独立、先光晕后颗粒、
    颗粒强度/尺寸合并、中文菜单、右侧注释删除、日期水印、菜单等全部保留。
  · 仍是 160 宽格网分带近似，不是全帧 m8 三段版本。

三、检查结果
  · 主机接缝：b372/b373 接缝行平均跳变均为 0.176（P1170091 标准），
    在 band 分界处不再是最差行；竖直灯管逐行恒定。
  · 主机原地颗粒路径与 b372 旧路径 Y/C 输出逐字节相等。
  · 0 warning，BIN 527,132 B，_end 0x008ffe68，free RAM 43,416 B。
  · 未发现其他新增逻辑 bug；b372 的接缝修法仍依赖“相机把静片分成两个等高 band”
    （g9grain.c 原注释已确认如此），若以后相机改成多带，需要按带推广。

四、文件/校验
  · NOVA13.BIN 527,132 B  SHA1 278251ea2e5d424cf37a06200b83f33dce33679a
  · NOVAZH.BIN 1,093,022 B 9ff823c73fdb353ada62d9d755062ea4f200a740（不变）
  · NOVAZH2.BIN 375,348 B aa8dc9d03a7c3254e0717515559aa2333f9a3ca7（不变）
  · NOVA.CFG 保持卡上现有设置（以相机菜单为准）。

五、回退
  换回 b372 的 NOVA13.BIN：
    NOVA13.BIN 527,196 B 2e206648bbd41d33ece0fe5543bebc4adc04f54e
  NOVAZH.BIN / NOVAZH2.BIN 不用动。
"""
write_txt(os.path.join(ROOT, '安装说明.txt'), README)
write_txt(os.path.join(ROOT, 'b373-更新说明.txt'), NOTE)

changed = [
    (BAK352, 'src_expo.c', 'src/expo.c'),
    (BAK352, 'src_feat.c', 'src/feat.c'),
    (BAK352, 'src_feat.h', 'src/feat.h'),
    (BAK352, 'src_g9_camset.c', 'src/g9_camset.c'),
    (BAK352, 'src_pages.c', 'src/pages.c'),
    (BAK352, 'tools_mksites.py', 'tools/mksites.py'),
    (BAK352, 'cn_lang_zh.txt', 'cn/lang/zh.txt'),
    (BAK352B, 'src_g9grain.c', 'src/g9grain.c'),
    (BAK352B, 'src_menu.c', 'src/menu.c'),
]
patch_lines = []
for bak, oldname, rel in changed:
    a = open(os.path.join(bak, oldname), encoding='utf-8', errors='replace').read().splitlines()
    b = open(os.path.join(MAIN, rel), encoding='utf-8', errors='replace').read().splitlines()
    patch_lines += list(difflib.unified_diff(a, b, fromfile='b352/' + rel, tofile='b373/' + rel, n=3, lineterm=''))
# level.c / level.h: unchanged since b333, so b333 is the b352 baseline
for rel in ('src/level.c', 'src/level.h'):
    a = open(os.path.join(BASE, rel), encoding='utf-8', errors='replace').read().splitlines()
    b = open(os.path.join(MAIN, rel), encoding='utf-8', errors='replace').read().splitlines()
    patch_lines += list(difflib.unified_diff(a, b, fromfile='b352/' + rel, tofile='b373/' + rel, n=3, lineterm=''))
# fw.c: reconstruct the b352 version by removing only the block this merge added
fw_cur = open(os.path.join(MAIN, 'src/fw.c'), encoding='utf-8', errors='replace').read()
fw_old = fw_cur.replace('''/* b335: the red button's recording flag (S2+0x3d1 / S2+0x8f7 behind st_recording()) is NOT set when a movie is started
 * with the shutter key, so the post-recording MP4 repair never saw those clips' stop edge. Ask the firmware's own
 * recording predicate (the same one g9_afscope.c / g9_fnx.c use), at most 10x/s and only after its first instruction
 * word matches, so a wrong address can never be called. */
#define FW_REC_STATE 0x00294b0eu
int p_recording_ext(void)
{
    if (st_recording()) return 1;
    static u32 t; u32 now = sys_ticks();
    if ((int)(t - now) > 0) return 0;
    t = now + 100u;
    if (p_peek32(FW_REC_STATE) != 0x28012200u) return 0;
    return p_call(FW_REC_STATE | 1u, 0, 0, 0, 0) != 0;
}
''', '')
if fw_old != fw_cur:
    patch_lines += list(difflib.unified_diff(fw_old.splitlines(), fw_cur.splitlines(),
                                             fromfile='b352/src/fw.c', tofile='b373/src/fw.c', n=3, lineterm=''))
open(os.path.join(ROOT, 'b373-源码改动.patch'), 'w', encoding='utf-8', newline='\n').write('\n'.join(patch_lines) + '\n')

zpath = os.path.join(DESK, NAME + '.zip')
if os.path.exists(zpath):
    os.remove(zpath)
with zipfile.ZipFile(zpath, 'w', zipfile.ZIP_DEFLATED) as z:
    for dirpath, dirs, files in os.walk(ROOT):
        for fn in files:
            full = os.path.join(dirpath, fn)
            arc = os.path.join(NAME, os.path.relpath(full, ROOT))
            z.write(full, arc)

print('package:', ROOT)
print('zip:', zpath)
for h, s, n in rows:
    print(n, s, h)
