# NOVA v4.70 — 颗粒渲染加速：Thumb-2 热点汇编 + 彩色/亮度颗粒融合（2026-12-25）

## 一句话

按用户选的两项做：**① 颗粒热点手写 Thumb-2 汇编**（噪声 hash 行 + 3×3 卷积/幅度表/定点舍入）；**② 彩色颗粒与亮度颗粒融合成单遍条带逐行处理**（顺带做了一处 bit-exact 的 BT.601 代数化简和循环展开）。效果数值不变；Unicorn ARM 逐字节对照 v4.69 全部通过。**本报告里的指令数不是相机实测耗时**；真机尚未测试。

## 改了什么

| 改动 | 位置 | 说明 |
|---|---|---|
| Thumb-2 luma 行循环 | `src/g9grain_arm_asm.h`（在 `g9grain.c` 的 `#ifdef __arm__` 里用 top-level asm 内嵌） | `g9g_apply_row_fast_arm`：2 像素展开 + 旋转 4 个窗口状态寄存器（避免逐像素搬移）；精确实现 kc=40/ka=5/kd=1 的 3×3、`amp[y]*(f-128)`、toward-zero /128、`usat` clamp；只对 KERN[0..3]（相机所有静态尺寸 class）走 asm，cls=4/5 仍走原 C |
| Thumb-2 噪声 hash 行 | 同上 | `g9g_noise_row_arm`：完整的 `rowkey` + `NOISE_IDX` 4 采样展开 + 尾部；额外用 `__asm__ volatile("" :: "r"(g_gauss) : "memory")` 防止编译器因只看到 asm 引用而把 `g_gauss` 初值填充当死代码删掉 |
| 彩色噪声行复用 | `g9grain.c`：`chroma_prepare()` + `chroma_row()` | 把原来的行内循环抽成每行/每条约带可复用的 helper；`g9g_chroma_band()` 对外行为不变 |
| **BT.601 代数化简** | `chroma_row()` | 原先把 RGB dye delta 减去 luma `dyv` 再做 BT.601；因 Cb 行 `-43-85+128=0`、Cr 行 `128-107-21=0`，整数 `dyv` 项在 >>8 前**精确抵消**，可直接算 `dcb=-43*dr0-85*dg0+128*db0`、`dcr=128*dr0-107*dg0-21*db0`（各自 +128 >>8 不变）。去掉 `dyv/rr/gg/bb`，逐字节验证一致 |
| 彩色循环展开 | `chroma_row()` | `#pragma clang loop unroll_count(2)` → `(8)`；逐字节验证一致（编译器生成，不是手写汇编） |
| **彩色+亮度融合** | `g9g_band_fused()` + `nova_g9_blend()` | 原来 `g9g_chroma_band` 扫一遍整幅（逐行），`g9g_band_step` 再扫一遍（逐条带）；现在 fused 以**条带为外层、同一行内先 chroma_row 再 luma 行**，Y 源行只从整幅取一次；halation 后原地路径（D/Dc，src==dst）和无 halo 路径（A/Ac → D/Dc）都用 fused；fmt=0/1 都支持。输出 D 与 Dc 在同一遍产生。fused 返回非 0 时worker 回退到旧的两段路径 |

### 为什么没有改变效果

- luma asm 是 `apply_row_fast(kc=40,ka=5,kd=1)` 的逐指令等价；`f = m0 + ((5*sa+sb-24*m0+32)>>6)` 是 b361 恒等式，asm 再把 `+32-128*64` 折进常数并直接算 `f-128`（`>>6` 对减去 8192 精确分配）；toward-zero 舍入与 `usat #8` clamp 都保留。
- noise asm 保持 `fmix`、`NOISE_IDX` 的 32 位乘法/移位（`(x^(x>>13))*0xc2b2ae35 >>20`）和 `&255-128` 等全部原值。
- BT.601 化简是整数恒等式（不是近似）。
- fused 的种子、条带/行遍历、噪声系数的 p0 偏移（第二条带 `rowkey + x0/2`）和原函数相同；已用 24 组正常/原地输入（fmt0/1、多种宽度）验证。

## 指令数对比（Unicorn Cortex-A7 模拟，camera flags，4592 宽条带；非耗时）

| 16 MP 估计 | v4.69 基线 | v4.70 | 变化 |
|---|---:|---:|---:|
| 亮度颗粒（`g9g_band`） | 658.3 M | **535.3 M** | **−18.7%** |
| 彩色颗粒 fmt0（`g9g_chroma_band`，单独） | 722.7 M | **608.1 M** | **−15.9%** |
| 两者分开合计 | 1,381.0 M | 1,143.4 M | −17.2% |
| **两者融合（`g9g_band_fused`，fmt0）** | — | **1,131 M** | **较基线 −18.1%** |
| 彩色 fmt1（单独） | 361.3 M | 304.0 M | −15.8% |
| 融合 fmt1 | — | 833 M | — |

- 亮度单独（彩色关）：−18.7% 指令；彩色+亮度都开：融合路径比 v4.69 少 **约 18.1%** 指令。
- 融合相对“v4.70 分开”只再省约 1.1% 指令，但省掉一遍整幅 Y 的读取/一遍遍历和进度开销；没有为了省写回而改变输出。
- 这些是动态指令计数（Unicorn），不是相机毫秒；IPC/缓存/内存带宽不同，真机收益需要实际拍一张测。真实 GX85 仍是单核 Cortex-A7、软浮点、无 NEON。

## 验证记录

1. **18/18 逐字节一致**：`work/bench/arm_g9g.py verify` 对 v4.69 保存的 golden 输出（6 组尺寸/等级/class × luma + chroma fmt0 + fmt1）比较，全部 `maxdiff 0 ndiff 0`。覆盖宽度 37、2400、2401（跨条带）、4592、4800、64；level 1–3；class 2/3/5。cls=5 走 C fallback，也一致。
2. **24/24 fused 逐字节一致**：`work/bench/g9g_fused_test.py` 对每组的 fmt0/fmt1 × (无 halo: A/Ac→D/Dc) 和 (halo 原地: D/Dc→D/Dc，先 chroma 后 luma) 比较 `g9g_band_fused` 与旧的 `chroma_band + band_step`，全部 PASS。该测试也覆盖第二条带（4592、4800）。
3. **模拟器 UI 回归**：v4.70 模拟器 5 张截图（home / home-film / lut-top / lut-on / lut-bottom）与 v4.69 **逐字节一致**（host 路径走 C fallback；本版改动不涉及 UI）。
4. **构建**：mkv13 0 unresolved；v13/v12 均 0 warnings。
5. **真机未测试**；建议写卡后实际开彩色颗粒/颗粒拍几张并量耗时。

## 构建结果与内存（v4.70）

| 文件 | 大小 | SHA1 |
|---|---:|---|
| NOVA13.BIN | 582,464 B | `38029c8a7b5444ee80702482a4ae7c5c73ae4e6a` |
| NOVA12.BIN | 582,144 B | `33199c3ad340767658e2994fc0c4e5e07055e05f` |
| NOVAZH2.BIN | 270,930 B | `786f6f81a22f97f61a3ac713935516e33ff3757b`（未变） |
| GX80LDR.BIN | 2,040 B | `ab58e8ee9c643c13bd284f06e273be6b0d7db390`（未变） |

- NOVA13 SHA-256 `4a40893bd92021b6ebc6dd4d54110abb40b0e651ff369c44aa123d79b3526ba0`；NOVA12 SHA-256 `b8ecab277a8238f59e3a96334ae679622ff985440424b8ef0149fd468fa4fbda`。
- `_end` 0x8f8144（v13）/ 0x8f8004（v12）；free RAM **75,452 B / 75,772 B**（v4.69 为 77,052 / 77,372；代码/展开增加约 1.6 KB）。
- `.far` 不变：v13 `__far_end=0x7ffc40`（960 B 余），v12 `0x7ffb40`（1,216 B 余）；`cube_cache` 仍在 FAR 尾部。
- 新符号（map）：`g9g_apply_row_fast_arm` 0x14c B、`g9g_noise_row_arm` 0xc4 B、`g9g_band_fused` 0x608 B。

## 风险 / 注意

- 手写 asm 只覆盖 k=40/5/1；**cls=4/5 走 C fallback**（相机静态尺寸 cls 只会是 1/2/3，均 40/5/1）。若以后改 KERN 或把 asm 用于别的 kernel，需要重测。
- `nova_g9_blend` 的 fused 分支在 worker 中**没有真机/整段 worker 模拟**；单元级已有 24 组 bit-exact 对照。真机首次请务必实际测试：彩色颗粒开/关、Halation 开/关（触发原地路径）、4:2:2/4:2:0（fmt 0/1，按相机实际输出）、4K 照片等。
- 融合后进度区间合并为 c0→g1（原来 chroma/luma 分开 c0..c1、g0..g1）；进度条百分比可能在视觉上略有不同，但不改变输出/渲染。UI 截图没有变化。
- `g_gauss` 的保活依赖 `ensure_tables()` 里的 asm escape；以后若删掉 noise asm 或改代码需检查该引用，否则编译器可能删掉 g_gauss 填充（本次测试已验证输出不变）。
- 代码体积增加：相对 v4.69，NOVA13 579,224→582,464（+3,240 B；其中 unroll8 又约 +1,640），free RAM 从 77,052→75,452。仍远高于安全余量。
- **真机没测**：以上均为静态汇编/模拟器/Unicorn 验证；请用写前备份回退。

## 写卡（如执行）

见最终回复/安装说明；写前备份 `card-backup-G-3F66CBCA-before-v470-20261225`。
