import difflib, hashlib, os, shutil, zipfile

DESK = r'D:\19426\桌面'
NAME = 'NOVA-b357-中文固件-发布包'
ROOT = os.path.join(DESK, NAME)
CARD = os.path.join(ROOT, '卡内文件')
PREV = os.path.join(DESK, 'NOVA-b352-中文固件-发布包', '卡内文件')
SRC = r'D:\19426\桌面\NOVA_CN-main\out\cn\cam13\GX80LDR_nova.BIN'
ZH = r'D:\19426\桌面\NOVA_CN-main\out\NOVAZH.BIN'
ZH2 = r'D:\19426\桌面\NOVA_CN-main\out\NOVAZH2.BIN'
SHUTTER = os.path.join(DESK, 'SHUTTER.WAV')
BAK352 = r'D:\19426\桌面\NOVA_CN-main\tmp\b353-premerge'
BAK352B = r'D:\19426\桌面\NOVA_CN-main\tmp\b354-premerge'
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

README = """NOVA 中文固件 b357  安装说明
================================

一、卡里要放哪些文件（全部放在卡根目录，不要放进任何文件夹）

    GX80LDR.BIN      引导器，2,048 字节
    NOVA13.BIN       固件本体（这一版：525,952 字节）
    NOVALANG.BIN     界面语言包
    NOVAZH.BIN       中文字库（这一版重打：1,092,944 字节）
    NOVAZH2.BIN      中文点阵字库（这一版重打：375,316 字节）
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

  本次改了 NOVA13.BIN；字库与 b356 相同，回退时连同 b356 的字库一起换回：
    b356: NOVA13.BIN 525,808 B 5dbe6d985b3f5847ad7c819ee9dd322cde7f7156
          NOVAZH.BIN 1,092,944 B d9d300cfafdccea61b040ec539022b04a2577a1c
          NOVAZH2.BIN 375,316 B e87fc675fa7240ca0e48a6d60ac75529795d4f3e
    b354: NOVA13.BIN 525,936 B de18b95e6cb843ea03b0f4d1748ce3e8729afab4
          NOVAZH.BIN 1,095,904 B 0d4f0bdf3a1f77724c5a2d86271e302ce5a871b3
          NOVAZH2.BIN 376,224 B 12a162746334845dff1dbb12ca94b23042385e35
  NOVALANG / NOVALUTS / IDX / GX80LDR 不用动。
"""

NOTE = """b357 相比 b356 的改动（bug 复查后的两处修复）
================================================

一、补上“快门键启动录像”的停录检测

  b356（及 b346 上游代码）在 c24_fix_poll 里用 p_recording() 判断录制状态，
  而 p_recording() 只看红色录制键的录制标志 S2+0x3d1/0x8f7；用快门键启动的
  录像不置这两个位（b321/b335 研究已证实），停录边沿看不到，PANA 头修复
  不会触发。

  本版把 b335 的 p_recording_ext() 补回 fw.c：
    · 先看 st_recording()；不是红键录像时，按 10 次/秒限频询问固件自己的
      录制谓词 FW_REC_STATE（v1.2 0x294b0e → v1.3 0x294bba，mkv13 已重定位），
      调用前先校验该地址首字为 0x28012200，地址不符就永不调用。
    · expo.c c24_fix_poll 的录制态采样与停录边沿检测改用 p_recording_ext()。
    · 这样红点键、快门键启动的隐藏画质 / 4K 24p / Open gate 录像停录后
      都能触发修复。

二、NOVA 菜单打开时不再做同步卡读写

  feat_tick() 原先不管菜单是否打开都会调 c24_fix_poll()；修复虽把等待设为 0，
  但一旦有 pending 且相机在拍摄画面，修复会在 NOVA 菜单当前任务里同步读写
  卡（p_fopen/fs_write），违反「菜单/触摸回调不能同步读卡」的铁律，可能卡顿
  甚至硬件冻结。本版改为：
        int fx = open ? 0 : c24_fix_poll();
  菜单关闭后（回到相机界面）再继续修复。

三、复查确认

  · b355 的 vq_consumer / vq_type_gate 已彻底移除，无残留符号/引用；
  · b356 的 PANA 修复路径仍为：AAC（QV_PRO）+ 停录后 0 ms 首个拍摄画面
    tick 重写 PANA 头 0x48 / QFH / 消费级速率；每 50 ms 重试，最多 30 次、
    20 次连续打开失败；仍只在拍摄画面执行（回放/菜单不碰卡）；
  · 无新增 warning：FW=13 release 编译 0 warning / 0 error；
  · zh.txt 未新增重复键（原有的 grain 说明重复项非本版引入，未动）；
  · 日期水印 SDF/点阵光晕/色度对、Starred、23 条翻译修复、b353/b354
    的全部 b346 底层修复保持不变。

四、校验

  · NOVA13.BIN 525,952 字节，_end 0x008f2ce8，剩余 97,048 字节 RAM，
    0 warning / 0 error，sha1 ef3d86472d7feffd3956b087f4e1771eaa6ee560
  · mkv13：717 address literals and 8 byte/word encodings, 4 layout constants rewritten in 45 files; 0 unresolved
  · 字库与 b356 相同（未改 zh.txt）：
      NOVAZH.BIN   1,092,944 字节 d9d300cfafdccea61b040ec539022b04a2577a1c
      NOVAZH2.BIN  375,316 字节 e87fc675fa7240ca0e48a6d60ac75529795d4f3e

五、验证建议

  1) 隐藏画质（50M/100M/200M）分别录 3～5 秒，停录后直接回放刚录的这条：
     应能立即播放；再连续录两条验证不再“慢一条”；
  2) 用快门键/红点键各录一条隐藏画质视频，停录后立即回放；
  3) 在 NOVA 菜单打开状态下停留/操作，确认无卡顿、无死机；
  4) 切回 Camera menu 录普通视频，确认相机菜单/普通画质正常；
  5) 4K 24p、Open gate 原有功能不受影响。

六、回退

  卡根 NOVA13.BIN 换回 b356 的 5dbe6d985b3f5847ad7c819ee9dd322cde7f7156
  （字库不用动），或三件一起换回 b354（见安装说明）。
"""

write_txt(os.path.join(ROOT, '安装说明.txt'), README)
write_txt(os.path.join(ROOT, 'b357-更新说明.txt'), NOTE)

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
    patch_lines += list(difflib.unified_diff(a, b, fromfile='b352/' + rel, tofile='b357/' + rel, n=3, lineterm=''))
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
                                             fromfile='b352/src/fw.c', tofile='b357/src/fw.c', n=3, lineterm=''))
open(os.path.join(ROOT, 'b357-源码改动.patch'), 'w', encoding='utf-8', newline='\n').write('\n'.join(patch_lines) + '\n')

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
