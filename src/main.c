#include "game_of_life.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static void print_usage(const char *prog) {
    printf("SAE Game of Life — Automate cellulaire de Conway (C11 / ncurses)\n\n");
    printf("Usage:\n");
    printf("  %s                       Lancer l'interface terminal ncurses\n", prog);
    printf("  %s --pattern <fichier>   Charger directement un motif (.cells / .txt)\n", prog);
    printf("  %s --toroidal            Activer les bords toriques au demarrage\n", prog);
    printf("  %s --headless <N>        Executer N generations en ASCII (sans ncurses)\n", prog);
    printf("  %s --help                Afficher cette aide\n", prog);
}

int main(int argc, char **argv) {
    const char *pattern_path = NULL;
    BoundaryMode boundary = BOUNDARY_FIXED;
    int headless_steps = -1;

    srand((unsigned int)time(NULL));

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            print_usage(argv[0]);
            return 0;
        } else if (strcmp(argv[i], "--toroidal") == 0 || strcmp(argv[i], "-t") == 0) {
            boundary = BOUNDARY_TOROIDAL;
        } else if (strcmp(argv[i], "--pattern") == 0 && i + 1 < argc) {
            pattern_path = argv[++i];
        } else if (strcmp(argv[i], "--headless") == 0 && i + 1 < argc) {
            headless_steps = atoi(argv[++i]);
            if (headless_steps < 0) {
                fprintf(stderr, "Erreur : --headless attend un entier >= 0.\n");
                return 1;
            }
        } else {
            fprintf(stderr, "Option inconnue : %s\n", argv[i]);
            print_usage(argv[0]);
            return 1;
        }
    }

    if (headless_steps >= 0) {
        Grid grid;
        Grid scratch;
        grid_init(&grid, boundary);
        grid_init(&scratch, boundary);

        if (pattern_path != NULL) {
            if (grid_load_file(&grid, pattern_path) != 0) {
                fprintf(stderr, "Erreur : impossible de lire '%s'.\n", pattern_path);
                return 1;
            }
        } else {
            grid_load_preset(&grid, PRESET_GOSPER_GUN);
        }

        for (int step = 0; step < headless_steps; step++) {
            grid_step(&grid, &scratch);
        }

        printf("Generation %d | Population : %d\n", headless_steps, grid_population(&grid));
        grid_print_ascii(&grid);
        return 0;
    }

    return ui_run(pattern_path, boundary);
}
