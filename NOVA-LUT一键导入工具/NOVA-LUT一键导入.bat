@echo off
chcp 65001 >nul
title NOVA LUT Importer
powershell.exe -NoProfile -STA -ExecutionPolicy Bypass -File "%~dp0NOVA-LUT-importer.ps1" %*
if errorlevel 1 pause
