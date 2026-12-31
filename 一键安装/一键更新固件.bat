@echo off
setlocal EnableExtensions
chcp 65001 >nul
title NOVA GX85 一键更新固件 - 准备中
set "NOVA_BASE=%~dp0"
set "NOVA_ZIP=%NOVA_BASE%NOVA-Installer-1.1.1-windows-x64.zip"
set "NOVA_HELPER=%NOVA_BASE%xiaobai_helper.py"
set "NOVA_DEST=%LOCALAPPDATA%\NOVA-GX85-Installer"
set "NOVA_PY=%NOVA_DEST%\NOVA-Installer\engine\python\python.exe"
set "PYTHONDONTWRITEBYTECODE=1"
set "PYTHONUNBUFFERED=1"

if not exist "%NOVA_ZIP%" goto missing_zip
if not exist "%NOVA_HELPER%" goto missing_helper

if exist "%NOVA_PY%" goto run_bundled

echo 首次运行：正在解压中文安装器自带 Python（约 80 MB，只需一次）...
echo   窗口可能十几秒没有新内容，这是正常的，请不要关闭本窗口。
if not exist "%NOVA_DEST%" mkdir "%NOVA_DEST%" >nul 2>nul
set "NOVA_TAR=%SystemRoot%\System32\tar.exe"
if not exist "%NOVA_TAR%" goto try_ps
"%NOVA_TAR%" -xf "%NOVA_ZIP%" -C "%NOVA_DEST%" >nul 2>nul
if exist "%NOVA_PY%" goto run_bundled

:try_ps
echo   换用系统自带解压方式，请再稍等几秒...
powershell -NoProfile -ExecutionPolicy Bypass -Command "$ErrorActionPreference='Stop'; try { Expand-Archive -LiteralPath $env:NOVA_ZIP -DestinationPath $env:NOVA_DEST -Force } catch { exit 1 }" >nul
if exist "%NOVA_PY%" goto run_bundled

echo [提示] 自带 Python 未能解压，尝试改用系统 Python...
where python >nul 2>nul
if errorlevel 1 goto no_python
title NOVA GX85 一键更新固件
python "%NOVA_HELPER%" --update %*
set "RC=%ERRORLEVEL%"
goto finish

:run_bundled
title NOVA GX85 一键更新固件
"%NOVA_PY%" "%NOVA_HELPER%" --update %*
set "RC=%ERRORLEVEL%"
goto finish

:missing_zip
echo [错误] 找不到 NOVA-Installer-1.1.1-windows-x64.zip
echo        它应该和本批处理在同一个文件夹：
echo        %NOVA_BASE%
echo        请重新完整下载整个仓库，不要只复制 一键更新固件.bat。
echo.
pause
exit /b 1

:missing_helper
echo [错误] 找不到 xiaobai_helper.py
echo        它应该和本批处理在同一个文件夹：
echo        %NOVA_BASE%
echo        请重新完整下载整个仓库，不要只复制 一键更新固件.bat。
echo.
pause
exit /b 1

:no_python
echo [错误] 自带 Python 解压失败，系统里也没有 Python。
echo        请确认 C 盘空间充足、杀毒软件没有拦截，然后重新双击 一键更新固件.bat。
echo        如果仍然失败，请手动把 NOVA-Installer-1.1.1-windows-x64.zip 解压到：
echo        %NOVA_DEST%
echo.
pause
exit /b 1

:finish
if not "%RC%"=="0" (
  echo.
  echo [提示] 程序没有正常结束，退出码 %RC%。请截图上方内容反馈。
  echo.
  pause
)
exit /b %RC%
