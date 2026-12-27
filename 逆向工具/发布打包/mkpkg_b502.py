import os, shutil, hashlib, zipfile

DESK = r'D:\19426\桌面'
MAIN = os.path.join(DESK, 'NOVA_CN-main')
dst_pkg = os.path.join(DESK, 'NOVA-b502-中文固件-发布包')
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
    if not os.path.exists(s):
        raise SystemExit('missing ' + s)
    shutil.copy2(s, os.path.join(card_dir, n))

# Unchanged shared files are taken from the verified previous release archive.
_bz = zipfile.ZipFile(os.path.join(DESK, 'NOVA-b501-中文固件-发布包.zip'))
with _bz.open('NOVA-b501-中文固件-发布包/卡内文件/NOVALANG.BIN') as _f:
    open(os.path.join(card_dir, 'NOVALANG.BIN'), 'wb').write(_f.read())
with _bz.open('NOVA-b501-中文固件-发布包/SHUTTER.WAV') as _f:
    open(os.path.join(dst_pkg, 'SHUTTER.WAV'), 'wb').write(_f.read())
for _n in ['LUT07.GX3', 'LUT08.GX3', 'LUT09.GX3', 'LUT10.GX3', 'LUT11.GX3']:
    with _bz.open('NOVA-b501-中文固件-发布包/卡内文件/' + _n) as _f:
        open(os.path.join(card_dir, _n), 'wb').write(_f.read())
_bz.close()
shutil.copy2(r'D:\19426\MyDocuments\deepseek-harness\default-workspace\opt\NAMES.TXT',
             os.path.join(dst_pkg, 'NAMES.TXT-示例'))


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

inst = rf'''NOVA 中文固件 b502  安装说明
================================

一、卡根文件（覆盖「卡内文件」全部文件，NOVA.CFG 不动）
    GX80LDR.BIN / NOVA13.BIN / NOVALANG.BIN / NOVAZH.BIN / NOVAZH2.BIN
    NOVALUTS.BIN / NOVALUTS.IDX / LUT07..LUT11.GX3 / SHUTTER.WAV

二、b502 改动：修复隐藏画质高码率视频声音断续
- 根因：以前隐藏画质会把相机的 is_pro_key 判定强行改成“非专业”，高码率下也强制走 AAC 音频。
  P1170360 / P1170361 实测都是 mp4a/AAC 48 kHz 立体声约 125 kb/s，音轨内容异常。
- b502 不再改写 is_pro_key：隐藏画质恢复相机原生的无压缩 LPCM（twos）录音，保留完整的声音动态。
- 停录后仍由 NOVA 自动修复原生复用器写出的音频 sample table（必要时前移 40 字节），
  并把 PANA 头/标签/帧率改成机身可识别的消费级形式。
- 其它功能、菜单、主题、片门全开、LUT、语言包与 b501 相同。

三、验证点
- 重新进入 Creative Video，确认 Video > Hidden quality 仍为你选的档位（当前配置 vq=4，即 FHD 60p 100M）。
- 按平时方式录 8–10 秒，最好说几句话或放一点持续声音；停录后留在拍摄画面等约 5 秒再回放。
- 机身回放应有连续声音；新片的音轨应为 LPCM/twos（不是 mp4a/AAC）。
- 已有旧片 P1170360 / P1170361 不会被改写；请以 b502 新录的片段为准。

四、版本
- NOVA13.BIN {sizes['NOVA13.BIN']:,} B  SHA1 {h['NOVA13.BIN']}
- _end 0x008feff4，free RAM {0x90a800 - 0x008feff4:,} B；0 warnings。
- NOVAZH.BIN {sizes['NOVAZH.BIN']:,} B  SHA1 {h['NOVAZH.BIN']}
- NOVAZH2.BIN {sizes['NOVAZH2.BIN']:,} B  SHA1 {h['NOVAZH2.BIN']}

五、回退 b501
- NOVA13 557,712 B  dacb26d7fd503f8307cbffa8deae75abee12b669
- NOVAZH 1,155,998 B  92f8c18a7154f463ec346b02f9e8f4b8fa18e0a4
- NOVAZH2 401,514 B  4358bc7ceca57efbfa2235916d2982e78fd58c27
'''
inst = inst.replace('\n', '\r\n')
open(os.path.join(dst_pkg, '安装说明.txt'), 'w', encoding='utf-8-sig', newline='').write(inst)

note = rf'''b502：隐藏画质高码率视频恢复原生 LPCM 音频，修复声音断续
============================================================

一、取证
- 新录 P1170360.MP4（8.51 s，96.3 MiB）与 P1170361.MP4（24.02 s，274 MiB）都是
  1920x1080 59.94p、平均约 95 Mb/s 的隐藏画质视频。
- 两条文件的音轨均为 mp4a/AAC LC、48 kHz 双声道、约 125 kb/s，PANA 头 0x48、标签 M60、速率 0x72。
- 这说明相机走了 NOVA 强行改写的 AAC 消费级路径；高码率下该路径输出的声音断续。
  早先试图靠强制 AAC 避开原生 LPCM 复用器的 40 字节 sample-table 缺陷，反而牺牲了录音质量。

二、修改（src/feat.c、src/expo.c 注释）
- qv_install() 不再把 is_pro_key（0x002d7340，v1.3 重定位为 0x002d73ec）改成恒返回 0。
  若发现旧实例残留补丁会先恢复原厂四条指令；确认原厂值后才安装隐藏档位表/验证表补丁。
- 隐藏档位（FHD 100M/200M ALL-I、50M 等）由相机原生专业路径录制 48 kHz 立体声无压缩 LPCM（twos）。
- 保留隐藏档位选择与校验补丁；保留 ql/qv 还原、录制中不修改、cfg.vq 配置。
- 保留停录后的 expo.c 自动修复：
  1) fix_fhd()：原生专业路径写出的音频 stbl 若在 free 后多出 N 字节，按既有前移语义修正并补 free 头；
  2) fix_fhd_pana()：把 PANA 头（0x47/0x49/0x4a）/标签/24p 速率改成机身可播的消费级形式；
  3) c24_fix_extra 仍在 cfg.vq>0 时设置，停录后自动排队修复，不改录制过程。
- 其它模块、菜单、主题、片门全开、LUT、中文包完全保持 b501。

三、版本
- NOVA13.BIN {sizes['NOVA13.BIN']:,} B  SHA1 {h['NOVA13.BIN']}
- _end 0x008feff4，free RAM {0x90a800 - 0x008feff4:,} B；0 warnings。
- NOVAZH.BIN {sizes['NOVAZH.BIN']:,} B  SHA1 {h['NOVAZH.BIN']}
- NOVAZH2.BIN {sizes['NOVAZH2.BIN']:,} B  SHA1 {h['NOVAZH2.BIN']}
'''
note = note.replace('\n', '\r\n')
open(os.path.join(dst_pkg, 'b502-更新说明.txt'), 'w', encoding='utf-8-sig', newline='').write(note)

short = '''b502 更新说明

- 隐藏画质高码率视频声音断续修复：不再强制 is_pro_key 走 AAC，恢复原生无压缩 LPCM 录音；停录后仍自动修复音频表与 PANA 标记。
- 当前隐藏画质档位（vq=4，FHD 60p 100M）与其它设置、菜单、片门全开、LUT 全部保持。
- 旧片不会被改写；请用 b502 新录一段并等约 5 秒再回放确认。
'''
short = short.replace('\n', '\r\n')
open(os.path.join(dst_pkg, 'b502-简短更新说明.txt'), 'w', encoding='utf-8-sig', newline='').write(short)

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
