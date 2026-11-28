# Contribuer à Pipe-Addict

Règles de travail de l'équipe (Rayan BARAKET, Rayan IDRISSI, Hugo LAVAL, Amine HAJI), fixées au mi-parcours et adaptées au dépôt GitHub.

## Branches

| Branche | Rôle |
|---|---|
| `main` | Version stable : on n'y fusionne que des Pull Requests relues. Les versions sont taguées (`v1.0`, …). |
| `feature/<nom>` | Une branche par fonctionnalité, créée depuis `main`. |

## Cycle d'une fonctionnalité

1. `git switch main && git pull`, puis `git switch -c feature/<nom>`.
2. Coder, puis lancer les tests : `./build.ps1 -Test`.
3. Pousser la branche et ouvrir une Pull Request vers `main`.
4. Le binôme relit la Pull Request avant la fusion. Les tests GitHub Actions doivent être verts.

## Messages de commit

Un préfixe indique le type de changement :

| Préfixe | Usage | Exemple |
|---|---|---|
| `feat:` | nouvelle fonctionnalité | `feat: bouton Terminer` |
| `fix:` | correction de bug | `fix: remplissage après une défaite` |
| `test:` | ajout ou modification de tests | `test: bombe dans les 4 directions` |
| `docs:` | documentation | `docs: hypothèses dans CONCEPTION.md` |
| `chore:` | outillage, configuration | `chore: ajout de .editorconfig` |

## Code

- C11, compilé sans avertissement avec `-Wall -Wextra -Wpedantic`.
- `game.c` ne doit inclure aucun en-tête graphique : toutes les règles restent testables sans fenêtre.
- Chaque fichier `.c` commence par l'en-tête du projet (équipe, module, sources, part de l'IA).
- Indentation de 4 espaces, fichiers en UTF-8.
