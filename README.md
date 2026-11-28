# Pipe-Addict : le bon tuyau — Neon Circuit

Projet C ING3 2026-2027 (groupe DU01), sujet de F. Ravaut et J.-P. Segado.
Équipe : **Rayan BARAKET, Rayan IDRISSI, Hugo LAVAL, Amine HAJI**.

Jeu en **C11** avec la librairie graphique **raylib 5.5**. Il faut relier l'entrée (à gauche) à la sortie (à droite) avant que le fluide n'arrive dans un cul-de-sac.

## Lancer le jeu

Double-cliquer sur **`Lancer.cmd`**. Il lance `bin/PipeAddict.exe` depuis la racine du projet, pour que les images et les polices soient trouvées. Si l'exécutable n'existe pas, il est d'abord compilé.

## Compiler

Dans PowerShell, à la racine du projet :

```powershell
./build.ps1          # compile bin/PipeAddict.exe
./build.ps1 -Run     # compile puis lance le jeu
./build.ps1 -Test    # compile et lance les tests, puis compile le jeu
```

Le script utilise `C:/msys64/ucrt64/bin/gcc.exe` s'il existe, sinon le `gcc` du PATH, ou la variable `PIPE_CC`. raylib, GLFW et la DLL sont fournis dans `vendor/` : aucun téléchargement n'est nécessaire.
Sous VS Code : `Ctrl+Maj+B` compile ; les tâches « jouer » et « tester » sont dans le menu Terminal.

## Règles et commandes

| Action | Commande |
|---|---|
| Révéler une case | Premier clic gauche |
| Échanger avec la réserve | Clic gauche sur un tuyau déjà révélé |
| Refaire (même disposition, mêmes entrée/sortie) | Bouton **Refaire** ou `R` |
| Nouvelle partie (nouveau tirage) | Bouton **Nouveau** ou `N` |
| Terminer l'écoulement si le chemin est complet | Bouton **Terminer** ou `T` |
| Briefing / pause | `F1` |
| Mouvements réduits | `M` |
| Retour au menu | `Échap` |
| Capture d'écran | `F12` (enregistrée dans `bin/capture.png`) |

- Toutes les cases sont masquées au départ. La réserve contient toujours un tuyau.
- Le fluide part après **5 secondes** et avance seul. Les cases traversées sont verrouillées.
- **Décharge** : le fluide la traverse tout droit et accélère.
- **Bombe** : le fluide s'arrête, les cases non remplies redeviennent cachées sans être mélangées, puis le fluide repart tout droit après 5 secondes.
- Les malus ne sont pas échangeables et les pièces ne tournent pas.
- Défaite : rupture de tuyau, bord du damier ou boucle. Victoire : sortie atteinte.

## Niveaux

| Niveau | Grille | Malus | Durée par case |
|---|---|---|---|
| Facile | 3 × 3 | 1 décharge | 7 s |
| Normal | 4 × 4 | 1 décharge, 1 bombe | 4,5 s |
| Difficile | 6 × 6 | 3 décharges, 3 bombes | 2,7 s |

Chaque grille est vérifiée avant affichage : on prouve qu'elle peut être résolue par échanges depuis sa disposition de départ.

## Fonctionnalités en plus du sujet

- Tutoriel guidé et campagne de trois quartiers à reconnecter.
- Après une défaite : bilan indiquant la case fautive et guide « Expliquer les échanges » pas à pas.
- Démo du circuit, profil local (pseudo, victoires, défaites, meilleur temps), mode mouvements réduits, fenêtre redimensionnable.
- Décor animé (pluie, néons, trafic) et personnages donnant des conseils au survol.

## Organisation du projet

| Chemin | Contenu |
|---|---|
| `src/game.h`, `src/game.c` | Moteur : données, génération, règles, écoulement (sans dépendance graphique) |
| `src/story.h`, `src/story.c` | Tutoriel, campagne, conseils, bilan de défaite |
| `src/visuals.h`, `src/visuals.c` | Affichage raylib |
| `src/main.c` | Fenêtre, boucle événementielle, écrans, profil |
| `tests/` | Tests automatiques sans fenêtre |
| `docs/CONCEPTION.md` | Analyse, hypothèses, architecture, algorithmes, tests |
| `docs/SOURCES.md` | Sources et déclaration de l'utilisation de l'IA |
| `assets/` | Images, polices, shaders |
| `vendor/` | raylib, GLFW et leurs licences |

Le fichier `profile.txt` est créé au premier lancement, à côté de `Lancer.cmd` (chemin relatif).

## Sources et IA

L’équipe estime que 33 % du travail sur l’ensemble du projet a été réalisé avec l’aide de l’intelligence artificielle. Voir `docs/SOURCES.md` et l'en-tête de chaque fichier `.c`.
