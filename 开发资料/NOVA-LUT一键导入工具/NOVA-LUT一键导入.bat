@echo off
chcp 65001 >nul
title NOVA LUT 一键导入 v2
setlocal
set "HERE=%~dp0"
if not exist "%HERE%NOVA-LUT-importer.ps1" (
    echo [错误] 找不到 NOVA-LUT-importer.ps1，请保证本 bat 与 ps1 在同一文件夹。
    pause
    exit /b 1
)
rem 双击打开图形界面；也可以把 LUT 文件直接拖到本 bat 上自动载入
powershell.exe -NoProfile -STA -ExecutionPolicy Bypass -File "%HERE%NOVA-LUT-importer.ps1" %*
if errorlevel 1 (
    echo.
    echo [提示] 导入过程出现异常，请把上方报错内容截图反馈。
    pause
)
endlocal
