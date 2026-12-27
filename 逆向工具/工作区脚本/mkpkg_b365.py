import difflib, hashlib, os, shutil, zipfile

DESK = r'D:\19426\桌面'
NAME = 'NOVA-b365-中文固件-发布包'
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

README = """NOVA 中文固件 b365  安装说明
================================

一、卡里要放哪些文件（全部放在卡根目录，不要放进任何文件夹）

    GX80LDR.BIN      引导器，2,048 字节
    NOVA13.BIN       固件本体（这一版：526,944 字节）
    NOVALANG.BIN     界面语言包
    NOVAZH.BIN       中文字库（与 b364 相同：1,092,976 字节）
    NOVAZH2.BIN      中文点阵字库（与 b364 相同：375,348 字节）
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

  本次只改了 NOVA13.BIN；字库与 b364 相同，回退时只需换 NOVA13.BIN：
    b364: NOVA13.BIN 526,480 B d454dc4bf82f3fe78c0982366f710e6ea0ddd579
          NOVAZH.BIN 1,092,976 B c0e829f3f9f97dd4570c14dacf0aac085c5967d7
          NOVAZH2.BIN 375,348 B aa8dc9d03a7c3254e0717515559aa2333f9a3ca7
  若回退到 b358 或更早，字库也一起换回（见相应安装说明）。
  NOVALANG / NOVALUTS / IDX / GX80LDR 不用动。
"""

NOTE = """b365 相比 b364 的改动（复查修复）
================================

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

二、复查 b364：修“中线以上/紧贴中线高光”的残余接缝

  复查方法：用 1920x1080 合成高光，分别放在中线以上、跨中线、紧贴中线（中心偏上）、
  仅中线以下，对比“两 band 输出”和“整幅调用”；再覆盖 1:1、4:5、16:9、4:3 等尺寸。

  发现的问题：
  · b364 对 band 外统一做“镜像”。当高光在**中线以上**时，镜像会把 8 格以外的
    高光反射成中线另一侧的“幻影光源”，使中线以上的光晕偏强、到中线突然掉下来：
    实测中线以上行 Y 增量 27 → 中线下方 12（整幅应为 13 → 12），最大差 15；
  · 紧贴中线/跨中线但上下不对称的高光，镜像在边界处也可能出现台阶（实测单行跳变 68）；
  · b364 的 12 行历史只能保证“中线以下”与整幅一致，边界处仍取决于顶部 band 的猜测。

  b365 修复：
  · 按列自适应 padding：顶部 band 检查边界最后 8 行（每格峰值 Y≥232 视为有近溢出高光）：
      - 有过曝高光 → 镜像反射（跨中线高光保持对称，和整幅逐字节一致）；
      - 没有 → 复制边缘行（避免把中线上方的光反射成下方幻影）；
    混合场景中，各列独立选择：中线以上高光列用边缘、跨中线高光列用镜像；
  · 顶部 band 额外保存“边界下方 4 行格网猜测”，底部 band 在边界下方 4 格内从该猜测
    渐变到自己的真实源；这样边界处两 band 的格网一致，任何近似都被摊到 4 格内，
    不再形成单行台阶；
  · 主机复查结果：
      - 中线以上高光：两 band 与整幅结果**完全一致（0 差异）**，无台阶；
      - 跨中线对称高光：**完全一致（0 差异）**；
      - 中线以上 + 跨中线混合场景：**完全一致（0 差异）**；
      - 紧贴中线/不对称高光：边界单行跳变 68 → 11，光晕连续（近边界略强于整幅，属于猜测）；
      - 仅中线以下高光：顶部 band 看不到未来行，中线以上仍缺上半光晕（固有限制），
        边界跳变约 11~12；
      - 4:3/16:9/1:1/6000x4000：整幅 vs 两 band 最大差 0；4:5 与 3448x3448 最大差 8
        （边界 2~3）；640x480 最大差 17（非相机常用尺寸）；
      - fmt=0（真机 4:2:2）下“中线以上/跨中线”仍为 0 差异；
      - 颗粒 108 组 bit-exact、P1170090/91/92 样片光晕数值与 b364 一致。
  · 内存：历史 12×128=1,536 B + 边界猜测 4×128=512 B + 逐列标志 128 B =
    2,176 B BSS；仍无整帧缓冲；整机 free RAM 95,128 B（>95K）。
  · 说明：如果你把强光**完全放在中线以下**，中线以上仍会缺上半光晕；这是两个 band
    顺序处理、full[5] 又不可用时的物理限制。当前 LED 跨中线/在线上方都已无接缝。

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

  · NOVA13.BIN 526,944 字节，_end 0x008f3468，剩余 95,128 字节 RAM，
    0 warning / 0 error，sha1 804f7d8c018eb7b9cc30dc3d60f853f08732b792
  · mkv13：717 address literals and 8 byte/word encodings, 4 layout constants rewritten in 45 files; 0 unresolved
  · 字库与 b364 相同：
    NOVAZH.BIN   1,092,976 B c0e829f3f9f97dd4570c14dacf0aac085c5967d7
    NOVAZH2.BIN  375,348 B aa8dc9d03a7c3254e0717515559aa2333f9a3ca7

六、验证

  1) 视频回归：隐藏画质 60p 200M 等仍能正常回放/相册可见；
  2) 颗粒：真实胶片 Fine/Medium 的 标准/高，观感应与 b360 一致，主观速度应更快；
     再试相机 Rough（柔光）与颗粒关闭；
  3) 光晕（当前卡上 halation=2 标准；再试 低/高）：
     - 灯管跨中线：光晕上下连续、无线状红带/硬切；b365 与整幅结果一致；
     - 灯管在中线以上：光晕应连续，不应在中线处掉一截；b365 与整幅结果一致；
     - 灯管完全在中线以下：中线以上仍可能缺上半光晕（固有限制）；如常用此类构图
       请告诉我，需要另找未来行数据来源；
     - 紧贴中线/不对称高光：应平滑过渡，不再有单行横截面；
     - 亮屏/白字：不应整屏泛红；普通亮区不应起晕；
     - 颗粒关闭只开光晕；真实胶片+光晕；柔光+光晕；黑白卷（纯亮度）；
     - 连拍/短 burst 抽查；若出现整屏红/异常，请把照片留在卡上并插回电脑；
  4) 惯性：主菜单/子页长列表、长 picker（例如 Video 页选项）快速滑动松手，
     应平滑滑行后停下；滑到顶部/底部有回弹；滑行中点击应只停住不误触；
     滑块、胶片架、键盘上下应保持原行为；
  5) 日期水印/视频/4K 24p/Open gate 回归。

七、回退

  卡根 NOVA13.BIN 换回 b364（字库相同，不用动）：
    NOVA13.BIN 526,480 B d454dc4bf82f3fe78c0982366f710e6ea0ddd579
  光晕/惯性/颗粒提速都随 NOVA13.BIN 一起回退。
"""

write_txt(os.path.join(ROOT, '安装说明.txt'), README)
write_txt(os.path.join(ROOT, 'b365-更新说明.txt'), NOTE)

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
    patch_lines += list(difflib.unified_diff(a, b, fromfile='b352/' + rel, tofile='b365/' + rel, n=3, lineterm=''))
# level.c / level.h: unchanged since b333, so b333 is the b352 baseline
for rel in ('src/level.c', 'src/level.h'):
    a = open(os.path.join(BASE, rel), encoding='utf-8', errors='replace').read().splitlines()
    b = open(os.path.join(MAIN, rel), encoding='utf-8', errors='replace').read().splitlines()
    patch_lines += list(difflib.unified_diff(a, b, fromfile='b352/' + rel, tofile='b365/' + rel, n=3, lineterm=''))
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
                                             fromfile='b352/src/fw.c', tofile='b365/src/fw.c', n=3, lineterm=''))
open(os.path.join(ROOT, 'b365-源码改动.patch'), 'w', encoding='utf-8', newline='\n').write('\n'.join(patch_lines) + '\n')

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
