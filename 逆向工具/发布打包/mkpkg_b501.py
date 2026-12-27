import os, shutil, hashlib, zipfile
DESK = r'D:\19426\桌面'
MAIN = os.path.join(DESK, 'NOVA_CN-main')
dst_pkg = os.path.join(DESK, 'NOVA-b501-中文固件-发布包')
card_dir = os.path.join(dst_pkg, '卡内文件')
if os.path.exists(dst_pkg): shutil.rmtree(dst_pkg)
os.makedirs(card_dir)
srcs = {
    'GX80LDR.BIN': os.path.join(MAIN, 'out', 'card', 'GX80LDR.BIN'),
    'NOVA13.BIN': os.path.join(MAIN, 'out', 'cn', 'cam13', 'GX80LDR_nova.BIN'),
    'NOVAZH.BIN': os.path.join(MAIN, 'out', 'NOVAZH.BIN'),
    'NOVAZH2.BIN': os.path.join(MAIN, 'out', 'NOVAZH2.BIN'),
    'NOVALUTS.BIN': os.path.join(MAIN, 'out', 'NOVALUTS.BIN'),
    'NOVALUTS.IDX': os.path.join(MAIN, 'out', 'NOVALUTS.IDX'),
}
for n in ['LUT07.GX3','LUT08.GX3','LUT09.GX3','LUT10.GX3','LUT11.GX3']:
    srcs[n] = os.path.join('__b500zip__', n)
for n, s in srcs.items():
    if s.startswith('__b500zip__'):
        continue
    if not os.path.exists(s): raise SystemExit('missing ' + s)
    shutil.copy2(s, os.path.join(card_dir, n))
# The previous release's extracted folder may have been cleaned up; take the unchanged shared files from its zip.
_bz = zipfile.ZipFile(os.path.join(DESK, 'NOVA-b500-中文固件-发布包.zip'))
with _bz.open('NOVA-b500-中文固件-发布包/卡内文件/NOVALANG.BIN') as _f:
    open(os.path.join(card_dir, 'NOVALANG.BIN'), 'wb').write(_f.read())
with _bz.open('NOVA-b500-中文固件-发布包/SHUTTER.WAV') as _f:
    open(os.path.join(dst_pkg, 'SHUTTER.WAV'), 'wb').write(_f.read())
for _n in ['LUT07.GX3','LUT08.GX3','LUT09.GX3','LUT10.GX3','LUT11.GX3']:
    with _bz.open('NOVA-b500-中文固件-发布包/卡内文件/' + _n) as _f:
        open(os.path.join(card_dir, _n), 'wb').write(_f.read())
_bz.close()
shutil.copy2(r'D:\19426\MyDocuments\deepseek-harness\default-workspace\opt\NAMES.TXT', os.path.join(dst_pkg, 'NAMES.TXT-示例'))

def sha1(p):
    h = hashlib.sha1()
    with open(p, 'rb') as f:
        for b in iter(lambda: f.read(1 << 20), b''): h.update(b)
    return h.hexdigest()

names = ['GX80LDR.BIN', 'NOVA13.BIN', 'NOVALANG.BIN', 'NOVAZH.BIN', 'NOVAZH2.BIN',
         'NOVALUTS.BIN', 'NOVALUTS.IDX', 'LUT07.GX3', 'LUT08.GX3', 'LUT09.GX3', 'LUT10.GX3', 'LUT11.GX3']
rows = [(sha1(os.path.join(card_dir, n)), os.path.getsize(os.path.join(card_dir, n)), n) for n in names]
txt = ''.join(f'{h}  {n}\n' for h, s, n in rows)
open(os.path.join(card_dir, 'SHA1SUMS.TXT'), 'w', encoding='utf-8-sig', newline='\r\n').write(txt)
open(os.path.join(dst_pkg, 'SHA1SUMS.TXT'), 'w', encoding='utf-8-sig', newline='\r\n').write(txt + '\n（上面 12 行就是「卡内文件」的校验值，与卡根同名文件逐一对应）\n')
sizes = {n: s for h, s, n in rows}
h = {n: h for h, s, n in rows}

inst = rf'''NOVA 中文固件 b501  安装说明
================================

一、卡根文件（覆盖「卡内文件」全部文件，NOVA.CFG 不动）
    GX80LDR.BIN / NOVA13.BIN / NOVALANG.BIN / NOVAZH.BIN / NOVAZH2.BIN
    NOVALUTS.BIN / NOVALUTS.IDX / LUT07..LUT11.GX3 / SHUTTER.WAV

二、b501 改动：菜单背景加入“黑色”
- 设置 → 个人化 → 菜单背景色，原有 6 套浅色主题后新增第 7 项：
      云白 / 薄荷 / 天空蓝 / 蜜桃 / 薰衣草 / 青绿 / 黑色
- 黑色主题：
    · 页面背景为纯黑（沿用面板不透明度设置）；
    · 卡片/面板/弹层为深灰，文字为浅色；
    · 强调色/选中条为琥珀色；
    · 菜单页面、首页、预览、确认框、工具页等统一走同一主题；
    · 菜单背景的帮助文字更新为：6 套浅色主题，另有黑色（深色背景、浅色文字）。
- 原有 6 套浅色主题、默认云白、旧主题索引迁移逻辑保持不变；
  NOVA.CFG 的 theme 字段仍为 0..7 范围，黑色为索引 6；旧文件缺失/旧索引仍按原规则迁移。
- 中文包同步更新：Black = 黑色，菜单背景帮助翻译为中文。

三、验证点
- 设置 → 个人化 → 菜单背景色：列表末尾出现“黑色”，选择后整个菜单变纯黑底、浅色字、深灰卡片；
- 切换到其他浅色主题再切回黑色，颜色要能完整恢复；
- 退出重进/重启后仍保持黑色；
- 首页、列表、微调、预览、确认框、工具页都正常可读。

四、版本
- NOVA13.BIN {sizes['NOVA13.BIN']:,} B  SHA1 {h['NOVA13.BIN']}
- _end 0x008feff4，free RAM {0x90a800 - 0x008feff4:,} B；0 warnings。
- NOVAZH.BIN {sizes['NOVAZH.BIN']:,} B  SHA1 {h['NOVAZH.BIN']}
- NOVAZH2.BIN {sizes['NOVAZH2.BIN']:,} B  SHA1 {h['NOVAZH2.BIN']}

五、回退 b500
- NOVA13 557,624 B  a7d509b061c55d055de5436a031f5c98764182b1
- NOVAZH 1,157,552 B  2f4e775b0438a6c9842655ed273c0fdfa443df70
- NOVAZH2 401,912 B  637c54dfdfaf679d5977c3732043a45ae8442e25
'''
inst = inst.replace('\n', '\r\n')
open(os.path.join(dst_pkg, '安装说明.txt'), 'w', encoding='utf-8-sig', newline='').write(inst)

note = rf'''b501：菜单背景加入黑色主题
================================================================

一、改动
- src/pages.c：THEMES 末尾加入 "Black"（中文“黑色”）；背景表加入纯黑 RGB(0,0,0)；
  theme_changed() 对索引 6 走 ui_set_light(0,...)（深色基准），其余浅色仍走 ui_set_light(1,...)。
- 黑色主题：T.bg = 纯黑（沿用 opacity 设置）；C_CARD/C_PANEL/C_PANEL_HI/C_LINE 等走深色基准；
  C_TEXT=浅色；强调色/选中条=琥珀色；卡片/弹层/确认框/工具页/首页/预览统一跟随。
- 帮助文字更新：
    Menu background: six light palettes, plus Black for a dark background with light text
    菜单背景：6 套浅色主题，另有黑色（深色背景、浅色文字）
- 中文包：Black 改为“黑色”；帮助翻译同步。
- 旧主题迁移保持不变（theme_ver=1 的新索引 0..5 不受影响；theme_ver!=1 的旧 0..7 仍按原映射）；
  默认仍为云白；黑色为索引 6，NOVA.CFG 的 theme 范围保持 0..7。

二、版本
- NOVA13.BIN {sizes['NOVA13.BIN']:,} B  SHA1 {h['NOVA13.BIN']}
- _end 0x008feff4，free RAM {0x90a800 - 0x008feff4:,} B；0 warnings。
- NOVAZH.BIN {sizes['NOVAZH.BIN']:,} B  SHA1 {h['NOVAZH.BIN']}
- NOVAZH2.BIN {sizes['NOVAZH2.BIN']:,} B  SHA1 {h['NOVAZH2.BIN']}
'''
note = note.replace('\n', '\r\n')
open(os.path.join(dst_pkg, 'b501-更新说明.txt'), 'w', encoding='utf-8-sig', newline='').write(note)

short = '''b501 更新说明

- 菜单背景新增“黑色”主题：纯黑底、深灰卡片、浅色文字、琥珀强调色；原 6 套浅色主题与默认云白不变。
- 帮助文字与中文包同步更新（黑色/说明）。
'''
short = short.replace('\n', '\r\n')
open(os.path.join(dst_pkg, 'b501-简短更新说明.txt'), 'w', encoding='utf-8-sig', newline='').write(short)

zp = dst_pkg + '.zip'; tmp = zp + '.tmp'
if os.path.exists(tmp): os.remove(tmp)
with zipfile.ZipFile(tmp, 'w', zipfile.ZIP_DEFLATED) as z:
    for dp, dn, fn in os.walk(dst_pkg):
        dn.sort(); fn.sort()
        for f in fn:
            p = os.path.join(dp, f); z.write(p, os.path.relpath(p, os.path.dirname(dst_pkg)).replace('\\', '/'))
os.replace(tmp, zp)
print('package built', dst_pkg)
print(txt)
