@echo off
chcp 65001 >nul
setlocal
cd /d "%~dp0serveur"

echo === Compilation du serveur C ===
gcc -std=c11 -O2 -Wall -Wextra serveur_ti.c -o serveur_ti.exe -lws2_32 -lm
if errorlevel 1 (
  echo.
  echo La compilation a echoue. gcc ^(MinGW-w64^) est-il installe et dans le PATH ?
  pause
  exit /b 1
)

rem Lance depuis E: (ext4), l'exe ne peut pas creer de socket : on
rem l'execute depuis une copie sur C:, dossier de travail = serveur\.
set "SRV=%LOCALAPPDATA%\TraitementImage"
if not exist "%SRV%" mkdir "%SRV%"
copy /y serveur_ti.exe "%SRV%\serveur_ti.exe" >nul

echo === Serveur C sur http://127.0.0.1:8080  (Ctrl+C pour l'arreter) ===
"%SRV%\serveur_ti.exe"
pause
