# Changelog

## [1.1.0] - 2026-12-14
### Ajouté
- Édition des cellules à la souris dans le terminal (`mousemask`) et gestion du redimensionnement (`KEY_RESIZE`).
- Détection automatique d'état stable (*still life*) et d'extinction (`population == 0`) dans le panneau d'information.
- Test unitaire `test_grid_equals_and_steady_state` + cibles `make asan` (AddressSanitizer/UBSan) et `make lint` (`cppcheck`).
- Carrousel SVG animé (`patterns-carousel.svg`) et cartouche académique IUT Nice Côte d'Azur.

## [1.0.0] - 2026-12-14
### Remise au propre depuis l'archive BUT 1 (2024)
- Séparation complète moteur C11 (`src/engine.c`) / interface `ncurses` (`src/ui.c`).
- Suppression du double `initscr()`, de la récursion menu ↔ jeu et de la fuite `nodelay`.
- Ajout des modes Canon de Gosper, Pulsar, Pentadecathlon, R-Pentomino, chargeur `.cells`, mode `--headless`, `Makefile`, `Dockerfile` et CI GitHub Actions.
