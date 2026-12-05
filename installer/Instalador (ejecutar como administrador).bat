@echo off
setlocal enableextensions
title IRK Riser - Instalador  (ABRIR COMO ADMINISTRADOR: clic derecho)
color 1F
mode con: cols=82 lines=52
cls
echo.
echo. ษออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออป
echo. บ                                                                            บ
echo. บ        ÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜÜ        บ
echo. บ                                                                            บ
echo. บ                            ÛÛÛ   ÛÛÛÛÛÛÜ   ÛÛ   ÛÛ                         บ
echo. บ                            ÛÛÛ   ÛÛ฿฿฿ÛÛ   ÛÛ ÜÛÛ฿                         บ
echo. บ                          ÛÛÛ    ÛÛÛÛÛÛ฿   ÛÛÛÛ฿                            บ
echo. บ                          ÛÛÛ    ÛÛ฿ÛÛÜ    ÛÛ฿ÛÛÜ                           บ
echo. บ                        ÛÛÛ     ÛÛ  ฿ÛÛÜ  ÛÛ  ฿ÛÛÜ                          บ
echo. บ                        ÛÛÛ     ÛÛ   ฿ÛÛ  ÛÛ   ฿ÛÛ                          บ
echo. บ                                                                            บ
echo. บ                            S  T  U  D  I  O  S                             บ
echo. บ        ฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿฿        บ
echo. บ                                                                            บ
echo. บ         I R K   R I S E R   -   R I S E R S   Y   S T U T T E R S          บ
echo. บ           Instalador para FL Studio  -  VST3  -  Windows 64 bits           บ
echo. บ                                                                            บ
echo. ศออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออผ
echo.
echo    Este instalador SOLO copia el plugin "IRK Riser.vst3" a la carpeta de plugins
echo    de Windows. No descarga nada de internet ni modifica nada mas.
echo.
echo    IMPORTANTE:  1. Cierra FL Studio.
echo                 2. Debe estar abierto COMO ADMINISTRADOR ^(clic derecho ^> Ejecutar
echo                    como administrador^). Si no, el instalador te avisara.
echo.
echo    ------------------------------------------------------------------------
echo.
echo            Presiona cualquier tecla para INSTALAR IRK Riser...
echo.
pause >nul

net session >nul 2>&1
if errorlevel 1 fltmc >nul 2>&1
if errorlevel 1 goto :noadmin

:checkfl
tasklist /FI "IMAGENAME eq FL64.exe" 2>nul | find /I "FL64.exe" >nul
if not errorlevel 1 (
  echo.
  echo    FL Studio esta abierto. Cierralo por completo y presiona una tecla...
  pause >nul
  goto :checkfl
)

set "SRC=%~dp0IRK Riser.vst3"
if not exist "%SRC%\Contents\x86_64-win\IRK Riser.vst3" set "SRC=%~dp0..\IRK Riser.vst3"
if not exist "%SRC%\Contents\x86_64-win\IRK Riser.vst3" goto :nosrc
set "DEST=%CommonProgramFiles%\VST3\IRK Riser.vst3"

echo.
echo    [1/3] Preparando...
if not exist "%CommonProgramFiles%\VST3" mkdir "%CommonProgramFiles%\VST3"
if exist "%DEST%" (
  echo    [2/3] Reemplazando la version anterior ^(no se duplica^)...
  rmdir /S /Q "%DEST%"
) else (
  echo    [2/3] Primera instalacion...
)
if exist "%DEST%" goto :inuse
echo    [3/3] Copiando IRK Riser...
xcopy "%SRC%" "%DEST%\" /E /I /Y /Q >nul
if not exist "%DEST%\Contents\x86_64-win\IRK Riser.vst3" goto :fail

cls
echo.
echo. ษออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออป
echo. บ                                                                            บ
echo. บ                 **  I N S T A L A C I O N   L I S T A  **                  บ
echo. บ                  IRK Riser quedo instalado correctamente.                  บ
echo. บ                                                                            บ
echo. ศออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออผ
echo.
echo. ษออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออป
echo. บ                                                                            บ
echo. บ       ESCANEA LOS PLUGINS EN FL STUDIO  para que aparezca IRK Riser        บ
echo. บ                                                                            บ
echo. บ   1. Abre FL Studio.                                                       บ
echo. บ   2. Arriba a la IZQUIERDA:  OPTIONS  ^>  MANAGE PLUGINS                    บ
echo. บ   3. Pulsa  "Find installed plugins"  ^(escanear^) y espera.                 บ
echo. บ   4. Busca "IRK Riser" y arrastralo a un slot de efecto del Mixer.         บ
echo. บ                                                                            บ
echo. บ                  IRK.STUDIOS  -  RISERS Y STUTTERS DE VOZ                  บ
echo. บ                                                                            บ
echo. ศออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออออผ
echo.
echo    Presiona cualquier tecla para cerrar...
pause >nul
exit /b 0

:noadmin
cls
echo.
echo    FALTA EL PERMISO DE ADMINISTRADOR.
echo.
echo    1. Cierra esta ventana.
echo    2. Haz clic DERECHO sobre este instalador ^(el archivo "Instalador"^).
echo    3. Elige "Ejecutar como administrador".
echo.
echo    Presiona cualquier tecla para salir...
pause >nul
exit /b 1

:nosrc
echo.
echo    No encuentro la carpeta "IRK Riser.vst3".
echo    Deja este instalador junto a la carpeta "IRK Riser.vst3" y vuelve a abrirlo.
echo    ^(Descomprime todo el zip primero: no lo abras desde dentro del zip.^)
echo.
echo    Presiona cualquier tecla para salir...
pause >nul
exit /b 1

:inuse
echo.
echo    No se pudo reemplazar la version anterior porque esta en uso.
echo    Cierra FL Studio por completo y vuelve a abrir el instalador.
echo.
echo    Presiona cualquier tecla para salir...
pause >nul
exit /b 1

:fail
echo.
echo    La copia fallo. Puedes instalar a mano: copia la carpeta "IRK Riser.vst3" a
echo    C:\Program Files\Common Files\VST3\  ^(mira el LEEME^).
echo.
echo    Presiona cualquier tecla para salir...
pause >nul
exit /b 1
