import difflib, hashlib, os, shutil, zipfile

DESK = r'D:\19426\桌面'
NAME = 'NOVA-b359-中文固件-发布包'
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

README = """NOVA 中文固件 b359  安装说明
================================

一、卡里要放哪些文件（全部放在卡根目录，不要放进任何文件夹）

    GX80LDR.BIN      引导器，2,048 字节
    NOVA13.BIN       固件本体（这一版：525,560 字节）
    NOVALANG.BIN     界面语言包
    NOVAZH.BIN       中文字库（这一版重打：1,092,976 字节）
    NOVAZH2.BIN      中文点阵字库（这一版重打：375,348 字节）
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

  本次改了 NOVA13.BIN + NOVAZH.BIN + NOVAZH2.BIN；回退时三个一起换回 b358：
    b358: NOVA13.BIN 525,416 B 8ed4a1104ec003dd3eeaa154aaaba4d07a04326e
          NOVAZH.BIN 1,092,944 B d9d300cfafdccea61b040ec539022b04a2577a1c
          NOVAZH2.BIN 375,316 B e87fc675fa7240ca0e48a6d60ac75529795d4f3e
  若回退到 b354 或更早，字库也一起换回（见相应安装说明）。
  NOVALANG / NOVALUTS / IDX / GX80LDR 不用动。
"""

NOTE = """b359 相比 b358 的改动
========================

一、修复隐藏画质视频“能播但最后一秒卡住、不自动停、音画不同步、音频卡顿”

  根因：
  · b336 起 fix_fhd_pana() 把 PANA 速率字节高半字节一律改成 1（23.976p 类）。
    隐藏 FHD 60p 文件实际是 class 7（59.94p），30p 是 class 4（29.97p），
    24.00p 才是 class 2。把 60p/30p 的文件标成 class 1 后，相机按错误帧率播放，
    就会出现“最后一秒冻结、不自动停止、音频一卡一卡、音画不同步”。
  · GitHub 作者版 fix_fhd_pana() 只在 rate class == 2（24.00p）时改成 1，
    60p/30p 保留原 class；本次采用同样的规则。

  修复：
  · src/expo.c fix_fhd_pana()：仅当 (v >> 4) == 2 时把速率高半字节改为 1；
    其他 class（60p=7、30p=4 等）原样保留，读回也按预期 class 校验。
    PANA 头 0x48、标签 QFH、AAC 音频保持不变。
  · 已修正卡上现有两条 60p 200M 测试片：
      P1170077.MP4、P1170078.MP4：PANA rate 0x12 → 0x72（实际 59.94p）；
      并补齐 P1170078 在 CONTENTS.D00 的媒体记录（77/78 记录模板，文件号 79）。
      备份：桌面同级 workspace/card_video_backup_before_rate_fix/。
  · pages.c / zh.txt：隐藏画质帮助改为“Clips can be played in the camera;
    wait a few seconds after recording before playback / 录制的片段可在相机内回放；
    停录后请等几秒再播放”。
  · 如果速率修正后仍有个别模式异常，再按 qid 做 PANA 标签 A/B（GitHub 版用
    M60/M24/FHD；本地目前保持 QFH，b311 实测标签不是决定项）。

二、其他说明

  · 未采用 GitHub main 的颗粒/光晕新实现（作者已反馈 Classic G9/224 宽全局网格
    光晕有横向断面、渲染慢、红色光晕效果不好）；本地 b358 继续使用真实胶片/
    柔光(Camera Rough) 与旧的 160 宽分带光晕，未改动颗粒/光晕/日期水印算法。
  · b358 的菜单删除“去除水平仪黑底”、b357 的快门键停录检测、菜单打开不碰卡、
    b356 的 0ms PANA 修复、QV_PRO/AAC、4K 24p/Open gate、b346 底层修复全部保留。
  · 视频仍需要停录后等几秒再回放（相机媒体库/会话收尾），帮助文字已注明。

三、校验

  · NOVA13.BIN 525,560 字节，_end 0x008f2b28，剩余 97,496 字节 RAM，
    0 warning / 0 error，sha1 494a157553175ac304b23dccb1491091e4d33049
  · mkv13：717 address literals and 8 byte/word encodings, 4 layout constants rewritten in 45 files; 0 unresolved
  · NOVAZH.BIN   1,092,976 B c0e829f3f9f97dd4570c14dacf0aac085c5967d7
    NOVAZH2.BIN  375,348 B aa8dc9d03a7c3254e0717515559aa2333f9a3ca7
  · zh_verify：629 条字符串 / 867 字 / 168 抽样字形 0 mismatch。

四、验证

  1) 隐藏画质选 FHD 60p 200M / 100M / 50M，各录 5 秒；停录后等 5～10 秒再回放；
  2) 重点看：视频能否完整播放到自动停止、最后一秒是否不再冻结、音频是否连续、
     音画是否同步；
  3) 30p 与 24p 隐藏画质各录一条，确认也能完整播放；
  4) 普通 Camera menu 档位、4K 24p / Open gate 不受影响。

五、回退

  卡根 NOVA13.BIN + NOVAZH.BIN + NOVAZH2.BIN 一起换回 b358：
    NOVA13.BIN 525,416 B 8ed4a1104ec003dd3eeaa154aaaba4d07a04326e
    NOVAZH.BIN 1,092,944 B d9d300cfafdccea61b040ec539022b04a2577a1c
    NOVAZH2.BIN 375,316 B e87fc675fa7240ca0e48a6d60ac75529795d4f3e
  另：卡上 P1170077/0078 的 PANA rate 已被改回 0x72；如需原样，备份在
  workspace/card_video_backup_before_rate_fix/。
"""

write_txt(os.path.join(ROOT, '安装说明.txt'), README)
write_txt(os.path.join(ROOT, 'b359-更新说明.txt'), NOTE)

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
    patch_lines += list(difflib.unified_diff(a, b, fromfile='b352/' + rel, tofile='b359/' + rel, n=3, lineterm=''))
# level.c / level.h: unchanged since b333, so b333 is the b352 baseline
for rel in ('src/level.c', 'src/level.h'):
    a = open(os.path.join(BASE, rel), encoding='utf-8', errors='replace').read().splitlines()
    b = open(os.path.join(MAIN, rel), encoding='utf-8', errors='replace').read().splitlines()
    patch_lines += list(difflib.unified_diff(a, b, fromfile='b352/' + rel, tofile='b359/' + rel, n=3, lineterm=''))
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
                                             fromfile='b352/src/fw.c', tofile='b359/src/fw.c', n=3, lineterm=''))
open(os.path.join(ROOT, 'b359-源码改动.patch'), 'w', encoding='utf-8', newline='\n').write('\n'.join(patch_lines) + '\n')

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
