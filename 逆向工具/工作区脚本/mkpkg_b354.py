import difflib, hashlib, os, shutil, zipfile

DESK = r'D:\19426\桌面'
NAME = 'NOVA-b354-中文固件-发布包'
ROOT = os.path.join(DESK, NAME)
CARD = os.path.join(ROOT, '卡内文件')
PREV = os.path.join(DESK, 'NOVA-b352-中文固件-发布包', '卡内文件')
SRC = r'D:\19426\桌面\NOVA_CN-main\out\cn\cam13\GX80LDR_nova.BIN'
ZH = r'D:\19426\桌面\NOVA_CN-main\out\NOVAZH.BIN'
ZH2 = r'D:\19426\桌面\NOVA_CN-main\out\NOVAZH2.BIN'
SHUTTER = os.path.join(DESK, 'SHUTTER.WAV')
BAK353 = r'D:\19426\桌面\NOVA_CN-main\tmp\b353-premerge'
BAK354 = r'D:\19426\桌面\NOVA_CN-main\tmp\b354-premerge'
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

README = """NOVA 中文固件 b354  安装说明
================================

一、卡里要放哪些文件（全部放在卡根目录，不要放进任何文件夹）

    GX80LDR.BIN      引导器，2,048 字节
    NOVA13.BIN       固件本体（这一版：525,936 字节）
    NOVALANG.BIN     界面语言包
    NOVAZH.BIN       中文字库（这一版重打：1,095,904 字节）
    NOVAZH2.BIN      中文点阵字库（这一版重打：376,224 字节）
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
    b353: NOVA13.BIN 525,936 B 18a92e5dd2ee7aab64e19e815e906e5047de7690
          NOVAZH.BIN 1,092,294 B 985ae787fa89dc24ff1661e6cfe235854d024d65
          NOVAZH2.BIN 374,382 B 0c056d27df1742f56ec8421098122e27c5b04fc4
    b352: NOVA13.BIN 524,464 B 7803f888bdc6eec5326ff831188f816e33df4930
          NOVAZH.BIN 1,092,134 B f3fc6cd7457ff723d030e45e01cf17e3054f5e18
          NOVAZH2.BIN 374,326 B 77ea2a98b91b50af2f70dc748f150cb85584f839
  NOVALANG / NOVALUTS / IDX / GX80LDR 不用动。
"""

NOTE = """b354 相比 b352 的改动
============================
（= b353 已合入的官方 b346 底层修复 + 本轮日期水印/翻译/收藏按钮修复；
  日期水印布局与菜单布局保持 b344，本地 b345～b352 功能全部保留）

一、b353 已合入的官方 b346 底层修复

  · nova_scratch 竞态：拆成 nova_scratch_busy_cfg（NOVA 任务 cfg_serialize）
    与 nova_scratch_busy_cam（UI 任务 g9cs_save / g9cs_commit_job）；
    修复入口看到任一置位就让路一帧，配置保存不再踩掉胶片机设置 undo 备份。
  · 视频文件修复链（b337～b346）：
      - 隐藏画质 / 隐藏 FHD 录后文件修复：4 深队列、settled 判定、重试/失败计数、
        PANA 标记放宽、分块拷贝改用 nova_scratch、PANA 读取扩到完整 6 KiB；
      - 隐藏画质 validator 的 QV_PRO（is_pro_key 0x2d7340 -> 标准 AAC）补丁，
        从根上绕开原厂 LPCM 40 字节尾 Bug；隐藏 FHD 的 PANA 头 'J'->'H' 与
        QFH / consumer rate class 重写；4:3 open gate 的 'FB' / 'QSD' 文件不误改；
      - vq_trace_tick 同时核对 S+0x1db 与 S2+0x8f5（红点键/快门键路径一致）；
      - 修复提示改为通用的 “clip marked playable:” / “clip playback mark FAILED:”。
  · NOVA.CFG：序列化尾部空间预算修正（looktune/fav/s9/end 各留余量，不越 6,144 B）；
    数值解析最多 9 位数字、损坏值回退默认；looktune 索引解析加 1000 上限。
  · feat_vq_is_hidden() 导出；tools/mksites.py 把 feat.c:QV_PRO 加入 JOURNAL_ONLY。

二、b354 本轮修复（按 b333 缺陷清单）

  · 日期水印（g9grain.c，仅算法/抗锯齿/色度，布局不动）：
      - 七段数码管改为“有符号距离”单次求值（glyph_sd_7seg / seg_dist_h/v），
        去掉每像素最多 20 次 hit + 8 次 edge 的重复探测；保留 b344 几何
        （H/24 字号、gap=t 段缝）与本地 b346 撇号形状；
      - 点阵光晕改为搜索相邻点阵格（dot_sd），不再被硬切成方块；
      - YUV 4:2:2 / 4:2:0 色度改为按色度对取最强 alpha 一次写入
        （stamp_chroma_put），修复奇数像素被跳过造成的 1 px 偏色条。
  · 胶片架收藏按钮：fav ? "Saved" -> "Starred"，中文显示“已收藏”而非“已保存”。
  · 恢复 b333 剪掉的 23 条仍在使用的中文翻译（来自 b346 zh.txt）：LIVE LUT、
    LOADS LIVE、Saved NOVA、Language、Loaded、Hold MENU、Rating、Touch control、
    Start-up indicator、Status chip in live view、Red frame while recording、
    Remove 29:59 limit、Open NOVA with、Try live、restore default、VLogL、ROLLEI、
    Exposure comp. in M、Limit check not as expected、图像/触摸/颗粒/时限等 hook 告警；
    并新增 Starred（已收藏）。
  · 已核对：gen/mkluts.py 的 cap:/n 语法错误与 src/donate_img.h 的 412 B 注释，
    本地源码树此前已修正，无需再改；不涉及固件。
  · 4K bitrate 实验项在本地版本中已移除，不适用其编码器 w17 坑。

三、布局不变

  · g9grain.c 的字号仍是 H/24（16 MP 约 143 px）、段缝 gap=t（约 8 px）、
    颜色 / 位置 / 光晕半径不变；
  · 本地日期写法（'YY 年份、撇号、点阵撇号）、柔光引擎、微调与菜单布局、
    Ultraviolet / 4K bitrate 的精简均不变；
  · 未采用 b346 的 H/20 字号、gap=t+2 及上游菜单/字库精简。

四、字库（zh.txt 更新后重打）

  · NOVAZH.BIN   1,095,904 字节 0d4f0bdf3a1f77724c5a2d86271e302ce5a871b3
    NOVAZH2.BIN   376,224 字节 12a162746334845dff1dbb12ca94b23042385e35
  · 629 条字符串、869 个汉字、6 套字体；zh_verify 抽样 168 字形 0 mismatch。

五、体积 / 校验 / 验证

  · NOVA13.BIN 525,936 字节，_end 0x008f2ce8，剩余 97,048 字节 RAM，
    0 warning / 0 error，sha1 de18b95e6cb843ea03b0f4d1748ce3e8729afab4
  · mkv13：716 address literals and 8 byte/word encodings, 4 layout constants rewritten in 45 files; 0 unresolved
  · 建议验证：
      1) 隐藏画质（FHD 30p 200M ALL-I）录一段 → 停录约 1 秒 → 相机内播放，确认可播且有音频；
      2) 进菜单保存一次胶片机设置（Custom Set）→ 重启确认相机设置未变；
      3) 日期水印七段拍一张：字号 / 8 px 段缝 / 位置应与 b344 一样，光晕边缘不应有方块；
      4) 日期水印点阵拍一张：点阵光晕应连续，不再是方形硬边；
      5) 胶片架收藏按钮的英文应为 Starred，中文应为“已收藏”；
      6) 菜单“隐藏画质”说明应显示“停录约 1 秒后自动改成可回放标签…”；
      7) 微调菜单/状态提示中出现 LIVE LUT、保存 NOVA、触摸控制等条目时应为中文。

六、回退

  卡根 NOVA13.BIN + NOVAZH.BIN + NOVAZH2.BIN 一起换回：
    b353: NOVA13.BIN 525,936 B 18a92e5dd2ee7aab64e19e815e906e5047de7690
          NOVAZH.BIN 1,092,294 B 985ae787fa89dc24ff1661e6cfe235854d024d65
          NOVAZH2.BIN 374,382 B 0c056d27df1742f56ec8421098122e27c5b04fc4
    b352: NOVA13.BIN 524,464 B 7803f888bdc6eec5326ff831188f816e33df4930
          NOVAZH.BIN 1,092,134 B f3fc6cd7457ff723d030e45e01cf17e3054f5e18
          NOVAZH2.BIN 374,326 B 77ea2a98b91b50af2f70dc748f150cb85584f839
"""

write_txt(os.path.join(ROOT, '安装说明.txt'), README)
write_txt(os.path.join(ROOT, 'b354-更新说明.txt'), NOTE)

# source-level diff against b352 (files changed since b352)
changed = [
    (BAK353, 'src_expo.c', 'src/expo.c'),
    (BAK353, 'src_feat.c', 'src/feat.c'),
    (BAK353, 'src_feat.h', 'src/feat.h'),
    (BAK353, 'src_g9_camset.c', 'src/g9_camset.c'),
    (BAK353, 'src_pages.c', 'src/pages.c'),
    (BAK353, 'tools_mksites.py', 'tools/mksites.py'),
    (BAK353, 'cn_lang_zh.txt', 'cn/lang/zh.txt'),
    (BAK354, 'src_g9grain.c', 'src/g9grain.c'),
    (BAK354, 'src_menu.c', 'src/menu.c'),
]
patch_lines = []
for bak, oldname, rel in changed:
    a = open(os.path.join(bak, oldname), encoding='utf-8', errors='replace').read().splitlines()
    b = open(os.path.join(MAIN, rel), encoding='utf-8', errors='replace').read().splitlines()
    patch_lines += list(difflib.unified_diff(a, b, fromfile='b352/' + rel, tofile='b354/' + rel, n=3, lineterm=''))
open(os.path.join(ROOT, 'b354-源码改动.patch'), 'w', encoding='utf-8', newline='\n').write('\n'.join(patch_lines) + '\n')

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
