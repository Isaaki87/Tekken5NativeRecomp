@echo off
rem SPDX-License-Identifier: Apache-2.0
rem Tekken 5 Native Recomp v0.1.0 Private RC: automatic check, about 15 minutes. Drop your disc image on this file, or type its path.
setlocal
cd /d "%~dp0"
set "ISO=%~1"
if "%ISO%"=="" set /p "ISO=Ruta de la ISO de Tekken 5 (tu copia): "
set "ISO=%ISO:"=%"
if not exist "%ISO%" (
  echo No existe: %ISO%
  pause
  exit /b 1
)
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0probar_rc.ps1" -Iso "%ISO%" %2 %3 %4
echo.
echo Terminado. Devuelve la carpeta "resultados-rc-..." que hay junto a este archivo.
pause
