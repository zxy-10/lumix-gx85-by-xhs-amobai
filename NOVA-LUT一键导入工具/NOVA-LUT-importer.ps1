param(
    [string[]]$InputFiles = @(),
    [string]$SourceDir = '',
    [string]$CardRoot = '',
    [switch]$NoGui
)
Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName System.Drawing
$ErrorActionPreference = 'Stop'
$script:LastResult = $null

function Format-Bytes([long]$n) {
    if ($n -ge 1MB) { return ('{0:N2} MB' -f ($n / 1MB)) }
    if ($n -ge 1KB) { return ('{0:N1} KB' -f ($n / 1KB)) }
    return "$n B"
}

function Get-SafeBase([string]$stem) {
    $n = $stem.Normalize([Text.NormalizationForm]::FormD)
    $sb = New-Object Text.StringBuilder
    foreach ($ch in $n.ToCharArray()) {
        $u = [int]$ch
        if (($u -ge 48 -and $u -le 57) -or ($u -ge 65 -and $u -le 90)) { [void]$sb.Append([char]$u) }
        elseif ($u -ge 97 -and $u -le 122) { [void]$sb.Append([char]($u - 32)) }
    }
    $s = $sb.ToString()
    if ($s.Length -eq 0) { $s = 'LUT' }
    if ($s.Length -gt 8) { $s = $s.Substring(0, 8) }
    return $s
}

function Truncate-Utf8([string]$s, [int]$maxBytes) {
    if ([Text.Encoding]::UTF8.GetByteCount($s) -le $maxBytes) { return $s }
    $en = [Globalization.StringInfo]::GetTextElementEnumerator($s)
    $sb = New-Object Text.StringBuilder
    while ($en.MoveNext()) {
        $e = [string]$en.Current
        if ([Text.Encoding]::UTF8.GetByteCount(($sb.ToString() + $e)) -gt $maxBytes) { break }
        [void]$sb.Append($e)
    }
    return $sb.ToString()
}

function Test-CubeFile([string]$path) {
    try {
        $text = [IO.File]::ReadAllText($path, [Text.Encoding]::UTF8)
        if ($null -eq $text) { return @{ Ok = $false; Why = '无法读取文本' } }
        $size = 0; $rows = 0; $has1d = $false
        $dmin = @(); $dmax = @()
        $num = '^[+-]?(?:(?:\d+(?:\.\d*)?)|(?:\.\d+))(?:[eE][+-]?\d+)?$'
        foreach ($raw in ($text -split "`r?`n")) {
            $line = ($raw -replace '#.*$', '').Trim()
            if ($line.Length -eq 0) { continue }
            $p = @($line -split '\s+')
            $tag = $p[0].ToUpperInvariant()
            if ($tag -eq 'LUT_1D_SIZE') { $has1d = $true; continue }
            if ($tag -eq 'LUT_3D_SIZE') {
                if ($p.Count -lt 2 -or -not [int]::TryParse($p[1], [ref]$size)) { return @{ Ok = $false; Why = 'LUT_3D_SIZE 无效' } }
                continue
            }
            if ($tag -eq 'DOMAIN_MIN' -or $tag -eq 'DOMAIN_MAX') {
                if ($p.Count -lt 4) { return @{ Ok = $false; Why = "$tag 需要3个数值" } }
                $vals = @()
                for ($i = 1; $i -le 3; $i++) {
                    $v = 0.0
                    if (-not [double]::TryParse($p[$i], [Globalization.NumberStyles]::Float, [Globalization.CultureInfo]::InvariantCulture, [ref]$v)) { return @{ Ok = $false; Why = "$tag 数值无效" } }
                    $vals += $v
                }
                if ($tag -eq 'DOMAIN_MIN') { $dmin = $vals } else { $dmax = $vals }
                continue
            }
            if ($p.Count -ge 3 -and $p[0] -match $num -and $p[1] -match $num -and $p[2] -match $num) { $rows++ }
        }
        if ($has1d) { return @{ Ok = $false; Why = '一维/1D shaper LUT 不支持，需要标准3D LUT' } }
        if ($size -lt 2 -or $size -gt 65) { return @{ Ok = $false; Why = 'LUT_3D_SIZE 必须为 2..65' } }
        if ($rows -ne ($size * $size * $size)) { return @{ Ok = $false; Why = "数据行 $rows ≠ ${size}³；可能不是标准3D LUT" } }
        if ($dmin.Count -eq 3 -and $dmax.Count -eq 3) {
            for ($i = 0; $i -lt 3; $i++) { if ($dmax[$i] -le $dmin[$i]) { return @{ Ok = $false; Why = 'DOMAIN_MAX 必须大于 DOMAIN_MIN' } } }
        }
        return @{ Ok = $true; Why = ''; Size = $size }
    } catch { return @{ Ok = $false; Why = $_.Exception.Message } }
}

function Import-CubeFiles([string[]]$files, [string]$root) {
    $result = [ordered]@{ Ok = 0; Already = 0; Invalid = @(); Failed = @(); Rows = @() }
    if (-not (Test-Path -LiteralPath $root -PathType Container)) { throw "SD 卡根目录不存在：$root" }
    $luts = Join-Path $root 'LUTS'
    if (-not (Test-Path -LiteralPath $luts -PathType Container)) { [void](New-Item -ItemType Directory -Path $luts) }
    $existing = @{}
    foreach ($f in (Get-ChildItem -LiteralPath $luts -File -ErrorAction SilentlyContinue)) { $existing[$f.Name.ToUpperInvariant()] = $true }
    $scripts = Join-Path $root 'LUTS\NAMES.TXT'
    $mapping = [ordered]@{}
    foreach ($line in (Get-ChildItem -LiteralPath $luts -File -Filter '*.CUB' -ErrorAction SilentlyContinue)) { }
    foreach ($src in $files) {
        $name = [IO.Path]::GetFileName($src)
        if ([IO.Path]::GetExtension($src).ToLowerInvariant() -ne '.cube') { $result.Invalid += "$name：不是 .cube 文件"; continue }
        if (-not (Test-Path -LiteralPath $src -PathType Leaf)) { $result.Failed += "$name：源文件不存在"; continue }
        $chk = Test-CubeFile $src
        if (-not $chk.Ok) { $result.Invalid += "$name：$($chk.Why)"; continue }
        $stem = [IO.Path]::GetFileNameWithoutExtension($src)
        $base = Get-SafeBase $stem
        $cand = $base
        $k = 1
        while ($existing.ContainsKey(($cand + '.CUB').ToUpperInvariant())) {
            $dst = Join-Path $luts ($cand + '.CUB')
            $same = $false
            try {
                if ((Get-Item -LiteralPath $dst).Length -eq (Get-Item -LiteralPath $src).Length) {
                    $h1 = (Get-FileHash -LiteralPath $dst -Algorithm SHA256).Hash
                    $h2 = (Get-FileHash -LiteralPath $src -Algorithm SHA256).Hash
                    $same = ($h1 -eq $h2)
                }
            } catch { }
            if ($same) { break }
            $prefix = if ($base.Length -ge 6) { $base.Substring(0, 6) } elseif ($base.Length -ge 3) { $base.Substring(0, $base.Length - 2) } else { 'LUT' }
            $cand = $prefix + ('{0:D2}' -f $k); $k++
            if ($k -gt 100) { $cand = Get-SafeBase (($base + 'X' + [guid]::NewGuid().ToString('N')).Substring(0, 10)); $base = $cand.Substring(0, [Math]::Min(6, $cand.Length)) }
        }
        $dstName = $cand + '.CUB'; $dst = Join-Path $luts $dstName
        if ($existing.ContainsKey($dstName.ToUpperInvariant())) {
            $result.Already++
            $status = '已存在相同文件，跳过复制'
        } else {
            [IO.File]::Copy($src, $dst, $false)
            $existing[$dstName.ToUpperInvariant()] = $true
            $result.Ok++
            $status = "复制成功（$($chk.Size)³ 标准3D）"
        }
        $alias = Truncate-Utf8 $stem 30
        if ($alias.Length -gt 0) { $mapping[$cand] = $alias }
        $result.Rows += [pscustomobject]@{ Source = $name; Target = $dstName; Size = $chk.Size; Status = $status; Alias = $alias }
    }
    # merge NAMES.TXT: keep unrelated existing lines, replace same short keys
    $lines = New-Object Collections.Generic.List[string]
    if (Test-Path -LiteralPath $scripts -PathType Leaf) {
        try { foreach ($l in [IO.File]::ReadAllLines($scripts, [Text.Encoding]::UTF8)) {
            $t = $l.Trim()
            if ($t.Length -eq 0 -or $t.StartsWith('#') -or $t.StartsWith(';')) { $lines.Add($l); continue }
            $eq = $t.IndexOf('='); if ($eq -lt 0) { $lines.Add($l); continue }
            $key = $t.Substring(0, $eq).Trim()
            if ($mapping.Contains($key)) { continue }
            $lines.Add($l)
        } } catch { }
    }
    foreach ($k in $mapping.Keys) { $lines.Add("$k=$($mapping[$k])") }
    if ($mapping.Count -gt 0) {
        [IO.File]::WriteAllLines($scripts, $lines, (New-Object Text.UTF8Encoding($true)))
    }
    $result.MappingCount = $mapping.Count
    return $result
}

function Show-Result([string]$root, $r) {
    $sb = New-Object Text.StringBuilder
    [void]$sb.AppendLine("SD卡根目录：$root")
    [void]$sb.AppendLine(("成功复制：{0} 个；已存在跳过：{1} 个；不合格：{2} 个；失败：{3} 个" -f $r.Ok,$r.Already,$r.Invalid.Count,$r.Failed.Count))
    [void]$sb.AppendLine("自动写入 NAMES.TXT 显示名：$($r.MappingCount) 条")
    [void]$sb.AppendLine("")
    foreach ($row in $r.Rows) { [void]$sb.AppendLine(("原文件：{0}`r`n  → 卡上：LUTS\{1}   [{2}] 显示名：{3}" -f $row.Source,$row.Target,$row.Status,$row.Alias)) }
    foreach ($e in $r.Invalid) { [void]$sb.AppendLine("未复制（不支持的格式）：$e") }
    foreach ($e in $r.Failed) { [void]$sb.AppendLine("复制失败：$e") }
    [void]$sb.AppendLine("")
    [void]$sb.AppendLine("下一步：安全弹出SD卡，插回相机重启。进入 NOVA → LUT，点右下角 Import card LUTs。")
    [void]$sb.AppendLine("等转换完成并退出菜单几秒后再进入LUT页。原 .cube 仍保留在电脑；卡上转换成功后该 .cube 会被固件删除。")
    return $sb.ToString()
}

if ($NoGui) {
    if ($SourceDir) { $InputFiles += @(Get-ChildItem -LiteralPath $SourceDir -File -Filter '*.cube' | ForEach-Object { $_.FullName }) }
    $InputFiles = @($InputFiles | Where-Object { $_ })
    if ($InputFiles.Count -eq 0) { Write-Error 'No .cube files selected'; exit 2 }
    if (-not $CardRoot) { Write-Error 'CardRoot required'; exit 3 }
    $r = Import-CubeFiles $InputFiles $CardRoot
    Write-Output (Show-Result $CardRoot $r)
    exit 0
}

# ---------------- Windows GUI ----------------
[Windows.Forms.Application]::EnableVisualStyles()
$form = New-Object Windows.Forms.Form
$form.Text = 'NOVA LUT 一键导入（.cube → SD卡）'
$form.Size = New-Object Drawing.Size(760,650); $form.StartPosition = 'CenterScreen'; $form.MinimumSize = New-Object Drawing.Size(650,560)
$font = New-Object Drawing.Font('Microsoft YaHei UI',10); $form.Font = $font
$lbl = New-Object Windows.Forms.Label
$lbl.Text = '步骤：1 选择你的 .cube 文件（可多选）  2 选择 SD 卡根目录（有 NOVA13.BIN 的那一层）  3 点击开始导入。' + "`r`n自动完成：标准3D校验、8.3大写命名、创建 LUTS、复制到卡、把原文件名写入 NAMES.TXT 显示名。"
$lbl.Location = New-Object Drawing.Point(16,12); $lbl.Size = New-Object Drawing.Size(710,56); $form.Controls.Add($lbl)
$btnFiles = New-Object Windows.Forms.Button; $btnFiles.Text='选择 .cube 文件（可多选）'; $btnFiles.Location=New-Object Drawing.Point(16,76); $btnFiles.Size=New-Object Drawing.Size(230,38); $form.Controls.Add($btnFiles)
$btnDir = New-Object Windows.Forms.Button; $btnDir.Text='选择整个文件夹'; $btnDir.Location=New-Object Drawing.Point(256,76); $btnDir.Size=New-Object Drawing.Size(170,38); $form.Controls.Add($btnDir)
$btnCard = New-Object Windows.Forms.Button; $btnCard.Text='选择 SD 卡根目录'; $btnCard.Location=New-Object Drawing.Point(436,76); $btnCard.Size=New-Object Drawing.Size(190,38); $form.Controls.Add($btnCard)
$lblSrc = New-Object Windows.Forms.Label; $lblSrc.Text='尚未选择 .cube 文件'; $lblSrc.Location=New-Object Drawing.Point(16,124); $lblSrc.Size=New-Object Drawing.Size(710,26); $form.Controls.Add($lblSrc)
$lblCard = New-Object Windows.Forms.Label; $lblCard.Text='尚未选择 SD 卡根目录'; $lblCard.Location=New-Object Drawing.Point(16,154); $lblCard.Size=New-Object Drawing.Size(710,26); $form.Controls.Add($lblCard)
$btnGo = New-Object Windows.Forms.Button; $btnGo.Text='开始导入到 SD 卡'; $btnGo.Location=New-Object Drawing.Point(16,192); $btnGo.Size=New-Object Drawing.Size(240,44); $btnGo.BackColor=[Drawing.Color]::FromArgb(35,120,210); $btnGo.ForeColor=[Drawing.Color]::White; $btnGo.FlatStyle='Flat'; $btnGo.Font=New-Object Drawing.Font('Microsoft YaHei UI',11,[Drawing.FontStyle]::Bold); $form.Controls.Add($btnGo)
$txt = New-Object Windows.Forms.TextBox; $txt.Multiline=$true; $txt.ScrollBars='Vertical'; $txt.ReadOnly=$true; $txt.Location=New-Object Drawing.Point(16,248); $txt.Size=New-Object Drawing.Size(710,330); $txt.Font=New-Object Drawing.Font('Consolas',9); $txt.Text='选择文件后点“开始导入到 SD 卡”。' + "`r`n提示：请先备份原始 .cube（本工具不会改电脑上的原件）。`r`n若此前导入过同名文件，本工具会识别已存在的相同卡上文件并跳过，不会重复生成。"; $form.Controls.Add($txt)
$script:Selected = @()
$script:Root = ''
# auto-detect exactly one NOVA SD card
try {
    $cands = @()
    foreach ($drv in [IO.DriveInfo]::GetDrives()) {
        if ($drv.IsReady -and $drv.DriveType -eq 'Removable') {
            try { if ((Test-Path -LiteralPath (Join-Path $drv.RootDirectory.FullName 'NOVA13.BIN')) -or (Test-Path -LiteralPath (Join-Path $drv.RootDirectory.FullName 'NOVA12.BIN'))) { $cands += $drv.RootDirectory.FullName } } catch { }
        }
    }
    if ($cands.Count -eq 1) { $script:Root = $cands[0]; $lblCard.Text = "SD卡根目录：$($script:Root)（已自动检测）" }
} catch { }
$btnFiles.Add_Click({
    $dlg = New-Object Windows.Forms.OpenFileDialog; $dlg.Title='选择 .cube 文件（可多选）'; $dlg.Filter='Cube LUT (*.cube)|*.cube|所有文件 (*.*)|*.*'; $dlg.Multiselect=$true
    if ($dlg.ShowDialog() -eq 'OK') { $script:Selected=@($dlg.FileNames); $lblSrc.Text="已选 $($script:Selected.Count) 个 .cube 文件：" + (($script:Selected | ForEach-Object {[IO.Path]::GetFileName($_)}) -join '、') }
})
$btnDir.Add_Click({
    $dlg = New-Object Windows.Forms.FolderBrowserDialog; $dlg.Description='选择存放 .cube 文件的文件夹（只导入该文件夹第一层的 .cube）'; $dlg.ShowNewFolderButton=$false
    if ($dlg.ShowDialog() -eq 'OK') { $script:Selected=@(Get-ChildItem -LiteralPath $dlg.SelectedPath -File -Filter '*.cube' | ForEach-Object {$_.FullName}); $lblSrc.Text="已找到 $($script:Selected.Count) 个 .cube 文件（目录：$($dlg.SelectedPath)）" }
})
$btnCard.Add_Click({
    $dlg = New-Object Windows.Forms.FolderBrowserDialog; $dlg.Description='选择 SD 卡根目录（里面有 NOVA13.BIN / NOVA12.BIN / DCIM 的那一层，不要选 LUTS 子文件夹）'; $dlg.ShowNewFolderButton=$true
    if ($dlg.ShowDialog() -eq 'OK') { $script:Root=$dlg.SelectedPath; $lblCard.Text="SD卡根目录：$($script:Root)" }
})
$btnGo.Add_Click({
    try {
        if ($script:Selected.Count -eq 0) { [void][Windows.Forms.MessageBox]::Show('请先选择 .cube 文件或文件夹。','NOVA LUT 导入'); return }
        if (-not $script:Root) { [void][Windows.Forms.MessageBox]::Show('请先选择 SD 卡根目录（有 NOVA13.BIN 的那一层）。','NOVA LUT 导入'); return }
        $looksCard = (Test-Path -LiteralPath (Join-Path $script:Root 'NOVA13.BIN')) -or (Test-Path -LiteralPath (Join-Path $script:Root 'NOVA12.BIN')) -or (Test-Path -LiteralPath (Join-Path $script:Root 'NOVA.CFG')) -or (Test-Path -LiteralPath (Join-Path $script:Root 'DCIM'))
        if (-not $looksCard) { if ([Windows.Forms.MessageBox]::Show("所选目录看起来不是 NOVA SD卡根目录：`r`n$($script:Root)`r`n`r`n仍要继续把 LUTS 写到这里吗？",'确认目录',[Windows.Forms.MessageBoxButtons]::YesNo,[Windows.Forms.MessageBoxIcon]::Warning) -ne 'Yes') { return } }
        $btnGo.Enabled=$false; $form.Refresh()
        $r = Import-CubeFiles $script:Selected $script:Root
        $msg = Show-Result $script:Root $r
        $txt.Text=$msg
        [void][Windows.Forms.MessageBox]::Show(("导入准备完成：成功 {0}，已存在 {1}，不合格 {2}，失败 {3}。`r`n下一步请插卡回相机，在 LUT 页点 Import card LUTs。" -f $r.Ok,$r.Already,$r.Invalid.Count,$r.Failed.Count),'NOVA LUT 导入')
    } catch { $txt.Text = "发生错误：$($_.Exception.Message)"; [void][Windows.Forms.MessageBox]::Show($_.Exception.Message,'NOVA LUT 导入') }
    finally { $btnGo.Enabled=$true }
})
[void]$form.ShowDialog()
