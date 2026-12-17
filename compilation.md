## Programme de test

gcc -std=c11 -Wall -Wextra test_traitement_image.c -o test -lm
./test

## Serveur C de l'application web

Windows (MinGW) :
cd serveur
gcc -std=c11 -O2 -Wall -Wextra serveur_ti.c -o serveur_ti.exe -lws2_32 -lm
serveur_ti.exe

Linux / macOS :
cd serveur
gcc -std=c11 -O2 -Wall -Wextra serveur_ti.c -o serveur_ti -lm
./serveur_ti

## Front React

cd frontend
npm install
npm run dev        -> http://localhost:5173

Ou simplement : double-cliquer sur lancer.bat (Windows).
