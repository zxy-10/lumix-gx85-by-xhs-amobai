import difflib, hashlib, os, shutil, zipfile

DESK = r'D:\19426\桌面'
NAME = 'NOVA-b372-中文固件-发布包'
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

README = """NOVA 中文固件 b372  安装说明
================================

一、卡里要放哪些文件（全部放在卡根目录，不要放进任何文件夹）

    GX80LDR.BIN      引导器，2,048 字节
    NOVA13.BIN       固件本体（这一版：527,196 字节）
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

  本次只改 NOVA13.BIN（带间接缝修复）；回退 b371：
    b371: NOVA13.BIN 527,204 B 7c065a89844eb2357f0ac9a68660ac69c2bc786c
    NOVAZH.BIN 不变（1,093,022 B 9ff823c73fdb353ada62d9d755062ea4f200a740）
          NOVAZH2.BIN 375,348 B aa8dc9d03a7c3254e0717515559aa2333f9a3ca7
  若回退到 b358 或更早，字库也一起换回（见相应安装说明）。
  NOVALANG / NOVALUTS / IDX / GX80LDR 不用动。
"""

NOTE = """b372 相比 b371 的改动：只修带间接缝
====================================

一、问题
  · 灯管/高光跨过颗粒两个 band 的分界线时，上下两半的光晕计算用了不同的
    未来掩膜行：上半带用自身底部镜像猜测，下半带再与真实掩膜取 max。
  · 结果分界线处出现一条横向断层。

二、修法（只改这条，其他全部与 b371 一致）
  · HAL_FUT 8 → 16（覆盖 3 次盒式模糊在接缝附近所需的全部未来格行）。
  · 下半带在接缝后的这 16 个格行直接使用上半带保存的同一份未来掩膜，
    不再与真实掩膜取 max。这样上下两半在接缝处模糊的是同一份掩膜。
  · 不改：三档光晕 250/400/600、光晕独立、先光晕后颗粒、颗粒强度/尺寸、
    中文选项、右侧注释删除、日期水印、菜单等。
  · 仍是 160 宽格网分带近似，不是全帧 m8 三段版本；HAL_FUT 多占 1,280 B。

三、主机对比（P1170091，两道 band，2× 裁切对比）
  · 接缝行平均跳变（均值，越小越好）：
      低: 0.323 → 0.122    标准: 0.462 → 0.176    高: 0.585 → 0.237
  · 另一张 P1170090：
      低: 0.769 → 0.170    标准: 1.270 → 0.165    高: 1.899 → 0.167
  · 竖直灯管贯穿全幅：多列逐行光晕保持恒定，无等间距横线。
  · 分界线处不再是最差行（之前最差行都在 band 分界）。

四、文件/校验
  · NOVA13.BIN 527,196 B  SHA1 2e206648bbd41d33ece0fe5543bebc4adc04f54e
    _end 0x008ffea8，free RAM 43,352 B，0 warning。
  · NOVAZH.BIN 1,093,022 B 9ff823c73fdb353ada62d9d755062ea4f200a740（不变）
  · NOVAZH2.BIN 375,348 B aa8dc9d03a7c3254e0717515559aa2333f9a3ca7（不变）
  · NOVA.CFG 未改：grain=2（低/细）、halation=2（标准）、date_stamp=2。

五、回退
  换回 b371 的 NOVA13.BIN：
    NOVA13.BIN 527,204 B 7c065a89844eb2357f0ac9a68660ac69c2bc786c
  NOVAZH.BIN / NOVAZH2.BIN 不用动。

六、测试
  · 找竖直灯管/车灯/霓虹贯穿画面：光晕上下应连续，band 分界（约画面中线）
    不应再有横向亮线/暗线。
  · 三档光晕、颗粒开/关、光晕独立、中文菜单/注释删除都应与 b371 相同。
  · 仍是降分辨率/分带近似；若 16MP 下接缝仍可见，请把成片留在卡上。
"""
write_txt(os.path.join(ROOT, '安装说明.txt'), README)
write_txt(os.path.join(ROOT, 'b372-更新说明.txt'), NOTE)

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
    patch_lines += list(difflib.unified_diff(a, b, fromfile='b352/' + rel, tofile='b372/' + rel, n=3, lineterm=''))
# level.c / level.h: unchanged since b333, so b333 is the b352 baseline
for rel in ('src/level.c', 'src/level.h'):
    a = open(os.path.join(BASE, rel), encoding='utf-8', errors='replace').read().splitlines()
    b = open(os.path.join(MAIN, rel), encoding='utf-8', errors='replace').read().splitlines()
    patch_lines += list(difflib.unified_diff(a, b, fromfile='b352/' + rel, tofile='b372/' + rel, n=3, lineterm=''))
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
                                             fromfile='b352/src/fw.c', tofile='b372/src/fw.c', n=3, lineterm=''))
open(os.path.join(ROOT, 'b372-源码改动.patch'), 'w', encoding='utf-8', newline='\n').write('\n'.join(patch_lines) + '\n')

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
