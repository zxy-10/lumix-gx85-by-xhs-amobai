import os, shutil, hashlib, zipfile

DESK = r'D:\19426\桌面'
MAIN = os.path.join(DESK, 'NOVA_CN-main')
dst_pkg = os.path.join(DESK, 'NOVA-b508-中文固件-发布包')
card_dir = os.path.join(dst_pkg, '卡内文件')
if os.path.exists(dst_pkg):
    shutil.rmtree(dst_pkg)
os.makedirs(card_dir)
srcs = {
    'GX80LDR.BIN': os.path.join(MAIN, 'out', 'card', 'GX80LDR.BIN'),
    'NOVA13.BIN': os.path.join(MAIN, 'out', 'cn', 'cam13', 'GX80LDR_nova.BIN'),
    'NOVAZH.BIN': os.path.join(MAIN, 'out', 'NOVAZH.BIN'),
    'NOVAZH2.BIN': os.path.join(MAIN, 'out', 'NOVAZH2.BIN'),
    'NOVALUTS.BIN': os.path.join(MAIN, 'out', 'NOVALUTS.BIN'),
    'NOVALUTS.IDX': os.path.join(MAIN, 'out', 'NOVALUTS.IDX'),
}
for n, s in srcs.items():
    shutil.copy2(s, os.path.join(card_dir, n))
_bz = zipfile.ZipFile(os.path.join(DESK, 'NOVA-b502-中文固件-发布包.zip'))
for _n, _dst in [('NOVALANG.BIN', card_dir), ('SHUTTER.WAV', dst_pkg)] + [(x, card_dir) for x in ['LUT07.GX3', 'LUT08.GX3', 'LUT09.GX3', 'LUT10.GX3', 'LUT11.GX3']]:
    with _bz.open(('NOVA-b502-中文固件-发布包/卡内文件/' + _n) if _n != 'SHUTTER.WAV' else 'NOVA-b502-中文固件-发布包/SHUTTER.WAV') as _f:
        open(os.path.join(_dst, _n), 'wb').write(_f.read())
_bz.close()
shutil.copy2(r'D:\19426\MyDocuments\deepseek-harness\default-workspace\opt\NAMES.TXT', os.path.join(dst_pkg, 'NAMES.TXT-示例'))


def sha1(p):
    h = hashlib.sha1()
    with open(p, 'rb') as f:
        for b in iter(lambda: f.read(1 << 20), b''):
            h.update(b)
    return h.hexdigest()


names = ['GX80LDR.BIN', 'NOVA13.BIN', 'NOVALANG.BIN', 'NOVAZH.BIN', 'NOVAZH2.BIN',
         'NOVALUTS.BIN', 'NOVALUTS.IDX', 'LUT07.GX3', 'LUT08.GX3', 'LUT09.GX3', 'LUT10.GX3', 'LUT11.GX3']
rows = [(sha1(os.path.join(card_dir, n)), os.path.getsize(os.path.join(card_dir, n)), n) for n in names]
txt = ''.join(f'{h}  {n}\n' for h, s, n in rows)
open(os.path.join(card_dir, 'SHA1SUMS.TXT'), 'w', encoding='utf-8-sig', newline='\r\n').write(txt)
open(os.path.join(dst_pkg, 'SHA1SUMS.TXT'), 'w', encoding='utf-8-sig', newline='\r\n').write(txt + '\n（上面 12 行就是「卡内文件」的校验值，与卡根同名文件逐一对应）\n')
sizes = {n: s for h, s, n in rows}
h = {n: h for h, s, n in rows}

inst = rf'''NOVA 中文固件 b508  安装说明
================================

一、卡根文件（覆盖「卡内文件」全部文件，NOVA.CFG 不动）
    GX80LDR.BIN / NOVA13.BIN / NOVALANG.BIN / NOVAZH.BIN / NOVAZH2.BIN
    NOVALUTS.BIN / NOVALUTS.IDX / LUT07..LUT11.GX3 / SHUTTER.WAV

二、b508：右侧展开选项改为占满整列高度，触控按钮更大（保留校色中文/记忆/SET 原色对比）
- 微调等页面的 IT_CHOICE 展开列：每个选项不再固定 30px 高，改为从右侧卡片顶部到底部均分。
  2 项各占一半、3 项各约 1/3、5 项各约 1/5（按键模式约 62px，触屏约 70px），一直铺到面板底部。
- 超过 7 项的列表（如隐藏画质 9 项）保持 7 行并滚动，按键模式每行约 44px、触屏约 50px（原 30px）。
- Glow/Halation 的 IT_FOLD 右侧子菜单同样由固定 46px 改为占满整列高度（5 项约 62/70px）。
- 触摸命中区随行高同步放大，选中框/分隔线/数值胶囊/图标保持垂直居中。
- Tools（工具）页新增 “Screen calibration / 屏显校色” 子页。
- 右侧预览卡：24 色 sRGB ColorChecker 色卡 + 16 级灰阶，使用与 GX9 相同的 15 轴整数公式实时着色。
- 左侧 15 个可调项（每项 -50..+50，默认 0）：左右键直接 -/+1 调节；
  SET 不再加值，改为切换“原色对比”（临时旁路校色，显示原厂 LCD/原始色卡），再按 SET 恢复校色。触屏点行仍打开滑块面板。
    明度、对比度、饱和度、色温蓝/黄、色调品红/绿、中间调、
    R Gain、R Offset、R 饱和、G Gain、G Offset、G 饱和、B Gain、B Offset、B 饱和；
    末尾另有 “Reset calibration” 重置全部并恢复原厂 LCD 输出级。
- 15 轴设置写入卡根 NOVA.CFG（lcdc0..lcdc14，范围 -50..+50），关机再开机自动读取并重新应用到 LCD。
  不写相机 EEPROM / 机身闪存。Reset calibration 把 15 轴清零并写回 NOVA.CFG，恢复原厂输出级。
- b508 汉化：工具页项、页面标题、15 个轴名、帮助文字、右侧色卡状态/提示、重置提示全部加入 zh.txt 翻译；
  重新生成并同步写入新的 NOVAZH.BIN（1,166,038 B）与 NOVAZH2.BIN（405,490 B，新增“屏显校色/原色/原色对比”等字形）。
- b508 以稳定版 b502 为基础；没有包含 b503 的侧栏 HUD 实验代码（相关源码文件留在电脑，
  但本构建未编译、发布包内没有启用）。

三、实际 LCD 校色实现（GX85）
- 预览公式：GX9 的 15 轴公式移植为纯整数（明度/对比/饱和/温度/色调/中间调 + RGB 三组 Gain/Offset/Sat）。
- LCD 实机效果：使用 GX85 显示输出级的 16 段逐通道色调表以及共享色度增益。
  源码新增 src/lcdcal.c/.h；原厂指纹校验不通过时不会写硬件，只保留预览。
  只调整 LCD 输出变体，EVF 表不修改；每次滑动立即写入并请求相机自身提交。
- 这是按 GX85 现有显示级机制做的近似实现，不是直接调用 GX9 的原生 LCD setter；
  因此各轴强度/效果与 GX9 真机不会完全等值，硬件写入尚未实机验证。

四、验证点
1. 进入工具（Tools）页，应看到新项 “Screen calibration”。
2. 进入后应显示 24 色色卡与15轴列表；上下选行，左右键调整 -50..+50；SET 切换原色对比，再按 SET 恢复。
3. 调整明度、对比、R/G/B Gain/Offset 等，屏幕整体亮度/色彩应实时变化；Reset calibration 应恢复。
4. 调好数值 -> 返回/关闭 NOVA 菜单，等约 2 秒让 NOVA.CFG 自动保存；关机再开机，数值与 LCD 校色应保持。
5. 若出现黑屏/异常颜色：取出电池再开机；或写回 b502 并删除 NOVA.CFG 中的 lcdc 行。

五、版本
- NOVA13.BIN {sizes['NOVA13.BIN']:,} B  SHA1 {h['NOVA13.BIN']}
- _end 0x009013f4，free RAM {0x90a800 - 0x009013f4:,} B；0 warnings；mkv13 0 unresolved。
- NOVAZH.BIN {sizes['NOVAZH.BIN']:,} B  SHA1 {h['NOVAZH.BIN']}
- NOVAZH2.BIN {sizes['NOVAZH2.BIN']:,} B  SHA1 {h['NOVAZH2.BIN']}
- 更新卡根三件套：NOVA13.BIN / NOVAZH.BIN / NOVAZH2.BIN（其余文件同 b506）。

六、回退 b502（含隐藏画质原生 LPCM 音频修复）
- NOVA13 557,728 B  b45af32f5a926de1d1e7a60046a58fa1936224f7
- NOVAZH 1,155,998 B  92f8c18a7154f463ec346b02f9e8f4b8fa18e0a4
- NOVAZH2 401,514 B  4358bc7ceca57efbfa2235916d2982e78fd58c27
'''
inst = inst.replace('\n', '\r\n')
open(os.path.join(dst_pkg, '安装说明.txt'), 'w', encoding='utf-8-sig', newline='').write(inst)

note = rf'''b508：微调/展开选项占满右侧整列高度，触控按钮放大
============================================================

一、UI/功能
- pages.c 的 Tools 页新增 “Screen calibration” IT_SUB；新增 pg_cal 自定义子页（15 个 IT_INT + Reset）。
- 右侧 cal_side 自绘：标题 “24 / sRGB”、24 块 ColorChecker 色卡、16 级灰阶；颜色由 lcdcal_preview_rgb()
  按 GX9 cal_rgb 的同一整数公式实时计算，因此预览会随全部15轴即时变化。
- 15轴：Brightness、Contrast、Saturation、Temp blue/yellow、Tint magenta/green、Midtones、
  R Gain/R Offset/R Saturation、G Gain/G Offset/G Saturation、B Gain/B Offset/B Saturation。
  范围 -50..+50，默认0。b508 起存入 NOVA.CFG 的 lcdc0..lcdc14（缺失键默认0，越界恢复默认0）；
  Reset calibration 清零、写回 CFG 并恢复原厂 LCD 输出级。
- 持久化：feat.h 的 config 末尾新增 int lcdc[15]；feat.c 的 EXTRA_ITEMS 新增 lcdc0..lcdc14（-50..50，默认0），
  因此自动走现有 cfg_serialize/cfg_parse/自动保存/损坏回退；feat_seed 的 cfg_def 默认值全0。
- 开机：feat_boot_apply 末尾置 lcd_boot_pending；NOVA 任务进入拍摄画面(app1)后 lcdcal_load(cfg.lcdc)
  重建 LCD 表并提交；feat_tick 每1.5秒调用 lcdcal_tick 重新提交，跨休眠/显示重初始化保持生效。
- Reset NOVA settings（feat_reset_all）也清空 lcdc 并 lcdcal_restore。
- 中文化：cn/lang/zh.txt 新增“屏显校色、明度、饱和度、色温 蓝/黄、色调 品红/绿、R/G/B 增益/偏移/饱和度、
  重置校色”、对应帮助、色卡右侧“实时生效/仅预览”及两句提示、重置 toast；pages.c 的色卡提示均套 tr()。
  重新运行 mkzh.py + mkzh3.py：NOVAZH.BIN 1,166,038 B SHA1 6a6384c28dbdd8c8e4577f321081f5e1ffcd0f1b，
  NOVAZH2.BIN 405,490 B SHA1 f7ca53ef36c0728798143d7ef0a78edff078051a；zh_verify 168 字形 0 失配。
- b508 按键修复：menu.h 新增 FL_COMPARE(32)，仅 15 个校色 IT_INT 行带此标志。
  menu.c activate()：带 FL_COMPARE 的 IT_INT 在主列表按 SET 不再 change(+1)，改为 lcdcal_set_original(!当前)。
  lcdcal.c：original_mode 时预览直接返回原始 sRGB，LCD 端 lcdcal_restore() 临时恢复原厂表/色度增益（保留 15 轴值）；
  再按 SET 或调节任意轴自动退出对比并重新应用校色。侧栏状态显示“原色”；键提示显示“原色对比”。
- 新增 zh.txt 词条 REFERENCE=原色、Compare=原色对比；重新生成 NOVAZH/NOVAZH2。
- 沿用 NOVA 现有页面系统（上下选行、左右调节、触屏行打开滑块面板、返回等）。
- b508 布局修复（menu.c）：inline_options()/group_panel() 不再用固定 IOPT_H=30 / GRP_H=46。
  inline_rows() = min(选项数, (PV_H-38)/44)，最多7行；每行高度按可用高度均分并精确顶到底，
  选项少时按钮显著变大；多选项保留滚动条。group_panel() 的每个子项同样按 (PV_H-40)/n 均分整列。
  触摸热区/选中底板/分隔线随动态行高更新；未改文字、图标、配色或功能逻辑。

二、LCD 引擎（src/lcdcal.c/.h，新增）
- 参考 GX9 gx9_lcd.h 的“15轴→LCD硬件”的设计，但 GX85 没有相同地址的 monitor_set 接口，
  本版改走 GX85 显示输出级：与旧 G9 夜间模式相同的 16 段逐通道色调表 + 共享色度增益。
- 写前校验 v1.3 函数指纹（mkv13 将 v1.2 地址重定位：0x2d3670→0x2d371c 等 5 处）与原厂表结构；
  不匹配则 lcdcal_hw_ok=0，仅预览不写。
- 保存原厂 LCD 33 字表与色度增益；每个轴改变时重建 R/G/B 各16段增量表，IRQ 锁内写 RAM 表，
  活动输出为 LCD 时写 commit=0 由固件自身提交；EVF 表不改。Reset 恢复原表与原色度增益。
- 曲线为近似：15轴先按 GX9 整数公式做预览，再转换为每通道亮度/对比/色温色调/RGB增益偏移等斜率表；
  全局 Saturation 走硬件色度增益。不是 GX9 真机逐轴等值映射。
- 已恢复 b502 的 hud.c/h 与构建脚本（b503 侧栏 HUD 未编译、不包含在本包）。minihud.c/h 文件仅留源码。

三、版本
- NOVA13.BIN {sizes['NOVA13.BIN']:,} B  SHA1 {h['NOVA13.BIN']}
- _end 0x009013f4，free RAM {0x90a800 - 0x009013f4:,} B；0 warnings；mkv13 0 unresolved；BIN 565,780 B。
- NOVAZH.BIN {sizes['NOVAZH.BIN']:,} B  SHA1 {h['NOVAZH.BIN']}
- NOVAZH2.BIN {sizes['NOVAZH2.BIN']:,} B  SHA1 {h['NOVAZH2.BIN']}
'''
note = note.replace('\n', '\r\n')
open(os.path.join(dst_pkg, 'b508-更新说明.txt'), 'w', encoding='utf-8-sig', newline='').write(note)

short = '''b508 更新说明

- 微调页等右侧展开选项改为占满右侧上下整列高度：选项越少按钮越大（3项约104/116px高），触控更方便；超过7项滚动且每行约44/50px。
- Glow/Halation 子菜单同样占满整列（5项约62/70px）。选中、命中区域、分隔线同步调整。
- 工具 → 屏显校色：左右键调节当前轴（-/+1）；SET 改为切换原色对比（旁路校色看原厂/原始色卡），再按恢复；不再与右键重复。
- 中文界面：工具项、标题、轴名、帮助、状态与提示全部中文。
- 15轴值保存到 NOVA.CFG（lcdc0..lcdc14）；关闭菜单等约2秒自动保存，关机重开后自动恢复。
- 同时更新 NOVA13、NOVAZH、NOVAZH2；基于稳定 b502，保留原生LPCM修复。
- 硬件效果未实机验证；异常请取出电池，或写回 b502 并删除 NOVA.CFG 中的 lcdc 行。
'''
short = short.replace('\n', '\r\n')
open(os.path.join(dst_pkg, 'b508-简短更新说明.txt'), 'w', encoding='utf-8-sig', newline='').write(short)

zp = dst_pkg + '.zip'; tmp = zp + '.tmp'
if os.path.exists(tmp):
    os.remove(tmp)
with zipfile.ZipFile(tmp, 'w', zipfile.ZIP_DEFLATED) as z:
    for dp, dn, fn in os.walk(dst_pkg):
        dn.sort(); fn.sort()
        for f in fn:
            p = os.path.join(dp, f)
            z.write(p, os.path.relpath(p, os.path.dirname(dst_pkg)).replace('\\', '/'))
os.replace(tmp, zp)
print('package built', dst_pkg)
print(txt)
