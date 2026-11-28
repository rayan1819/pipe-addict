# Dossier de conception — Pipe-Addict : le bon tuyau

Projet C ING3 2026-2027, groupe DU01. Équipe : Rayan BARAKET, Rayan IDRISSI, Hugo LAVAL, Amine HAJI.
Référence : sujet *Pipe-Addict : le bon Tuyau*, F. Ravaut et J.-P. Segado.

## 1. Besoin

Construire, en temps limité, un chemin continu de tuyaux entre une entrée (bord gauche) et une sortie (bord droit) tirées au hasard, sur un damier dont toutes les cases sont masquées au départ. Le joueur révèle une case par un premier clic, puis l'échange avec la case « swap » (réserve) par un second clic. Le fluide part 5 secondes après le début et avance seul.

**Exigences fonctionnelles** : damier masqué ; 6 types de tuyau et 2 malus (décharge, bombe) tirés aléatoirement ; réserve toujours visible contenant un tuyau ; malus non échangeables ; écoulement autonome à vitesse constante ; décharge (passage tout droit et accélération) ; bombe (arrêt, remasquage des cases sèches sans mélange, reprise après 5 s tout droit) ; défaite sur cul-de-sac ou bord ; victoire à la sortie ; boutons **Nouveau**, **Refaire** et **Terminer**.

**Exigences non fonctionnelles** : langage C, librairie graphique au choix, programme modulaire et lisible, comportement indépendant du nombre d'images par seconde, fichiers ouverts en chemin relatif, exécution sur nos PC Windows.

## 2. Hypothèses retenues sur les ambiguïtés du sujet

| # | Ambiguïté | Choix | Justification |
|---|---|---|---|
| 1 | Page 2 : « les malus ont un effet immédiat » ; page 4 : « cliquer dessus n'a aucun impact » | Le malus agit au passage du fluide | La description détaillée (p. 4) est la plus précise |
| 2 | Le fluide atteint une case encore cachée | La case est révélée automatiquement et sa pièce est appliquée | Le sujet ne dit pas que le masquage bloque le fluide |
| 3 | Échange d'une case déjà remplie | Interdit : les cases traversées sont verrouillées | Le sujet parle de cases « bloquées par le fluide » (bombe) |
| 4 | Échange entre deux tuyaux identiques | Ignoré, le compteur ne bouge pas | Aucun effet visible pour le joueur |
| 5 | Intensité de l'accélération | Durée par case × 0,72 à chaque décharge, plancher 0,55 s | Accélération nette mais jeu encore jouable |
| 6 | Fluide qui revient sur une case déjà remplie | Défaite « boucle » | C'est une rupture de la logique du tuyau |
| 7 | Taille du damier et nombre de malus | Trois niveaux (voir §4) | « Le nombre de malus varie selon la difficulté » |
| 8 | Rotation des pièces | Aucune : les 6 orientations sont 6 pièces distinctes | Le sujet ne parle que de swap |
| 9 | Grille tirée sans solution | Chaque grille est vérifiée avant affichage (§5.1) | Évite une partie impossible dès le départ |
| 10 | « Terminer » | Accepté seulement si le chemin actuel mène à la sortie | Le sujet le présente pour un chemin déjà gagnant |

## 3. Architecture

| Module | Rôle | Dépend de |
|---|---|---|
| `game.h / game.c` | Données et règles : génération, clics, écoulement, malus, Terminer | bibliothèque standard uniquement |
| `story.h / story.c` | Tutoriel, campagne de 3 quartiers, conseils, bilan de défaite | `game` |
| `visuals.h / visuals.c` | Dessin : décor, tuyaux, grille, boutons, personnages | raylib, `game`, `story` |
| `main.c` | Fenêtre, boucle événementielle, écrans, profil | tous |
| `tests/` | Tests automatiques du moteur et de la progression, sans fenêtre | `game`, `story` |

La logique de jeu ne connaît pas raylib : elle se teste seule et on pourrait changer de librairie graphique sans la toucher.

**Choix de raylib 5.5** : API C simple, gestion de la fenêtre, des événements, du temps (`GetFrameTime`), des images et des polices dans une seule bibliothèque, licence zlib, fournie compilée dans `vendor/`. Allegro aurait aussi convenu, mais raylib demandait moins de configuration sous Windows.

### Structures de données (`game.h`)

- `Piece` (énumération) : `PIPE_H, PIPE_V, PIPE_NE, PIPE_ES, PIPE_SW, PIPE_WN, SHOCK, BOMB`.
- `Direction` : `NORTH, EAST, SOUTH, WEST`. Chaque pièce a un **masque de 4 bits** d'ouvertures (`game_ports`) : connecter deux cases revient à tester un bit.
- `Cell` : pièce, révélée, mouillée, direction d'entrée et de sortie du fluide.
- `Game` : grille active, disposition initiale (pour Refaire), solution témoin, réserve, entrée/sortie, position et direction du fluide, phase, minuteries, compteurs.
- Les tableaux ont une taille maximale fixe (6 × 6) : la grille est petite, et cela évite toute allocation dynamique, donc tout risque de fuite mémoire.

### Machine à états

`COUNTDOWN` (5 s) → `FLOWING` → `VICTORY` ou `DEFEAT`.
Une bombe fait passer `FLOWING` → `EXPLOSION` (5 s) → `FLOWING`.

## 4. Niveaux

| Niveau | Grille | Malus | Durée par case |
|---|---|---|---|
| Facile | 3 × 3 | 1 décharge | 7 s |
| Normal | 4 × 4 | 1 décharge, 1 bombe | 4,5 s |
| Difficile | 6 × 6 | 3 décharges, 3 bombes | 2,7 s |

Tous démarrent après 5 secondes. En facile, la réserve contient le tuyau nécessaire devant l'entrée. Les paramètres sont regroupés dans `game_difficulty` (`game.c`).

## 5. Algorithmes principaux

### 5.1 Génération vérifiée (`game_new`)

1. Tirer la ligne d'entrée. Pour chaque colonne, choisir une ligne voisine, poser les tuyaux verticaux et les coudes nécessaires, puis repartir vers la droite. La ligne finale devient la sortie.
2. Remplir les autres cases avec des tuyaux aléatoires, puis placer les malus hors du chemin.
3. Mélanger **uniquement les tuyaux** (les malus restent en place) : l'inventaire permet toujours de reconstruire le chemin.
4. **Preuve** : sur une copie, rejouer de vrais clics (`game_click`) pour reconstruire la solution via la réserve, puis simuler le fluide jusqu'à la victoire. Une grille refusée est retirée (64 essais, puis grille de secours vérifiée).

Le générateur est un xorshift 32 bits à graine explicite : une même graine redonne exactement la même grille, ce qui rend les tests reproductibles.

### 5.2 Propagation du fluide (`game_update`, `advance`)

À chaque image, `main.c` transmet le temps écoulé `dt`. `progress += dt / interval` ; quand `progress` atteint 1, `advance` fait passer le fluide à la case voisine dans la direction courante :

- sortie du damier à la ligne de sortie → victoire ;
- autre bord → défaite « bord » ;
- case déjà remplie → défaite « boucle » ;
- pièce sans ouverture du côté d'arrivée → défaite « connexion » ;
- sinon la case est remplie et verrouillée, et la nouvelle direction est l'autre ouverture du tuyau.

Le fluide progresse donc sans aucun clic (« vie autonome »), et sa vitesse ne dépend pas des FPS.

### 5.3 Malus

- **Décharge** : le fluide la traverse tout droit, `interval *= 0,72` (plancher 0,55 s).
- **Bombe** : phase `EXPLOSION`. Toutes les cases non remplies repassent face cachée sans changer de pièce. Après 5 s, le fluide repart tout droit, à l'opposé du point d'impact.

### 5.4 Boutons

- **Refaire** (`game_restart`) : recopie la disposition initiale et la réserve initiale ; les entrée/sortie sont identiques.
- **Nouveau** : nouvelle graine, donc nouvelle grille et nouvelles entrée/sortie.
- **Terminer** (`game_finish`) : simule l'écoulement complet sur une copie de la partie. Si la copie gagne, elle remplace la partie (victoire immédiate, malus compris). Sinon la partie n'est pas modifiée et un message l'indique.

## 6. Tests et validation

`./build.ps1 -Test` compile et lance `tests/test_game.c` et `tests/test_story.c` :

- 3 000 grilles (1 000 par niveau) : taille, nombre de malus, cases masquées, inventaire, reconstruction par échanges puis victoire ;
- échange, échange identique refusé, malus non échangeable, clic hors grille ;
- départ après exactement 5 s ; défaite sur mauvaise connexion et sur bord ;
- décharge : accélération et passage tout droit ;
- bombe dans les 4 directions : remasquage sans mélange, pause stricte de 5 s, reprise en face ;
- Refaire : retour exact à la disposition initiale ;
- Terminer : victoire instantanée, refus sur cul-de-sac sans modifier la partie, traversée d'une bombe et d'une décharge, inactif après la fin ;
- contrôles négatifs sur des grilles volontairement corrompues ;
- tutoriel, déblocage des quartiers et diagnostic des défaites.

Les tests ont aussi été compilés avec AddressSanitizer et UndefinedBehaviorSanitizer : aucune erreur mémoire ni comportement indéfini détecté.

## 7. Limites et améliorations possibles

- La fonction `main` reste longue : l'affichage de chaque écran pourrait être découpé en sous-fonctions.
- Pas de son.
- La preuve de génération garantit une solution depuis le départ, pas qu'un état intermédiaire (après verrouillage par le fluide) reste rattrapable.
- Le profil (`profile.txt`) est un simple fichier texte local.
