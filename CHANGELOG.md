# Changelog

## [2.0.0] - 2026-12-22
### Ajouté
- Le monde prend tout le terminal : deux cellules par caractère, une couleur par âge, et il suit la fenêtre quand elle change de taille.
- Un menu avec un aperçu vivant de chaque motif. Déposer un fichier dans `patterns/` suffit pour l'y ajouter.
- Le programme reconnaît les motifs qui se répètent et affiche leur période, jusqu'à 120 générations.
- Lecture du format `.rle`, celui des bibliothèques de motifs en ligne. Trois nouveaux motifs : gland, irréductible, vaisseau léger.
- Courbe de population, soupe au hasard (`g`), et options `--size`, `--density`, `--seed`.
- Des tests qui jouent dans un vrai pseudo-terminal : touches, souris, redimensionnement, interruption.

### Corrigé
- Une touche pouvait attendre 1,6 seconde quand la simulation était lente. Elle répond maintenant tout de suite.
- `r` remettait aussi les bords à leur réglage d'origine.
- `--headless abc` était accepté comme `0`, et un dossier s'ouvrait comme un motif vide.
- Une ligne de plus de 512 caractères était coupée en deux dans un fichier de motif.
- Les motifs n'étaient trouvés que depuis le dossier du projet.
- Réduire la fenêtre abîmait l'affichage. En dessous de 64 × 20, le programme demande de l'agrandir.

### Modifié
- Le programme s'appelle `life` et s'installe avec `make install`. Les motifs ne sont plus recopiés dans le code.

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
