<div align="center">

<img src="assets/banner.svg" alt="SAE Game of Life — Automate cellulaire de Conway en ISO C11 et ncurses" width="100%">

<br><br>

<a href="https://iut.univ-cotedazur.fr/" target="_blank">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/logo-iut-dark.png">
    <source media="(prefers-color-scheme: light)" srcset="assets/logo-iut-light.png">
    <img src="assets/logo-iut-light.png" alt="IUT Nice Côte d'Azur" height="58">
  </picture>
</a>
&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;
<a href="https://univ-cotedazur.fr/" target="_blank">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/logo-uca-dark.png">
    <source media="(prefers-color-scheme: light)" srcset="assets/logo-uca-light.png">
    <img src="assets/logo-uca-light.png" alt="Université Côte d'Azur" height="44">
  </picture>
</a>

<br>

<sub><i>Projet d'année de <b>BUT 1 Informatique</b> — Algorithmique &amp; Programmation Système en C · IUT Nice Côte d'Azur</i></sub>

<br><br>

<a href="https://github.com/CodeByHaamza/sae-game-of-life/actions/workflows/ci.yml">
  <img src="https://img.shields.io/github/actions/workflow/status/CodeByHaamza/sae-game-of-life/ci.yml?branch=main&style=flat-square&label=CI%20%2B%20ASan%2FUBSan&color=22c55e" alt="CI">
</a>
<img src="https://img.shields.io/badge/Norme-ISO%20C11-16a34a?style=flat-square" alt="ISO C11">
<img src="https://img.shields.io/badge/TUI-ncurses%20%2B%20souris-0ea5e9?style=flat-square" alt="ncurses">
<img src="https://img.shields.io/badge/Tests-7%20unitaires%20C-22c55e?style=flat-square" alt="Tests">
<img src="https://img.shields.io/badge/Docker-Alpine%20ready-0284c7?style=flat-square&logo=docker&logoColor=white" alt="Docker">
<img src="https://img.shields.io/badge/Licence-MIT-64748b?style=flat-square" alt="MIT">

</div>

---

## `NAME` — Automate Cellulaire de Conway (`B3/S23`)

Implémentation système en **C11** et **`ncurses`** du *Jeu de la Vie* de John Horton Conway (1970). Ce projet de **1ʳᵉ année de BUT Informatique** explore la séparation stricte entre un moteur mathématique déterministe (`src/engine.c`), un chargeur de motifs `.cells` (`patterns/`) et une interface terminal interactive gérant clavier, souris et redimensionnement dynamique (`src/ui.c`).

```text
  État d'une cellule c(i, j) à t+1 selon ses 8 voisins de Moore V(c) :
    · Vivante  (1) ──▶ survit ssi  |V(c)| ∈ {2, 3}   (règle S23)
    · Morte    (0) ──▶ naît   ssi  |V(c)| = 3        (règle B3)
    · Topologies   ──▶ Plan borné [H × W]  ou  Tore T² = (ℤ/Hℤ) × (ℤ/Wℤ)
```

---

## Simulations en direct *(rendu réel B3/S23)*

<div align="center">
  <img src="assets/simulation-preview.svg" alt="Aperçu animé du Canon de planeurs de Gosper dans le terminal ncurses" width="100%">
  <br><br>
  <img src="assets/patterns-carousel.svg" alt="Carrousel animé des motifs Pulsar, Pentadecathlon et R-Pentomino" width="100%">
</div>

---

## `SYNOPSIS` — Compilation, Tests & Exécution

```bash
# Compilation & vérification complète (GCC -Wall -Wextra -Werror + sanitizers)
make all
make test      # Exécute les 7 tests unitaires C (tests/test_engine.c)
make asan      # Compile et lance sous AddressSanitizer + UBSan (0 fuite mémoire)
make lint      # Analyse statique cppcheck
```

### Lancer en terminal interactif ou en pipeline headless

```bash
./bin/game_of_life
./bin/game_of_life --pattern patterns/pulsar.cells --toroidal
./bin/game_of_life --headless 30 --pattern patterns/gosper_glider_gun.cells
```

### Conteneur Docker minimal (`Dockerfile`)

```bash
docker build -t sae-game-of-life .
docker run -it --rm sae-game-of-life
```

---

## `COMMANDS` — Contrôles en session `ncurses`

| Raccourci | Mode | Comportement |
|---|---|---|
| `a` ou `Espace` | Simulation | Démarre ou met en pause l'horloge de générations |
| `s` | Pas-à-pas | Calcule exactement `t + 1` génération |
| `z` / `e` (`+` / `-`) | Vitesse | Fait varier le pas d'horloge entre **20 ms** et **1600 ms** |
| `b` | Topologie | Bascule en direct entre **Bords Fixes** et **Grille Torique** |
| `r` / `c` | Grille | Recharge le motif initial ou nettoie toutes les cellules |
| `Flèches` + `Entrée` / `Clic` | Édition *(Pause)* | Bascule l'état d'une cellule au clavier ou à la souris |
| `q` | Navigation | Revient au menu de sélection des motifs |

---

<details>
<summary><b>Architecture modulaire &amp; remaniement BUT 1 → Clean C11</b></summary>
<br>

- **`include/game_of_life.h` &amp; `src/engine.c`** : moteur pur sans dépendance I/O (double-buffering, comptage population, détection d'extinction et d'état stationnaire via `grid_equals`).
- **`src/ui.c`** : boucle terminal `ncurses`, capture souris (`mousemask`), gestion propre de `KEY_RESIZE`, menu interactif.
- **`src/main.c`** : parseur d'options CLI et mode `--headless <N>` scriptable pour les tests automatisés et la CI.
- **Motifs inclus (`patterns/`)** : `gosper_glider_gun.cells`, `glider.cells`, `pulsar.cells`, `pentadecathlon.cells`, `r_pentomino.cells`, `Motif.txt`.

</details>

> **Contexte académique** — Projet d'année de **BUT 1 Informatique** réalisé à l'**IUT Nice Côte d'Azur** (*Université Côte d'Azur*), re-architecturé pour isoler la logique métier testable et garantir zéro erreur mémoire sous `ASan`/`UBSan` et `cppcheck`.
