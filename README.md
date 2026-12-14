<div align="center">

<img src="assets/banner.svg" alt="SAE Game of Life — Automate cellulaire de Conway en C11 et ncurses" width="100%">

<br><br>

<a href="https://univ-cotedazur.fr" target="_blank">
  <img src="assets/logo-UCA.webp" alt="Université Côte d'Azur" height="48">
</a>
&nbsp;&nbsp;&nbsp;&nbsp;
<a href="https://iut.univ-cotedazur.fr" target="_blank">
  <img src="assets/IUT.webp" alt="IUT Nice Côte d'Azur" height="48">
</a>

<br>

<sub><i>Projet d'année de <b>BUT 1 Informatique</b> — IUT Nice Côte d'Azur · Université Côte d'Azur</i></sub>

<br><br>

<a href="https://github.com/CodeByHaamza/sae-game-of-life/actions/workflows/ci.yml">
  <img src="https://img.shields.io/github/actions/workflow/status/CodeByHaamza/sae-game-of-life/ci.yml?branch=main&style=for-the-badge&label=CI%20%2B%20ASan&labelColor=0f172a&color=22c55e" alt="CI">
</a>
<img src="https://img.shields.io/badge/C-ISO%20C11-3b82f6?style=for-the-badge&labelColor=0f172a" alt="C11">
<img src="https://img.shields.io/badge/UI-ncurses%20%2B%20souris-22d3ee?style=for-the-badge&labelColor=0f172a" alt="ncurses">
<img src="https://img.shields.io/badge/Docker-ready-0ea5e9?style=for-the-badge&labelColor=0f172a&logo=docker&logoColor=white" alt="Docker">
<img src="https://img.shields.io/badge/Licence-MIT-a78bfa?style=for-the-badge&labelColor=0f172a" alt="MIT">

<br><br>

<table>
  <tr>
    <td align="center"><b>7</b><br><sub>tests unitaires C</sub></td>
    <td align="center"><b>ASan + UBSan</b><br><sub>0 fuite / UB</sub></td>
    <td align="center"><b>5</b><br><sub>motifs intégrés</sub></td>
    <td align="center"><b>2</b><br><sub>topologies (fixe / tore)</sub></td>
    <td align="center"><b>CLI + TUI</b><br><sub>ncurses &amp; headless</sub></td>
  </tr>
</table>

</div>

---

## Aperçus animés (simulation B3/S23 réelle)

<div align="center">
  <img src="assets/simulation-preview.svg" alt="Aperçu animé du Canon de planeurs de Gosper dans le terminal ncurses" width="100%">
  <br><br>
  <img src="assets/patterns-carousel.svg" alt="Carrousel animé des motifs Pulsar, Pentadecathlon et R-Pentomino" width="100%">
</div>

---

## Fonctionnalités

- **Moteur C11 pur isolé de l'UI** (`src/engine.c`) : règles de Conway B3/S23, double-buffering, comptage de population, détection d'extinction et d'état stable (`grid_equals`).
- **Deux topologies** : bords fixes ou grille torique (`b` en direct ou `--toroidal` en CLI).
- **Bibliothèque de motifs & chargeur `.cells`** (`patterns/`) : grille aléatoire (25 %), **Canon de planeurs de Gosper**, **Planeur**, **Pulsar**, **Pentadecathlon**, **R-Pentomino** et `Motif.txt`.
- **Interface terminal `ncurses` interactive** (`src/ui.c`) : bannière animée, statistiques en direct, **édition clavier (flèches + `Entrée`) et souris (clic en pause)**, gestion du redimensionnement (`KEY_RESIZE`).
- **Mode CLI headless** : exécute `N` générations sans terminal interactif (`--headless 30 --pattern patterns/gosper_glider_gun.cells`).

---

## Démarrage rapide

### Avec Docker

```bash
docker build -t sae-game-of-life .
docker run -it --rm sae-game-of-life
```

### En local (Linux / macOS / WSL)

```bash
make all
make test
make asan    # Vérification AddressSanitizer + UBSan
./bin/game_of_life
```

Exemples CLI :

```bash
./bin/game_of_life --pattern patterns/pulsar.cells --toroidal
./bin/game_of_life --headless 30 --pattern patterns/gosper_glider_gun.cells
```

---

## Contrôles en simulation

| Touche / Action | Effet |
|---|---|
| `a` ou `Espace` | Basculer **Auto** / **Pause** |
| `s` | Avancer d'une génération (**Step**) |
| `z` / `e` (ou `+` / `-`) | Accélérer / ralentir (20 ms à 1600 ms) |
| `b` | Basculer bords **Fixes** ↔ **Torique** |
| `r` / `c` | Réinitialiser au motif initial / vider la grille |
| `Flèches` + `Entrée` ou **Clic** | Éditer les cellules *(en pause)* |
| `q` | Retourner au menu principal |

---

## Contexte académique

Ce dépôt est un **projet d'année de BUT 1 Informatique** réalisé à l'**IUT Nice Côte d'Azur** (Université Côte d'Azur), remis au propre pour corriger la gestion mémoire/fenêtres `ncurses`, isoler la logique testable, ajouter les sanitizers C (`ASan`/`UBSan`), `cppcheck`, Docker et l'intégration continue.
