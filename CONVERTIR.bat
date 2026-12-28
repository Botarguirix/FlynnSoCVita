@echo off
rem Doble clic: genera el VPK y los datos desde TU copia de Steam. Tambien se puede arrastrar encima la carpeta del juego.
chcp 65001 >nul
cd /d "%~dp0"
wsl.exe -e bash -c "exit 0" >nul 2>&1
if errorlevel 1 (
  echo Falta WSL con Ubuntu. Abre PowerShell como administrador, escribe:  wsl --install -d Ubuntu
  echo Reinicia, crea tu usuario de Ubuntu y vuelve a abrir este archivo.
  pause
  exit /b 1
)
wsl.exe -e bash tools/convertir.sh "%~1"
echo.
pause
