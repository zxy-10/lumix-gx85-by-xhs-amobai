import difflib, hashlib, os, shutil, zipfile

DESK = r'D:\19426\桌面'
NAME = 'NOVA-b367-中文固件-发布包'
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

README = """NOVA 中文固件 b367  安装说明
================================

一、卡里要放哪些文件（全部放在卡根目录，不要放进任何文件夹）

    GX80LDR.BIN      引导器，2,048 字节
    NOVA13.BIN       固件本体（这一版：526,304 字节）
    NOVALANG.BIN     界面语言包
    NOVAZH.BIN       中文字库（与 b366 相同：1,092,976 字节）
    NOVAZH2.BIN      中文点阵字库（与 b366 相同：375,348 字节）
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

  本次只改了 NOVA13.BIN；字库与 b366 相同，回退时只需换 NOVA13.BIN：
    b366: NOVA13.BIN 525,952 B 5d72e885177e9ae49b8c16e99b06505c2cfba149
          NOVAZH.BIN 1,092,976 B c0e829f3f9f97dd4570c14dacf0aac085c5967d7
          NOVAZH2.BIN 375,348 B aa8dc9d03a7c3254e0717515559aa2333f9a3ca7
  若回退到 b358 或更早，字库也一起换回（见相应安装说明）。
  NOVALANG / NOVALUTS / IDX / GX80LDR 不用动。
"""

NOTE = """b367 相比 b366 的改动：复查渲染问题修复
========================================

一、颗粒渲染提速（观感不变，主机逐字节一致）

  · apply_row_1()：两套核都满足 kc + 4*ka + 4*kd == 64，把 m0 项提出：
    f = m0 + ((ka*(sa-4*m0) + kd*(sb-4*m0) + 32) >> 6)，每像素少一次乘法；
  · step==1 路径按颗粒尺寸传入编译期常量（Fine 32/6/2；中/粗 24/7/3），
    让编译器做移位/加法的强度削减；step>1 路径保持原公式。
  · 主机同源 clang -O3 基准（16MP，Standard，Fine/Medium）：
      Fine   0.0325 s -> 0.0227 s（约 -30%）
      Medium 0.0315 s -> 0.0224 s（约 -29%）
    各尺寸/等级/类别/种子与 b360 逐字节一致；Coarse 仍走 apply_row_coarse。
    真机耗时待测（预计同比例受益）。

二、复查 b366 渲染：修中线附近光环被抹掉、中等过曝跨线接缝、方形环

  复查用 b366 源码 + 主机同源：逐像素环剖面、环/中心比、RGB 比例、中线以上/跨线/
  紧贴中线/中线以下点光源、Y=184/190/200/220/230/255 过曝、1:1/4:5/16:9/4:3、fmt=0。

  发现并修复的问题：
  1) 中线下方紧邻中线的高光，红环几乎被抹掉（实测点在 y=547 时 b366 环最大 0，整幅应为 27）。
     原因：b366 用“顶部猜测 与 底部真实源加权平均”做边界过渡；点在中线下方时顶部猜测
     是暗的，平均把底部真实高光压掉。
     修复：边界下方 4 格改为 max(真实, 猜测) —— 只允许猜测抬高，不允许压低真实源。
     实测 y=547 点：b366 环 0 → b367 环 17（与整幅最大 17 一致）；y=560 点 maxdiff 12。
  2) 中等过曝（Y=190..230）跨中线时出现接缝（b366 实测 straddle 最大差 22..33）。
     原因：镜像/边缘选择的阈值写死 232，高于新的 0.72 触发阈值 184，Y=200..230 的跨线光
     被当成“无高光”走了边缘复制。
     修复：逐列判断改用 HAL_M0（184）。实测 Y=190/200/230 跨线/以上/以下 maxdiff 0~1。
  3) 环形状是圆角方形（b366 用 0 次模糊 + 128 宽格网）。
     修复：内外场各 1 次 [1,2,1]/4 模糊，并把格网加宽到 160 宽（HAL_GW=160）。
     形状由方形 → 八边形近似；环峰半径 1920 上约 28~32px（约 1.6% 画幅宽，16MP 约 77px）。
     仍不是完美圆：160 宽格网的分辨率上限；更强圆形需更细格网或逐像素径向核。
  4) 8bit 色度截断使 B/R 偏高（b366 实测 0.13）。修复：Cb/Cr 四舍五入（+128）。
     实测环增量 R:G:B = 12.96 : 4.08 : 1.29 → G/R=0.314、B/R=0.099（目标 0.32/0.10）。
  5) 中心/环峰：KO/KI 从 256/230 调到 256/195，使大过曝区中心不过度清零：
     R40 圆盘 Y=190/210/230 时环峰/中心≈3.1/6.4/6.9（目标 3~8）；点光源中心仍被扣减。
  6) 阈值/强度：维持 M0=184、M1=225、P0=190、强度起点 0.30；档位增益改为
     低/标准/高 = 120/195/280（约 0.47/0.76/1.09）。
     实测 R40 环峰：Y=184→6.68、190→8.23、210→13.58、230→23.74、255→27.64；
     Y=175 仍为 0。
  7) 跨带/尺寸：中线以上/跨线/中线以下（半径20、Y255）vs 整幅 maxdiff 0；紧贴中线
     不对称高光 maxdiff 28 但边界无单行台阶；fmt=0 以上/跨线 maxdiff 0；
     1:1/4:5/16:9/4:3 抽查未见异常。

  主机样片（P1170090/91/92）：亮屏最大 Y 增量 67（环覆盖 33%）、LED 56/52。
  说明：按 0.72 阈值，亮屏白字会触发红橙环；夜景强点光源才是典型场景，亮屏环多可先用
  “低”档（120）或告诉我们提高阈值。

  内存：160 宽格网共 160×80 + 80×40 = 16,000 B（仍在共享 g_work 内，无额外整帧缓冲）；
  跨带状态 12+4+1 行 ×160 = 2,720 B BSS；整机 free RAM 92,440 B（>92K）；
  环网格比 b366 宽 25%，性能/内存略增；无额外模糊 pass（各 1 次）。

三、触摸菜单列表惯性（最小内存）

  · 列表与长 picker 松手后按速度继续滑行：复用已有 L.fling 字段；仅新增
    static int sh_fling（4 B）；无数组、无动态分配；BSS 净增 8 B；
  · |v|>150 px/s 才惯性，clamp ±4000；摩擦 tau≈330 ms；越界约 40 ms 停速并由
    spring 回弹；快速接停时只停住、不误触发点击/scrub；
  · 惯性期间刷新触摸命中区、滚动条 active、隐藏次要文字并让
    menu_animating() 非 0；键盘/滑块/胶片架逻辑不变；
  · 真机手感与边界回弹幅度待验；若过冲太大可降低 4000 上限或 over>70 阈值。

四、保留项与文档

  · b360 的 PANA 头/标签/相册修复、b359 的速率与等待提示、b358 的菜单/水平仪、
    b357 快门键停录检测等全部保留；字库与 b362 相同（未改 zh.txt）。
  · README.md / AGENTS.md / docs/USER_GUIDE_CN.txt 已同步新光晕/颗粒/惯性描述。

五、校验

  · NOVA13.BIN 526,304 字节，_end 0x008f3ee8，剩余 92,440 字节 RAM，
    0 warning / 0 error，sha1 dcfe675ebc3f3aaba0b5cee03bb40badd210e284
  · mkv13：717 address literals and 8 byte/word encodings, 4 layout constants rewritten in 45 files; 0 unresolved
  · 字库与 b366 相同：
    NOVAZH.BIN   1,092,976 B c0e829f3f9f97dd4570c14dacf0aac085c5967d7
    NOVAZH2.BIN  375,348 B aa8dc9d03a7c3254e0717515559aa2333f9a3ca7

六、验证

  1) 视频回归：隐藏画质 60p 200M 等仍能正常回放/相册可见；
  2) 颗粒：真实胶片 Fine/Medium 的 标准/高，观感应与 b360 一致，主观速度应更快；
     再试相机 Rough（柔光）与颗粒关闭；
  3) 光晕（当前卡上 halation=2 标准；再试 低/高）：
     - 暗背景 + 强点光源（路灯、LED、车灯、小灯珠）：高光外围应出现一圈红/橙环，
       中心仍亮白，环外渐隐；不是从中心均匀渗出的一团；
     - 换成蓝霓虹/冷白 LED：过曝后环仍应是红到橙红，不随光源偏蓝；
     - 把灯管放在中线以上/跨中线/紧贴中线：环应连续，无中线红带或单行台阶；
     - 特别试“点光源正好在中线下方几像素”：b366 会几乎无环，b367 应有环；
     - 灯管完全在中线以下：贴近中线时中线以上仍可能缺上半环（固有限制）；
     - 亮屏白字：按 0.72 阈值会出现围绕白字的红橙环；若过多先试“低”档，或告诉我调阈值；
     - 颗粒关闭只开光晕；真实胶片+光晕；柔光+光晕；黑白卷（纯亮度）；
     - 连拍/短 burst 抽查；若出现整屏红/异常，请把照片留在卡上并插回电脑；
  4) 惯性：主菜单/子页长列表、长 picker（例如 Video 页选项）快速滑动松手，
     应平滑滑行后停下；滑到顶部/底部有回弹；滑行中点击应只停住不误触；
     滑块、胶片架、键盘上下应保持原行为；
  5) 日期水印/视频/4K 24p/Open gate 回归。

七、回退

  卡根 NOVA13.BIN 换回 b366（字库相同，不用动）：
    NOVA13.BIN 525,952 B 5d72e885177e9ae49b8c16e99b06505c2cfba149
  光晕/惯性/颗粒提速都随 NOVA13.BIN 一起回退。
"""

write_txt(os.path.join(ROOT, '安装说明.txt'), README)
write_txt(os.path.join(ROOT, 'b367-更新说明.txt'), NOTE)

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
    patch_lines += list(difflib.unified_diff(a, b, fromfile='b352/' + rel, tofile='b367/' + rel, n=3, lineterm=''))
# level.c / level.h: unchanged since b333, so b333 is the b352 baseline
for rel in ('src/level.c', 'src/level.h'):
    a = open(os.path.join(BASE, rel), encoding='utf-8', errors='replace').read().splitlines()
    b = open(os.path.join(MAIN, rel), encoding='utf-8', errors='replace').read().splitlines()
    patch_lines += list(difflib.unified_diff(a, b, fromfile='b352/' + rel, tofile='b367/' + rel, n=3, lineterm=''))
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
                                             fromfile='b352/src/fw.c', tofile='b367/src/fw.c', n=3, lineterm=''))
open(os.path.join(ROOT, 'b367-源码改动.patch'), 'w', encoding='utf-8', newline='\n').write('\n'.join(patch_lines) + '\n')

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
