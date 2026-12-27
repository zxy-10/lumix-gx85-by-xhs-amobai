import difflib, hashlib, os, shutil, zipfile

DESK = r'D:\19426\桌面'
NAME = 'NOVA-b370-中文固件-发布包'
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

README = """NOVA 中文固件 b370  安装说明
================================

一、卡里要放哪些文件（全部放在卡根目录，不要放进任何文件夹）

    GX80LDR.BIN      引导器，2,048 字节
    NOVA13.BIN       固件本体（这一版：527,492 字节）
    NOVALANG.BIN     界面语言包
    NOVAZH.BIN       中文字库（与 b369 相同：1,092,976 字节）
    NOVAZH2.BIN      中文点阵字库（与 b369 相同：375,348 字节）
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

  本次只改了 NOVA13.BIN；字库与 b369 相同，回退时只需换 NOVA13.BIN：
    b369: NOVA13.BIN 526,916 B b9967d6de97286d682950a3843d165b425659003
          NOVAZH.BIN 1,092,976 B c0e829f3f9f97dd4570c14dacf0aac085c5967d7
          NOVAZH2.BIN 375,348 B aa8dc9d03a7c3254e0717515559aa2333f9a3ca7
  若回退到 b358 或更早，字库也一起换回（见相应安装说明）。
  NOVALANG / NOVALUTS / IDX / GX80LDR 不用动。
"""

NOTE = """b370 相比 b369 的改动：光晕独立 3 档 + 光晕先于颗粒
====================================================

一、光晕按新规格写进相机 NOVA 颗粒实现（g9g_halation_band）

  目标规格（固定常量）：HAL_G=87、HAL_B=46、THR=170、HI=247；b370 光晕独立 3 档：Low/Standard/High 固定增益 250/400/600；不再和颗粒开关绑定；
  256 项软阈值 LUT → 逐像素亮度掩膜 → 三尺度盒式模糊 → 加权 115/84/56 →
  p=min((h*GAIN)>>8,255) → 固定色度饱和加法。相机没有 8MB 工作内存，
  因此按“降分辨率/分带”实现，逐像素 5px/40px 验收不等价。

  相机实现（b370）：
  · 160 宽掩膜格网；LUT 建一次；网格值 = 该格内 LUT[Y] 的平均（源 Y 作亮度，
    不是逐像素 RGB 重算）。
  · 三个独立尺度：半径 2 / 4 / 5 个格，每层 3 次水平 + 3 次垂直盒式模糊
    （由滑窗 O(1) 实现），全部从同一份原始 mask 出发，不级联。
  · 权重 115/84/56；光晕独立三档 Low/Standard/High = 250/400/600（另有 Off），与颗粒开关互不绑定。
    b370 在 nova_g9_blend 中先算光晕，再把颗粒做在光晕之上；颗粒关闭时光晕仍可单独工作。
  · 相机真实路径 fmt=0：每个水平像素对先解成 RGB，做字面饱和加法
    R+=p、G+=(p*87)>>8、B+=(p*46)>>8，再编码回 Y/平均 CbCr；这样白高光核心
    加满后仍是白，不会像纯 YCbCr 近似那样偏粉。fmt=1 仍走 Y/Cb/Cr 近似系数
    （Y+=p*133/256、Cb-=p*49/256、Cr+=p*88/256）。黑白卷加亮度不加色度。
  · 不使用 full[5]；band 外按列自适应镜像/边缘；顶部 band 带 16 行 mask 历史 +
    8 行边界猜测；跨带用 max(真实, 猜测)。
  · 工作内存：两个可复用 8bit 格网（mask/work）+ 一个 16bit 累加格网，
    160×96 格 ≈ 61,440 B，加跨带状态 4,000 B；无整帧缓冲。
  · 整机剩余 RAM：44,312 B（b367 为 92,440 B；为了格网多用了约 47 KB）。

  主机同源验证（libg9g_b370.dll，非真机）：
  · 黑底 + 200×200 白块（1920×1080，fmt=0，GAIN=400）：5px 外 RGB 增量约
    1:0.332:0.175，20px 约 1:0.347:0.195，白块核心保持 255,255,255；
    b369 的亮度增量明显低于 b368（示例照片 maxYdelta 从 132 降到约 97），
    若仍觉得强/弱可继续改固定 GAIN 后重编。
  · 中线以上/跨线/中线以下（半径20、满白）两 band vs 整幅最大差 0/3/9（fmt=0）；
    fmt=0、fmt=1 都检查；颗粒 108 组 bit-exact；B&W 光晕不改色度。
  · 全尺寸 640×480 到 4592×3448、1:1、3:4、9:16 均能产生光晕，没有静默空环。

二、菜单调整（按用户要求）

  · 恢复“Film halation”独立菜单：Off / Low / Standard / High；grain_apply 不再强迫光晕开关。
  · 删除“Grain size”选项；颗粒强度与尺寸合并：低=细、标准=中、高=粗。
    Grain (photos) 标签同步改为 Low/Fine、Standard/Mid、High/Coarse。
  · 颗粒颜色、颗粒引擎、日期水印等其它项保留。
  · NOVA.CFG 旧键 grain_sz / halation 仍能读取但会被上述固定逻辑覆盖。

三、构建与回退

  · NOVA13.BIN 527,492 字节，_end 0x008ffae8，剩余 44,312 字节 RAM，
    0 warning / 0 error，sha1 b43cb20c75b49b6a50e85401f5c0b3de402c2629
  · 字库与 b368 相同：
    NOVAZH.BIN   1,092,976 B c0e829f3f9f97dd4570c14dacf0aac085c5967d7
    NOVAZH2.BIN  375,348 B aa8dc9d03a7c3254e0717515559aa2333f9a3ca7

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

  · NOVA13.BIN 527,492 字节，_end 0x008ffae8，剩余 44,312 字节 RAM，
    0 warning / 0 error，sha1 b43cb20c75b49b6a50e85401f5c0b3de402c2629
  · mkv13：717 address literals and 8 byte/word encodings, 4 layout constants rewritten in 45 files; 0 unresolved
  · 字库与 b368 相同：
    NOVAZH.BIN   1,092,976 B c0e829f3f9f97dd4570c14dacf0aac085c5967d7
    NOVAZH2.BIN  375,348 B aa8dc9d03a7c3254e0717515559aa2333f9a3ca7

六、验证

  1) 视频回归：隐藏画质 60p 200M 等仍能正常回放/相册可见；
  2) 颗粒：真实胶片 Fine/Medium 的 标准/高，观感应与 b360 一致，主观速度应更快；
     再试相机 Rough（柔光）与颗粒关闭；
  3) 光晕/菜单（b370 独立 3 档，先光晕后颗粒）：
     - 风格 → 颗粒与质感：应能看到 Film halation（Off/Low/Standard/High），且不再看到 Grain size；
     - Grain (photos) 的 Low/Standard/High 分别对应细/中/粗颗粒（强度也随档位）；
     - 暗背景强点光源（路灯/LED/车灯）：高光外应出现柔和的宽幅红橙光晕，中心不被额外保护，
       边缘不应有硬环/方形边界；相机端是降分辨率近似，边缘柔和度与宽度以成片为准；
     - 换蓝霓虹/冷白 LED：仍应偏红橙；黑白卷：光晕应为中性亮度不偏红；
     - 把灯管放在中线以上/跨中线/紧贴中线：检查无横向硬切；
     - 颗粒关闭、日期水印各种组合；RAW 不受影响；
     - 三档分别使用固定增益 250/400/600；若整体过强/过弱，告诉我调整这三个值；
     - 连拍/短 burst 抽查；若出现异常，请把照片留在卡上并插回电脑；
  4) 惯性：主菜单/子页长列表、长 picker（例如 Video 页选项）快速滑动松手，
     应平滑滑行后停下；滑到顶部/底部有回弹；滑行中点击应只停住不误触；
     滑块、胶片架、键盘上下应保持原行为；
  5) 日期水印/视频/4K 24p/Open gate 回归。

七、回退

  卡根 NOVA13.BIN 换回 b369（字库相同，不用动）：
    NOVA13.BIN 526,916 B b9967d6de97286d682950a3843d165b425659003
  光晕/惯性/颗粒提速都随 NOVA13.BIN 一起回退。
"""

write_txt(os.path.join(ROOT, '安装说明.txt'), README)
write_txt(os.path.join(ROOT, 'b370-更新说明.txt'), NOTE)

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
    patch_lines += list(difflib.unified_diff(a, b, fromfile='b352/' + rel, tofile='b370/' + rel, n=3, lineterm=''))
# level.c / level.h: unchanged since b333, so b333 is the b352 baseline
for rel in ('src/level.c', 'src/level.h'):
    a = open(os.path.join(BASE, rel), encoding='utf-8', errors='replace').read().splitlines()
    b = open(os.path.join(MAIN, rel), encoding='utf-8', errors='replace').read().splitlines()
    patch_lines += list(difflib.unified_diff(a, b, fromfile='b352/' + rel, tofile='b370/' + rel, n=3, lineterm=''))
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
                                             fromfile='b352/src/fw.c', tofile='b370/src/fw.c', n=3, lineterm=''))
open(os.path.join(ROOT, 'b370-源码改动.patch'), 'w', encoding='utf-8', newline='\n').write('\n'.join(patch_lines) + '\n')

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
