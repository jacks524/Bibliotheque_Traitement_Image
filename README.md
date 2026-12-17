# Bibliothèque de traitement d'images — lancement du projet

Le projet a trois parties :

| Partie | Dossier | Rôle |
|---|---|---|
| Bibliothèque C | `traitement_image.h` | toutes les fonctions `ti_...` des cours (chapitres 1 à 8 + chaîne complète) |
| Serveur C (back) | `serveur/serveur_ti.c` | serveur HTTP qui appelle la bibliothèque, sur `http://127.0.0.1:8080` |
| Application React (front) | `frontend/` | interface web, sur `http://localhost:5173` |

La documentation détaillée des fonctions est dans
[README_traitement_image.md](README_traitement_image.md).

---

## 1. Prérequis (une seule fois)

- **gcc** (WinLibs, MinGW-w64) installé dans `C:\mingw64`, avec
  `C:\mingw64\bin` dans le PATH. Vérifier : `gcc --version`
- **Node.js** (avec npm). Vérifier : `node --version`

---

## 2. Lancer toute l'application (serveur + front)

Double-cliquer sur **`lancer.bat`**, ou dans un terminal :

```bat
E:\home\juns-ml-dev\Bibliotheque_Traitement_Image\lancer.bat
```

Le script :

1. compile `serveur\serveur_ti.c` ;
2. démarre le serveur C dans une fenêtre à part (port 8080) ;
3. copie `frontend\` vers `%LOCALAPPDATA%\TraitementImage\frontend` ;
4. y fait `npm install` la première fois (1 à 3 minutes) ;
5. lance `npm run dev` et ouvre le navigateur sur http://localhost:5173.

Pour arrêter : fermer la fenêtre « Serveur C » et faire `Ctrl+C` dans la
fenêtre du front.

---

## 3. Lancer seulement le serveur C (back)

Double-cliquer sur **`lancer_serveur.bat`**, ou :

```bat
E:\home\juns-ml-dev\Bibliotheque_Traitement_Image\lancer_serveur.bat
```

Il compile puis lance le serveur dans la fenêtre courante (`Ctrl+C` pour
l'arrêter). Vérifier qu'il répond :

```bat
curl http://127.0.0.1:8080/api/sante
```

Réponse attendue : `{"ok":true,"bibliotheque":"traitement_image.h"}`

### Appeler le serveur sans le front

```
POST /api/traiter?op=<operation>&largeur=<L>&hauteur=<H>&<parametres...>
Corps : L x H octets bruts (niveaux de gris, ligne par ligne)
        + une deuxième image de même taille si image_b=1
```

La réponse JSON contient l'image résultat en base64, les histogrammes, les
mesures et les résultats propres à l'algorithme (`infos`). La liste des
opérations et de leurs paramètres est dans `frontend/src/catalogue.js`.

---

## 4. Lancer seulement le front

Le serveur C doit déjà tourner (sinon l'interface affiche « serveur
injoignable »).

```bat
robocopy E:\home\juns-ml-dev\Bibliotheque_Traitement_Image\frontend "%LOCALAPPDATA%\TraitementImage\frontend" /MIR /XD node_modules dist
cd /d "%LOCALAPPDATA%\TraitementImage\frontend"
npm install
npm run dev
```

---

## 5. Compiler et lancer les tests de la bibliothèque

```bat
cd /d E:\home\juns-ml-dev\Bibliotheque_Traitement_Image
gcc -std=c11 -Wall -Wextra -O2 test_traitement_image.c -o test.exe -lm
test.exe
```

Plus de détails dans [compilation.md](compilation.md).

---

## 6. Pourquoi des copies sur C: ?

Le disque **E:** est en **ext4** (pilote tiers sous Windows). Deux choses
n'y marchent pas :

- **npm** n'arrive pas à écrire les milliers de petits fichiers de
  `node_modules` (erreurs `TAR_ENTRY_ERROR`, `EBADF`, puis blocage) ;
- **`serveur_ti.exe`** lancé depuis E: s'arrête avec
  « Impossible de creer la socket ».

Les scripts travaillent donc sur des copies dans
`%LOCALAPPDATA%\TraitementImage\`. **Les sources restent sur E:** : c'est
là qu'il faut les modifier. Les copies sont mises à jour à chaque
lancement. Une modification du front faite pendant que l'application
tourne n'est prise en compte qu'au lancement suivant.

Ne pas faire `npm install` directement dans `E:\...\frontend`. S'il reste
un dossier `frontend\node_modules` sur E:, il est inutile : il vaut mieux
le supprimer depuis Linux (`rm -rf frontend/node_modules`), car Windows
se bloque dessus.

---

## 7. Problèmes fréquents

| Symptôme | Solution |
|---|---|
| `gcc` n'est pas reconnu | ajouter `C:\mingw64\bin` au PATH puis rouvrir le terminal |
| `npm` n'est pas reconnu | réinstaller Node.js puis rouvrir le terminal |
| « Serveur C injoignable » dans l'interface | lancer `lancer_serveur.bat` et vérifier `curl http://127.0.0.1:8080/api/sante` |
| Le port 8080 ou 5173 est déjà utilisé | une ancienne instance tourne : la fermer (Gestionnaire des tâches → `serveur_ti.exe` ou `node.exe`) |
| « Impossible de creer la socket » | le serveur a été lancé depuis E: : passer par `lancer_serveur.bat` |
