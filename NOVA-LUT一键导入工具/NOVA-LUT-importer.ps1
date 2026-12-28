param(
    [string[]]$InputFiles = @(),
    [string]$SourceDir = '',
    [string]$CardRoot = '',
    [string]$ExportDir = '',
    [switch]$NoGui,
    [switch]$Library,
    [string]$ForceOrder = 'auto',
    [string]$AliasList = '',
    [string]$AliasFile = '',
    [switch]$DryRun
)
# NOVA LUT Importer v2 - any text 3D/1D LUT -> standard .cube 8.3 name + Chinese alias for Lumix GX80/GX85 NOVA.
# No external dependencies. Firmware contract (v4.93 src/cube.c, src/feat.c):
#   a:\LUTS\NAME.CUB  NAME = 1..8 [A-Z0-9]; .cube text, LUT_3D_SIZE 2..65, R fastest, no 1D, no BOM.
#   a:\LUTS\NAMES.TXT UTF-8, "SHORTKEY=Chinese alias", alias < 32 bytes UTF-8, line < 128 bytes.
$ErrorActionPreference = 'Stop'

$IC = [Globalization.CultureInfo]::InvariantCulture
$NF = [Globalization.NumberStyles]::Float
$NI = [Globalization.NumberStyles]::Integer
$SEP = [char[]]@(' ', "`t", ',', ';', "`r", "`f", "`v")

function Format-Bytes([long]$n) {
    if ($n -ge 1MB) { return ('{0:N2} MB' -f ($n / 1MB)) }
    if ($n -ge 1KB) { return ('{0:N1} KB' -f ($n / 1KB)) }
    return "$n B"
}

function Read-LutText([string]$path) {
    $b = [IO.File]::ReadAllBytes($path)
    if ($b.Length -ge 2 -and $b[0] -eq 0xFF -and $b[1] -eq 0xFE) { return [Text.Encoding]::Unicode.GetString($b, 2, $b.Length - 2) }
    if ($b.Length -ge 2 -and $b[0] -eq 0xFE -and $b[1] -eq 0xFF) { return [Text.Encoding]::BigEndianUnicode.GetString($b, 2, $b.Length - 2) }
    if ($b.Length -ge 3 -and $b[0] -eq 0xEF -and $b[1] -eq 0xBB -and $b[2] -eq 0xBF) {
        return (New-Object Text.UTF8Encoding($false, $true)).GetString($b, 3, $b.Length - 3)
    }
    $nul = 0
    for ($i = 0; $i -lt $b.Length; $i++) { if ($b[$i] -eq 0) { $nul++; break } }
    if ($nul -gt 0) { throw '二进制文件（含 NUL 字节）：只支持文本 LUT，请先导出为 .cube/.3dl/.spi3d/.csp 文本格式' }
    try { return (New-Object Text.UTF8Encoding($false, $true)).GetString($b) }
    catch {
        try { return [Text.Encoding]::GetEncoding(936).GetString($b) }
        catch { return [Text.Encoding]::GetEncoding(1252).GetString($b) }
    }
}

function Split-Lines([string]$text) {
    return @($text -split "`r`n|`n|`r")
}

function Get-NumRow([string]$line) {
    $t = $line.Split($SEP, [StringSplitOptions]::RemoveEmptyEntries)
    if ($t.Count -eq 0) { return $null }
    $d = New-Object 'double[]' $t.Count
    for ($i = 0; $i -lt $t.Count; $i++) {
        $v = 0.0
        if (-not [double]::TryParse($t[$i], $NF, $IC, [ref]$v)) { return $null }
        $d[$i] = $v
    }
    return ,$d
}

function Get-IntRow([string]$line) {
    $t = $line.Split($SEP, [StringSplitOptions]::RemoveEmptyEntries)
    if ($t.Count -eq 0) { return $null }
    $d = New-Object 'int[]' $t.Count
    for ($i = 0; $i -lt $t.Count; $i++) {
        $v = 0
        if (-not [int]::TryParse($t[$i], $NI, $IC, [ref]$v)) { return $null }
        $d[$i] = $v
    }
    return ,$d
}

function Strip-Comment([string]$line) {
    $p = $line.IndexOf('#')
    if ($p -lt 0) { $p = $line.IndexOf(';') }
    if ($p -lt 0) { return $line.Trim() }
    return $line.Substring(0, $p).Trim()
}

function Get-BitMax([int]$mx) {
    foreach ($bits in @(8, 10, 12, 14, 16)) {
        if ($mx -le ((1 -shl ($bits + 1)) - 1)) {
            if ($bits -eq 14) { return 65535 }
            return ((1 -shl $bits) - 1)
        }
    }
    return 65535
}

function Get-CubeRoot([int]$n) {
    if ($n -lt 8) { return 0 }
    $r = [int][Math]::Round([Math]::Pow($n, 1.0 / 3.0))
    for ($k = $r - 2; $k -le $r + 2; $k++) {
        if ($k -ge 2 -and ($k * $k * $k) -eq $n) { return $k }
    }
    return 0
}

function Test-HasVlog([string]$s) {
    if (-not $s) { return $false }
    $u = $s.ToUpperInvariant()
    return ($u.Contains('VLOG') -or $u.Contains('V-LOG') -or $u.Contains('V709') -or $u.Contains('VLG'))
}

# internal order: ((b*N + g)*N + r)*3 + c  (R fastest)
function Get-Idx([int]$n, [int]$r, [int]$g, [int]$b, [int]$c) {
    return ((($b * $n + $g) * $n + $r) * 3) + $c
}

function Get-Sample3D([double[]]$src, [int]$n, [double]$u, [double]$v, [double]$w, [int]$c) {
    if ($u -lt 0) { $u = 0 }; if ($u -gt 1) { $u = 1 }
    if ($v -lt 0) { $v = 0 }; if ($v -gt 1) { $v = 1 }
    if ($w -lt 0) { $w = 0 }; if ($w -gt 1) { $w = 1 }
    $x = $u * ($n - 1); $y = $v * ($n - 1); $z = $w * ($n - 1)
    $x0 = [int][Math]::Floor($x); $y0 = [int][Math]::Floor($y); $z0 = [int][Math]::Floor($z)
    if ($x0 -gt $n - 2) { $x0 = $n - 2 }
    if ($y0 -gt $n - 2) { $y0 = $n - 2 }
    if ($z0 -gt $n - 2) { $z0 = $n - 2 }
    $fx = $x - $x0; $fy = $y - $y0; $fz = $z - $z0
    $n2 = $n * $n
    $i000 = (($z0 * $n + $y0) * $n + $x0) * 3 + $c
    $i100 = $i000 + 3
    $i010 = $i000 + $n * 3
    $i110 = $i010 + 3
    $i001 = $i000 + $n2 * 3
    $i101 = $i001 + 3
    $i011 = $i001 + $n * 3
    $i111 = $i011 + 3
    $c00 = $src[$i000] * (1 - $fx) + $src[$i100] * $fx
    $c01 = $src[$i001] * (1 - $fx) + $src[$i101] * $fx
    $c10 = $src[$i010] * (1 - $fx) + $src[$i110] * $fx
    $c11 = $src[$i011] * (1 - $fx) + $src[$i111] * $fx
    return (($c00 * (1 - $fy) + $c10 * $fy) * (1 - $fz)) + (($c01 * (1 - $fy) + $c11 * $fy) * $fz)
}

function Get-SampleRect([double[]]$src, [int]$nr, [int]$ng, [int]$nb, [double]$u, [double]$v, [double]$w, [int]$c) {
    if ($u -lt 0) { $u = 0 }; if ($u -gt 1) { $u = 1 }
    if ($v -lt 0) { $v = 0 }; if ($v -gt 1) { $v = 1 }
    if ($w -lt 0) { $w = 0 }; if ($w -gt 1) { $w = 1 }
    $r0 = [int][Math]::Floor($u * ($nr - 1)); $g0 = [int][Math]::Floor($v * ($ng - 1)); $b0 = [int][Math]::Floor($w * ($nb - 1))
    if ($r0 -gt $nr - 2) { $r0 = $nr - 2 }
    if ($g0 -gt $ng - 2) { $g0 = $ng - 2 }
    if ($b0 -gt $nb - 2) { $b0 = $nb - 2 }
    $fr = $u * ($nr - 1) - $r0; $fg = $v * ($ng - 1) - $g0; $fb = $w * ($nb - 1) - $b0
    $i000 = ((($b0 * $ng + $g0) * $nr + $r0) * 3) + $c
    $i100 = $i000 + 3
    $i010 = ((($b0 * $ng + $g0 + 1) * $nr + $r0) * 3) + $c
    $i110 = $i010 + 3
    $i001 = (((($b0 + 1) * $ng + $g0) * $nr + $r0) * 3) + $c
    $i101 = $i001 + 3
    $i011 = (((($b0 + 1) * $ng + $g0 + 1) * $nr + $r0) * 3) + $c
    $i111 = $i011 + 3
    $c00 = $src[$i000] * (1 - $fr) + $src[$i100] * $fr
    $c01 = $src[$i001] * (1 - $fr) + $src[$i101] * $fr
    $c10 = $src[$i010] * (1 - $fr) + $src[$i110] * $fr
    $c11 = $src[$i011] * (1 - $fr) + $src[$i111] * $fr
    return (($c00 * (1 - $fg) + $c10 * $fg) * (1 - $fb)) + (($c01 * (1 - $fg) + $c11 * $fg) * $fb)
}

function Get-Interp1D([double[]]$arr, [double]$u) {
    if ($null -eq $arr -or $arr.Count -eq 0) { return $u }
    if ($arr.Count -eq 1) { return $arr[0] }
    $x = $u * ($arr.Count - 1)
    $i = [int][Math]::Floor($x)
    if ($i -gt $arr.Count - 2) { $i = $arr.Count - 2 }
    $f = $x - $i
    return $arr[$i] * (1 - $f) + $arr[$i + 1] * $f
}

function Apply-Shaper([double[]]$src, [int]$n, [object[]]$shaper) {
    $dst = New-Object 'double[]' ($n * $n * $n * 3)
    $s0 = [double[]]($shaper[0]); $s1 = [double[]]($shaper[1]); $s2 = [double[]]($shaper[2])
    for ($b = 0; $b -lt $n; $b++) {
        $ub = Get-Interp1D $s2 ($b / [double]($n - 1))
        for ($g = 0; $g -lt $n; $g++) {
            $ug = Get-Interp1D $s1 ($g / [double]($n - 1))
            for ($r = 0; $r -lt $n; $r++) {
                $ur = Get-Interp1D $s0 ($r / [double]($n - 1))
                $base = (($b * $n + $g) * $n + $r) * 3
                $dst[$base] = Get-Sample3D $src $n $ur $ug $ub 0
                $dst[$base + 1] = Get-Sample3D $src $n $ur $ug $ub 1
                $dst[$base + 2] = Get-Sample3D $src $n $ur $ug $ub 2
            }
        }
    }
    return ,$dst
}

function Apply-Domain([double[]]$src, [int]$n, [double[]]$dmin, [double[]]$dmax) {
    $need = $false
    for ($c = 0; $c -lt 3; $c++) { if ([Math]::Abs($dmin[$c]) -gt 1e-6 -or [Math]::Abs($dmax[$c] - 1.0) -gt 1e-6) { $need = $true } }
    if (-not $need) { return ,$src }
    $dst = New-Object 'double[]' $src.Length
    for ($b = 0; $b -lt $n; $b++) {
        for ($g = 0; $g -lt $n; $g++) {
            for ($r = 0; $r -lt $n; $r++) {
                $base = (($b * $n + $g) * $n + $r) * 3
                for ($c = 0; $c -lt 3; $c++) {
                    $s = if ($c -eq 0) { $r } elseif ($c -eq 1) { $g } else { $b }
                    $u = $dmin[$c] + ($s / [double]($n - 1)) * ($dmax[$c] - $dmin[$c])
                    $p = @($s / [double]($n - 1), $s / [double]($n - 1), $s / [double]($n - 1))
                    $p[$c] = $u
                    $dst[$base + $c] = Get-Sample3D $src $n $p[0] $p[1] $p[2] $c
                }
            }
        }
    }
    return ,$dst
}

function Resample-Cubic([double[]]$raw, [int]$nr, [int]$ng, [int]$nb, [string]$fmt, [string]$note, [bool]$vlog) {
    $n = [Math]::Max($nr, [Math]::Max($ng, $nb))
    if ($n -gt 65) { $n = 65 }
    if ($n -lt 2) { throw 'LUT 网格太小' }
    $dst = New-Object 'double[]' ($n * $n * $n * 3)
    for ($b = 0; $b -lt $n; $b++) {
        $w = if ($nb -eq 1) { 0 } else { $b / [double]($n - 1) * ($nb - 1) }
        $b1 = [int][Math]::Round($w)
        for ($g = 0; $g -lt $n; $g++) {
            $v = if ($ng -eq 1) { 0 } else { $g / [double]($n - 1) * ($ng - 1) }
            $g1 = [int][Math]::Round($v)
            for ($r = 0; $r -lt $n; $r++) {
                $u = if ($nr -eq 1) { 0 } else { $r / [double]($n - 1) * ($nr - 1) }
                $r1 = [int][Math]::Round($u)
                $srcBase = (($b1 * $ng + $g1) * $nr + $r1) * 3
                $dstBase = (($b * $n + $g) * $n + $r) * 3
                $dst[$dstBase] = $raw[$srcBase]
                $dst[$dstBase + 1] = $raw[$srcBase + 1]
                $dst[$dstBase + 2] = $raw[$srcBase + 2]
            }
        }
    }
    return @{ Ok = $true; Format = $fmt; Note = "$note（重采样为 ${n}³）"; N = $n; Data = $dst; VlogHint = $vlog }
}

# ---------- format parsers ----------
function Parse-CubeLines([object[]]$lines, [string]$path, [string]$order, [int]$implicitN = 0) {
    $n = 0; $n1d = 0; $title = ''
    $dmin = @(0.0, 0.0, 0.0); $dmax = @(1.0, 1.0, 1.0)
    $dmin1 = @(0.0, 0.0, 0.0); $dmax1 = @(1.0, 1.0, 1.0)
    $data = New-Object 'Collections.Generic.List[double[]]'
    $shaperRows = New-Object 'Collections.Generic.List[double[]]'
    $in1d = $false
    foreach ($raw in $lines) {
        $s = [string]$raw
        $p = $s.IndexOf('#'); if ($p -ge 0) { $s = $s.Substring(0, $p) }
        $p = $s.IndexOf(';'); if ($p -ge 0) { $s = $s.Substring(0, $p) }
        $s = $s.Trim()
        if ($s.Length -eq 0) { continue }
        $t = $s.Split($SEP, [StringSplitOptions]::RemoveEmptyEntries)
        if ($t.Count -eq 0) { continue }
        $first = $t[0]; $c0 = $first[0]
        if ($c0 -ge '0' -and $c0 -le '9' -or $c0 -eq '-' -or $c0 -eq '+' -or $c0 -eq '.') {
            if ($t.Count -ge 3) {
                try {
                    $row = [double[]]@([double]::Parse($t[0], $IC), [double]::Parse($t[1], $IC), [double]::Parse($t[2], $IC))
                    if ($in1d -and $shaperRows.Count -lt $n1d) { [void]$shaperRows.Add($row) }
                    else { [void]$data.Add($row) }
                } catch { }
            }
            continue
        }
        $kw = $first.ToUpperInvariant()
        if ($kw -eq 'TITLE') {
            $q = $s.IndexOf('"'); $e = if ($q -ge 0) { $s.IndexOf('"', $q + 1) } else { -1 }
            if ($q -ge 0 -and $e -gt $q) { $title = $s.Substring($q + 1, $e - $q - 1) }
            elseif ($t.Count -gt 1) { $title = ($t[1..($t.Count - 1)] -join ' ') }
            continue
        }
        if ($kw -eq 'LUT_3D_SIZE') {
            if ($t.Count -lt 2) { throw 'LUT_3D_SIZE 缺少数值' }
            $v = 0; if (-not [int]::TryParse($t[1], $NI, $IC, [ref]$v) -or $v -lt 2 -or $v -gt 65) { throw 'LUT_3D_SIZE 必须 2..65' }
            $n = $v; $in1d = $false; continue
        }
        if ($kw -eq 'LUT_1D_SIZE') {
            if ($t.Count -lt 2) { throw 'LUT_1D_SIZE 缺少数值' }
            $v = 0; if (-not [int]::TryParse($t[1], $NI, $IC, [ref]$v) -or $v -lt 2 -or $v -gt 65536) { throw 'LUT_1D_SIZE 无效' }
            $n1d = $v; $in1d = $true; continue
        }
        if ($kw -eq 'DOMAIN_MIN' -or $kw -eq 'DOMAIN_MAX') {
            $a = Get-NumRow $s
            if ($null -eq $a -or $a.Count -lt 4) { throw "$kw 需要 3 个数值" }
            $vals = @($a[1], $a[2], $a[3])
            if ($in1d) { if ($kw -eq 'DOMAIN_MIN') { $dmin1 = $vals } else { $dmax1 = $vals } }
            else { if ($kw -eq 'DOMAIN_MIN') { $dmin = $vals } else { $dmax = $vals } }
            continue
        }
        if ($kw -eq 'LUT_3D_INPUT_RANGE' -or $kw -eq 'LUT_1D_INPUT_RANGE') {
            $a = Get-NumRow $s
            if ($null -eq $a -or $a.Count -lt 3) { throw "$kw 需要 2 个数值" }
            if ($kw.StartsWith('LUT_1D')) { $dmin1 = @($a[1], $a[1], $a[1]); $dmax1 = @($a[2], $a[2], $a[2]) }
            else { $dmin = @($a[1], $a[1], $a[1]); $dmax = @($a[2], $a[2], $a[2]) }
            continue
        }
    }
    if ($n -eq 0) {
        if ($implicitN -ge 2 -and $implicitN -le 65) { $n = $implicitN }
        else { throw '缺少 LUT_3D_SIZE；1D LUT 请确认格式' }
    }
    $need = $n * $n * $n
    if ($data.Count -ne $need) { throw "数据行 $($data.Count) ≠ ${n}³ = $need" }
    $blueFast = ($order -eq 'blue')
    $buf = New-Object 'double[]' ($need * 3)
    $mx = 0.0
    for ($k = 0; $k -lt $need; $k++) {
        # red fastest: b = k/(n*n), g = (k/n)%n, r = k%n ; blue fastest: swap r/b
        $qn = [int][Math]::Floor($k / $n)
        $qn2 = [int][Math]::Floor($k / ($n * $n))
        $g = $qn % $n
        $r = if ($blueFast) { $qn2 } else { $k % $n }
        $b = if ($blueFast) { $k % $n } else { $qn2 }
        $row = $data[$k]
        $base = (($b * $n + $g) * $n + $r) * 3
        for ($c = 0; $c -lt 3; $c++) {
            $v = $row[$c]
            if ($v -gt $mx) { $mx = $v }
            $buf[$base + $c] = $v
        }
    }
    if ($mx -gt 1.5) {
        $sc = Get-BitMax ([int][Math]::Round($mx))
        if ($sc -gt 1) { for ($i = 0; $i -lt $buf.Length; $i++) { $buf[$i] /= $sc } }
    }
    $dmn = @(0.0, 0.0, 0.0); $dmx = @(1.0, 1.0, 1.0)
    for ($c = 0; $c -lt 3; $c++) {
        $s3 = if ($dmax[$c] -gt 1.5) { Get-BitMax ([int][Math]::Round($dmax[$c])) } else { 1.0 }
        $dmn[$c] = $dmin[$c] / $s3
        $dmx[$c] = $dmax[$c] / $s3
    }
    $buf = Apply-Domain $buf $n $dmn $dmx
    $note = '标准 3D .cube'
    if ($shaperRows.Count -gt 0) {
        $s1 = if ($dmax1[0] -gt 1.5) { Get-BitMax ([int][Math]::Round($dmax1[0])) } else { 1.0 }
        $sh = New-Object 'object[]' 3
        for ($c = 0; $c -lt 3; $c++) {
            $arr = New-Object 'double[]' $shaperRows.Count
            for ($i = 0; $i -lt $shaperRows.Count; $i++) {
                $ci = [Math]::Min($c, $shaperRows[$i].Count - 1)
                $arr[$i] = ($shaperRows[$i][$ci] - ($dmin1[$c] / $s1)) / (($dmax1[$c] - $dmin1[$c]) / $s1)
            }
            $sh[$c] = $arr
        }
        $buf = Apply-Shaper $buf $n $sh
        $note += ' + 1D shaper 已烘焙'
    }
    if ($blueFast) { $note += '（强制蓝最快）' }
    return @{ Ok = $true; Format = 'CUBE'; Note = $note; N = $n; Data = $buf; VlogHint = ((Test-HasVlog $title) -or (Test-HasVlog ([IO.Path]::GetFileNameWithoutExtension($path)))); Title = $title }
}

function Parse-3dlLines([object[]]$lines, [string]$path, [string]$order) {
    $inBits = 0; $outBits = 0
    $rows = New-Object 'Collections.Generic.List[int[]]'
    $mx = 0
    foreach ($raw in $lines) {
        $s = Strip-Comment ([string]$raw)
        if ($s.Length -eq 0) { continue }
        $t = $s.Split($SEP, [StringSplitOptions]::RemoveEmptyEntries)
        if ($t[0].Equals('Mesh', [StringComparison]::OrdinalIgnoreCase) -and $t.Count -ge 3) {
            $a = 0; $b = 0
            if ([int]::TryParse($t[1], $NI, $IC, [ref]$a) -and [int]::TryParse($t[2], $NI, $IC, [ref]$b)) { $inBits = $a; $outBits = $b }
            continue
        }
        $v = Get-IntRow $s
        if ($null -eq $v -or $v.Count -ne 3) { continue }  # >3 ints = shaper line
        [void]$rows.Add($v)
        foreach ($x in $v) { if ($x -gt $mx) { $mx = $x } }
    }
    $nMesh = if ($inBits -gt 0) { (1 -shl [Math]::Min($inBits, 8)) + 1 } else { 0 }
    $nCbrt = Get-CubeRoot $rows.Count
    $n = if ($nMesh -ge 2 -and ($nMesh * $nMesh * $nMesh) -eq $rows.Count) { $nMesh } elseif ($nCbrt -ge 2) { $nCbrt } else { $nMesh }
    if ($n -lt 2 -or $n -gt 65) { throw "3DL 数据行 $($rows.Count) 不是 2..65 的立方数" }
    if ($rows.Count -ne ($n * $n * $n)) { throw "3DL 数据行 $($rows.Count) ≠ ${n}³" }
    $outMax = if ($outBits -gt 0) { (1 -shl [Math]::Min($outBits, 16)) - 1 } else { Get-BitMax $mx }
    if ($outMax -le 0) { throw '3DL 输出位深无效' }
    $blueFast = ($order -ne 'red')
    $buf = New-Object 'double[]' ($rows.Count * 3)
    for ($k = 0; $k -lt $rows.Count; $k++) {
        $qn = [int][Math]::Floor($k / $n)
        $qn2 = [int][Math]::Floor($k / ($n * $n))
        $g = $qn % $n
        $r = if ($blueFast) { $qn2 } else { $k % $n }
        $b = if ($blueFast) { $k % $n } else { $qn2 }
        $row = $rows[$k]
        $base = (($b * $n + $g) * $n + $r) * 3
        $buf[$base] = $row[0] / [double]$outMax
        $buf[$base + 1] = $row[1] / [double]$outMax
        $buf[$base + 2] = $row[2] / [double]$outMax
    }
    $fast = if ($blueFast) { '蓝' } else { '红' }
    $bitsDesc = if ($outBits -gt 0) { "${outBits}-bit" } elseif ($outMax -eq 4095) { '12-bit' } elseif ($outMax -eq 1023) { '10-bit' } elseif ($outMax -eq 65535) { '16-bit' } else { '8-bit' }
    return @{ Ok = $true; Format = '3DL'; Note = "3DL（${fast}最快，$bitsDesc）"; N = $n; Data = $buf; VlogHint = (Test-HasVlog ([IO.Path]::GetFileNameWithoutExtension($path))) }
}

function Parse-Spi3dLines([object[]]$lines, [string]$path, [bool]$hasHeader) {
    $nr = 0; $ng = 0; $nb = 0; $hi = 0
    $entries = New-Object 'Collections.Generic.List[double[]]'
    foreach ($raw in $lines) {
        $s = Strip-Comment ([string]$raw)
        if ($s.Length -eq 0) { continue }
        if ($hasHeader -and $hi -lt 3) {
            $t = $s.Split($SEP, [StringSplitOptions]::RemoveEmptyEntries)
            if ($hi -eq 0 -and -not $t[0].ToUpperInvariant().StartsWith('SPILUT')) { throw '不是 SPILUT 1.0' }
            if ($hi -eq 2) {
                if ($t.Count -lt 3) { throw 'SPI3D 尺寸行无效' }
                $nr = [int]$t[0]; $ng = [int]$t[1]; $nb = [int]$t[2]
            }
            $hi++; continue
        }
        $v = Get-NumRow $s
        if ($null -ne $v -and $v.Count -ge 6) { [void]$entries.Add($v) }
    }
    if ($nr -eq 0) {
        $rmax = 0; $gmax = 0; $bmax = 0
        foreach ($v in $entries) {
            if ($v[0] -gt $rmax) { $rmax = [int]$v[0] }
            if ($v[1] -gt $gmax) { $gmax = [int]$v[1] }
            if ($v[2] -gt $bmax) { $bmax = [int]$v[2] }
        }
        $nr = $rmax + 1; $ng = $gmax + 1; $nb = $bmax + 1
    }
    if ($nr -lt 2 -or $nr -gt 65 -or $ng -lt 2 -or $ng -gt 65 -or $nb -lt 2 -or $nb -gt 65) { throw 'SPI3D 网格超出 2..65' }
    if ($entries.Count -ne ($nr * $ng * $nb)) { throw "SPI3D 条目 $($entries.Count) ≠ ${nr}x${ng}x${nb}" }
    $buf = New-Object 'double[]' ($nr * $ng * $nb * 3)
    $seen = New-Object 'bool[]' ($nr * $ng * $nb)
    foreach ($v in $entries) {
        $r = [int]$v[0]; $g = [int]$v[1]; $b = [int]$v[2]
        if ($r -lt 0 -or $r -ge $nr -or $g -lt 0 -or $g -ge $ng -or $b -lt 0 -or $b -ge $nb) { throw 'SPI3D 索引越界' }
        $p = (($b * $ng + $g) * $nr + $r)
        if ($seen[$p]) { throw 'SPI3D 重复索引' }
        $seen[$p] = $true
        $buf[$p * 3] = $v[3]; $buf[$p * 3 + 1] = $v[4]; $buf[$p * 3 + 2] = $v[5]
    }
    $mx = 0.0; for ($i = 0; $i -lt $buf.Length; $i++) { if ($buf[$i] -gt $mx) { $mx = $buf[$i] } }
    if ($mx -gt 1.5) { $sc = Get-BitMax ([int][Math]::Round($mx)); for ($i = 0; $i -lt $buf.Length; $i++) { $buf[$i] /= $sc } }
    $vlog = Test-HasVlog ([IO.Path]::GetFileNameWithoutExtension($path))
    if ($nr -eq $ng -and $ng -eq $nb) { return @{ Ok = $true; Format = 'SPI3D'; Note = 'Sony SPI 3D'; N = $nr; Data = $buf; VlogHint = $vlog } }
    return (Resample-Cubic $buf $nr $ng $nb 'SPI3D' 'Sony SPI 3D' $vlog)
}

function Parse-CspLines([object[]]$lines, [string]$path) {
    # valid lines: no leading whitespace, no metadata, no comments; backslash continuation joined
    $valid = New-Object 'Collections.Generic.List[string]'
    $meta = $false; $carry = ''
    foreach ($raw in $lines) {
        $line = [string]$raw
        if ($line.Length -gt 0 -and ($line[0] -eq ' ' -or $line[0] -eq "`t")) { continue }
        $s = $line.TrimEnd()
        if ($s.StartsWith('BEGIN METADATA', [StringComparison]::OrdinalIgnoreCase)) { $meta = $true; continue }
        if ($s.StartsWith('END METADATA', [StringComparison]::OrdinalIgnoreCase)) { $meta = $false; continue }
        if ($meta -or $s.StartsWith('#') -or $s.Length -eq 0) { continue }
        if ($s.EndsWith('\')) { $carry += $s.Substring(0, $s.Length - 1) + ' '; continue }
        $valid.Add(($carry + $s).Trim()); $carry = ''
    }
    if ($carry.Length -gt 0) { $valid.Add($carry.Trim()) }
    if ($valid.Count -lt 12) { throw 'CSP 文件有效行不足 12 行' }
    if (-not $valid[0].ToUpperInvariant().StartsWith('CSPLUTV100')) { throw '不是 cineSpace CSPLUTV100' }
    if (-not $valid[1].Trim().Equals('3D', [StringComparison]::OrdinalIgnoreCase)) { throw 'CSP 不是 3D LUT（不支持 1D）' }
    $pre = New-Object 'object[]' 3
    $j = 2
    for ($c = 0; $c -lt 3; $c++) {
        $m = 0
        if (-not [int]::TryParse($valid[$j].Trim(), $NI, $IC, [ref]$m) -or $m -lt 2 -or $m -gt 65536) { throw 'CSP preLUT 长度无效' }
        $j++
        $xs = Get-NumRow $valid[$j]; $j++
        $ys = Get-NumRow $valid[$j]; $j++
        if ($null -eq $xs -or $null -eq $ys -or $xs.Count -lt $m -or $ys.Count -lt $m) { throw 'CSP preLUT 数据不足' }
        $inv = New-Object 'double[]' $m
        for ($i = 0; $i -lt $m; $i++) { $v = $ys[$i]; if ($v -lt 0) { $v = 0 }; if ($v -gt 1) { $v = 1 }; $inv[$i] = $v }
        $pre[$c] = $inv
    }
    $dim = Get-IntRow $valid[$j]; $j++
    if ($null -eq $dim -or $dim.Count -lt 3) { throw 'CSP 尺寸行无效' }
    $nr = $dim[0]; $ng = $dim[1]; $nb = $dim[2]
    if ($nr -lt 2 -or $nr -gt 65 -or $ng -lt 2 -or $ng -gt 65 -or $nb -lt 2 -or $nb -gt 65) { throw 'CSP 网格超出 2..65' }
    $rows = New-Object 'Collections.Generic.List[double[]]'
    for (; $j -lt $valid.Count -and $rows.Count -lt ($nr * $ng * $nb); $j++) {
        $v = Get-NumRow $valid[$j]
        if ($null -ne $v -and $v.Count -ge 3) { [void]$rows.Add($v) }
    }
    if ($rows.Count -ne ($nr * $ng * $nb)) { throw "CSP 数据 $($rows.Count) ≠ ${nr}x${ng}x${nb}" }
    $buf = New-Object 'double[]' ($rows.Count * 3)
    for ($k = 0; $k -lt $rows.Count; $k++) {
        $r = $k % $nr; $g = ([int][Math]::Floor($k / $nr)) % $ng; $b = [int][Math]::Floor($k / ($nr * $ng))  # CSP: red fastest
        $p = ((($b * $ng + $g) * $nr + $r) * 3)
        $buf[$p] = $rows[$k][0]; $buf[$p + 1] = $rows[$k][1]; $buf[$p + 2] = $rows[$k][2]
    }
    $shaped = New-Object 'double[]' $buf.Length
    $p0 = [double[]]($pre[0]); $p1 = [double[]]($pre[1]); $p2 = [double[]]($pre[2])
    for ($b = 0; $b -lt $nb; $b++) {
        $ub = Get-Interp1D $p2 ($b / [double]($nb - 1))
        for ($g = 0; $g -lt $ng; $g++) {
            $ug = Get-Interp1D $p1 ($g / [double]($ng - 1))
            for ($r = 0; $r -lt $nr; $r++) {
                $ur = Get-Interp1D $p0 ($r / [double]($nr - 1))
                $p = ((($b * $ng + $g) * $nr + $r) * 3)
                for ($c = 0; $c -lt 3; $c++) { $shaped[$p + $c] = Get-SampleRect $buf $nr $ng $nb $ur $ug $ub $c }
            }
        }
    }
    $vlog = Test-HasVlog ([IO.Path]::GetFileNameWithoutExtension($path))
    if ($nr -eq $ng -and $ng -eq $nb) { return @{ Ok = $true; Format = 'CSP'; Note = 'cineSpace CSP 3D + preLUT'; N = $nr; Data = $shaped; VlogHint = $vlog } }
    return (Resample-Cubic $shaped $nr $ng $nb 'CSP' 'cineSpace CSP 3D + preLUT' $vlog)
}

function Parse-PandoraLines([object[]]$lines, [string]$path, [string]$order) {
    $total = 0; $outMax = 0; $inValues = $false
    $rows = New-Object 'Collections.Generic.List[int[]]'
    foreach ($raw in $lines) {
        $s = Strip-Comment ([string]$raw)
        if ($s.Length -eq 0) { continue }
        $t = $s.Split($SEP, [StringSplitOptions]::RemoveEmptyEntries)
        $k = $t[0].ToLowerInvariant()
        if (-not $inValues) {
            if ($k -eq 'in' -and $t.Count -ge 2) { $total = [int]$t[1]; continue }
            if ($k -eq 'out' -and $t.Count -ge 2) { $outMax = [int]$t[1]; continue }
            if ($k -eq 'values') { $inValues = $true; continue }
            if ($k -in @('channel', 'format')) { continue }
        }
        $v = Get-IntRow $s
        if ($null -eq $v) { continue }
        if ($v.Count -ge 4) { [void]$rows.Add(@($v[1], $v[2], $v[3])) }
        elseif ($v.Count -eq 3) { [void]$rows.Add($v) }
    }
    $n = if ($total -gt 0) { Get-CubeRoot $total } else { Get-CubeRoot $rows.Count }
    if ($n -lt 2 -or $n -gt 65) { throw 'Pandora MGA/M3D 网格超出 2..65' }
    if ($rows.Count -ne ($n * $n * $n)) { throw "Pandora 数据 $($rows.Count) ≠ ${n}³" }
    $mx = 0
    foreach ($r in $rows) { foreach ($x in $r) { if ($x -gt $mx) { $mx = $x } } }
    if ($outMax -gt 0) {
        # out 256/1024/4096/65536 are full-scale counts -> divide by out-1; 1023/4095 are max codes
        $scale = if (($outMax -band ($outMax - 1)) -eq 0) { $outMax - 1 } else { $outMax }
    } else { $scale = Get-BitMax $mx }
    if ($scale -le 0) { throw 'Pandora 输出满量程无效' }
    $blueFast = ($order -ne 'red')
    $buf = New-Object 'double[]' ($rows.Count * 3)
    for ($k = 0; $k -lt $rows.Count; $k++) {
        $qn = [int][Math]::Floor($k / $n)
        $qn2 = [int][Math]::Floor($k / ($n * $n))
        $g = $qn % $n
        $r = if ($blueFast) { $qn2 } else { $k % $n }
        $b = if ($blueFast) { $k % $n } else { $qn2 }
        $row = $rows[$k]
        $base = (($b * $n + $g) * $n + $r) * 3
        $buf[$base] = $row[0] / [double]$scale
        $buf[$base + 1] = $row[1] / [double]$scale
        $buf[$base + 2] = $row[2] / [double]$scale
    }
    $fast = if ($blueFast) { '蓝' } else { '红' }
    return @{ Ok = $true; Format = 'MGA/M3D'; Note = "Pandora（${fast}最快，/$scale）"; N = $n; Data = $buf; VlogHint = (Test-HasVlog ([IO.Path]::GetFileNameWithoutExtension($path))) }
}

function Parse-1DLines([object[]]$lines, [string]$path) {
    $rows = New-Object 'Collections.Generic.List[double[]]'
    foreach ($raw in $lines) {
        $v = Get-NumRow (Strip-Comment ([string]$raw))
        if ($null -ne $v -and $v.Count -ge 1) { [void]$rows.Add($v) }
    }
    if ($rows.Count -lt 2) { throw '1D LUT 数据不足' }
    $ch = 1; foreach ($r in $rows) { if ($r.Count -gt $ch) { $ch = $r.Count } }
    $mx = 0.0; foreach ($r in $rows) { foreach ($v in $r) { if ($v -gt $mx) { $mx = $v } } }
    $scale = if ($mx -gt 1.5) { Get-BitMax ([int][Math]::Round($mx)) } else { 1.0 }
    $curves = New-Object 'object[]' 3
    for ($c = 0; $c -lt 3; $c++) {
        $arr = New-Object 'double[]' $rows.Count
        $sc = [Math]::Min($c, $ch - 1)
        for ($i = 0; $i -lt $rows.Count; $i++) { $arr[$i] = $rows[$i][$sc] / $scale }
        $curves[$c] = $arr
    }
    $n = 33
    $buf = New-Object 'double[]' ($n * $n * $n * 3)
    $tabs = New-Object 'object[]' 3
    for ($c = 0; $c -lt 3; $c++) {
        $cv = [double[]]($curves[$c])
        $tb = New-Object 'double[]' $n
        for ($i = 0; $i -lt $n; $i++) { $tb[$i] = Get-Interp1D $cv ($i / [double]($n - 1)) }
        $tabs[$c] = $tb
    }
    $t0 = [double[]]($tabs[0]); $t1 = [double[]]($tabs[1]); $t2 = [double[]]($tabs[2])
    for ($b = 0; $b -lt $n; $b++) {
        for ($g = 0; $g -lt $n; $g++) {
            for ($r = 0; $r -lt $n; $r++) {
                $p = (($b * $n + $g) * $n + $r) * 3
                $buf[$p] = $t0[$r]; $buf[$p + 1] = $t1[$g]; $buf[$p + 2] = $t2[$b]
            }
        }
    }
    return @{ Ok = $true; Format = '1D→3D'; Note = "1D 曲线合成为 ${n}³ 3D LUT"; N = $n; Data = $buf; VlogHint = (Test-HasVlog ([IO.Path]::GetFileNameWithoutExtension($path))) }
}

function Convert-LutFile([string]$path, [string]$order) {
    if (-not (Test-Path -LiteralPath $path -PathType Leaf)) { throw '源文件不存在' }
    $text = Read-LutText $path
    $lines = Split-Lines $text
    $head = ''
    foreach ($l in $lines) {
        $s = ([string]$l).Trim()
        if ($s.Length -gt 0 -and $s[0] -ne '#') { $head = $s; break }
    }
    $hu = $head.ToUpperInvariant()
    $all = $text.ToUpperInvariant()
    if ($hu.StartsWith('SPILUT')) { return (Parse-Spi3dLines $lines $path $true) }
    if ($hu.StartsWith('CSPLUTV100')) { return (Parse-CspLines $lines $path) }
    if ($all.Contains('LUT_3D_SIZE') -or $all.Contains('LUT_1D_SIZE')) { return (Parse-CubeLines $lines $path $order) }
    if ($all.Contains('VALUES RED GREEN BLUE') -or $all.Contains('CHANNEL 3D') -or $all.Contains('FORMAT LUT')) { return (Parse-PandoraLines $lines $path $order) }
    if ($text -match '(?m)^\s*3DMESH\s*$' -or $text -match '(?m)^\s*Mesh\s+\d+\s+\d+') { return (Parse-3dlLines $lines $path $order) }

    # sniff by shape of numeric rows (ignore short header/shaper lines)
    $rows3 = New-Object 'Collections.Generic.List[double[]]'
    $rows4 = New-Object 'Collections.Generic.List[double[]]'
    $rows6 = New-Object 'Collections.Generic.List[double[]]'
    $rows1 = New-Object 'Collections.Generic.List[double[]]'
    $dot3 = $false; $int3 = $true
    foreach ($l in $lines) {
        $s = Strip-Comment ([string]$l)
        if ($s.Length -eq 0) { continue }
        $d = Get-NumRow $s
        if ($null -eq $d) { continue }
        $iv = Get-IntRow $s
        if ($d.Count -ge 6) { [void]$rows6.Add($d) }
        elseif ($d.Count -eq 4) { [void]$rows4.Add($d) }
        elseif ($d.Count -eq 3) {
            [void]$rows3.Add($d)
            if ($s.Contains('.') -or $s.Contains('e') -or $s.Contains('E')) { $dot3 = $true }
            if ($null -eq $iv -or $iv.Count -ne 3) { $int3 = $false }
        }
        elseif ($d.Count -le 2) { [void]$rows1.Add($d) }
    }
    if ($rows6.Count -gt 0) { return (Parse-Spi3dLines $lines $path $false) }
    if ($rows4.Count -gt 0) { return (Parse-PandoraLines $lines $path $order) }
    if ($rows3.Count -gt 0) {
        if ($int3 -and (-not $dot3)) { return (Parse-3dlLines $lines $path $order) }
        $imp = Get-CubeRoot $rows3.Count
        if ($imp -ge 2 -and $imp -le 65) { return (Parse-CubeLines $lines $path $(if ($order -eq 'auto') { 'red' } else { $order }) $imp) }
        throw "3 列数据 $($rows3.Count) 行不是 2..65 的立方数，且无 LUT_3D_SIZE"
    }
    if ($rows1.Count -ge 2) { return (Parse-1DLines $lines $path) }
    throw '未找到 LUT 数据，无法识别格式'
}

function Convert-ToCubeText($lut, [string]$title) {
    if (-not $lut.Ok -or $null -eq $lut.Data) { throw '没有可写出的 LUT 数据' }
    $n = [int]$lut.N
    if ($n -lt 2 -or $n -gt 65) { throw '网格 N 超出 2..65' }
    $clean = ''
    foreach ($ch in $title.ToCharArray()) {
        if ([int]$ch -ge 0x20 -and [int]$ch -le 0x7E -and $ch -ne '"' -and $ch -ne '\') { $clean += $ch }
    }
    $clean = $clean.Trim()
    if ($clean.Length -gt 60) { $clean = $clean.Substring(0, 60) }
    if ($clean.Length -eq 0) { $clean = 'NOVA LUT' }
    $sb = New-Object Text.StringBuilder (1024)
    [void]$sb.Append("TITLE `"").Append($clean).Append("`"`n")
    [void]$sb.Append("LUT_3D_SIZE $n`nDOMAIN_MIN 0.0 0.0 0.0`nDOMAIN_MAX 1.0 1.0 1.0`n")
    $d = $lut.Data
    for ($b = 0; $b -lt $n; $b++) {
        for ($g = 0; $g -lt $n; $g++) {
            for ($r = 0; $r -lt $n; $r++) {
                $p = (($b * $n + $g) * $n + $r) * 3
                [void]$sb.Append([string]::Format($IC, '{0:F6} {1:F6} {2:F6}' + "`n", $d[$p], $d[$p + 1], $d[$p + 2]))
            }
        }
    }
    return $sb.ToString()
}

function Get-Utf8Bytes([string]$s) { return [Text.Encoding]::UTF8.GetByteCount($s) }

function Truncate-Utf8([string]$s, [int]$maxBytes) {
    if (-not $s) { return '' }
    $s = $s.Replace("`r", ' ').Replace("`n", ' ').Replace('=', ' ').Trim()
    if ((Get-Utf8Bytes $s) -le $maxBytes) { return $s }
    $sb = New-Object Text.StringBuilder
    for ($i = 0; $i -lt $s.Length; ) {
        $len = 1
        if ([char]::IsHighSurrogate($s[$i]) -and $i + 1 -lt $s.Length -and [char]::IsLowSurrogate($s[$i + 1])) { $len = 2 }
        $piece = $s.Substring($i, $len)
        if ((Get-Utf8Bytes ($sb.ToString() + $piece)) -gt $maxBytes) { break }
        [void]$sb.Append($piece)
        $i += $len
    }
    return $sb.ToString().Trim()
}

function Get-SafeBase([string]$stem, [int]$index) {
    $sb = New-Object Text.StringBuilder
    foreach ($c in $stem.ToUpperInvariant().ToCharArray()) {
        if (($c -ge 'A' -and $c -le 'Z') -or ($c -ge '0' -and $c -le '9')) { [void]$sb.Append($c) }
    }
    $s = $sb.ToString()
    if ($s.Length -eq 0) { $s = 'LUT' }
    if ($s.Length -gt 8) { $s = $s.Substring(0, 8) }
    if ($index -gt 0) {
        $suf = $index.ToString('D2', $IC)
        $head = [Math]::Max(1, 8 - $suf.Length)
        if ($s.Length -gt $head) { $s = $s.Substring(0, $head) }
        $s += $suf
    }
    return $s
}

function Get-CardCandidates() {
    $cands = @()
    foreach ($drv in [IO.DriveInfo]::GetDrives()) {
        if ($drv.IsReady -and $drv.DriveType -eq 'Removable') {
            try {
                $r = $drv.RootDirectory.FullName
                if ((Test-Path -LiteralPath (Join-Path $r 'NOVA13.BIN')) -or (Test-Path -LiteralPath (Join-Path $r 'NOVA12.BIN')) -or (Test-Path -LiteralPath (Join-Path $r 'NOVA.CFG'))) {
                    $cands += $r
                }
            } catch { }
        }
    }
    return $cands
}

function Write-CardLuts($rows, [string]$root) {
    if (-not (Test-Path -LiteralPath $root -PathType Container)) { throw "SD 卡根目录不存在：$root" }
    $luts = Join-Path $root 'LUTS'
    if (-not (Test-Path -LiteralPath $luts -PathType Container)) { [void](New-Item -ItemType Directory -Path $luts) }
    $scripts = Join-Path $luts 'NAMES.TXT'
    $existing = @{}
    foreach ($f in (Get-ChildItem -LiteralPath $luts -File -ErrorAction SilentlyContinue)) { $existing[$f.Name.ToUpperInvariant()] = $true }

    $used = @{}
    $mapping = [ordered]@{}
    $out = [ordered]@{ Ok = 0; Skip = 0; Invalid = @(); Failed = @(); Rows = @(); AliasCount = 0 }
    foreach ($row in $rows) {
        $src = [string]$row.Source
        $short = ([string]$row.Short).Trim().ToUpperInvariant()
        $alias = Truncate-Utf8 ([string]$row.Alias) 31
        $baseMode = [string]$row.Base
        if (-not $short -or $short -notmatch '^[A-Z0-9]{1,8}$') { $out.Invalid += "$([IO.Path]::GetFileName($src))：卡上短名必须 1-8 位字母/数字"; continue }
        if ($used.ContainsKey($short)) { $out.Invalid += "$([IO.Path]::GetFileName($src))：卡上短名 $short 与同一批重复"; continue }
        $used[$short] = $true
        try {
            $lut = if ($row.PSObject.Properties['Lut'] -and $null -ne $row.Lut) { $row.Lut } else { Convert-LutFile $src ([string]$row.Order) }
            $vlog = if ($baseMode -eq 'V-Log L') { $true } elseif ($baseMode -eq '跟随机身') { $false } else { [bool]$lut.VlogHint }
            $title = if ($vlog) { "V-Log L $short" } else { "NOVA $short" }
            $cube = Convert-ToCubeText $lut $title
            $dstName = "$short.CUB"
            $dst = Join-Path $luts $dstName
            # byte-for-byte comparison to decide skip
            $same = $false
            if (Test-Path -LiteralPath $dst -PathType Leaf) {
                $old = [IO.File]::ReadAllBytes($dst)
                $new = [Text.Encoding]::UTF8.GetBytes($cube)
                if ($old.Length -eq $new.Length) {
                    $same = $true
                    for ($i = 0; $i -lt $old.Length; $i++) { if ($old[$i] -ne $new[$i]) { $same = $false; break } }
                }
            }
            $status = ''
            if ($same) {
                $out.Skip++
                $status = '内容相同，跳过复制'
            } else {
                [IO.File]::WriteAllText($dst, $cube, (New-Object Text.UTF8Encoding($false)))
                # remove stale .GXC cache so the firmware never loads an old converted table
                $cache = Join-Path $luts "$short.GXC"
                if (Test-Path -LiteralPath $cache -PathType Leaf) { Remove-Item -LiteralPath $cache -Force }
                $out.Ok++
                $status = "已写入标准 $($lut.N)³ .cube"
            }
            $existing[$dstName] = $true
            if ($alias.Length -gt 0) { $mapping[$short] = $alias }
            $out.Rows += [pscustomobject]@{ Source = [IO.Path]::GetFileName($src); Format = $lut.Format; Note = $lut.Note; Target = $dstName; Alias = $alias; Status = $status; Base = $(if ($vlog) { 'V-Log L' } else { '跟随机身' }) }
        } catch {
            $out.Failed += "$([IO.Path]::GetFileName($src))：$($_.Exception.Message)"
        }
    }
    if ($mapping.Count -gt 0) {
        $lines = New-Object 'Collections.Generic.List[string]'
        if (Test-Path -LiteralPath $scripts -PathType Leaf) {
            try {
                foreach ($l in [IO.File]::ReadAllLines($scripts, [Text.Encoding]::UTF8)) {
                    $t = $l.Trim()
                    if ($t.Length -eq 0 -or $t.StartsWith('#') -or $t.StartsWith(';')) { $lines.Add($l); continue }
                    $eq = $t.IndexOf('='); if ($eq -lt 0) { $lines.Add($l); continue }
                    $key = $t.Substring(0, $eq).Trim().ToUpperInvariant()
                    if ($mapping.Contains($key)) { continue }
                    $lines.Add($l)
                }
            } catch { }
        }
        foreach ($k in $mapping.Keys) { $lines.Add("$k=$($mapping[$k])") }
        [IO.File]::WriteAllLines($scripts, $lines, (New-Object Text.UTF8Encoding($true)))
    }
    $out.AliasCount = $mapping.Count
    return $out
}

function Format-Result([string]$root, $r) {
    $sb = New-Object Text.StringBuilder
    [void]$sb.AppendLine("SD 卡根目录：$root")
    [void]$sb.AppendLine(("新写入：{0} 个；内容相同跳过：{1} 个；短名错误：{2} 个；转换失败：{3} 个" -f $r.Ok, $r.Skip, $r.Invalid.Count, $r.Failed.Count))
    [void]$sb.AppendLine("NAMES.TXT 中文显示名：$($r.AliasCount) 条")
    [void]$sb.AppendLine('')
    foreach ($row in $r.Rows) {
        [void]$sb.AppendLine(("{0}  [{1} · {2}]" -f $row.Source, $row.Format, $row.Note))
        [void]$sb.AppendLine(("  → LUTS\{0}   显示名：{1}   基准：{2}   {3}" -f $row.Target, $row.Alias, $row.Base, $row.Status))
    }
    foreach ($e in $r.Invalid) { [void]$sb.AppendLine("短名错误：$e") }
    foreach ($e in $r.Failed) { [void]$sb.AppendLine("转换失败：$e") }
    [void]$sb.AppendLine('')
    [void]$sb.AppendLine('下一步：安全弹出 SD 卡 → 插回相机 → NOVA 菜单 LUT 页 → 点右下角 Import card LUTs。')
    [void]$sb.AppendLine('转换成功后固件会删除卡上的 .CUB，请保留电脑上的原始 LUT 文件。')
    return $sb.ToString()
}

function Build-TableRows([string[]]$files, [string]$order, $nameOverride) {
    $list = New-Object 'Collections.Generic.List[object]'
    $used = @{}
    $idx = 0
    foreach ($f in $files) {
        $stem = [IO.Path]::GetFileNameWithoutExtension($f)
        $short = Get-SafeBase $stem 0
        $k = 1
        while ($used.ContainsKey($short)) { $short = Get-SafeBase $stem $k; $k++ }
        $used[$short] = $true
        $alias = Truncate-Utf8 $stem 31
        $fk = $f.Replace('/', '\')
        if ($nameOverride -and $nameOverride.Contains($fk)) { $alias = Truncate-Utf8 ([string]$nameOverride[$fk]) 31 }
        $fmt = '检测中…'; $note = ''; $grid = ''; $status = '就绪'; $base = '自动'; $lut = $null
        try {
            $lut = Convert-LutFile $f $order
            $fmt = $lut.Format
            $note = $lut.Note
            $grid = "$($lut.N)³"
            if ($lut.VlogHint) { $base = 'V-Log L' }
            if (-not $lut.Ok) { $status = '失败' }
        } catch {
            $fmt = '不支持'; $status = $_.Exception.Message; $grid = '-'
        }
        $list.Add([pscustomobject]@{
            Source = $f; Format = $fmt; Note = $note; Grid = $grid
            Short = $short; Alias = $alias; Base = $base; Order = $order; Status = $status; Lut = $lut
        })
        $idx++
    }
    return $list
}

# ---------------- headless / batch mode ----------------
if ($Library) { return }
if ($NoGui) {
    if ($SourceDir) {
        $InputFiles += @(Get-ChildItem -LiteralPath $SourceDir -File -Recurse | Where-Object { $_.Extension -notin @('.exe', '.bat', '.ps1', '.dll', '.jpg', '.png', '.mp4') } | ForEach-Object { $_.FullName })
    }
    $files = @($InputFiles | Where-Object { $_ } | Select-Object -Unique)
    if ($files.Count -eq 0) { Write-Error '未选择任何 LUT 文件'; exit 2 }
    $ov = @{}
    if ($AliasFile -and (Test-Path -LiteralPath $AliasFile -PathType Leaf)) {
        $AliasList = [IO.File]::ReadAllText($AliasFile, [Text.Encoding]::UTF8)
    }
    if ($AliasList) {
        foreach ($line in ($AliasList -split "`r?`n")) {
            $eq = $line.IndexOf('=')
            if ($eq -gt 0) { $ov[$line.Substring(0, $eq).Trim().Replace('/', '\')] = $line.Substring($eq + 1).Trim() }
        }
    }
    $rows = Build-TableRows $files $ForceOrder $ov
    if ($DryRun) {
        foreach ($r in $rows) {
            Write-Output ("{0} | {1} | {2} | {3} | 短名={4} | 中文名={5} | 基准={6} | {7}" -f [IO.Path]::GetFileName($r.Source), $r.Format, $r.Grid, $r.Note, $r.Short, $r.Alias, $r.Base, $r.Status)
        }
        exit 0
    }
    $target = if ($ExportDir) { $ExportDir } else { $CardRoot }
    if (-not $target) { Write-Error 'CardRoot or ExportDir required'; exit 3 }
    if ($ExportDir -and -not (Test-Path -LiteralPath $target -PathType Container)) { [void](New-Item -ItemType Directory -Path $target -Force) }
    $r = Write-CardLuts $rows $target
    Write-Output (Format-Result $target $r)
    exit 0
}

# ---------------- Windows GUI ----------------
Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName System.Drawing
[Windows.Forms.Application]::EnableVisualStyles()
$form = New-Object Windows.Forms.Form
$form.Text = 'NOVA LUT 一键导入 v2（任意格式 → 自定义中文名 → SD卡）'
$form.Size = New-Object Drawing.Size(1120, 760)
$form.StartPosition = 'CenterScreen'
$form.MinimumSize = New-Object Drawing.Size(900, 620)
$form.Font = New-Object Drawing.Font('Microsoft YaHei UI', 9)
$form.AllowDrop = $true

$lbl = New-Object Windows.Forms.Label
$lbl.Text = '1 选文件或把文件拖进窗口  →  2 在表格里改「卡上短名」和「机身中文名」  →  3 选 SD 卡根目录  →  4 点开始导入。' + "`r`n支持 .cube / .3dl / .spi3d / .csp / .mga / .m3d / 裸文本，按内容自动识别并转成机身标准 3D .cube；中文名写进 LUTS\NAMES.TXT。"
$lbl.Location = New-Object Drawing.Point(14, 10); $lbl.Size = New-Object Drawing.Size(1080, 48)
$form.Controls.Add($lbl)

$btnFiles = New-Object Windows.Forms.Button; $btnFiles.Text = '选择 LUT 文件（可多选）'
$btnFiles.Location = New-Object Drawing.Point(14, 64); $btnFiles.Size = New-Object Drawing.Size(200, 36)
$form.Controls.Add($btnFiles)
$btnDir = New-Object Windows.Forms.Button; $btnDir.Text = '选择整个文件夹'
$btnDir.Location = New-Object Drawing.Point(222, 64); $btnDir.Size = New-Object Drawing.Size(150, 36)
$form.Controls.Add($btnDir)
$btnOrder = New-Object Windows.Forms.Button; $btnOrder.Text = '通道顺序：自动'
$btnOrder.Location = New-Object Drawing.Point(380, 64); $btnOrder.Size = New-Object Drawing.Size(150, 36)
$form.Controls.Add($btnOrder)
$btnCard = New-Object Windows.Forms.Button; $btnCard.Text = '选择 SD 卡根目录'
$btnCard.Location = New-Object Drawing.Point(538, 64); $btnCard.Size = New-Object Drawing.Size(180, 36)
$form.Controls.Add($btnCard)
$lblCard = New-Object Windows.Forms.Label; $lblCard.Text = '尚未选择 SD 卡'
$lblCard.Location = New-Object Drawing.Point(728, 68); $lblCard.Size = New-Object Drawing.Size(370, 30)
$form.Controls.Add($lblCard)

$grid = New-Object Windows.Forms.DataGridView
$grid.Location = New-Object Drawing.Point(14, 112); $grid.Size = New-Object Drawing.Size(1084, 430)
$grid.AutoGenerateColumns = $false; $grid.AllowUserToAddRows = $false; $grid.AllowUserToDeleteRows = $true
$grid.SelectionMode = 'FullRowSelect'; $grid.AutoSizeColumnsMode = 'Fill'
$grid.RowHeadersVisible = $false; $grid.Font = New-Object Drawing.Font('Microsoft YaHei UI', 9)
function Add-Col([string]$name, [string]$header, [int]$width, [bool]$readOnly) {
    $c = New-Object Windows.Forms.DataGridViewTextBoxColumn
    $c.Name = $name; $c.DataPropertyName = $name; $c.HeaderText = $header
    $c.Width = $width; $c.ReadOnly = $readOnly; $c.FillWeight = $width
    [void]$grid.Columns.Add($c)
}
Add-Col 'Source' '源文件' 200 $true
Add-Col 'Format' '识别格式' 72 $true
Add-Col 'Grid' '网格' 48 $true
Add-Col 'Note' '解析说明' 160 $true
Add-Col 'Short' '卡上短名(1-8位A-Z0-9)' 136 $false
Add-Col 'Alias' '机身显示中文名(≤10汉字)' 180 $false
$cBase = New-Object Windows.Forms.DataGridViewComboBoxColumn
$cBase.Name = 'Base'; $cBase.DataPropertyName = 'Base'; $cBase.HeaderText = '输入基准'
$cBase.Width = 92; $cBase.FillWeight = 92
[void]$cBase.Items.Add('自动'); [void]$cBase.Items.Add('跟随机身'); [void]$cBase.Items.Add('V-Log L')
[void]$grid.Columns.Add($cBase)
Add-Col 'Status' '状态' 196 $true
$form.Controls.Add($grid)

$btnGo = New-Object Windows.Forms.Button; $btnGo.Text = '开始导入到 SD 卡'
$btnGo.Location = New-Object Drawing.Point(14, 560); $btnGo.Size = New-Object Drawing.Size(220, 42)
$btnGo.BackColor = [Drawing.Color]::FromArgb(35, 120, 210); $btnGo.ForeColor = [Drawing.Color]::White
$btnGo.FlatStyle = 'Flat'; $btnGo.Font = New-Object Drawing.Font('Microsoft YaHei UI', 10, [Drawing.FontStyle]::Bold)
$form.Controls.Add($btnGo)
$btnClear = New-Object Windows.Forms.Button; $btnClear.Text = '清空列表'
$btnClear.Location = New-Object Drawing.Point(244, 560); $btnClear.Size = New-Object Drawing.Size(110, 42)
$form.Controls.Add($btnClear)
$lblHint = New-Object Windows.Forms.Label
$lblHint.Text = '提示：短名是卡上真实文件名（必须 8.3 大写）；中文名只影响机身菜单显示，写进 LUTS\NAMES.TXT。'
$lblHint.Location = New-Object Drawing.Point(368, 566); $lblHint.Size = New-Object Drawing.Size(730, 34)
$form.Controls.Add($lblHint)

$txt = New-Object Windows.Forms.TextBox
$txt.Multiline = $true; $txt.ScrollBars = 'Vertical'; $txt.ReadOnly = $true
$txt.Location = New-Object Drawing.Point(14, 612); $txt.Size = New-Object Drawing.Size(1084, 100)
$txt.Font = New-Object Drawing.Font('Consolas', 9)
$txt.Text = '选文件后表格会自动识别格式并填好默认短名与中文名；直接改表格里的中文名即可。'
$form.Controls.Add($txt)

$script:Rows = New-Object 'Collections.Generic.List[object]'
$script:Root = ''
$script:Order = 'auto'

function Refresh-Grid {
    $dt = New-Object Data.DataTable
    foreach ($col in @('Source', 'Format', 'Grid', 'Note', 'Short', 'Alias', 'Base', 'Status')) { [void]$dt.Columns.Add($col, [string]) }
    foreach ($r in $script:Rows) {
        $dr = $dt.NewRow()
        foreach ($col in @('Source', 'Format', 'Grid', 'Note', 'Short', 'Alias', 'Base', 'Status')) { $dr[$col] = [string]$r.$col }
        [void]$dt.Rows.Add($dr)
    }
    $grid.DataSource = $dt
}

function Add-Files([string[]]$files) {
    $add = @($files | Where-Object { $_ -and (Test-Path -LiteralPath $_ -PathType Leaf) })
    if ($add.Count -eq 0) { return }
    $existing = @{}
    foreach ($r in $script:Rows) { $existing[$r.Source] = $true }
    $new = @($add | Where-Object { -not $existing.ContainsKey($_) } | Select-Object -Unique)
    if ($new.Count -eq 0) { return }
    $parsed = Build-TableRows $new $script:Order $null
    foreach ($p in $parsed) { $script:Rows.Add($p) }
    Refresh-Grid
    $txt.Text = "已载入 $($script:Rows.Count) 个文件。改好「机身显示中文名」后点「开始导入到 SD 卡」。"
}

$cands = Get-CardCandidates
if ($cands.Count -eq 1) { $script:Root = $cands[0]; $lblCard.Text = "SD卡：$($script:Root)（自动检测）" }

$btnFiles.Add_Click({
    $dlg = New-Object Windows.Forms.OpenFileDialog
    $dlg.Title = '选择 LUT 文件（任意常见格式，可多选）'
    $dlg.Filter = '全部 LUT 文件 (*.cube;*.3dl;*.spi3d;*.csp;*.mga;*.m3d;*.lut;*.txt;*.csv;*.dat)|*.cube;*.3dl;*.spi3d;*.csp;*.mga;*.m3d;*.lut;*.txt;*.csv;*.dat|所有文件 (*.*)|*.*'
    $dlg.Multiselect = $true
    if ($dlg.ShowDialog() -eq 'OK') { Add-Files $dlg.FileNames }
})

$btnDir.Add_Click({
    $dlg = New-Object Windows.Forms.FolderBrowserDialog
    $dlg.Description = '选择存放 LUT 的文件夹（含子文件夹）'
    $dlg.ShowNewFolderButton = $false
    if ($dlg.ShowDialog() -eq 'OK') {
        $fs = @(Get-ChildItem -LiteralPath $dlg.SelectedPath -File -Recurse | Where-Object { $_.Extension -notin @('.exe', '.bat', '.ps1', '.dll', '.jpg', '.png', '.mp4') } | ForEach-Object { $_.FullName })
        Add-Files $fs
    }
})

$btnOrder.Add_Click({
    $script:Order = switch ($script:Order) { 'auto' { 'red' } 'red' { 'blue' } default { 'auto' } }
    $btnOrder.Text = switch ($script:Order) { 'auto' { '通道顺序：自动' } 'red' { '通道顺序：红最快' } default { '通道顺序：蓝最快' } }
    if ($script:Rows.Count -gt 0) {
        for ($i = 0; $i -lt $script:Rows.Count; $i++) { $script:Rows[$i].Order = $script:Order }
        $re = Build-TableRows @($script:Rows | ForEach-Object { $_.Source }) $script:Order $null
        for ($i = 0; $i -lt $re.Count -and $i -lt $script:Rows.Count; $i++) {
            $script:Rows[$i].Format = $re[$i].Format; $script:Rows[$i].Note = $re[$i].Note
            $script:Rows[$i].Grid = $re[$i].Grid; $script:Rows[$i].Status = $re[$i].Status
        }
        Refresh-Grid
    }
})

$btnCard.Add_Click({
    $dlg = New-Object Windows.Forms.FolderBrowserDialog
    $dlg.Description = '选择 SD 卡根目录（有 NOVA13.BIN / DCIM 的那一层，不是 LUTS 子文件夹）'
    $dlg.ShowNewFolderButton = $true
    if ($dlg.ShowDialog() -eq 'OK') { $script:Root = $dlg.SelectedPath; $lblCard.Text = "SD卡：$($script:Root)" }
})

$btnClear.Add_Click({ $script:Rows.Clear(); Refresh-Grid; $txt.Text = '已清空。' })

$form.Add_DragEnter({ if ($_.Data.GetDataPresent([Windows.Forms.DataFormats]::FileDrop)) { $_.Effect = 'Copy' } })
$form.Add_DragDrop({ $fs = @($_.Data.GetData([Windows.Forms.DataFormats]::FileDrop)); Add-Files $fs })

$btnGo.Add_Click({
    try {
        $grid.EndEdit()
        $dt = $grid.DataSource
        for ($i = 0; $i -lt $dt.Rows.Count -and $i -lt $script:Rows.Count; $i++) {
            $script:Rows[$i].Short = ([string]$dt.Rows[$i]['Short']).Trim().ToUpperInvariant()
            $script:Rows[$i].Alias = Truncate-Utf8 ([string]$dt.Rows[$i]['Alias']) 31
            $script:Rows[$i].Base = [string]$dt.Rows[$i]['Base']
        }
        if ($script:Rows.Count -eq 0) { [void][Windows.Forms.MessageBox]::Show('请先选择 LUT 文件。', 'NOVA LUT 导入'); return }
        if (-not $script:Root) { [void][Windows.Forms.MessageBox]::Show('请先选择 SD 卡根目录（有 NOVA13.BIN 的那一层）。', 'NOVA LUT 导入'); return }
        $looksCard = (Test-Path -LiteralPath (Join-Path $script:Root 'NOVA13.BIN')) -or (Test-Path -LiteralPath (Join-Path $script:Root 'NOVA12.BIN')) -or (Test-Path -LiteralPath (Join-Path $script:Root 'NOVA.CFG')) -or (Test-Path -LiteralPath (Join-Path $script:Root 'DCIM'))
        if (-not $looksCard) {
            if ([Windows.Forms.MessageBox]::Show("所选目录看起来不是 NOVA SD 卡根目录：`r`n$($script:Root)`r`n`r`n仍要写入吗？", '确认目录', [Windows.Forms.MessageBoxButtons]::YesNo, [Windows.Forms.MessageBoxIcon]::Warning) -ne 'Yes') { return }
        }
        $btnGo.Enabled = $false; $form.Refresh()
        $r = Write-CardLuts $script:Rows $script:Root
        $txt.Text = Format-Result $script:Root $r
        [void][Windows.Forms.MessageBox]::Show(("导入准备完成：新写入 {0}，跳过 {1}，短名错误 {2}，转换失败 {3}。`r`n下一步插卡回相机，在 LUT 页点 Import card LUTs。" -f $r.Ok, $r.Skip, $r.Invalid.Count, $r.Failed.Count), 'NOVA LUT 导入')
    } catch { $txt.Text = "发生错误：$($_.Exception.Message)"; [void][Windows.Forms.MessageBox]::Show($_.Exception.Message, 'NOVA LUT 导入') }
    finally { $btnGo.Enabled = $true }
})

if ($InputFiles.Count -gt 0) { Add-Files $InputFiles }

[void]$form.ShowDialog()
