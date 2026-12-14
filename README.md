<div align="center">

<img src="assets/banner.svg" alt="SAE Game of Life — Automate cellulaire de Conway en C11 et ncurses" width="100%">

<br><br>

<a href="https://github.com/CodeByHaamza/sae-game-of-life/actions/workflows/ci.yml">
  <img src="https://img.shields.io/github/actions/workflow/status/CodeByHaamza/sae-game-of-life/ci.yml?branch=main&style=for-the-badge&label=CI&labelColor=0f172a&color=22c55e" alt="CI">
</a>
<img src="https://img.shields.io/badge/C-ISO%20C11-3b82f6?style=for-the-badge&labelColor=0f172a" alt="C11">
<img src="https://img.shields.io/badge/UI-ncurses-22d3ee?style=for-the-badge&labelColor=0f172a" alt="ncurses">
<img src="https://img.shields.io/badge/Docker-ready-0ea5e9?style=for-the-badge&labelColor=0f172a&logo=docker&logoColor=white" alt="Docker">
<img src="https://img.shields.io/badge/Licence-MIT-a78bfa?style=for-the-badge&labelColor=0f172a" alt="MIT">

### L'automate cellulaire de John Conway (B3/S23) en C11 pur et ncurses, né en BUT 1 Informatique et entièrement refactoré.

</div>

---

## Aperçu animé

<div align="center">
  <img src="assets/simulation-preview.svg" alt="Aperçu animé du Canon de planeurs de Gosper" width="100%">
</div>

---

## Fonctionnalités

- **Moteur C11 isolé de l'affichage** (`src/engine.c`) : règles B3/S23 strictes, double-buffer propre, comptage de population, reproductible en tests unitaires et en mode `--headless`.
- **Deux topologies de grille** : bords fixes ou grille torique (`b` en direct ou `--toroidal` en CLI).
- **Bibliothèque de motifs & chargeur de fichiers** (`patterns/`) :
  - Grille aléatoire (densité 25 %)
  - **Canon de planeurs de Gosper** (36 cellules initiales)
  - **Planeur**, **Pulsar** (période 3), **Pentadecathlon** (période 15), **R-Pentomino**
  - Chargement sécurisé de fichiers `.cells` / `Motif.txt` avec centrage automatique dans la grille
- **Interface terminal `ncurses` réactive** (`src/ui.c`) : bannière animée en couleur, panneau latéral de statistiques en direct, mode **édition en pause** (flèches + `Entrée` pour poser/effacer des cellules), `r` pour réinitialiser, `c` pour vider.
- **Mode CLI headless** : exécute `N` générations sans terminal interactif (`--headless 30 --pattern patterns/gosper_glider_gun.cells`).

---

## Architecture

```text
sae-game-of-life/
├── .github/workflows/ci.yml   # Compilation stricte (-Werror), tests unitaires, smoke CLI & build Docker
├── assets/                    # Bannières et aperçus SVG animés
├── include/game_of_life.h     # API publique documentée (moteur + TUI)
├── patterns/                  # Motifs prêts à charger (.cells)
│   ├── glider.cells
│   ├── gosper_glider_gun.cells
│   ├── pentadecathlon.cells
│   ├── pulsar.cells
│   └── r_pentomino.cells
├── src/
│   ├── engine.c               # Simulation pure (aucune dépendance ncurses)
│   ├── ui.c                   # Machine à états & rendu terminal ncurses
│   └── main.c                 # Point d'entrée et parsing des options CLI
├── tests/test_engine.c        # 6 tests unitaires C (oscillateurs, planeur, tore, Gosper, fichier)
├── Dockerfile                 # Image multi-stage Debian slim + ncurses
├── Makefile                   # Targets all, test, run, clean (-std=c11 -Wall -Wextra -Werror)
└── Motif.txt                  # Motif historique conservé pour compatibilité
```

---

## Démarrage rapide

### Avec Docker (zéro installation locale)

```bash
docker build -t sae-game-of-life .
docker run -it --rm sae-game-of-life
```

### En local (Linux / macOS / WSL)

Prérequis : `gcc`, `make` et les en-têtes `ncurses` (`libncurses-dev` sous Debian/Ubuntu).

```bash
make all
make test
./bin/game_of_life
```

Exemples en ligne de commande :

```bash
./bin/game_of_life --pattern patterns/pulsar.cells --toroidal
./bin/game_of_life --headless 30 --pattern patterns/gosper_glider_gun.cells
```

---

## Contrôles en simulation

| Touche | Action |
|---|---|
| `a` ou `Espace` | Basculer entre mode **Auto** et **Pause** |
| `s` | Avancer d'une génération (**Step**) |
| `z` / `e` (ou `+` / `-`) | Accélérer / ralentir (20 ms à 1600 ms) |
| `b` | Basculer les bords (**Fixes** ↔ **Torique**) |
| `r` | Réinitialiser au motif de départ |
| `c` | Vider la grille (passe en pause) |
| `Flèches` + `Entrée` | Déplacer le curseur et basculer une cellule *(en pause)* |
| `q` | Retourner au menu principal |

---

## Contexte académique

Projet initialement réalisé en **BUT 1 Informatique — IUT Nice Côte d'Azur** (Université Côte d'Azur), remis au propre pour corriger la gestion mémoire/fenêtres `ncurses`, éliminer la boucle récursive menu ↔ jeu, séparer le moteur testable de l'interface et ajouter une suite de tests unitaires, un `Dockerfile` et une CI GitHub Actions.
