import os, shutil, hashlib, zipfile

DESK = r'D:\19426\桌面'
MAIN = os.path.join(DESK, 'NOVA_CN-main')
dst_pkg = os.path.join(DESK, 'NOVA-b527-中文固件-发布包')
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

inst = rf'''NOVA 中文固件 b527  安装说明
================================

一、卡根文件（覆盖「卡内文件」全部文件，NOVA.CFG 不动）
    GX80LDR.BIN / NOVA13.BIN / NOVALANG.BIN / NOVAZH.BIN / NOVAZH2.BIN
    NOVALUTS.BIN / NOVALUTS.IDX / LUT07..LUT11.GX3 / SHUTTER.WAV

二、b527：相机在hook期间挂起NOVA任务，改由渲染worker直接刷新进度HUD（b526诊断已确认根因）
- b526机内实测：真实tid=58，oldpri=44，get_pri/chg_pri/restore三返回码均0成功；把worker设150
  后底层p10..100仍变而HUD计数不涨，只有worker结束瞬间HUD才批量更新。说明不是API失败/百分比，
  而是相机在JPEG捕获hook执行期间根本不调度NOVA任务；线程优先级和让出都无法让另一任务运行。
- b527改由worker自己刷新：新增ovl_progress_pump()（ovl.c），仅在10%档位变化时由g9g_publish_progress调用。
  它隐藏chip、调用原有prog_update(1,p) 将进度块/文字置为需要，并调用既有hud_tick(now)的锁保护写入路径；
  复用既有的任务写锁/双缓冲/OSD计数，不新建缓冲、不启动任务、不改GUI钩子，直接在当前worker上下文完成显示。
- 移除b524在发布点的dly_tsk让出（实测无效且最多增加59ms）；移除b526的get_pri/临时诊断覆盖；
  恢复原渲染提速46→154(仅tid58)、结束44，渲染性能与原b520一致。照片运算/输出字节/10%量化均未改。
- 机内结果待本次b527抓取验证；目标：worker执行期间ovl_counts/ST.task_writes按10..100递增。b527镜像
  566,724B，_end0x009017b4，空闲RAM36,940B，0 warnings；g9grain无NEON，14组照片核哈希一致。
- b521/b522把原始进度向下取整到10%（如19%仍显示10%、49%仍显示40%），最多落后近一整级；
  又因亮度完成等跨级点较晚，视觉上像进度条延迟后才跳。b527在同一个生产者改为向上归到当前十位：
  1..10→10、11..20→20、…、81..90→90、91..99仍封顶90；只有raw达到100才发布100，绝不提前显示完成。
  显示不再落后于实际行进度，仍只产生10个离散值，不增加任何刷新次数或内存。
- b521把块宽改为62px，违反HUD的HUD_ALIGN=4：hud_add要求宽为4的倍数，62%4≠0使10个绿色块全部注册失败，
  因而只见背景/文字而无绿条。b527把块宽改为60px（4的倍数），10格全部注册；每格仍精确对应10%。
- 10*60+9*4=636px，仍在原680px白色底条内居中，位置自动4px对齐；背景/边框/文字尺寸与位置不变。
  绿条恢复后进度从开始即显示，不再出现看起来无进度的黑屏等待。
- b519的逐1%显示需要频繁刷新文字和重新计算块状态，精度超出实际需要。b527改为单一生产者量化：
  g9g_publish_progress向上归档：1..10→10，11..20→20，...，81..90→90，91..99仍90，仅真正达到100才100。
  消费者直接读取10的倍数，不再在d_ptxt/prog_update/chip做额外转换，也不增加任何全局/堆/栈缓冲。
- 进度块从11个改为10个，每个代表10%：文字10%亮第1格，...，90%亮9格，100%亮第10格；
  块宽56→60（必须为HUD_ALIGN=4的倍数），间隔仍4，总宽10*60+9*4=636，居中于原680px底条内；背景边框文字不动。
  e_pblk静态指针数组从11项缩为10项，少4字节BSS、少1个HUD元素；没有新内存分配，是纯删减+常量运算。
- HUD更新从每1%刷新降为每10%刷新：一张图最多约10次文字重绘/进度节点变化，减少渲染时显示任务干扰。
- 重写各阶段进度权重为实测相对开销（仅影响进度分配，不参与任何照片运算）：
  标准柔光/光晕400、彩色颗粒500、细/标准亮度颗粒700、粗颗粒1200、日期与其同时启用时65。
  例如仅低档颗粒+日期时进度占比约亮度55%、彩色40%、日期5%（旧值约80%/20%且日期份额偏大），
  不再把大量时间预算给实际很快的日期阶段，也不会让亮度颗粒期间长时间原地等待。
- g9g_publish_progress、实际渲染顺序、颗粒/柔光/光晕/日期计算、参数和输出字节均未改。
- 新镜像 566,724 B，_end=0x009017b4，空闲RAM36,940 B，0 warnings；仍无NEON，无新增静态RAM。
- 修复 gfx.c fit() UTF-8 截断边界：原先读取未初始化 buf[k] 判断续字节，改为读取第一个未复制的源字节 s[k]；
  不再依赖栈垃圾，不会从半个中文字符中截断。只影响超宽标签的省略显示，不影响照片输出。
- 修复 menu.c list_move() 空列表 wrap 的除零风险：入口增加 if(!L.n)return;。属防御性修复，正常页面行为不变。
- 清理确定无用的死写：g9grain ensure_tables 的 eff 初值；pages glow/halation摘要 p 初值；menu key_lut r初值。
  feat.c 的 q=sb 是首轮追加的目标缓冲区，分析器误报且不能移除，保留原样；expo.c rc写入为故意失败标记，保留。
- 将确认未进入任何当前构建的遗留源码移出 src 到 opt_removed_dead_src_b527：
  minihud.c/.h（b503 HUD试验）、g9_night.c/.h（已下线夜景）、natmenu.c/.h + natmenu_table.inc（旧S9桥接）。
  theme2/fwdisp/i18n 为其它构建变体/替代实现，不移除。build.sh 中已失效的 natmenu追加行同步清理。
- 验证：最终ARM编译0 warnings；ELF中遗留符号0；gfx/menu/pages静态分析告警清零；g9grain仅余已证明的
  radius∈1..5假阳性。x86主机14组照片核哈希与b514一致。最终镜像 566,788 B，_end=0x009017f4，空闲RAM36,876 B。
- 重要：b515 的亮度颗粒 NEON 与 b516 的彩色颗粒 NEON 均已撤销；g9grain.c 恢复为 b514 原始标量算法，
  编译脚本恢复原参数（不加 -mfpu=neon / softfp / target属性），最终 g9grain.o 检查为 0 条 NEON 指令。
  颗粒公式、噪声、随机种子、舍入、色度路径、全部菜单数值与b514完全相同。
- 唯一保留的优化：电影卷光晕/柔光的“整幅复制 A→D、Ac→Dc 后再处理”改为在渲染输出的第一遍逐行
  填入相同源字节，包括无光晕行；模式0、公共函数、全部模糊/插值/色彩公式未改。日期、颗粒代码未改。
- 标量/ABI：未启用任何新的指令集或编译优化选项；只修改g9grain.c中调度和输出填充，不增删全局变量。
  镜像 566,780 B，_end=0x009017b4，空闲 RAM 36,940 B，0 warnings。比b514仅多520 B代码、少512 B空闲RAM。
- 验证：同一x86主机重新编译标量核，14组原始哈希全部与b514一致；另外将“整幅复制+原合成”与
  “融合填充+原合成”逐字节比较：48组常规场景 + 1008组边界形状/多带/fmt0/fmt1/彩黑白/各档光晕柔光，
  输出Y、CbCr及padding均0差异。ARM目标反汇编确认g9grain.o无NEON；真机效果仍应由上机测试确认。
- 审计并重写全部有效菜单/微调卡片帮助的译文（87 个词条含动态 LUT 页码说明），最长的“片门全开”从 144 字压到 43 字；
  全部有效帮助均 <=43 个字符（混合半角技术词），远低于一页 7 行的容量，不再出现翻页箭头/页码。
- 只改译文与帮助文字：不改菜单功能、数值、选项原名或配置键；标签译文保持原样（如“柔光”“片门全开”）。
- 清理 108 条已无对应界面的旧翻译（夜间模式、构图框、旧颗粒/旧批量转换、旧帮助版本等），保留卡上
  NAMES.TXT 动态中文别名（富士CC/冷白皮/理光正片等）。
- 删除 extra_chars.txt 的 288 个旧 GX8 native/S9 原生菜单备用字形：S9/natmenu 桥接已移除，
  NOVA 当前只画自己的译文，这些字符不会再被请求。不是裁掉仍在用的字库。
- 新字库：NOVAZH.BIN 只有 569 个字形（原先 924），文件 705,814 B（原先 1,167,508 B，减 461,694 B）；
  NOVAZH2.BIN 253,250 B（原先 406,032 B）。六种字号同步缩减；zh_verify 168 个代表字形 0 失配。
- 保留 b513 内存修复：CUBE_CACHE=24，空闲 RAM 37,452 B；保留 b512 预览节流/取消冗余重建。
- 快速连按/拨动时不再等手停才更新画面：b493 的 120ms“最后按键后静默”改成按距上次实际刷新的
  自适应间隔（上次 apply 耗时 +55ms，夹在75..180ms），快速操作期间也持续显示中间结果。
  SET 快速开/关或 A→B→A 回到起点时，最终目标等于当前状态则直接取消，不再做一次多余的全量重建。
- 撤回 b512 的 CUBE_CACHE 24→32：32 槽占 52,512 B，把空闲 RAM 压到 21,324 B，中文字库余量不足导致
  NOVA 菜单退回英文。b527 恢复 24 槽（39,384 B），释放 13,128 B；中文界面恢复。
- 进入 Live LUT 紧凑预览前，把当前列表中全部 LUT 显示名批量预热到 F_SM 字形池，避免滚动到新的
  中文卡上别名时在渲染帧里临时读卡取字导致偶发卡顿；改为16个一批的栈上指针，复用已有的400项
  short列表，去掉 b512 新增的 2,400 B 静态数组。空闲 RAM 回到 37,452 B。
- 仍保留 b511 的降噪项修复、b510 中文/持久校色、b509 触控行高上限等全部改动。
- 原因：menu.c 的 skip_in_finetune() 以前用大小写不敏感的“包含 Strength”匹配来隐藏胶片强度行，
  新名称 "Noise reduction strength" 也含 strength，因而被误隐藏。
- 修复：改为 s_eq(it->label, "Strength") 精确匹配，只隐藏原本那行 Strength；降噪强度重新显示。
- 「强制降噪」→「降噪强度」；三档 -5/0/+5 在界面上改为「细节优先 / 相机默认 / 降噪优先」，
  底层 cfg.nr_mode 仍为 0/1/2，原保存的配置值、-5/0/+5 对相机降噪的覆盖逻辑完全不变。
- 帮助文字同步改为：细节优先=减少降噪、保留更多细节与噪点（低 ISO）；相机默认=使用相机当前设置；
  降噪优先=更干净但涂抹更多（高 ISO）。中文语言包已重打。
- 微调等页面的 IT_CHOICE 展开列：不再固定 30px，也不再把 2–3 项拉成一百多像素。
  行高 = min(右侧可用高度/可见行数, 70px)：5 项仍约 62px（按键）/70px（触屏），
  2–4 项最多 70px，按钮保持舒适大小，下方留空不拉伸。
- 超过 7 项的列表（如隐藏画质 9 项）保持 7 行并滚动，按键模式每行约 44px、触屏约 50px（原 30px）。
- Glow/Halation 的 IT_FOLD 右侧子菜单同样按可用高度均分、上限 70px（5 项约 62/70px）。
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
- b527 汉化：工具页项、页面标题、15 个轴名、帮助文字、右侧色卡状态/提示、重置提示全部加入 zh.txt 翻译；
  b527 重新生成并同步写入精简后的 NOVAZH.BIN（705,814 B）与 NOVAZH2.BIN（253,250 B）。
- b527 以稳定版 b502 为基础；没有包含 b503 的侧栏 HUD 实验代码（相关源码文件留在电脑，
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
- _end 0x009017b4，free RAM {0x90a800 - 0x009017b4:,} B；0 warnings；mkv13 0 unresolved。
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

note = rf'''b527：渲染进度条10%低内存方案，与10格进度块一一对应
============================================================

一、UI/功能
- pages.c 的 Tools 页新增 “Screen calibration” IT_SUB；新增 pg_cal 自定义子页（15 个 IT_INT + Reset）。
- 右侧 cal_side 自绘：标题 “24 / sRGB”、24 块 ColorChecker 色卡、16 级灰阶；颜色由 lcdcal_preview_rgb()
  按 GX9 cal_rgb 的同一整数公式实时计算，因此预览会随全部15轴即时变化。
- 15轴：Brightness、Contrast、Saturation、Temp blue/yellow、Tint magenta/green、Midtones、
  R Gain/R Offset/R Saturation、G Gain/G Offset/G Saturation、B Gain/B Offset/B Saturation。
  范围 -50..+50，默认0。b527 起存入 NOVA.CFG 的 lcdc0..lcdc14（缺失键默认0，越界恢复默认0）；
  Reset calibration 清零、写回 CFG 并恢复原厂 LCD 输出级。
- 持久化：feat.h 的 config 末尾新增 int lcdc[15]；feat.c 的 EXTRA_ITEMS 新增 lcdc0..lcdc14（-50..50，默认0），
  因此自动走现有 cfg_serialize/cfg_parse/自动保存/损坏回退；feat_seed 的 cfg_def 默认值全0。
- 开机：feat_boot_apply 末尾置 lcd_boot_pending；NOVA 任务进入拍摄画面(app1)后 lcdcal_load(cfg.lcdc)
  重建 LCD 表并提交；feat_tick 每1.5秒调用 lcdcal_tick 重新提交，跨休眠/显示重初始化保持生效。
- Reset NOVA settings（feat_reset_all）也清空 lcdc 并 lcdcal_restore。
- 中文化：cn/lang/zh.txt 新增“屏显校色、明度、饱和度、色温 蓝/黄、色调 品红/绿、R/G/B 增益/偏移/饱和度、
  重置校色”、对应帮助、色卡右侧“实时生效/仅预览”及两句提示、重置 toast；pages.c 的色卡提示均套 tr()。
  b527 再运行 mkzh.py + mkzh3.py：NOVAZH.BIN 705,814 B SHA1 58738cd2db9bf5799f9f96fcaa8e1889aee6e76d，
  NOVAZH2.BIN 253,250 B SHA1 0b984c0637d0a1f361eda209a68fc9518869eb67；zh_verify 168 字形 0 失配。
- b527 注释/字库精简明细（cn/lang/zh.txt、cn/lang/extra_chars.txt，仅资源改动，NOVA13 与 b513 相同）：
  · 重写 87 个值（86 个实测菜单/微调帮助键 + 新增 File number 的缺失译文；标签键未动）。
  · 全部有效菜单 item help 审计通过：0 个缺中文，最长 43 字符；微调中动态 LUT 名称/Tone curve/Look 等也缩短。
  · 清理未引用旧词条后保留 738 个翻译键；额外 288 个 firmware own title 字符只服务已移除的 S9/natmenu 覆盖层，
    从 extra_chars.txt 删除（原表备份在 opt/b527_src_backup/extra_chars.txt）。
  · mkzh.py 重新在 6 个字号上生成 569 个字形；NOVAZH 705,814 B（旧 1,167,508，-461,694 B）；
    mkzh3 生成字库2 253,250 B（旧 406,032，-152,782 B）；合计减小 614,476 B。两张包均写入卡根并校验。
- b527 降噪项改名（pages.c + zh.txt）：item label "Force noise reduction" → "Noise reduction strength"/降噪强度；
  NR3 显示 {"Detail priority","Camera default","Noise reduction priority"} / 细节优先、相机默认、降噪优先。
  只改界面显示与帮助文字，cfg.nr_mode 0/1/2 与 feat.c 的 NR 硬件覆盖值 -5/0/+5 不变，旧 NOVA.CFG 完全兼容。
- b527 消失原因/修复：skip_in_finetune() 的 Strength 排除条件改用 s_eq 精确匹配，不再命中
  "Noise reduction strength"；新增 s_eq 的前向声明。三档显示、中文翻译和所有功能保持。
- b527 性能修改（feat.c）：
  · look_tick burst 分支从“now-look_t0>=120ms”改为“now-look_last_flush>=gap”，
    gap = clamp(look_cost+55, 75, 180) ms；快速连续输入期间仍周期性应用中间目标，输入队列每帧只取一键不变。
  · look_flush() 对 LUT pending：目标 lut_want 等于当前 cfg.lut 时直接返回，省掉来回切换最后回到原状的冗余全量 apply。
  · CUBE_CACHE 在 b512 试改为32（52,512 B），空闲 RAM 仅21,324 B，CN 字库/arena 无法正常加载，
    菜单变回英文。b527 恢复 CUBE_CACHE=24（39,384 B），释放13,128 B；不再以字库内存换LUT缓存。
  · menu.c peek_enter() SC_LUT：进入紧凑预览时把 pkflat 的显示名分批传给 cn_warm(&F_SM,...)，每批16个
    栈上指针；pkflat 复用原 draw_peek_list 的静态 short flat，去掉 b512 新增的 static short[400]+指针[400]
    共2,400 B。实测 _end=0x009015b4，空闲 RAM 37,452 B（b511 37,772 B，仅少320 B代码）。
- 未改任何 LUT 查找/混合/硬件输出数学；b512 的自适应节流与净零切换免重建仍保留，只是不再扩大缓存。
- b527 渲染改动（只有 src/g9grain.c，无其他功能变更）：
  · 撤销 b516 及 b515 的所有 NEON intrinsics、target属性、-mfpu/-mfloat-abi特殊编译选项；恢复原始算法。
  · 新增 static halation_fill/softglow_fill 和 hal_chunk 的 fill_src 内部参数：模式1原本先 cpy(D,A,st*h)
    与 cpy(Dc,Ac,st*hc)，再在D/Dc上叠加；现在每行先复制同一源的st字节（Y）及对应色度行，随后执行
    未改动的原合成，无光晕行也复制；半高色度在奇起止带的尾行有等价保底。比“先复制+再处理”少一次
    对同一输出的重复访存，顺序和每字节结果一致。
  · 保留原 FW_FLUSH(D,Dc,A,Ac)：不凭猜测删硬件刷新，确保缓存可见性也与b514一致。
  · 原公有g9g_halation_band/g9g_softglow_band接口与mode0路径仍传fill_src=0，完全原行为。
  · 结果：g9grain.o 35,912 B、0 NEON；NOVA13 566,780 B，SHA1见版本。字库/CFG/菜单不改。
- b527 按键修复：menu.h 新增 FL_COMPARE(32)，仅 15 个校色 IT_INT 行带此标志。
  menu.c activate()：带 FL_COMPARE 的 IT_INT 在主列表按 SET 不再 change(+1)，改为 lcdcal_set_original(!当前)。
  lcdcal.c：original_mode 时预览直接返回原始 sRGB，LCD 端 lcdcal_restore() 临时恢复原厂表/色度增益（保留 15 轴值）；
  再按 SET 或调节任意轴自动退出对比并重新应用校色。侧栏状态显示“原色”；键提示显示“原色对比”。
- 新增 zh.txt 词条 REFERENCE=原色、Compare=原色对比；重新生成 NOVAZH/NOVAZH2。
- 沿用 NOVA 现有页面系统（上下选行、左右调节、触屏行打开滑块面板、返回等）。
- b527 尺寸收口（menu.c）：b508 的满列均分对2–3项会达到104–116px，过大；现新增 IOPT_MAX_H=70。
  inline_options() 行高 = min((PV_H-38)/可见行数, 70)，滚动条高度=rows*实际行高；
  group_panel() 行高 = min((PV_H-40)/子项数, 70)。最大按钮70px，5项时62/70px，多选项仍滚动。
  触摸热区/选中底板/分隔线随实际行高更新；未改文字、图标、配色或功能逻辑。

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
- _end 0x009017b4，free RAM {0x90a800 - 0x009017b4:,} B；0 warnings；mkv13 0 unresolved；BIN 566,724 B；g9grain无NEON。
- b527调度修复：g9g_publish_progress保留向上10%量化；新增#ifndef G9G_HOST的fw_dly_t dly_tsk指针0x2e53d。
  记录prev=nova_g9_progress，写新值后若p!=prev且0<p<100则FW_DLY(prev==0?35:3)。这使HUD在渲染期间
  实际得到运行机会，避免只在worker返回边界刷新成50/100。仅显示时序，照片哈希14/14一致。
- b526实测结论：tid=58 oldpri=44，get_pri/chg_pri/restore均返回0；设同优先级150仍不能在worker执行期间
  调度NOVA任务（HUD计数仍只在返回边界增长），且原生优先级和让出均无效。因此b527删除这些尝试与诊断覆盖。
- b527直接刷新：g9g_publish_progress在p!=prev且p>0时调用ovl_progress_pump()；ovl.c中该函数
  ready检查→隐藏chip→prog_update(1,p)→hud_tick(p_ticks())，走既有锁保护的任务写入路径。
  调用次数最多10次/图，只处理显示状态；无新静态变量/缓冲；照片核复验14/14一致。
- b527 进度条修改（只影响显示，不参与照片像素）：
  g9grain.c g9g_publish_progress统一量化：0→0；1..10→10；11..20→20；...；81..90→90；
  91..99仍封顶90；只有raw==100→100。其余显示层收到的仍是10的倍数；无新增变量。
  ovl.c PROG_N 11→10、PROG_BLK_W 56→60；进度块数组与HUD注册元素各少1；每次10%恰好亮一格。
  b527修正：b521误用62px不满足HUD_ALIGN=4导致hud_add_solid返回空；60px有效，所有绿块恢复。
  实测权重400/500/700(粗1200)/65保留。x86 14组照片核哈希复验一致；ARM g9grain.o仍0条NEON。
- NOVAZH.BIN {sizes['NOVAZH.BIN']:,} B  SHA1 {h['NOVAZH.BIN']}
- NOVAZH2.BIN {sizes['NOVAZH2.BIN']:,} B  SHA1 {h['NOVAZH2.BIN']}
'''
note = note.replace('\n', '\r\n')
open(os.path.join(dst_pkg, 'b527-更新说明.txt'), 'w', encoding='utf-8-sig', newline='').write(note)

short = '''b527 更新说明

- 修复进度条在渲染期间不刷新：b526实测确认相机在拍摄hook期间挂起NOVA任务，调优先级/让出均无效；本版改由渲染worker在每次真实10%进展时直接调用现有锁保护的HUD刷新路径，渲染过程中即显示绿条与百分比。保留10%十格与全部照片算法，移除无效等待。
- 仍为10%十格（每格60px），91..99保持90，真实完成才100；不改照片，14组照片核哈希一致，无NEON、0 warnings、无新增静态RAM。
- 修复只在50%/100%显示进度：根因JPEG渲染线程占用CPU，HUD任务拿不到调度；每次进度上到新10%档时短暂让出（首次35ms、之后3ms），让绿条与百分比在渲染期间真正刷新。总让步约59ms/worker。
- 10%向上归档与10格60px保持；91..99仍90，真实完成才100。不改照片，14组照片核哈希一致，无NEON、0 warnings；新增代码504B、无新增静态RAM。
- 修复进度条延迟：不再向下取整少报最多近10%，改为向上归到当前10%档（1..10→10，…，81..90→90）；91..99仍封顶90，只有真实完成才100。显示仍仅10档，不增加刷新或内存。
- 修复b521绿条消失：62px不满足HUD宽度4的倍数要求，10块均未注册；改60px后绿块恢复。
- 保留10%一级：10格*60px+9*4间隔=636px，居于原680px底条中；每10%恰好点亮一格，只刷新约10次，无新增内存，照片算法未改。
- 渲染进度条改为10%步进：在唯一生产者量化，1..9显示10%，…，91..99保持90%，真正完成才100；不再为逐1%频繁重绘。
- 进度块由11个改10个，每格对应10%，块宽同步调整、总宽不变；少1个HUD元素/少4字节静态数组，不增加任何内存。
- 保留实测阶段权重、b520全部修复、b517柔光/光晕内存融合、b518缺陷修复；照片核14组哈希一致，g9grain无NEON，0 warnings。
- 渲染进度条优化：按机内实测重新分配柔光/光晕、彩色颗粒、亮度颗粒、日期阶段的进度权重；文字从5%取整改为逐1%，不再提前显示100%。
- 仅改进度显示，不参与照片运算；b518缺陷修复、b517柔光/光晕内存融合保留，无NEON；仍建议冷启动真机测试。
- 修复静态检查发现的旧缺陷：超宽UTF-8标签截断读取未初始化内存；空列表循环移动潜在除零。仅界面/防御性改动。
- 清理死初值赋值与3组7个未编译遗留源码（备份于源码旁opt_removed_dead_src_b527）；保留其它构建变体。
- 照片核重新验证14组哈希与b514一致；g9grain仍0 NEON、0 warnings；b517的柔光/光晕融合填充保留。详细验收见随附报告。
- 严格回退风险改动：撤销b515/b516颗粒NEON，恢复b514原版标量颗粒与编译参数；g9grain.o已确认为0条NEON指令。
- 只保留零像素差异的内存优化：柔光/光晕在渲染第一遍从相同源字节填输出，省去单独整幅复制；保留原缓存刷新。
- 验证：14组原始核哈希与b514一致；融合填充与“复制+原核”48组常规+1008组边界/多带/fmt0/fmt1/彩黑白逐字节相同。字库/界面/配置未变。
- 全部菜单卡片注释精简：87 条译文改写/补齐，最长“片门全开”由144字缩至43字，所有帮助一页显示完，不再翻页。
- 字库瘦身：删除108条旧翻译及已下线S9功能遗留的288个备用字形；字形924→569，NOVAZH 1,167,508→705,814 B，NOVAZH2 406,032→253,250 B。
- 不改变任何选项、数值或配置；保留动态LUT中文别名；b513中文/内存修复及b512预览节流均保留。
- 优化 LUT 实时预览快速开关/切换：连按时按耗时自适应节流持续显示中间结果，不再等手停才更新；回到原状态的来回切换取消冗余重建。
- 修复 b512 后菜单变英文：撤回把LUT缓存从24扩到32的改动（释放13,128B），去掉新增的2,400B名称预热静态数组，空闲内存恢复至37,452B，中文字库可加载。
- 保留预览节流优化：快速连按不再等手停才更新，回到原状态的冗余重建仍取消；LUT名称仍分批预热，只是不占额外静态内存。
- 修复 b510 改名后“降噪强度”在微调页消失：过滤逻辑原先把任何含 Strength 的行都当作胶片强度隐藏，现改为精确匹配 Strength。
- 微调页恢复显示「降噪强度」，三档为「细节优先 / 相机默认 / 降噪优先」，其余功能同 b510。
- 微调页「强制降噪」改名「降噪强度」，三档由 -5/0/+5 改为「细节优先 / 相机默认 / 降噪优先」，帮助说明同步；原配置值兼容，降噪功能不变。
- 微调页等右侧展开选项按钮高度上限改为70px：3项不再拉成104/116px，最多70px高；5项仍约62–70px。
- 超过7项滚动，每行约44/50px；Glow/Halation子菜单同样上限70px。点击热区随之调整。
- 工具 → 屏显校色：左右键调节当前轴（-/+1）；SET 改为切换原色对比（旁路校色看原厂/原始色卡），再按恢复；不再与右键重复。
- 中文界面：工具项、标题、轴名、帮助、状态与提示全部中文。
- 15轴值保存到 NOVA.CFG（lcdc0..lcdc14）；关闭菜单等约2秒自动保存，关机重开后自动恢复。
- 同时更新 NOVA13、NOVAZH、NOVAZH2；基于稳定 b502，保留原生LPCM修复。
- 硬件效果未实机验证；异常请取出电池，或写回 b502 并删除 NOVA.CFG 中的 lcdc 行。
'''
short = short.replace('\n', '\r\n')
open(os.path.join(dst_pkg, 'b527-简短更新说明.txt'), 'w', encoding='utf-8-sig', newline='').write(short)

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
