$ErrorActionPreference = 'Continue'
$m = $env:NOVA_MAIN
if (-not $m) { throw 'NOVA_MAIN not set' }
$tree = Join-Path $m 'out\v13\tree'
$out = Join-Path $m 'out\cn\cam13'
$obj = Join-Path $m 'out\v13\obj-b353'
$llvm = 'C:\Program Files\LLVM\bin'
$clang = Join-Path $llvm 'clang.exe'
$lld = Join-Path $llvm 'ld.lld.exe'
$nm = Join-Path $llvm 'llvm-nm.exe'
$objcopy = Join-Path $llvm 'llvm-objcopy.exe'

if (Test-Path -LiteralPath $obj) { Remove-Item -LiteralPath $obj -Recurse -Force }
New-Item -ItemType Directory -Force -Path $obj | Out-Null
New-Item -ItemType Directory -Force -Path $out | Out-Null
New-Item -ItemType Directory -Force -Path (Join-Path $out 'test') | Out-Null

# build-map.sh: replace the tree's cn with the authoritative root cn
$treeCn = Join-Path $tree 'cn'
if (Test-Path -LiteralPath $treeCn) { Remove-Item -LiteralPath $treeCn -Recurse -Force }
Copy-Item -LiteralPath (Join-Path $m 'cn') -Destination $treeCn -Recurse -Force
Push-Location -LiteralPath $tree

$modules = @('fw','gfx','menu','pages','feat','looks','assets','lut3d','native','opengate','cube','ui','can','filmdb','pstyle','hud','lcdcal','disp','ovl','lutc','grain','g9grain','monograin','expo','g9menu','g9_ae','g9_camset','g9_afscope','g9_fnx','g9_rating','g9_folder','splash','shutsnd','peaking','level')
$cn = @('cn/src/cn.c','cn/src/cn_hooks.c','cn/src/i18n_renamed.c')
$cf = @('--target=armv7a-none-eabi','-mthumb','-mcpu=cortex-a7','-mfloat-abi=soft','-O3','-ffreestanding','-fno-builtin','-nostdlib','-fno-unwind-tables','-fno-asynchronous-unwind-tables','-fno-pic','-mno-unaligned-access','-ffunction-sections','-fdata-sections','-Isdk13','-Isrc','-Wall','-Wno-misleading-indentation','-Wno-parentheses','-Wno-unused-function','-DNOVA_FW=13')

$warn = @()
function Compile-One([string]$rel, [string[]]$extra, [string]$outName) {
    $args = @($cf) + $extra + @('-c', $rel, '-o', (Join-Path $obj $outName))
    $res = & $clang @args 2>&1
    if ($LASTEXITCODE -ne 0) { throw "compile failed: $rel`n$($res -join "`n")" }
    if ($res) { $script:warn += ($res | ForEach-Object { "${rel}: $_" }) }
}

foreach ($f in $modules) {
    $x = @()
    if ($f -eq 'natmenu') { $x = @('-Os') }
    elseif ($f -in @('fw','menu','pages','feat')) { $x = @('-DNOVA_NO_S9') }
    elseif ($f -in @('splash','shutsnd')) { $x = @('-DNOVA_NO_THEME2') }
    Compile-One "src/$f.c" $x "$f.o"
}
foreach ($f in $cn) {
    $n = [IO.Path]::GetFileNameWithoutExtension($f)
    Compile-One $f @('-Os') "$n.o"
}
Compile-One 'src/tramp.S' @() 'tramp.o'
# payload build compiles fw.c again with NOVA_PAYLOAD (same object name)
Compile-One 'src/fw.c' @('-DNOVA_NO_S9','-DNOVA_PAYLOAD') 'fw.o'

$objs = Get-ChildItem -LiteralPath $obj -Filter '*.o' | ForEach-Object { $_.FullName }
$map = Join-Path $out 'novap.map'
& $lld -T 'nova_payload.ld' --gc-sections "-Map=$map" @objs -o (Join-Path $obj 'novap.elf') 2>&1 | ForEach-Object { Write-Host "ld: $_" }
if ($LASTEXITCODE -ne 0) { throw 'link failed' }
$elf = Join-Path $obj 'novap.elf'
$undef = & $nm -u $elf 2>&1
if ($LASTEXITCODE -ne 0) { throw 'llvm-nm failed' }
if ($undef) { throw "UNDEFINED SYMBOLS:`n$($undef -join "`n")" }
& $objcopy -O binary $elf (Join-Path $out 'GX80LDR_nova.BIN')
if ($LASTEXITCODE -ne 0) { throw 'objcopy failed' }
$symLines = & $nm $elf | Sort-Object
Set-Content -LiteralPath (Join-Path $out 'nova_payload.sym') -Value $symLines -Encoding Ascii

$bin = Join-Path $out 'GX80LDR_nova.BIN'
$endLine = $symLines | Where-Object { $_ -match '\s_end$' } | Select-Object -First 1
$endHex = ($endLine -split '\s+')[0]
$end = [Convert]::ToInt64($endHex, 16)
$free = 0x90a800 - $end
"fw13 release: $((Get-Item -LiteralPath $bin).Length) B GX80LDR_nova.BIN; _end 0x$endHex, $free B of free RAM for the glyph cache"
if ($warn.Count -gt 0) {
    "WARNINGS ($($warn.Count)):"
    $warn | Select-Object -First 40
} else { "0 warnings" }
