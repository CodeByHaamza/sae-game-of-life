# Contribuer

```bash
make run
make lint test
```

## Conventions

- **Moteur** (`world.c`, `pattern.c`) : jamais d'affichage, pour rester testable seul.
- **Interface** (`ui.c`) : seule à connaître ncurses.
- **Compilation** : aucun avertissement, `-Werror` est actif.
- **Nouveau motif** : un fichier `.cells` ou `.rle` dans `patterns/`, sans toucher au code.
- **Commits** : [Conventional Commits](https://www.conventionalcommits.org/fr/) en français, un sujet par commit.
- **Bug corrigé** : un test qui échoue sans la correction.
