# Sources et utilisation de l'IA

Projet C ING3 2026-2027, groupe DU01. Équipe : Rayan BARAKET, Rayan IDRISSI, Hugo LAVAL, Amine HAJI.

## Cahier des charges et cours

- F. Ravaut et J.-P. Segado, **Pipe-Addict : le bon Tuyau**, projet informatique en langage C avec librairie graphique, 2026-2027.
- Consignes des livrables, page BoostCamp du module « Algo et Prog Structurée en C ING3 ».

## Documentation et outils

- raylib 5.5 : https://github.com/raysan5/raylib et https://www.raylib.com/cheatsheet/cheatsheet.html (fenêtre, événements, temps, textures, polices, shaders).
- GLFW 3 : https://www.glfw.org/ (utilisé par raylib, DLL fournie à côté de l'exécutable).
- GCC (MinGW-w64 / MSYS2), norme C11. Licences des bibliothèques dans `vendor/LICENSES.txt`.
- Polices Consolas et Bahnschrift (Microsoft, installées avec Windows), utilisées dans le cadre de ce projet scolaire non distribué.

## Part de l’IA dans le projet

L’équipe estime que 33 % du travail sur l’ensemble du projet a été réalisé avec l’aide de l’intelligence artificielle. Cette estimation porte sur le projet dans son ensemble. Les contributions documentées ci-dessous précisent les usages par outil.

## Utilisation de l’IA pour le code

| Outil | Versions concernées | Usages documentés |
|---|---|---|
| OpenAI Codex | 0.1 à 0.6.1 | architecture, moteur, affichage et tests |
| Claude (Anthropic) | version 1.0 | bouton Terminer et ses tests, mise en forme du code, mise à jour de la documentation |

Exemples de prompts (Codex) :

- « Programmer en C les règles de Pipe-Addict, avec génération soluble, échanges, fluide et deux malus. »
- « Construire un jeu C/raylib dans VS Code avec une ville animée, des personnages et des conseils au survol. »
- « Vérifier les échanges, le délai initial, les bombes, les décharges et la restauration exacte de la partie. »

Exemples de prompts (Claude, version 1.0) :

- « Ajouter un bouton TERMINER qui achève instantanément l'écoulement si le chemin actuel mène à la sortie, sans modifier la partie sinon, avec des tests. »
- « Reformater le code C pour une instruction par ligne et mettre la documentation de conception en cohérence avec le code. »

Le code produit avec l'IA a été vérifié par les tests automatiques (`./build.ps1 -Test`).

## IA pour les images

Images créées avec l'outil intégré **ImageGen d'OpenAI**, puis copiées dans le projet. Les tuyaux et l'interface sont dessinés par le code C.

### `assets/art/city.png`

Prompt final :

> Use case: stylized-concept. Asset: 16:9 full screen background for a real C puzzle game inspired by Cyberpunk Edgerunners. Create a gorgeous detailed ANIME cel shaded panoramic view from a rooftop in a futuristic night city in heavy rain. Saturated electric yellow, cyan, pink neon, black navy architecture. Dense skyscrapers and billboards on LEFT and RIGHT, holographic Japanese signage, glowing windows, pedestrian bridges, distant sky traffic. Foreground rooftop railings at extreme lower edges, a dark rooftop floor at bottom. Center 45 percent of image deliberately quiet, deep dark blue fog with distant faint skyline, suitable for overlaying a game board. Left bottom quarter and right bottom quarter leave space for character sprites. Cinematic atmospheric depth and controlled bloom, crisp professional anime background painting like Cyberpunk Edgerunners, no people, no UI, no grid, no game title, no watermark. Landscape 16:9.

### `assets/art/crew.png`

Prompt final :

> Use case: stylized-concept. Asset: transparent game character sprite atlas. Draw the recognizable Cyberpunk Edgerunners anime characters LUCY, DAVID MARTINEZ, and REBECCA as polished full body anime sprites on a transparent background, no backdrop, no text. STRICT atlas composition: THREE equal width columns and TWO equal height rows, six separate non touching sprites, identical scale and baseline inside each cell, ample transparent padding on every side. Column 1 LUCY white asymmetric bob hair with pastel pink and lavender tips, black cropped netrunner outfit and white jacket, slim adult woman. Column 2 DAVID short dark undercut hair, yellow oversized paramedic jacket, black shirt, gray pants, adult man. Column 3 REBECCA petite adult woman mint green twin tail hair, pink eyes, black outfit and oversized dark jacket with pink details, no weapon. Top row: relaxed neutral pose facing slightly inward. Bottom row: SAME CHARACTERS same scale same feet placement but a small talking gesture, one hand raised, mouth slightly open. Full body head to shoes in EVERY cell. Clean authentic anime cel shading, strong silhouette, subtle cyan rim light from right and warm yellow rim light from left, richly drawn, suitable for layered 2D game. Keep all six cells separated with transparent gutters, no labels or borders. Atlas aspect ratio 3:2.


### Visuels de la version 0.2

Les cinq fichiers PNG ci-dessous ont été créés avec ImageGen d’OpenAI, puis copiés dans `assets/art/`. L’ancien atlas est conservé comme solution de secours.

- title-v2.png : logo transparent PIPE ADDICT et sous-titre NEON CIRCUIT, typographie cyberpunk anguleuse et inclinée, jaune électrique, liseré cyan et soulignement magenta. Prompt : “Create a spectacular professional videogame title logo as a TRANSPARENT PNG cutout. EXACT main text PIPE ADDICT stacked in two dynamic lines, smaller subtitle NEON CIRCUIT. Custom heavily slanted angular cyberpunk racing typography, elongated blade-like letter strokes, deliberately designed ligatures, electric yellow dominant with thin cyan rim light and a magenta underline slash.”
- tiles-v2.png : atlas de six cases métalliques, trois colonnes et deux lignes. Prompt : “Produce a perfectly aligned 3 COLUMN by 2 ROW atlas of SIX separate square tiles for a cyberpunk pipe puzzle. Ultra polished AAA cyberpunk anime painted industrial art, graphite gunmetal panel, yellow hardware markings, brushed steel with cyan inset conductive glass.” Contenu demandé : conduit horizontal, coude haut/droite, case mystère, décharge, bombe et panneau vide.
- lucy-v2.png, david-v2.png, rebecca-v2.png : une planche transparente de huit poses pour chaque personnage reconnaissable de Cyberpunk: Edgerunners. Prompt commun : “EXACT FOUR equal width COLUMNS and TWO equal height ROWS, eight full body sprites of the SAME character. All sprites SAME SCALE SAME POSITION SAME baseline inside their cells. Top row is a gentle four-frame idle breathing loop. Bottom row is a four-frame conversational loop. Keep feet fixed, no walking, no zooming, no major pose changes. Smooth small meaningful motion, consistent volume, consistent lighting.” Chaque prompt précisait le personnage, sa tenue, sa palette, la direction du regard et l’éclairage de contour cyan/jaune.

Code supplémentaire généré avec OpenAI Codex : rotation optionnelle, correction des échanges identiques, retours visuels, contrôles et interpolation des animations.

## Contributions de l’IA documentées par version

### Version 0.3

OpenAI Codex : retrait intégral de la rotation, vérification par échanges à chaque génération, contrôles négatifs et affichage de la solution de la même grille après défaite. Prompt : « Retirer la rotation pour respecter le sujet. Vérifier chaque grille générée en la reconstruisant via la réserve puis en simulant le fluide jusqu’à la victoire. »


### Version 0.4

OpenAI Codex : guide pas à pas remplaçant l’affichage instantané de la solution. Prompt : « Repartir des pièces initiales et montrer chaque échange réel avec la réserve, sans rotation ni remplacement magique du plateau. »


### Version 0.5

OpenAI Codex : niveaux Facile/Normal/Difficile, grilles actives 3 × 3 / 4 × 4 / 6 × 6, vitesses et malus progressifs, réserve adaptée à l’entrée en facile. Prompt : « Rendre le jeu beaucoup plus accessible en facile, avec une petite grille, et adapter le moteur, les tests et l’interface aux différentes tailles. »


### Version 0.6

OpenAI Codex : module story.c, tutoriel interactif, trois quartiers, sauvegarde de la progression, dialogues contextuels, shader d’illumination de la ville et bilan précis de défaite. Prompt : « Ajouter un tutoriel avec Lucy, des conseils selon la situation, trois quartiers à reconnecter, un décor qui réagit au courant et un bilan de défaite expliquant la connexion fautive. » Les illustrations existantes sont réutilisées.


### Version 0.6.1

OpenAI Codex : visibilité de l’explosion et de l’état déclenché, correction du remplissage final après défaite. Prompt : « Vérifier le passage du fluide dans une bombe, sa pause de cinq secondes et rendre ses différents états clairement visibles. »

### Version 1.0

Claude (Anthropic) : bouton **Terminer** (`game_finish`, touche `T`) et ses tests, reformatage du code (une instruction par ligne, 110 caractères maximum), en-têtes de fichiers avec l'équipe et la déclaration IA, mise à jour de `README.md`, `docs/CONCEPTION.md` et de ce fichier.
