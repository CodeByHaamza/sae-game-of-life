<div align="center">

<img src="assets/banner.svg" alt="Jeu de la vie : un canon à planeurs dans le terminal" width="100%">

<br>

<a href="https://iut.univ-cotedazur.fr/"><picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/logo-iut-dark.png">
  <img src="assets/logo-iut-light.png" alt="IUT Nice Côte d'Azur" height="56">
</picture></a>
&nbsp;&nbsp;&nbsp;&nbsp;
<a href="https://univ-cotedazur.fr/"><picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/logo-uca-dark.png">
  <img src="assets/logo-uca-light.png" alt="Université Côte d'Azur" height="42">
</picture></a>

<sub>Projet de <b>BUT 1 Informatique</b>, IUT Nice Côte d'Azur</sub>

<a href="https://github.com/CodeByHaamza/sae-game-of-life/actions/workflows/ci.yml"><img src="https://img.shields.io/github/actions/workflow/status/CodeByHaamza/sae-game-of-life/ci.yml?branch=main&style=for-the-badge&label=CI&labelColor=0d1117&color=4cc26b" alt="État de la CI"></a>
<img src="https://img.shields.io/badge/C11-sans_avertissement-00af87?style=for-the-badge&labelColor=0d1117&logo=c&logoColor=white" alt="C11">
<img src="https://img.shields.io/badge/ncurses-clavier_et_souris-5f9e3f?style=for-the-badge&labelColor=0d1117&logo=gnometerminal&logoColor=white" alt="ncurses">
<img src="https://img.shields.io/badge/ASan_+_UBSan-à_chaque_test-2f8f6b?style=for-the-badge&labelColor=0d1117&logo=gnu&logoColor=white" alt="ASan + UBSan">
<img src="https://img.shields.io/badge/Docker-une_commande-0d8cd5?style=for-the-badge&labelColor=0d1117&logo=docker&logoColor=white" alt="Docker">

**[Essayer](#essayer)** · **[Le programme](#le-programme)** · **[Sous le capot](#sous-le-capot)** · **[Tests](#tests)**

</div>

Le jeu de la vie de Conway, en C, dans un terminal. Une cellule naît avec trois voisines, survit avec deux ou trois, et meurt
sinon. De ces deux règles sortent des vaisseaux, des oscillateurs et des canons.

<div align="center">
<img src="assets/captures/film.webp" alt="Le menu montre un aperçu vivant de chaque motif, puis le canon de Gosper tire ses planeurs en plein écran" width="820">
<br>
<sub>Le vrai programme, dans un terminal de 110 colonnes. La couleur d'une cellule est son âge.</sub>
</div>

## Essayer

Avec [Docker](https://docs.docker.com/get-docker/) :

```bash
git clone https://github.com/CodeByHaamza/sae-game-of-life.git && cd sae-game-of-life
docker build -t life . && docker run -it --rm life
```

Sous Linux, avec gcc et ncurses (`sudo apt install gcc make libncurses-dev`) :

```bash
make run            # ou : sudo make install, puis « life » depuis n'importe où
```

## Le programme

<table>
<tr>
<td width="50%"><img src="assets/captures/menu.webp" alt="Le menu, avec le pulsar en aperçu"></td>
<td width="50%"><img src="assets/captures/canon.webp" alt="Le canon de Gosper et ses planeurs"></td>
</tr>
<tr>
<td><b>Le menu.</b> Chaque motif du dossier <code>patterns/</code>, avec un aperçu qui vit.</td>
<td><b>Le canon de Gosper.</b> Un planeur toutes les 30 générations, sans fin.</td>
</tr>
<tr>
<td width="50%"><img src="assets/captures/soupe.webp" alt="Une soupe au hasard"></td>
<td width="50%"><img src="assets/captures/dessin.webp" alt="Le mode dessin, avec son curseur rose"></td>
</tr>
<tr>
<td><b>La soupe.</b> Un quart de cellules vivantes, au hasard, et on regarde ce qui survit.</td>
<td><b>Le dessin.</b> En pause, une cellule se pose au clavier ou à la souris.</td>
</tr>
</table>

| Touche | Effet |
|---|---|
| `espace` | pause ou reprise |
| `s` | une seule génération |
| `+` `-` | vitesse, de 20 ms à 1,28 s |
| `b` | bords ouverts, ou reliés : ce qui sort d'un côté revient de l'autre |
| flèches et `entrée`, ou clic | dessiner |
| `r` `g` `c` | revenir au départ, soupe au hasard, tout effacer |
| `q` | menu |

En bas, le programme annonce ce qu'il reconnaît : un monde éteint, stable, ou qui se répète, avec sa période.

**Ajouter un motif** : déposez un fichier `.cells` ou `.rle` dans `patterns/`. Ce sont les formats de
[LifeWiki](https://conwaylife.com/wiki/), qui en répertorie des milliers.

**Sans interface**, pour un script :

```bash
life --headless 30 --pattern patterns/gosper_glider_gun.cells
life --headless 500 --size 200x100 --density 30 --seed 7
```

## Sous le capot

```mermaid
flowchart LR
    F["patterns/<br/>.cells et .rle"] --> P["pattern.c<br/>lecture, erreurs claires"] --> W["world.c<br/>règles, âges, période"]
    M["main.c<br/>options"] --> P
    W --> U["ui.c<br/>ncurses"]
    W --> H["--headless<br/>texte"]
```

- **Deux cellules par caractère.** `▀` colore le haut avec l'encre et le bas avec le fond : un terminal de 110 × 34 montre 7 040 cellules, carrées.
- **Le moteur ne sait pas qu'il est affiché.** Il se teste seul, et sert aussi au mode sans interface.
- **Les touches n'attendent pas le monde.** Le programme dort jusqu'à la prochaine génération, ou jusqu'à la prochaine touche.
- **La période vient d'une empreinte.** Chaque génération est résumée en un nombre, comparé aux 120 précédents.

Le premier motif du projet, un planeur écrit à la main en 2024, est toujours là : `patterns/motif_de_2024.cells`.
L'historique est dans les [changements](CHANGELOG.md).

## Tests

```bash
make test lint
```

78 vérifications sur le moteur et la lecture des fichiers, puis 10 parcours dans un vrai pseudo-terminal : les touches sont
envoyées, l'écran est relu. Tout tourne sous AddressSanitizer et UndefinedBehaviorSanitizer. La CI recommence avec gcc et clang.

<sub>**Hamza Karrouchi** · [@CodeByHaamza](https://github.com/CodeByHaamza). Code sous [licence MIT](LICENSE), logos à leurs établissements.</sub>
