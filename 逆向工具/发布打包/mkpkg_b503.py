import os, shutil, hashlib, zipfile

DESK = r'D:\19426\桌面'
MAIN = os.path.join(DESK, 'NOVA_CN-main')
dst_pkg = os.path.join(DESK, 'NOVA-b503-中文固件-发布包')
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
    with _bz.open('NOVA-b502-中文固件-发布包/卡内文件/' + _n if _n != 'SHUTTER.WAV' else 'NOVA-b502-中文固件-发布包/SHUTTER.WAV') as _f:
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
open(os.path.join(dst_pkg, 'SHA1SUMS.TXT'), 'w', encoding='utf-8-sig', newline='\r\n').write(
    txt + '\n（上面 12 行就是「卡内文件」的校验值，与卡根同名文件逐一对应）\n')
sizes = {n: s for h, s, n in rows}
h = {n: h for h, s, n in rows}

inst = rf'''NOVA 中文固件 b503  安装说明
================================

一、卡根文件（覆盖「卡内文件」全部文件，NOVA.CFG 不动）
    GX80LDR.BIN / NOVA13.BIN / NOVALANG.BIN / NOVAZH.BIN / NOVAZH2.BIN
    NOVALUTS.BIN / NOVALUTS.IDX / LUT07..LUT11.GX3 / SHUTTER.WAV

二、b503 改动：4:3 拍照实时取景“紧凑侧边 HUD”
参考 gx9-nova-lab / NOVA GX9 v15.0 极简 HUD 的思路，为 GX85 的 720x480 屏幕重画两列 40px 侧边栏：
- 左侧（从上到下）：曝光模式圆标、LUT 状态、对焦模式 AFS/AFC/AFF/MF、对焦区域简称、
  画质 JPG/RAW/R+J、白平衡、测光方式（MULT/CENT/SPOT）、闪光灯图标，以及小字号的
  快门 / 光圈 / ISO。
- 右侧：电池轮廓和百分比、纵向曝光标尺（±2EV 刻度）与补偿数值；底部小字剩余张数。
- 原厂软件 OSD 信息层被替换，画面中央不再绘制大字拍摄参数；硬件叠加层（AF 对焦框、
  对焦峰值、水平仪/直方图等 Plane A/B/C）不修改。
- 仅在同时满足以下条件的普通拍照取景生效：4:3 画幅、LCD 取景、拍照档（非录像/非录制）、
  原厂信息显示开启、未打开弹出菜单/Q.MENU/NOVA 菜单。其它屏幕保持原厂。
- 右侧 y=200..444 的原生触控标签区域不重绘，保留 FN / < / ISO 等原厂右侧按钮。
  左侧栏整列为新 HUD，原厂左下角信息会被替换。
- 关闭本 HUD 的方法：在拍照取景中按相机 DISP 切到“无信息显示”即可立即恢复原厂界面。

三、验证点
1. 拍照档、4:3、原厂信息显示打开：左右黑边出现紧凑新 HUD；画面内不再有原厂大号参数。
2. 转动/改变模式、对焦模式、对焦区域、测光、白平衡、快门/光圈/ISO、曝光补偿：侧栏读数应跟随变化。
3. 打开 NOVA 菜单、相机 Q.MENU、回放、切换 16:9/3:2、切到视频或 EVF：应完整回到原厂界面。
4. 右侧 FN / < / ISO 原厂按钮仍显示并能点。
5. 若不适应或出现遮挡，可将 DISP 信息关掉恢复原厂取景，或换回 b502。

四、版本
- NOVA13.BIN {sizes['NOVA13.BIN']:,} B  SHA1 {h['NOVA13.BIN']}
- _end 0x00901834，free RAM {0x90a800 - 0x00901834:,} B；0 warnings。
- NOVAZH.BIN {sizes['NOVAZH.BIN']:,} B  SHA1 {h['NOVAZH.BIN']}
- NOVAZH2.BIN {sizes['NOVAZH2.BIN']:,} B  SHA1 {h['NOVAZH2.BIN']}

五、回退 b502（含隐藏画质原生 LPCM 音频修复）
- NOVA13 557,728 B  b45af32f5a926de1d1e7a60046a58fa1936224f7
- NOVAZH 1,155,998 B  92f8c18a7154f463ec346b02f9e8f4b8fa18e0a4
- NOVAZH2 401,514 B  4358bc7ceca57efbfa2235916d2982e78fd58c27
'''
inst = inst.replace('\n', '\r\n')
open(os.path.join(dst_pkg, '安装说明.txt'), 'w', encoding='utf-8-sig', newline='').write(inst)

note = rf'''b503：GX9 风格紧凑侧边 HUD（4:3 拍照取景）
============================================================

一、依据与范围
- 参考 gx9-nova-lab-main.zip（NOVA GX9 v15.0）：在全屏 OSD 平面重画 3:2 侧栏，保留硬件叠加层。
- GX85 LCD 为 720x480，4:3 画面占 x=40..679，左右各 40px 黑边；b503 新增独立
  src/minihud.c / minihud.h，在 hud.c 的 swap 合成入口、EGL 同步之后重画 UI/OSD 平面。
- 只在普通 4:3 拍照实时取景启用；录像/录制、EVF、TV/HDMI、其它画幅、信息关闭、
  相机模态/Q.MENU、NOVA 菜单均不接管。
- 硬件 Plane A/B/C 不动；软件 OSD 中央变透明，原厂大号顶部/底部参数不再出现。
- 右侧 y=200..444 原生触控标签区域保留原像素；左侧为新 HUD。

二、布局
- 左栏 x=0..39：橙色模式圆标（P/A/S/M/iA），LUT 状态，对焦模式 AFS/AFC/AFF/MF，
  对焦区域 FACE/TRK/49A/CUST/PIN/1A，画质 JPG/RAW/R+J，白平衡 AWB/DAY/CLD/SHD/INC/FLS/WB1/KELV，
  测光 MULT/CENT/SPOT，闪光灯图标，快门/光圈/ISO 用小号 4x5/5x5 点阵字（普通字符 8x10px）。
- 右栏 x=680..719：顶部电池轮廓+百分比；纵向 EV 标尺 13 个刻度（±6 个 1/3EV，即 ±2EV 指示），
  EV 数值小字；底部 SHOTS 和剩余张数。y=200..444 留白给原生右侧触控标签。
- 字符用整点阵直接写 OSD（0xRRGGBBAA 的相机字序），不使用浮点，不申请额外大缓冲区；
  b503 _end=0x00901834，余 36,812 B（仍高于 20 KiB 安全线）。
- 全部代码只改 RAM 内的显示缓冲，不改相机闪存/EEPROM；DISP 切到无信息即可退出新 HUD。

三、已知限制（首版，需实机确认）
- 这是参考 GX9 设计重写的 GX85 版本，不是把 GX9 代码直接运行在 GX85 上。
- 闪光灯首版仅显示闪电图标，还没有读取实时闪光模式（不显示 OFF/AUTO/ON 区别）。
- 曝光标尺显示曝光补偿量；M 档实时测光偏差未单独接入，M 档请以相机原生测光或 EV 读数为准。
- 原生右侧触控标签保留区域按 GX9 同代布局固定为 y=200..444；如 GX85 原生位置不同，
  可能出现重叠/残留，需要实机反馈调整。未实机验证。
- ISO 数字由设置索引按 GX80 标称序列换算；极端扩展 ISO 档位可能有一档偏差。

四、版本
- NOVA13.BIN {sizes['NOVA13.BIN']:,} B  SHA1 {h['NOVA13.BIN']}
- _end 0x00901834，free RAM {0x90a800 - 0x00901834:,} B；0 warnings；mkv13 0 unresolved。
- NOVAZH.BIN {sizes['NOVAZH.BIN']:,} B  SHA1 {h['NOVAZH.BIN']}
- NOVAZH2.BIN {sizes['NOVAZH2.BIN']:,} B  SHA1 {h['NOVAZH2.BIN']}
'''
note = note.replace('\n', '\r\n')
open(os.path.join(dst_pkg, 'b503-更新说明.txt'), 'w', encoding='utf-8-sig', newline='').write(note)

short = '''b503 更新说明

- 参考 GX9 极简 HUD：4:3 拍照取景改画两列 40px 紧凑侧栏——模式、LUT、对焦模式/区域、画质、白平衡、测光、闪光灯图标，以及小字号快门/光圈/ISO；右侧电池、纵向曝光标尺/EV、剩余张数。
- 原厂软件 OSD 大字参数从画面中央移除；硬件 AF/水平仪等叠加层不动，右侧原生触控标签保留。
- 仅普通 4:3 拍照 LCD 取景、原厂信息显示开启时生效；NOVA 菜单/Q.MENU/回放/视频/EVF 交还原厂。DISP 切“无信息”可退出新 HUD。
- 保留 b502 隐藏画质原生 LPCM 修复；本版为未实机验证的首版，详见更新说明。
'''
short = short.replace('\n', '\r\n')
open(os.path.join(dst_pkg, 'b503-简短更新说明.txt'), 'w', encoding='utf-8-sig', newline='').write(short)

zp = dst_pkg + '.zip'
tmp = zp + '.tmp'
if os.path.exists(tmp):
    os.remove(tmp)
with zipfile.ZipFile(tmp, 'w', zipfile.ZIP_DEFLATED) as z:
    for dp, dn, fn in os.walk(dst_pkg):
        dn.sort()
        fn.sort()
        for f in fn:
            p = os.path.join(dp, f)
            z.write(p, os.path.relpath(p, os.path.dirname(dst_pkg)).replace('\\', '/'))
os.replace(tmp, zp)
print('package built', dst_pkg)
print(txt)
