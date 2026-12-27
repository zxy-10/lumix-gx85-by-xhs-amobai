import difflib, hashlib, os, shutil, zipfile

DESK = r'D:\19426\桌面'
NAME = 'NOVA-b366-中文固件-发布包'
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

README = """NOVA 中文固件 b366  安装说明
================================

一、卡里要放哪些文件（全部放在卡根目录，不要放进任何文件夹）

    GX80LDR.BIN      引导器，2,048 字节
    NOVA13.BIN       固件本体（这一版：525,952 字节）
    NOVALANG.BIN     界面语言包
    NOVAZH.BIN       中文字库（与 b365 相同：1,092,976 字节）
    NOVAZH2.BIN      中文点阵字库（与 b365 相同：375,348 字节）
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

  本次只改了 NOVA13.BIN；字库与 b365 相同，回退时只需换 NOVA13.BIN：
    b365: NOVA13.BIN 526,944 B 804f7d8c018eb7b9cc30dc3d60f853f08732b792
          NOVAZH.BIN 1,092,976 B c0e829f3f9f97dd4570c14dacf0aac085c5967d7
          NOVAZH2.BIN 375,348 B aa8dc9d03a7c3254e0717515559aa2333f9a3ca7
  若回退到 b358 或更早，字库也一起换回（见相应安装说明）。
  NOVALANG / NOVALUTS / IDX / GX80LDR 不用动。
"""

NOTE = """b366 相比 b365 的改动：CineStill 800T 环形光晕模型
====================================================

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

二、电影卷光晕改为 CineStill 800T 环形模型

  依据：CineStill 800T 高光周围应是“环形晕影”，不是从高光中心均匀渗出的光斑；
  片基反射在 r_c 处形成亮环，中心被菲涅尔反射抑制，色相由乳剂层序决定。

  b366 实现（全部在原有 128 宽格网内，无额外整帧缓冲）：
  · 触发阈值：归一化亮度约 0.72~0.75。
      - 面积项：格网单元平均 Y 184..225（0.722..0.882）；
      - 点项：单元峰值 Y 190..255（0.745..1.0）；
      - 强度起点 0.30（刚过阈值也有可见但克制的红晕，不是硬开关）。
  · 环形 PSF：粗 2x2 场 − 窄内场（KO/KI = 256/230，blur pass=0）。
      - 中心被扣减，实测大面积过曝 R40 在 Y=190 时环峰/中心≈7.5，Y=230 时≈5.1；
      - 点光源径向剖面：中心≈0，r≈20 开始起、r≈24 达峰（1920 画幅），r≈44 已衰减到 2.6、
        r≈52 归零 → 内缘较锐、外缘拖尾；
      - 环峰半径约 1.2% 画幅宽（1920 上约 24px，16MP 上约 57px；35mm 上约 0.45mm，
        对应 n=1.5 时 d≈0.25mm；受 128 格网分辨率限制为近似值，并非任意 d 的精确解）。
  · 色相固定：每单位 Y 增量加 Cr +0.718Y、Cb −0.451Y（8bit 四舍五入），即
      R:G:B = 1.00:0.32:0.10，与光源原始颜色无关。
      - 主机实测环平均增量：R 28.4 / G 8.86 / B 2.70 → G/R=0.312、B/R=0.095；
      - 蓝光源（高 Y + 蓝 chroma）同一环：G/R=0.311、B/R=0.094，色相不随源色变。
  · 去掉了 b365 的 highlight-centre screen 因子（中心抑制改由 DoG 扣减完成），
    环不再被压成模糊光斑；仍不读 full[5]，不依赖源色度。
  · 强度档：低/标准/高 = 90/150/220（约 0.35/0.59/0.86）；实测 R40 圆盘环峰 Y 增量：
      Y=175→0、184→4.58、190→8.51、195→8.55、210→10.4、230→16.69、255→32.32；
      过曝越高环越强，符合“高光过曝敏感”。
  · 跨带/接缝沿用 b365 的自适应 padding + 12 行历史 + 4 行猜测渐变。环形 PSF 支撑变窄，
    复查结果更好：中线以上/跨中线/混合场景两 band vs 整幅均 0 差异；紧贴中线无单行台阶；
    仅中线以下高光仍无上半光晕（物理限制）。
  · 样片 P1170091/92（LED）：环峰 Y 增量最大 57/62；P1170090（亮屏）：最大 97。
    注意：按 0.72 阈值，亮屏白字本身属于过曝，会看到围绕白字的红橙环；
    这是模型按阈值工作的结果，夜景路灯/LED/车灯等暗背景强点光源才是典型场景；
    若觉得亮屏环过多，可先用“低”档（0.35）或告诉我提高阈值。
  · 内存：128 格网仍用共享 g_work（14,518 B）；跨带状态 2,176 B BSS；无整帧缓冲；
    整机 free RAM 96,152 B；环计算没有额外 blur pass（pass=0），反而更省时。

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

  · NOVA13.BIN 525,952 字节，_end 0x008f3068，剩余 96,152 字节 RAM，
    0 warning / 0 error，sha1 5d72e885177e9ae49b8c16e99b06505c2cfba149
  · mkv13：717 address literals and 8 byte/word encodings, 4 layout constants rewritten in 45 files; 0 unresolved
  · 字库与 b365 相同：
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
     - 灯管完全在中线以下：中线以上仍可能缺上半环（固有限制）；
     - 亮屏白字：按 0.72 阈值会出现围绕白字的红橙环；若过多先试“低”档，或告诉我调阈值；
     - 颗粒关闭只开光晕；真实胶片+光晕；柔光+光晕；黑白卷（纯亮度）；
     - 连拍/短 burst 抽查；若出现整屏红/异常，请把照片留在卡上并插回电脑；
  4) 惯性：主菜单/子页长列表、长 picker（例如 Video 页选项）快速滑动松手，
     应平滑滑行后停下；滑到顶部/底部有回弹；滑行中点击应只停住不误触；
     滑块、胶片架、键盘上下应保持原行为；
  5) 日期水印/视频/4K 24p/Open gate 回归。

七、回退

  卡根 NOVA13.BIN 换回 b365（字库相同，不用动）：
    NOVA13.BIN 526,944 B 804f7d8c018eb7b9cc30dc3d60f853f08732b792
  光晕/惯性/颗粒提速都随 NOVA13.BIN 一起回退。
"""

write_txt(os.path.join(ROOT, '安装说明.txt'), README)
write_txt(os.path.join(ROOT, 'b366-更新说明.txt'), NOTE)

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
    patch_lines += list(difflib.unified_diff(a, b, fromfile='b352/' + rel, tofile='b366/' + rel, n=3, lineterm=''))
# level.c / level.h: unchanged since b333, so b333 is the b352 baseline
for rel in ('src/level.c', 'src/level.h'):
    a = open(os.path.join(BASE, rel), encoding='utf-8', errors='replace').read().splitlines()
    b = open(os.path.join(MAIN, rel), encoding='utf-8', errors='replace').read().splitlines()
    patch_lines += list(difflib.unified_diff(a, b, fromfile='b352/' + rel, tofile='b366/' + rel, n=3, lineterm=''))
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
                                             fromfile='b352/src/fw.c', tofile='b366/src/fw.c', n=3, lineterm=''))
open(os.path.join(ROOT, 'b366-源码改动.patch'), 'w', encoding='utf-8', newline='\n').write('\n'.join(patch_lines) + '\n')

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
