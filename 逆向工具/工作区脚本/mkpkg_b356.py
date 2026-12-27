import difflib, hashlib, os, shutil, zipfile

DESK = r'D:\19426\桌面'
NAME = 'NOVA-b356-中文固件-发布包'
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

README = """NOVA 中文固件 b356  安装说明
================================

一、卡里要放哪些文件（全部放在卡根目录，不要放进任何文件夹）

    GX80LDR.BIN      引导器，2,048 字节
    NOVA13.BIN       固件本体（这一版：525,808 字节）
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

  本次改了 NOVA13.BIN + NOVAZH.BIN + NOVAZH2.BIN 三个文件，回退时这三个一起换回上一版：
    b355: NOVA13.BIN 526,480 B 262c29575586ab1d0a633440f20640ae5c58d8c6
          NOVAZH.BIN 1,097,760 B e28e5690a6e0786a20ca3b1f1893bfd1268a7503
          NOVAZH2.BIN 376,996 B e66c8d5c7b54d7a94c614be6c48528851702f51d
    b354: NOVA13.BIN 525,936 B de18b95e6cb843ea03b0f4d1748ce3e8729afab4
          NOVAZH.BIN 1,095,904 B 0d4f0bdf3a1f77724c5a2d86271e302ce5a871b3
          NOVAZH2.BIN 376,224 B 12a162746334845dff1dbb12ca94b23042385e35
  NOVALANG / NOVALUTS / IDX / GX80LDR 不用动。
"""

NOTE = """b356 相比 b354/b355 的改动（解决“刚录的那一条要等下一条录像才能播”）
====================================================================

一、结论：真正需要的是停录后立刻重写 PANA 头

  b355 把“隐藏画质=消费级”理解成“不用修文件”并把停录修复整套关掉，
  实测仍然不能播。读取 b355 在卡上新录的 P1170055/0056：
    · 音频已是 mp4a(AAC)，说明 is_pro_key 门（QV_PRO）生效；
    · 但 PANA 头是 0x47 / 代号 AA / 速率 0x72，不是回放白名单认可的 0x48；
    · 相机只认特定 PANA 头（b311 真机对照：0x49 拒播，0x48 能播）。
  所以隐藏画质不是“录完即消费级”，仍必须停录后把 PANA 头改成 0x48。

  而 b337/b346 的修复要等 800 ms，并且只在拍摄画面执行；实际操作是
  “停录 → 立刻按回放”，800 ms 还没到就进了回放，修复被推迟，
  于是永远慢一条：录 B 时 A 才被修好，A 能播、B 又不行。
  b338 早就定位过这个时机问题；b339/b340/b341 的“不打开文件/改画质表类型”
  都绕开了真正要修的 PANA 头，所以无效（b342 已全部撤回）。

二、b356 的改动

  · 恢复 b354 的 PANA 修复路径：停录后把 PANA 头改成 0x48、代号改为 QFH、
    速率字节改为消费级（fix_fhd_pana），保留 AAC 音频（QV_PRO），无 LPCM 40 B 缺陷。
  · 修复时机提前：FIX_SETTLE_MS 800 → 0，停录后第一个拍摄画面 tick 就修；
    打不开/还没写完时每 50 ms 重试（最多 30 次、20 次连续打开失败），
    不再等 800 ms；仍只在拍摄画面执行，避免回放/菜单/相机恢复期间碰卡。
  · 去掉 b355 的 vq_consumer / vq_type_gate：
    实测它们既没让 PANA 头变成 0x48，也没改变 CONTENTS.D00 最新条目的残条，
    还改变了 PANA 头（0x47）；因此撤回，避免副作用。
  · 隐藏画质菜单说明改为“录制的片段可在相机内回放”（不再要求等一秒）。
  · b353/b354 已有的 b346 修复、日期水印修复、翻译/Starred 等全部保留。

三、字库（zh.txt 更新后重打）

  · NOVAZH.BIN   1,092,944 字节 d9d300cfafdccea61b040ec539022b04a2577a1c
    NOVAZH2.BIN   375,316 字节 e87fc675fa7240ca0e48a6d60ac75529795d4f3e
  · 629 条字符串、867 个汉字、6 套字体；zh_verify 抽样 168 字形 0 mismatch。

四、体积 / 校验 / 验证

  · NOVA13.BIN 525,808 字节，_end 0x008f2c68，剩余 97,176 字节 RAM，
    0 warning / 0 error，sha1 5dbe6d985b3f5847ad7c819ee9dd322cde7f7156
  · mkv13：716 address literals and 8 byte/word encodings, 4 layout constants rewritten in 45 files; 0 unresolved
  · 建议验证：
      1) 隐藏画质选 FHD 60p 50M 或 100M → 录 3～5 秒 → 停录；
      2) 停录后直接进回放播刚录的那一条：应立即能播（不再需要录下一条）；
      3) 连续录两条，每条都立刻回放：两条都应能播；
      4) 在 50M/100M/200M 档之间切换各录一条，确认都能立即回放；
      5) 切回 Camera menu 录一条普通档位，确认相机菜单/画质正常。
  注意：b355 之前/期间录在卡上的 P1170055/0056 已经是 0x47 头且没有被修复，
  它们不会自动变好；请以 b356 装好后新录的片段为准。

五、回退

  卡根 NOVA13.BIN + NOVAZH.BIN + NOVAZH2.BIN 一起换回：
    b355: NOVA13.BIN 526,480 B 262c29575586ab1d0a633440f20640ae5c58d8c6
          NOVAZH.BIN 1,097,760 B e28e5690a6e0786a20ca3b1f1893bfd1268a7503
          NOVAZH2.BIN 376,996 B e66c8d5c7b54d7a94c614be6c48528851702f51d
    b354: NOVA13.BIN 525,936 B de18b95e6cb843ea03b0f4d1748ce3e8729afab4
          NOVAZH.BIN 1,095,904 B 0d4f0bdf3a1f77724c5a2d86271e302ce5a871b3
          NOVAZH2.BIN 376,224 B 12a162746334845dff1dbb12ca94b23042385e35
"""

write_txt(os.path.join(ROOT, '安装说明.txt'), README)
write_txt(os.path.join(ROOT, 'b356-更新说明.txt'), NOTE)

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
    patch_lines += list(difflib.unified_diff(a, b, fromfile='b352/' + rel, tofile='b356/' + rel, n=3, lineterm=''))
open(os.path.join(ROOT, 'b356-源码改动.patch'), 'w', encoding='utf-8', newline='\n').write('\n'.join(patch_lines) + '\n')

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
