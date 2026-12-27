import difflib, hashlib, os, shutil, zipfile

DESK = r'D:\19426\桌面'
NAME = 'NOVA-b355-中文固件-发布包'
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

README = """NOVA 中文固件 b355  安装说明
================================

一、卡里要放哪些文件（全部放在卡根目录，不要放进任何文件夹）

    GX80LDR.BIN      引导器，2,048 字节
    NOVA13.BIN       固件本体（这一版：526,480 字节）
    NOVALANG.BIN     界面语言包
    NOVAZH.BIN       中文字库（这一版重打：1,097,760 字节）
    NOVAZH2.BIN      中文点阵字库（这一版重打：376,996 字节）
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
    b354: NOVA13.BIN 525,936 B de18b95e6cb843ea03b0f4d1748ce3e8729afab4
          NOVAZH.BIN 1,095,904 B 0d4f0bdf3a1f77724c5a2d86271e302ce5a871b3
          NOVAZH2.BIN 376,224 B 12a162746334845dff1dbb12ca94b23042385e35
    b352: NOVA13.BIN 524,464 B 7803f888bdc6eec5326ff831188f816e33df4930
          NOVAZH.BIN 1,092,134 B f3fc6cd7457ff723d030e45e01cf17e3054f5e18
          NOVAZH2.BIN 374,326 B 77ea2a98b91b50af2f70dc748f150cb85584f839
  NOVALANG / NOVALUTS / IDX / GX80LDR 不用动。
"""

NOTE = """b355 相比 b354 的改动（高码率/隐藏画质：刚录完的那一条直接可播）
====================================================================

一、问题与根因（结合 b338～b341 实验记录）

  现象：隐藏画质录完 A，A 不能播；再录 B 之后 A 能播了，B 又不能播；
  同一份字节复制到别的目录却立刻能播。根因有两处，都不是码率或文件损坏：

  1. 事后修复会打开刚录的片子。相机对「刚录完的那一条」有内部记录状态；
     即使修复程序一个字都没改（只打开读一遍 PANA/盒结构），这条片子也会被
     播放器拒绝，直到下一次录像或重新插卡重扫——也就是「修复慢一条」。
     隐藏画质从 b337 起已经是 consumer-born（is_pro_key 被强制非专业，
     第一帧起就是 AAC + PANA 'H'，没有 LPCM 40 字节 Bug），本来不需要修。

  2. 相机媒体库账本 PRIVATE/PANA_GRP/PAVC/LUMIX/CONTENTS.D00 里，隐藏画质
     刚录的那条写成「格式未知 ff、明细空」的残条：相机画质记录表把隐藏档位
     标的类型是 2（不在菜单），收尾时按未知内容记账。下一条录像或重插卡
     重扫后账本被补全，所以又能播了。"正常条目 vs 隐藏残条"见 b340 记录。

二、b355 怎么改

  1. 隐藏画质选中且 is_pro_key 门生效时（vq_consumer），临时修复整套不跑：
     c24_fix_extra=0、fhd_rec_id 不采样 → 修复器连 p_fopen 都不做，
     刚录的那条保持相机写完后的原样。
  2. 画质记录表类型门 vq_type_gate：选中隐藏档位时把该行类型 2 改成 1
     （菜单档位），收尾时相机把 CONTENTS.D00 写成完整条目；切回相机菜单
     时改回 2。扫描式定位（RAM 表基址 v1.3 0x1d790ec，32 B/行，+0x1c 类型），
     任何布局不符就一个字节都不改；本版还支持隐藏档位之间直接切换时
     同步还原旧行、修改新行。
  3. 隐藏画质菜单说明改为“录制的片段按普通消费级文件写入，可直接在相机内
     播放”，不再提示要等一秒/留在拍摄画面。
  4. 4K 24p、Open gate 的停录修复路径完全不受影响。

  说明：b353/b354 合入的官方 b346 修复（nova_scratch 双标志竞态、隐藏 FHD
  队列/PANA 重写、QV_PRO、配置边界、日期水印 SDF/点阵光晕/色度对修复、
  收藏按钮与 23 条翻译等）全部保留；日期水印仍保持 b344 布局（H/24≈143 px、
  gap=t≈8 px），菜单布局不变。

三、字库（zh.txt 更新后重打）

  · NOVAZH.BIN   1,097,760 字节 e28e5690a6e0786a20ca3b1f1893bfd1268a7503
    NOVAZH2.BIN   376,996 字节 e66c8d5c7b54d7a94c614be6c48528851702f51d
  · 629 条字符串、871 个汉字、6 套字体；zh_verify 抽样 168 字形 0 mismatch。

四、体积 / 校验 / 验证

  · NOVA13.BIN 526,480 字节，_end 0x008f2f28，剩余 96,472 字节 RAM，
    0 warning / 0 error，sha1 262c29575586ab1d0a633440f20640ae5c58d8c6
  · mkv13：717 address literals and 8 byte/word encodings, 4 layout constants rewritten in 45 files; 0 unresolved
  · 建议验证：
      1) 设置隐藏画质（先试 FHD 60p 50M 或 100M）→ 录 3～5 秒 → 停录；
      2) 不用等，不用等录下一条，直接进回放播刚录的那一条：应可播；
      3) 再录一条、再立即回放，确认两条都正常；
      4) 在 200M / 100M / 50M 之间直接切换隐藏档位，各录一条，均应立即能播；
      5) 切回 Camera menu 录一条普通档位，确认相机菜单/画质正常；
      6) Open gate / 4K 24p 原有回放表现不变。

五、回退

  卡根 NOVA13.BIN + NOVAZH.BIN + NOVAZH2.BIN 一起换回：
    b354: NOVA13.BIN 525,936 B de18b95e6cb843ea03b0f4d1748ce3e8729afab4
          NOVAZH.BIN 1,095,904 B 0d4f0bdf3a1f77724c5a2d86271e302ce5a871b3
          NOVAZH2.BIN 376,224 B 12a162746334845dff1dbb12ca94b23042385e35
    b352: NOVA13.BIN 524,464 B 7803f888bdc6eec5326ff831188f816e33df4930
          NOVAZH.BIN 1,092,134 B f3fc6cd7457ff723d030e45e01cf17e3054f5e18
          NOVAZH2.BIN 374,326 B 77ea2a98b91b50af2f70dc748f150cb85584f839
"""

write_txt(os.path.join(ROOT, '安装说明.txt'), README)
write_txt(os.path.join(ROOT, 'b355-更新说明.txt'), NOTE)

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
    patch_lines += list(difflib.unified_diff(a, b, fromfile='b352/' + rel, tofile='b355/' + rel, n=3, lineterm=''))
open(os.path.join(ROOT, 'b355-源码改动.patch'), 'w', encoding='utf-8', newline='\n').write('\n'.join(patch_lines) + '\n')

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
