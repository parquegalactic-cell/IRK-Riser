@echo off
title Instalar IRK Riser (VST3)
net session >nul 2>&1
if %errorlevel% neq 0 (
  echo Pidiendo permisos de administrador...
  powershell -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
  exit /b
)
set "DEST=%CommonProgramFiles%\VST3"
if not exist "%DEST%" mkdir "%DEST%"
set FOUND=0
for /d %%D in ("%~dp0*.vst3") do (
  echo Copiando %%~nxD ...
  xcopy "%%D" "%DEST%\%%~nxD\" /E /I /Y >nul
  set FOUND=1
)
for %%F in ("%~dp0*.vst3") do (
  echo Copiando %%~nxF ...
  copy /Y "%%F" "%DEST%\" >nul
  set FOUND=1
)
if "%FOUND%"=="0" (
  echo No encontre el archivo .vst3 junto a este instalador. Descomprime todo el ZIP primero.
) else (
  echo.
  echo Listo! IRK Riser quedo instalado en: %DEST%
  echo Abre FL Studio ^> Options ^> Manage plugins ^> Find installed plugins ^(rescan^).
)
echo.
pause
