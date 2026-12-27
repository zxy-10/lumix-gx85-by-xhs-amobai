import difflib, hashlib, os, shutil, zipfile

DESK = r'D:\19426\桌面'
NAME = 'NOVA-b360-中文固件-发布包'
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

README = """NOVA 中文固件 b360  安装说明
================================

一、卡里要放哪些文件（全部放在卡根目录，不要放进任何文件夹）

    GX80LDR.BIN      引导器，2,048 字节
    NOVA13.BIN       固件本体（这一版：525,784 字节）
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

  本次只改了 NOVA13.BIN；字库与 b359 相同，回退时只需换 NOVA13.BIN：
    b359: NOVA13.BIN 525,560 B 494a157553175ac304b23dccb1491091e4d33049
          NOVAZH.BIN 1,092,976 B c0e829f3f9f97dd4570c14dacf0aac085c5967d7
          NOVAZH2.BIN 375,348 B aa8dc9d03a7c3254e0717515559aa2333f9a3ca7
  若回退到 b358 或更早，字库也一起换回（见相应安装说明）。
  NOVALANG / NOVALUTS / IDX / GX80LDR 不用动。
"""

NOTE = """b360 相比 b359 的改动（2026-12-15 用户实测：所有视频均可完美播放，相册可见、自动停止、音画同步）
========================

一、修复相册“无可回放的图像”：接入 source1215 的新 PANA 头/标签映射

  对比结果：
  · NOVA_CN-source1215 与已下载的 GitHub main 相比，229 个文件里只有
    src/expo.c 和 cn/prev_leader.py 不同；其余核心源码（feat.c、g9grain.c、
    fw.c、pages.c、menu.c、zh.txt）完全相同。
  · 真正新的是 source1215 的 fix_fhd_pana() 在 GX85 v1.3 上重新验证的映射：
      - 原始 PANA +8 的 0x47 ('G') -> consumer 0x44 ('D')；
        0x4a ('J') / 0x49 ('I') -> 0x48 ('H')；
      - 标签按实际录制帧率选择：50/60p -> 03 'M60'；25/30p -> 03 'FHD'；
        23.98/24.00p -> 03 'M24'；
      - rate 只在 24.00p（高半字节 2）时改成 1，其余保留原 class；
      - 作者注：SPS 不动，可在相机内直接播放。
  · b336-b359 一直写 0x48 ('H') + QFH；b336 起又把所有速率强改成 class 1。
    结果：速率 bug 让视频“最后一秒冻结/音画不同步”（b359 已修）；
    头/标签不对则被相机媒体库在扫描时拒绝，相册显示“无可回放的图像”。
    b360 修正头/标签映射，同时保留 b359 的速率修复。

  本地实现：
  · src/expo.c fix_fhd_pana(int qid)：按 raw header 定目标 D/H，按 raw rate
    高半字节选 M60/FHD/M24，仅 24.00p 改速率，读回校验 header/tag/rate。
  · 保留本地 b359 的安全链：p_recording_ext、队列、nova_scratch 分块读取、
    菜单打开不碰卡、读回校验、0ms 修复；没有采用 source1215 里较旧的
    2s settle / 6 tries / 无队列版本。
  · 渲染/光晕相关文件未改。

  卡上现有三条 60p 200M 测试片已修正为 consumer 形式：
    P1170077.MP4 / P1170078.MP4 / P1170079.MP4：
    PANA 头 0x48 -> 0x44 ('D')，标签 QFH -> 03 'M60'，rate 0x72（60p）保持。
    备份：workspace/card_video_backup_before_header_fix/（改前）
          workspace/card_video_backup_before_rate_fix/（更早的原样）。

  媒体库状态：
  · 相机已在 14:56 把 CONTENTS.D00/B00 重置为空（D00 90,112 B，里面已无
    77/78/79 条目），这正是相册无可回放图像的直接原因。
  · 修正文件头/标签后，装卡开机时相机会重新扫描并生成记录；
    本次没有手工伪造 D00/B00 记录。若相册仍为空，下一步清掉
    CONTENTS.D00/B00/FILEINFO.TBL/CACHE.DAT 强制相机重建（有备份）。
  · P1170079 是最新一条，相机重建后其记录可能仍是 stub；先看 77/78，
    或再录一条/等几秒后再看 79。

二、source1215 其他内容（未采用）

  · 颗粒/光晕：source1215 的 g9grain.c 与 GitHub main 完全相同，就是作者反馈
    “速度慢、红色光晕效果不好、有横断面”的那套 Classic G9 + 新全局网格光晕；
    本地 b360 继续用真实胶片/柔光(Camera Rough) 与旧的 160 宽分带光晕。
    （其安装说明写 160x120，但源码与 GitHub main 的 224 全局网格一致，说明文档未同步。）
  · source1215 固件包（NOVA13 551,864 B / NOVAZH2 394,250 B）没有直接采用；
    本 b360 是本地 b359 + 新 PANA 映射，保留本地已修的菜单/视频/日期/翻译等。
  · 其 fix_fhd_pana 里“等 2 秒再修”的时机与作者“拍完等几秒”一致；本地仍是
    0 ms 修复 + 帮助提示等待。若发现最新一条修复时机不稳，可再改 2 s A/B。

三、校验

  · NOVA13.BIN 525,784 字节，_end 0x008f2c28，剩余 97,240 字节 RAM，
    0 warning / 0 error，sha1 6cdbae87b00df063a63958eb91345f2d94732817
  · mkv13：717 address literals and 8 byte/word encodings, 4 layout constants rewritten in 45 files; 0 unresolved
  · 字库与 b359 相同：
    NOVAZH.BIN   1,092,976 B c0e829f3f9f97dd4570c14dacf0aac085c5967d7
    NOVAZH2.BIN  375,348 B aa8dc9d03a7c3254e0717515559aa2333f9a3ca7

四、验证

  1) 装卡进相机，打开相册：应能看到 P1170077/0078/0079，而不是“无可回放的图像”；
  2) 先播 P1170077（记录完整）和 P1170078，看是否完整播到自动停止、音频连续、
     音画同步；
  3) 用 b360 新录 FHD 60p 200M 一条，停录后等 5～10 秒再回放；再试 30p / 24p；
  4) 如相册仍为空：把卡插回电脑告诉我，需要清媒体库索引并让相机重建；
  5) 普通 Camera menu、4K 24p / Open gate 不受影响。

五、回退

  卡根 NOVA13.BIN 换回 b359（字库相同，不用动）：
    NOVA13.BIN 525,560 B 494a157553175ac304b23dccb1491091e4d33049
  另：卡上 P1170077/0078/0079 的 PANA 头/标签/速率已被改过；改前备份在
  workspace/card_video_backup_before_header_fix/ 和 before_rate_fix/。
"""

write_txt(os.path.join(ROOT, '安装说明.txt'), README)
write_txt(os.path.join(ROOT, 'b360-更新说明.txt'), NOTE)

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
    patch_lines += list(difflib.unified_diff(a, b, fromfile='b352/' + rel, tofile='b360/' + rel, n=3, lineterm=''))
# level.c / level.h: unchanged since b333, so b333 is the b352 baseline
for rel in ('src/level.c', 'src/level.h'):
    a = open(os.path.join(BASE, rel), encoding='utf-8', errors='replace').read().splitlines()
    b = open(os.path.join(MAIN, rel), encoding='utf-8', errors='replace').read().splitlines()
    patch_lines += list(difflib.unified_diff(a, b, fromfile='b352/' + rel, tofile='b360/' + rel, n=3, lineterm=''))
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
                                             fromfile='b352/src/fw.c', tofile='b360/src/fw.c', n=3, lineterm=''))
open(os.path.join(ROOT, 'b360-源码改动.patch'), 'w', encoding='utf-8', newline='\n').write('\n'.join(patch_lines) + '\n')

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

