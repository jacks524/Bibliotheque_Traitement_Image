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
rem Lance depuis E: (ext4), l'exe ne peut pas creer de socket
rem ("Impossible de creer la socket") : on l'execute depuis une copie sur C:.
rem Le dossier de travail reste serveur\ (pour servir ..\frontend\dist).
set "SRV=%LOCALAPPDATA%\TraitementImage"
if not exist "%SRV%" mkdir "%SRV%"
copy /y serveur_ti.exe "%SRV%\serveur_ti.exe" >nul
start "Serveur C - traitement d'images" /D "%~dp0serveur" "%SRV%\serveur_ti.exe"
popd

rem Le disque E: (ext4 via un pilote tiers) ne supporte pas les milliers de
rem petits fichiers de node_modules : npm y echoue (TAR_ENTRY_ERROR, EBADF).
rem On travaille donc sur une copie du front sur le disque C: (NTFS).
rem Les sources restent dans frontend\ : la copie est mise a jour a chaque
rem lancement (node_modules et dist ne sont jamais copies ni effaces).
set "FRONT=%LOCALAPPDATA%\TraitementImage\frontend"
echo === Copie du front vers %FRONT% ===
robocopy "%~dp0frontend" "%FRONT%" /MIR /XD node_modules dist /NFL /NDL /NJH /NJS /NP >nul
if errorlevel 8 (
  echo La copie du front a echoue.
  pause
  exit /b 1
)

echo === Lancement du front React ===
pushd "%FRONT%"
if not exist node_modules\.bin\vite.cmd (
  echo Installation des dependances npm ^(premiere fois seulement^)...
  call npm install
  if errorlevel 1 (
    echo npm install a echoue.
    popd
    pause
    exit /b 1
  )
)
start "" http://localhost:5173
call npm run dev
popd
