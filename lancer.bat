@echo off
chcp 65001 >nul
setlocal
cd /d "%~dp0"

echo === Compilation du serveur C ===
pushd serveur
gcc -std=c11 -O2 -Wall -Wextra serveur_ti.c -o serveur_ti.exe -lws2_32 -lm
if errorlevel 1 (
  echo.
  echo La compilation a echoue. gcc ^(MinGW-w64^) est-il installe et dans le PATH ?
  popd
  pause
  exit /b 1
)
start "Serveur C - traitement d'images" serveur_ti.exe
popd

echo === Lancement du front React ===
pushd frontend
if not exist node_modules (
  echo Installation des dependances npm...
  call npm install
)
start "" http://localhost:5173
call npm run dev
popd
