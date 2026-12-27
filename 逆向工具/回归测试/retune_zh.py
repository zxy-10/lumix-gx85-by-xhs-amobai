"""b514: tighten every menu card annotation to one short page and re-pack only needed glyphs.

Run from the workspace root.  Uses the same decoding rules as cn/tools/mkzh.py.
The original translation file is backed up beside this script.
"""
import re, shutil
from pathlib import Path

ROOT = Path(r'D:/19426/桌面/NOVA_CN-main')
ZH = ROOT / 'cn/lang/zh.txt'
HERE = Path(__file__).resolve().parent
if not (HERE / 'zh_before_b514.txt').exists():
    shutil.copyfile(ZH, HERE / 'zh_before_b514.txt')

def parse(path):
    out = {}
    key = None
    for raw in path.read_text(encoding='utf-8').splitlines():
        if not raw.strip():
            key = None
        elif raw.startswith('#') or raw.startswith('@'):
            continue
        elif raw.startswith('= '):
            if key is not None:
                out[key] = raw[2:].replace('\\n', '\n').replace('\\\\', '\\')
            key = None
        else:
            key = raw.replace('\\n', '\n').replace('\\\\', '\\')
    return out

# Concise card text.  Keys are the original runtime English strings (hashes do not change).
NEW = {
    # Looks / Fine-tune
    "Cinelike D / V in Photo Style": "解锁相机隐藏的 Cinelike D/V",
    "L.Monochrome D in Photo Style": "L.Monochrome 改用 D 曲线，名称不变",
    "Look": "胶片、电影与相机风格",
    "Live LUT": "用自己的 3D LUT 调色",
    "Strength": "0=中性，100=完整胶片 LUT",
    "WB warmth": "暖(+)/蓝(-)：LUT 前的白平衡偏移",
    "WB tint": "绿(+)/洋红(-)：LUT 前的白平衡偏移",
    "Glow": "展开设置；仅 JPEG，与光晕互斥",
    "Glow effect": "柔光：亮部向周围扩散；仅 JPEG，与光晕互斥",
    "Glow amount": "柔光强度：低 / 标准 / 高",
    "Glow range": "柔光范围：高光 / 标准 / 中间调",
    "Glow diffusion": "柔光扩散：紧 / 标准 / 宽",
    "Glow warmth": "柔光颜色：冷 / 中性 / 暖",
    "Halation": "展开设置；仅 JPEG，与柔光互斥",
    "Halation effect": "高光周围的红橙光晕；仅 JPEG，与柔光互斥",
    "Halation amount": "光晕强度：低 / 标准 / 高",
    "Halation range": "光晕范围：高光 / 标准 / 中间调",
    "Halation diffusion": "光晕扩散：紧 / 标准 / 宽",
    "Halation colour": "光晕颜色：深红 / 红橙 / 琥珀",
    "Tone tuner": "对比、阴影、高光与色阶微调",
    "Colour mixer": "八色带的饱和度与色相微调",
    "Noise reduction strength": "细节优先少降噪；相机默认；降噪优先更干净",
    # Video
    "Hidden quality": "隐藏 MP4 编码；回放前等几秒，关机前恢复相机设置",
    "Open gate": "4:3 片门全开：选 4K 24p；需创意视频、MP4，退出 4K 照片；录制中不可开",
    "4K 24p": "先设录制质量 4K 24p；不与片门全开或隐藏画质同用",
    "Enhance detail / sharpness": "适合光线好、低 ISO",
    "Creative Video mode: shutter 1/frequency to remove banding from screens and lights; the camera keeps showing its Tv": "创意视频：快门=1/频率，消除屏幕与灯光条纹",
    "0.1 Hz steps. Peek (DISP.) and turn the dial to tune it while watching the picture": "0.1 Hz 步进；按 DISP 后转拨盘边看边调",
    # Peaking
    "Lowers the VOU hardware edge threshold so fine edges trigger peaking accurately (zero CPU overhead)": "降低 VOU 边缘阈值，让细边准确显示峰值",
    "Stops the camera from multiplying peaking threshold at high ISO in Boost +1/+2/Ultra modes": "增强/超敏档下，高 ISO 不再抬高检测阈值",
    "Custom hardware VOU highlight colour (overrides camera menu colour)": "自定义峰值高亮颜色",
    "Hardware VOU peaking sensitivity and custom colour (zero CPU overhead)": "调整峰值灵敏度与高亮颜色",
    # Personalization / system / tools
    "Menu background: six light palettes, plus Black for a dark background with light text": "菜单背景：6 套浅色＋黑色深色主题",
    "Shrinks the electronic level gauge lines and pitch bars": "缩小水平仪刻度与俯仰条",
    "Select SHUTTER1..5.WAV on card (slot 1 also checks SHUTTER.WAV)": "选卡上 SHUTTER1..5.WAV（1 兼认 SHUTTER.WAV）",
    "Play the selected WAV immediately": "立即播放当前快门声",
    "Replaces the power-off LUMIX logo with SPLASH.BIN on the card": "用卡上 SPLASH.BIN 替换关机画面",
    "Releases counted by the camera since it was made": "相机累计快门释放次数",
    "Save the screen overlay to the card as a BMP": "将当前屏幕保存为卡上 BMP",
    "24-patch sRGB chart + 15-axis rear-LCD colour calibration, saved in NOVA.CFG": "24 色 sRGB 色卡，15 轴后屏校色",
    "Saved automatically to NOVA.CFG on the card (shortly after a change, once the menu is closed) and read at start-up": "改完并关闭菜单后自动存入 NOVA.CFG，开机恢复",
    "Every NOVA setting back to its default and switched off; deletes NOVA.CFG": "全部恢复默认并删除 NOVA.CFG",
    "Scan with Xiaohongshu to follow the author for updates": "小红书扫码关注，获取固件更新",
    "Shows the developer's reward code": "显示开发者赞赏码",
    "For the running card LUT: V-Log L input or on top of the Photo Style": "当前卡 LUT：V-Log L 输入或叠加相机风格",
    "UTF-8 file on the card, in the \\LUTS folder": "\\LUTS 文件夹内的 UTF-8 名称表",
    "One per line: file name=Chinese name, e.g. FUJICC=富士CC": "每行：文件名=中文名，如 FUJICC=富士CC",
    "Firmware, shutter count, battery, card space and temperature": "固件、快门数、电池、卡空间与温度",
    "Fill free GX3 slots from \\LUTS .cube files; extra cubes stay .cube": "空闲槽位填入 GX3；多余保留为 .cube",
    "Delete LUTxx.GX3 or \\LUTS\\*.cube from the card": "删除卡上 LUTxx.GX3 或 LUTS 内 .cube",
    # Screen calibration
    "Overall screen brightness; saved to NOVA.CFG": "屏幕明度；自动存入 NOVA.CFG",
    "LCD contrast around mid grey": "屏幕中灰对比度",
    "Global chroma gain of the rear LCD": "后屏整体色彩浓度",
    "Positive = warmer/yellow; negative = cooler/blue": "正数偏暖黄，负数偏冷蓝",
    "Positive = green; negative = magenta": "正数偏绿，负数偏品红",
    "Gamma-like bell adjustment centred on mid grey": "以中间灰为中心的明暗微调",
    "Return all 15 axes to neutral and restore the stock LCD tone stage": "15 轴归零并恢复原厂显示",
    # G9 exposure / focus / buttons
    "P / A photo with Auto ISO: slowest shutter before ISO goes up (AUTO = camera: 1/60, 1/f above 60 mm). Camera ISO Limit Set must be OFF": "P/A 自动 ISO 最慢快门（AUTO=相机）；需关闭相机 ISO 上限",
    "ISO Auto lower limit: lowest ISO Auto ISO uses for photos (camera: 200; 100/125/160 = extended low ISO)": "自动 ISO 最低值；100/125/160 为扩展低感",
    "ISO Auto upper limit: highest ISO for photos (camera: 3200). Camera ISO Limit Set must be OFF, or it overrides this": "自动 ISO 照片上限（默认 3200）；需关闭相机 ISO 上限",
    "ISO Auto upper limit for video (Creative Video) (also moves the i.ISO ceiling). No video lower limit: not safely portable": "创意视频的自动 ISO 上限；无下限可移植",
    "Per metering mode, 1/6 EV steps up to +-1 EV, on top of exposure compensation": "按测光模式微调曝光，±1 EV，叠加曝光补偿",
    "Enlarges the AF area on an Fn press (MF, or AFS + AF+MF with AF locked). Assign it in Interface > NOVA Fn": "按 Fn 放大 AF 区域；在 界面→NOVA Fn 分配",
    "Put a NOVA function (one-press WB / style, AF scope, open NOVA ...) on a camera Fn button": "把 NOVA 功能分配给相机 Fn 按钮",
    "Camera settings to a file on the card (NOVACSnn.BIN) and check it": "把相机设置存到卡上并校验或恢复",
    "Added to the metered exposure in multi metering (+ = brighter); exposure compensation still adds on top": "多重测光偏移：+更亮，曝光补偿照常叠加",
    "Enlargement while the scope is open; the camera's MF-assist value comes back when it closes": "放大镜倍率；关闭后恢复相机设置",
    "Toggle: press opens, next press closes. Hold: open while held (only on Fn1 / Fn2)": "切换：再按关闭；按住：仅 Fn1/Fn2 按住时开",
    "Untested: opens the scope in AFS without half-press. Leave off for the first tests": "未验证：AFS 不半按也开放大镜；首次请关闭",
    "Camera Fn button that runs function A (not the one that opens NOVA)": "运行功能 A 的相机 Fn 键（不负责打开 NOVA）",
    "What that button does. Open NOVA = the NOVA menu (S9 style: its NOVA tab)": "该 Fn 键的功能；可设为打开 NOVA 菜单",
    "A second button with its own function": "第二个 Fn 键，功能独立设置",
    "Assignments are kept in NOVA.CFG; nothing is written to camera settings": "只存 NOVA.CFG，不改相机设置",
    "Off (default): the functions of this page are installed only when you change one of their rows. On: at every start": "关：仅在改动时安装；开：每次开机安装",
    "What the Operation lock function blocks; press the same Fn again to unlock": "操作锁拦截项；再按同一 Fn 解锁",
    "Both dials and the dial press": "两个拨盘及按下拨盘",
    "Allow the one-press WB and Photo Style functions during video recording": "录像时可一键白平衡或切换照片风格",
    "Saves the camera settings to this file when they change (never while recording) and loads them when NOVA starts": "设置变动时保存，NOVA 启动时载入（录制除外）",
    "Reads the camera's settings (no change to the camera) and writes the file": "读取相机设置并写入文件",
    "Overwrites the file with an invalid header": "把文件头写坏，使该存档失效",
    "a:\\NOVACS01.BIN .. NOVACS10.BIN": "卡上的 NOVACS01–10.BIN 存档",
    # Dynamic browser annotations
    "Tone curve and colour response, set SET to switch on or off": "色调曲线与色彩，按 SET 开关",
    "LOOKnn.GXL files from the card (tools/mklook.py)": "卡上 LOOKnn.GXL 风格文件",
    "Switch the 3D LUT stage off": "关闭 LUT 调色",
    "SET loads it into the camera's 9x9x9 colour table": "按 SET 载入相机 3D LUT",
    "Applied live to the viewfinder, photos and video": "实时影响取景、照片和视频",
    "0% = the base only (camera style, or plain V-Log L), 100% = the full LUT": "0%=仅底层；100%=完整 LUT",
}

# The first draft above used the visible row label as the key for these 26 rows.  mkzh hashes the hidden
# English HELP string, so move each concise value to the real key; the label translations stay untouched.
KEY_FIX = {
    "Cinelike D / V in Photo Style": "The firmware's hidden styles 8 and 9 in the camera's own menu",
    "L.Monochrome D in Photo Style": "The camera's L.Monochrome gets Panasonic's L.Monochrome D curve; its name stays L.Monochrome",
    "Look": "Film stocks (3D LUT films), cinema and camera looks",
    "Live LUT": "3D LUT in the camera's own colour stage: film stocks, false colour",
    "Strength": "Film: blends its 3D LUT toward neutral (0) / full film (100). Other looks: camera curve to look",
    "WB warmth": "Amber (+) or blue (-) white balance shift before the film LUT. Peek (DISP.) to tune live",
    "WB tint": "Green (+) or magenta (-) white balance shift before the film LUT",
    "Glow": "Glow settings (amount, range, diffusion, colour). SET/Right opens this group in the right column. JPEG photos only; mutually exclusive with Halation",
    "Glow effect": "Lightroom-style soft glow (bloom): bright parts diffuse into their surroundings. JPEG photos only, RAW and video untouched. Mutually exclusive with Halation",
    "Glow amount": "Glow strength: Low / Standard / High (JPEG stills only)",
    "Glow range": "Glow range: Highlights / Standard / Midtones",
    "Glow diffusion": "Glow diffusion: Tight / Standard / Wide",
    "Glow warmth": "Glow colour: Cool / Neutral / Warm",
    "Halation": "Film halation settings (amount, range, diffusion, colour). SET/Right opens this group in the right column. JPEG photos only; mutually exclusive with Glow",
    "Halation effect": "Film halation: red-orange halo around highlights. JPEG photos only. Mutually exclusive with Glow",
    "Halation amount": "Halation strength: Low / Standard / High",
    "Halation range": "Halation range: Highlights / Standard / Midtones",
    "Halation diffusion": "Halation diffusion: Tight / Standard / Wide",
    "Halation colour": "Halation colour: Deep red / Red-orange / Amber",
    "Tone tuner": "Contrast, shadows, highlights and levels on any style",
    "Colour mixer": "Saturation and hue for eight colour bands",
    "Noise reduction strength": "In-camera noise reduction strength. Detail priority: less noise reduction, more detail and more noise (low ISO). Camera default: use the camera setting. Noise reduction priority: cleaner but more smearing and less detail (high ISO).",
    "Hidden quality": "Hidden encoder modes (MP4). Clips can be played in the camera; wait a few seconds after recording before playback. Set back to Camera menu before power-off",
    "Open gate": "Creative Video mode and leaving 4K Photo are manual; set Rec Format MP4. NOVA clears Hidden quality / 4K 24p, sets Aspect Ratio 4:3 and Rec Quality 4K 24p, and applies once the camera is ready. Output 3328x2496 24p (crop 1.11). Not while recording.",
    "4K 24p": "Set Rec Quality 4K 24p first. 24.00p crop, or 23.98/24.00p full width (Aspect Ratio 16:9). Not with Open gate / Hidden quality",
    "Enhance detail / sharpness": "Recommended in good light and at low ISO",
}
NEW = {KEY_FIX.get(k, k): v for k, v in NEW.items()}

tr = parse(ZH)
missing = [k for k in NEW if k not in tr]
print('new entries added:', len(missing))
tr.update(NEW)

# Prune obsolete entries: keep every translation whose key occurs in a compiled source/header,
# plus runtime names supplied by card NAMES.TXT / LUT pack (never static literals).
MODULES = ['fw','gfx','menu','pages','feat','looks','assets','lut3d','native','opengate','cube','ui','can','filmdb','pstyle','hud','lcdcal','disp','ovl','lutc','grain','g9grain','monograin','expo','g9menu','g9_ae','g9_camset','g9_afscope','g9_fnx','g9_rating','g9_folder','splash','shutsnd','peaking','level']
blob = ''
for name in MODULES:
    blob += '\n' + (ROOT / 'src' / (name + '.c')).read_text(encoding='utf-8', errors='replace')
for p in list((ROOT / 'src').glob('*.h')) + list((ROOT / 'cn/src').glob('*.*')):
    if p.suffix in ('.c', '.h'):
        blob += '\n' + p.read_text(encoding='utf-8', errors='replace')
RUNTIME_NAMES = {'FujiCC','FujiNC','CoolWhite','RicohNeg','RicohPos','GuZao','Leica','Movie','QingTian','V-Log to 709','V-Log L V-Gamut','V-Log L lift'}
keep = {}
removed = []
for k, v in tr.items():
    variants = {k, k.replace('\\', '\\\\'), k.replace('\n', '\\n'), k.replace('\n', '\n')}
    if k in RUNTIME_NAMES or any(x in blob for x in variants):
        keep[k] = v
    else:
        removed.append(k)

def enc(s):
    return s.replace('\\', '\\\\').replace('\n', '\\n')
out = ['# 中文（简体）— NOVA-CN 外挂翻译；b514 已精简卡片注释并裁去未用词条',
       '# 格式：英文原文一行，下一行 "= 译文"；由 cn/tools/mkzh.py 打包为 NOVAZH.BIN。',
       '', '@code zh', '@name 中文', '@status draft', '']
for k, v in keep.items():
    out += [enc(k), '= ' + enc(v), '']
ZH.write_text('\n'.join(out), encoding='utf-8')
print('kept', len(keep), 'overridden', len(NEW), 'removed', len(removed))
for k in removed:
    print('  removed:', k[:100])
print('chars in glyph pack:', len(set(c for v in keep.values() for c in v if ord(c) >= 0x2e80)))
