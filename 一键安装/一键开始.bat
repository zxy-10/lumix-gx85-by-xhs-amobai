@echo off
chcp 65001 >nul
title NOVA GX85 / GX80 一键刷完
set "BASE=%~dp0"
set "DEST=%LOCALAPPDATA%\NOVA-GX85-Installer"
set "PY=%DEST%\NOVA-Installer\engine\python\python.exe"

if not exist "%BASE%NOVA-Installer-1.1.1-windows-x64.zip" (
  echo [错误] 找不到 NOVA-Installer-1.1.1-windows-x64.zip，请完整下载整个仓库。
  pause
  exit /b 1
)

if not exist "%PY%" (
  echo 首次运行：正在解压上游中文安装器（约 80 MB），请稍候...
  powershell -NoProfile -ExecutionPolicy Bypass -Command "Expand-Archive -LiteralPath '%BASE%NOVA-Installer-1.1.1-windows-x64.zip' -DestinationPath '%DEST%' -Force"
)

if exist "%PY%" (
  "%PY%" "%BASE%xiaobai_helper.py" %*
) else (
  echo [警告] 安装包自带 Python 缺失，改用系统 Python...
  python "%BASE%xiaobai_helper.py" %*
)

if errorlevel 1 (
  echo.
  echo [提示] 出现异常，请截图上方内容反馈。
  pause
)
