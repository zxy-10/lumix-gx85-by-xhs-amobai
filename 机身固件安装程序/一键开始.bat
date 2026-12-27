@echo off
chcp 65001 >nul
title NOVA GX85 / GX80 Starter
set "BASE=%~dp0"
set "DEST=%LOCALAPPDATA%\NOVA-GX85-Installer"
set "PY=%DEST%\NOVA-Installer\engine\python\python.exe"

if not exist "%BASE%NOVA-Installer-1.1.1-windows-x64.zip" (
  echo [ERROR] NOVA-Installer-1.1.1-windows-x64.zip not found next to this file.
  pause
  exit /b 1
)

if not exist "%PY%" (
  echo First run: extracting NOVA Installer 1.1.1 to user folder, please wait...
  powershell -NoProfile -ExecutionPolicy Bypass -Command "Expand-Archive -LiteralPath '%BASE%NOVA-Installer-1.1.1-windows-x64.zip' -DestinationPath '%DEST%' -Force"
)

if exist "%PY%" (
  "%PY%" "%BASE%xiaobai_helper.py"
) else (
  echo [WARN] Bundled Python missing, trying system Python...
  python "%BASE%xiaobai_helper.py"
)

echo.
pause
