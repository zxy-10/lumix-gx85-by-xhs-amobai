import difflib, hashlib, os, shutil, zipfile

DESK = r'D:\19426\桌面'
NAME = 'NOVA-b353-中文固件-发布包'
ROOT = os.path.join(DESK, NAME)
CARD = os.path.join(ROOT, '卡内文件')
PREV = os.path.join(DESK, 'NOVA-b352-中文固件-发布包', '卡内文件')
SRC = r'D:\19426\桌面\NOVA_CN-main\out\cn\cam13\GX80LDR_nova.BIN'
ZH = r'D:\19426\桌面\NOVA_CN-main\out\NOVAZH.BIN'
ZH2 = r'D:\19426\桌面\NOVA_CN-main\out\NOVAZH2.BIN'
SHUTTER = os.path.join(DESK, 'SHUTTER.WAV')
BAK = r'D:\19426\桌面\NOVA_CN-main\tmp\b353-premerge'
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

README = """NOVA 中文固件 b353  安装说明
================================

一、卡里要放哪些文件（全部放在卡根目录，不要放进任何文件夹）

    GX80LDR.BIN      引导器，2,048 字节
    NOVA13.BIN       固件本体（这一版：525,936 字节）
    NOVALANG.BIN     界面语言包
    NOVAZH.BIN       中文字库（这一版重打：1,092,294 字节）
    NOVAZH2.BIN      中文点阵字库（这一版重打：374,382 字节）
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

  本次改了 NOVA13.BIN + NOVAZH.BIN + NOVAZH2.BIN 三个文件（只更新了 3 条与视频修复相关的文案），
  回退 b352 时这三个一起换回上一版即可（NOVALANG / NOVALUTS / IDX / GX80LDR 不用动）：
    NOVA13.BIN   b352 = 524,464 字节 7803f888bdc6eec5326ff831188f816e33df4930
    NOVAZH.BIN   b352 = 1,092,134 字节 f3fc6cd7457ff723d030e45e01cf17e3054f5e18
    NOVAZH2.BIN  b352 = 374,326 字节 77ea2a98b91b50af2f70dc748f150cb85584f839
"""

NOTE = """b353 相比 b352 的改动（合入官方 b346 底层修复；布局保持 b344）
====================================================================

一、合入官方 b346 的底层修复（视频文件修复链 + 共享缓冲竞态 + 配置边界）

  · nova_scratch 竞态：拆成 nova_scratch_busy_cfg（NOVA 任务的 cfg_serialize）与
    nova_scratch_busy_cam（UI 任务的 g9cs_save / g9cs_commit_job）；
    修复入口看到任一置位就让路一帧，配置保存不再踩掉胶片机设置的 undo 备份。
  · 视频文件修复链（b337～b346）：
      - 隐藏画质 / 隐藏 FHD 录制后的文件修复：4 深队列、settled 判定、重试与失败计数、
        PANA 标记放宽、分块拷贝改用 nova_scratch、PANA 读取扩到完整的 6 KiB；
      - 隐藏 FHD 的 QFH 标签与 consumer（H）头 / rate class 重写；4:3 open gate 的
        'FB' / 'QSD' 文件不再被误改；
      - 隐藏画质 validator 的 QV_PRO（AAC audio）补丁；vq_tick 同时核对 S2+0x8f5；
      - 视频修复提示从 “24.00p file marked playable:” 改为通用的
        “clip marked playable:” / “clip playback mark FAILED:”。
  · NOVA.CFG 序列化尾部空间预算修正（looktune / fav / s9 / end 各留足余量），
    避免写越 6,144 字节 nova_scratch；数值解析最多接受 9 位数字，损坏数值回退默认值；
    looktune 索引解析加 1000 上限。
  · feat_vq_is_hidden() 导出给 expo.c 共用 VQ_ID 表；tools/mksites.py 把
    feat.c:QV_PRO 加入 JOURNAL_ONLY，保持 warm-restart unhook 表一致。

二、布局：保持 b344，未动

  · g9grain.c 未修改：日期水印七段数码管仍是 143 px（H/24）、段缝 8 px（gap=t）、
    颜色 / 位置 / 光晕均与 b344 相同；
  · 本地已有的日期写法（'YY 年份、撇号）、点阵撇号、柔光引擎、微调与菜单布局，
    以及 Ultraviolet / 4K bitrate 的精简均保持不变；
  · 未采用 b346 的 H/20 字号、gap=t+2 及各上游菜单/字库精简。

三、语言包与字库（只改 3 条与本次行为相关的文案）

  · zh.txt 更新：隐藏画质说明（停录约 1 秒后自动改成可回放标签）、
    “clip marked playable: / clip playback mark FAILED:” 两条提示；
  · NOVAZH.BIN   1,092,294 字节 985ae787fa89dc24ff1661e6cfe235854d024d65
    NOVAZH2.BIN  374,382 字节 0c056d27df1742f56ec8421098122e27c5b04fc4

四、体积 / 校验 / 验证

  · NOVA13.BIN 525,936 字节，_end 0x008f2ce8，剩余 97,048 字节 RAM，
    0 warning / 0 error，sha1 18a92e5dd2ee7aab64e19e815e906e5047de7690
  · mkv13：716 address literals and 8 byte/word encodings, 4 layout constants rewritten in 45 files; 0 unresolved
  · 建议验证：
      1) 录 FHD 30p 200M ALL-I（隐藏画质）→ 停录约 1 秒 → 相机内播放确认可播；
      2) 进菜单保存一次胶片机设置（Custom Set）→ 重启确认相机设置未变；
      3) 日期水印七段拍一张：字号 / 8 px 段缝 / 位置应与 b344 一样；
      4) 微调菜单“隐藏画质”说明文字应显示为“停录约 1 秒后自动改成可回放标签…”。

五、回退

  卡根 NOVA13.BIN + NOVAZH.BIN + NOVAZH2.BIN 一起换回 b352；
    NOVA13.BIN   b352 = 524,464 字节 7803f888bdc6eec5326ff831188f816e33df4930
    NOVAZH.BIN   b352 = 1,092,134 字节 f3fc6cd7457ff723d030e45e01cf17e3054f5e18
    NOVAZH2.BIN  b352 = 374,326 字节 77ea2a98b91b50af2f70dc748f150cb85584f839
"""

write_txt(os.path.join(ROOT, '安装说明.txt'), README)
write_txt(os.path.join(ROOT, 'b353-更新说明.txt'), NOTE)

# source-level diff against b352 (only the files changed in this merge)
changed = [
    ('src_expo.c', 'src/expo.c'),
    ('src_feat.c', 'src/feat.c'),
    ('src_feat.h', 'src/feat.h'),
    ('src_g9_camset.c', 'src/g9_camset.c'),
    ('src_pages.c', 'src/pages.c'),
    ('tools_mksites.py', 'tools/mksites.py'),
    ('cn_lang_zh.txt', 'cn/lang/zh.txt'),
]
patch_lines = []
for oldname, rel in changed:
    a = open(os.path.join(BAK, oldname), encoding='utf-8', errors='replace').read().splitlines()
    b = open(os.path.join(MAIN, rel), encoding='utf-8', errors='replace').read().splitlines()
    patch_lines += list(difflib.unified_diff(a, b, fromfile='b352/' + rel, tofile='b353/' + rel, n=3, lineterm=''))
open(os.path.join(ROOT, 'b353-源码改动.patch'), 'w', encoding='utf-8', newline='\n').write('\n'.join(patch_lines) + '\n')

# zip the release folder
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
