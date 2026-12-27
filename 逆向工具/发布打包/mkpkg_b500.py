import os, shutil, hashlib, zipfile
DESK = r'D:\19426\桌面'
MAIN = os.path.join(DESK, 'NOVA_CN-main')
dst_pkg = os.path.join(DESK, 'NOVA-b500-中文固件-发布包')
card_dir = os.path.join(dst_pkg, '卡内文件')
if os.path.exists(dst_pkg): shutil.rmtree(dst_pkg)
os.makedirs(card_dir)
srcs = {
    'GX80LDR.BIN': os.path.join(MAIN, 'out', 'card', 'GX80LDR.BIN'),
    'NOVA13.BIN': os.path.join(MAIN, 'out', 'cn', 'cam13', 'GX80LDR_nova.BIN'),
    'NOVALANG.BIN': os.path.join(DESK, 'NOVA-b499-中文固件-发布包', '卡内文件', 'NOVALANG.BIN'),
    'NOVAZH.BIN': os.path.join(MAIN, 'out', 'NOVAZH.BIN'),
    'NOVAZH2.BIN': os.path.join(MAIN, 'out', 'NOVAZH2.BIN'),
    'NOVALUTS.BIN': os.path.join(MAIN, 'out', 'NOVALUTS.BIN'),
    'NOVALUTS.IDX': os.path.join(MAIN, 'out', 'NOVALUTS.IDX'),
}
lut_dir = os.path.join(DESK, 'NOVA-新增5个LUT-GX3-20261216')
for n in ['LUT07.GX3','LUT08.GX3','LUT09.GX3','LUT10.GX3','LUT11.GX3']:
    srcs[n] = os.path.join(lut_dir, n)
for n, s in srcs.items():
    if not os.path.exists(s): raise SystemExit('missing ' + s)
    shutil.copy2(s, os.path.join(card_dir, n))
shutil.copy2(os.path.join(DESK, 'NOVA-b499-中文固件-发布包', 'SHUTTER.WAV'), os.path.join(dst_pkg, 'SHUTTER.WAV'))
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

inst = rf'''NOVA 中文固件 b500  安装说明
================================

一、卡根文件（覆盖「卡内文件」全部文件，NOVA.CFG 不动）
    GX80LDR.BIN / NOVA13.BIN / NOVALANG.BIN / NOVAZH.BIN / NOVAZH2.BIN
    NOVALUTS.BIN / NOVALUTS.IDX / LUT07..LUT11.GX3 / SHUTTER.WAV

二、b500 改动：检查并修复帮助排版里的边缘 bug
b499 的新帮助排版在离线测试中发现并修复了以下问题（都只影响右侧帮助显示）：
1. 行尾残留空格：括号/标点回退后没有再次去尾空格，某些行会多一个空格、居中偏移；
   现在每次移动断点后都重新去空格。
2. 英文单词被标点回退拆开：如 "CUB," 曾被拆成 "CU" + "B,"；
   现在若行尾能容纳关闭标点（不超过硬最大行宽）就把它留在本行；
   否则退回整词/整 token 开头，不再拆英文词。
3. "i.e." 未被识别为缩写（之前只漏了 i.e.），导致句子被错误拆成两点；已补。
4. 文件名/代号 token 被拆开：og_fh_*、0x6ba41e..、\LUTS\NAMES.TXT、B&W、L.Monochrome 等
   原先可能从中间断开；现在把 _ . \ / - + * % # @ = ~ & ' " : 视为 token 内字符，
   整体换行或整体保留。
5. .cube / .GXC 开头的点被误当句号拉到上一行，导致 ".cube" 被拆成 "." + "cube"；
   现在点后紧跟 token 字符时不算句末标点。
6. 帮助布局缓存原来只按字符串指针判断，缓冲区地址被复用时可能复用旧排版；
   现在缓存键加内容哈希（固件的帮助字符串是静态的，此项为加固）。
7. 验证：用与固件相同的 C 代码离线跑全部 215 条帮助（161 中文 + 54 英文）：
   · 0 条非法 UTF-8、0 条行首/行尾空格、0 条超宽、0 条英文/文件名中途断开；
   · 最长 13 行，9 条多页；翻页测试正常。
8. 另核对：强制降噪 -5/0/+5 的配置/默认/开机恢复/引擎写入、微调 7 项不滚动、
   柔光/光晕曲线移除、Fn2 长按退出清理、s_cat 缓冲区初始化，未发现新的代码缺陷。

三、版本
- NOVA13.BIN {sizes['NOVA13.BIN']:,} B  SHA1 {h['NOVA13.BIN']}
- _end 0x008fef74，free RAM {0x90a800 - 0x008fef74:,} B；0 warnings。
- NOVAZH.BIN {sizes['NOVAZH.BIN']:,} B  SHA1 {h['NOVAZH.BIN']}
- NOVAZH2.BIN {sizes['NOVAZH2.BIN']:,} B  SHA1 {h['NOVAZH2.BIN']}

四、回退 b499
- NOVA13 556,664 B  85907c099f132bccf1dea0abb6e771034596d1e0
- NOVAZH 1,157,552 B  2f4e775b0438a6c9842655ed273c0fdfa443df70
- NOVAZH2 401,912 B  637c54dfdfaf679d5977c3732043a45ae8442e25
'''
inst = inst.replace('\n', '\r\n')
open(os.path.join(dst_pkg, '安装说明.txt'), 'w', encoding='utf-8-sig', newline='').write(inst)

note = rf'''b500：帮助排版边缘 bug 修复（检查结果）
================================================================

b499 的排版做了离线全量测试，发现并修掉 6 处边缘问题：
1. 行尾空格：括号/标点回退后未重新 trim；导致部分行多空格、偏离中心。
2. 英文词被拆：CUB, 被拆成 CU + B,；现在优先把关闭标点留在本行（≤硬最大宽），
   否则退回整词/整 token 开头。
3. i.e. 未被当作缩写（只有 e.g. 被处理）；已补 i.e. / vs. / No.。
4. 文件名/代号被从中间断开：og_fh_*、0x6ba41e..、\\LUTS\\NAMES.TXT、B&W、L.Monochrome；
   现在 token 内字符包含 _ . \\ / - + * % # @ = ~ & ' " :，整 token 保留。
5. .cube / .GXC 开头的点被当句号拉到上一行；现在点后紧跟 token 字符不算关闭标点。
6. 布局缓存只按指针判断；加入内容哈希，防止缓冲区复用导致旧排版（固件帮助是静态串，属加固）。
7. 测试：与固件相同 C 代码跑全部 215 条帮助（161 zh +54 en）→ 0 非法 UTF-8、0 首尾空格、
   0 超宽、0 token 中途断开；最长13行，9条多页；翻页正常。
8. 其它核对：降噪三挡配置/开机/引擎、微调7项不滚动、曲线移除、Fn2 退出清理、
   s_cat 初始化，未发现新缺陷。
9. 仅改 src/ui.c 的帮助布局代码；帮助内容、功能、配置、默认值、中文包均未改。

二、版本
- NOVA13.BIN {sizes['NOVA13.BIN']:,} B  SHA1 {h['NOVA13.BIN']}
- _end 0x008fef74，free RAM {0x90a800 - 0x008fef74:,} B；0 warnings。
- NOVAZH.BIN {sizes['NOVAZH.BIN']:,} B  SHA1 {h['NOVAZH.BIN']}
- NOVAZH2.BIN {sizes['NOVAZH2.BIN']:,} B  SHA1 {h['NOVAZH2.BIN']}
'''
note = note.replace('\n', '\r\n')
open(os.path.join(dst_pkg, 'b500-更新说明.txt'), 'w', encoding='utf-8-sig', newline='').write(note)

short = '''b500 更新说明

- 修复帮助排版边缘 bug：行尾空格、英文/文件名 token 被拆、i.e. 缩写误拆、.cube 前导点被当句号、缓存指针复用旧排版。
- 全量 215 条帮助离线测试通过；只改排版，内容/功能不变。
'''
short = short.replace('\n', '\r\n')
open(os.path.join(dst_pkg, 'b500-简短更新说明.txt'), 'w', encoding='utf-8-sig', newline='').write(short)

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
