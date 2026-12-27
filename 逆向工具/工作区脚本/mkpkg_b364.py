import difflib, hashlib, os, shutil, zipfile

DESK = r'D:\19426\桌面'
NAME = 'NOVA-b364-中文固件-发布包'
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

README = """NOVA 中文固件 b364  安装说明
================================

一、卡里要放哪些文件（全部放在卡根目录，不要放进任何文件夹）

    GX80LDR.BIN      引导器，2,048 字节
    NOVA13.BIN       固件本体（这一版：526,480 字节）
    NOVALANG.BIN     界面语言包
    NOVAZH.BIN       中文字库（与 b363 相同：1,092,976 字节）
    NOVAZH2.BIN      中文点阵字库（与 b363 相同：375,348 字节）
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

  本次只改了 NOVA13.BIN；字库与 b363 相同，回退时只需换 NOVA13.BIN：
    b363: NOVA13.BIN 526,320 B 6de235e2900dff1ca7048387c035716ff61d75ef
          NOVAZH.BIN 1,092,976 B c0e829f3f9f97dd4570c14dacf0aac085c5967d7
          NOVAZH2.BIN 375,348 B aa8dc9d03a7c3254e0717515559aa2333f9a3ca7
  若回退到 b358 或更早，字库也一起换回（见相应安装说明）。
  NOVALANG / NOVALUTS / IDX / GX80LDR 不用动。
"""

NOTE = """b364 相比 b363 的改动
========================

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

二、光晕根因确认：full[5] 不是解码图像；改为 band-local 镜像 + 跨带历史

  用诊断固件（P1170095/96）在照片角落直接读取的缩略图：
  · 左缩略图 = full[5] 采样：显示的是黑白/二进制样式的“内存图案”，既不是当前
    拍摄场景，也不是上一张照片；右缩略图 = 当前 band 的 A：正常显示当前场景；
  · 元数据（有 ±1 的 JPEG 量化误差）：full[0]=0、full[1]=4592、full[2]=3448、
    full[3]/[4]≈band stride、full[5] 低 16 位为 0；同时确认真机 rq[0]=0（fmt=0，
    chroma 行数 = h），而之前主机模拟都按 fmt=1 测的。
  · 因此 b361 的满屏红、b363 中线红带都来自读 full[5]：它不是整幅 Y 源。

  b364 修复：
  · 完全不读 full[5]（/full[6]）；halation 只用当前 band 的 A；
  · 128 宽全局网格保持不变；band 外的 halo 边距用“边缘镜像”补齐（不再用整幅源）；
  · 顶部 band 把自己最后 12 行原始格网存到 BSS（12*128 = 1,536 B），底部 band 在
    边界上方复用这 12 行；这样上半画面高光能精确溢出到下半画面，中线不再出现
    横截面/红带；
  · 宿主验证：
    - 跨中线高光：两 band 输出与“整幅调用”逐字节一致（0 差异）；
    - 高光在中线以上：边界以下各行与整幅结果一致；中线以上因镜像略有不同（最多 15）；
    - 仅中线以下的高光：物理上无法向上溢出（顶部 band 看不到未来行），边界以上
      仍会缺上半光晕；这是两 band 顺序处理且没有可靠整幅源时的固有限制；
    - 干净样片 P1170091/92（LED）：Y 增量最大 69/88，红/橙光晕正常；
      P1170090（亮屏）：最大 40、覆盖 4.3%，不整屏泛红；
    - 按真机 fmt=0 重测：结果与 fmt=1 一致，无额外横纹；
    - 颗粒/色度 108 组 bit-exact 仍通过；
  · 内存：光晕网格仍用共享 g_work（12,800 B），新增历史 1,536 B BSS；
    无整帧缓冲；整机 free RAM 96,216 B（仍 >96K）；_end 0x008f3028。
  · 增益仍 215/345/475；面积/点阈值仍 210..232 / 246..255。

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

  · NOVA13.BIN 526,480 字节，_end 0x008f3028，剩余 96,216 字节 RAM，
    0 warning / 0 error，sha1 d454dc4bf82f3fe78c0982366f710e6ea0ddd579
  · mkv13：717 address literals and 8 byte/word encodings, 4 layout constants rewritten in 45 files; 0 unresolved
  · 字库与 b363 相同：
    NOVAZH.BIN   1,092,976 B c0e829f3f9f97dd4570c14dacf0aac085c5967d7
    NOVAZH2.BIN  375,348 B aa8dc9d03a7c3254e0717515559aa2333f9a3ca7

六、验证

  1) 视频回归：隐藏画质 60p 200M 等仍能正常回放/相册可见；
  2) 颗粒：真实胶片 Fine/Medium 的 标准/高，观感应与 b360 一致，主观速度应更快；
     再试相机 Rough（柔光）与颗粒关闭；
  3) 光晕（当前卡上 halation=2 标准；再试 低/高）：
     - 对着 LED 灯管/强反光拍：过曝高光周围应有暖红/橙光晕；
     - 把灯管放在画面垂直中线附近（跨中线）：光晕应连续，不应在 y=H/2 出现
       红带/横截面；b364 的跨中线高光与整幅处理一致；
     - 把灯管放在中线以上：中线以下的光晕应连续；放在中线以下：顶部 band 无法
       看到未来行，中线以上可能仍缺上半光晕（这是固有限制）；
     - 对着亮屏/白字拍：不应整屏泛红；普通亮区（没到过曝）不应起晕；
     - 颗粒关闭只开光晕；真实胶片+光晕；柔光+光晕；黑白卷（应纯亮度）；
     - 连拍/短 burst 抽查；若出现整屏红/异常，请把照片留在卡上并插回电脑；
  4) 惯性：主菜单/子页长列表、长 picker（例如 Video 页选项）快速滑动松手，
     应平滑滑行后停下；滑到顶部/底部有回弹；滑行中点击应只停住不误触；
     滑块、胶片架、键盘上下应保持原行为；
  5) 日期水印/视频/4K 24p/Open gate 回归。

七、回退

  卡根 NOVA13.BIN 换回 b363（字库相同，不用动）：
    NOVA13.BIN 526,320 B 6de235e2900dff1ca7048387c035716ff61d75ef
  光晕/惯性/颗粒提速都随 NOVA13.BIN 一起回退。
"""

write_txt(os.path.join(ROOT, '安装说明.txt'), README)
write_txt(os.path.join(ROOT, 'b364-更新说明.txt'), NOTE)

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
    patch_lines += list(difflib.unified_diff(a, b, fromfile='b352/' + rel, tofile='b364/' + rel, n=3, lineterm=''))
# level.c / level.h: unchanged since b333, so b333 is the b352 baseline
for rel in ('src/level.c', 'src/level.h'):
    a = open(os.path.join(BASE, rel), encoding='utf-8', errors='replace').read().splitlines()
    b = open(os.path.join(MAIN, rel), encoding='utf-8', errors='replace').read().splitlines()
    patch_lines += list(difflib.unified_diff(a, b, fromfile='b352/' + rel, tofile='b364/' + rel, n=3, lineterm=''))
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
                                             fromfile='b352/src/fw.c', tofile='b364/src/fw.c', n=3, lineterm=''))
open(os.path.join(ROOT, 'b364-源码改动.patch'), 'w', encoding='utf-8', newline='\n').write('\n'.join(patch_lines) + '\n')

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
