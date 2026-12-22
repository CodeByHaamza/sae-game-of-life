#include <errno.h>
#include <getopt.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "pattern.h"
#include "ui.h"
#include "world.h"

static void usage(FILE *out) {
    fputs("Le jeu de la vie de Conway, dans le terminal.\n\n"
          "  life                     ouvre le menu\n"
          "  life -p FICHIER          ouvre un motif (.cells ou .rle)\n\n"
          "  -t, --toroidal           relie les bords opposés\n"
          "  -n, --headless N         calcule N générations et affiche le résultat, sans interface\n"
          "  -s, --size LxH           taille du monde sans interface (58x28)\n"
          "  -d, --density P          sans motif, part de cellules vivantes au départ (25)\n"
          "      --seed N             graine du hasard, pour retrouver le même départ\n"
          "  -h, --help               cette aide\n",
          out);
}

/* Un entier entier : « 10x », « abc » et « » sont refusés. */
static bool parse_number(const char *text, long min, long max, long *value) {
    char *end = NULL;
    errno = 0;
    *value = strtol(text, &end, 10);
    return errno == 0 && end != text && *end == '\0' && *value >= min && *value <= max;
}

static bool parse_size(const char *text, int *cols, int *rows) {
    char tail;
    return sscanf(text, "%5dx%5d%c", cols, rows, &tail) == 2 && *cols >= 1 && *rows >= 1
        && *cols <= WORLD_MAX_SIDE && *rows <= WORLD_MAX_SIDE;
}

static int run_headless(const Pattern *pattern, World *world, long steps, long density, uint32_t seed) {
    if (pattern == NULL) {
        world_randomize(world, (int)density, seed);
    } else if (!world_place(world, pattern)) {
        fprintf(stderr, "Le motif (%d x %d) dépasse du monde : agrandissez-le avec --size.\n", pattern->cols, pattern->rows);
        return EXIT_FAILURE;
    }
    for (long i = 0; i < steps; i++) {
        world_step(world);
    }
    printf("Génération %lu, population %ld\n", world->generation, world_population(world));
    for (int r = 0; r < world->rows; r++) {
        for (int c = 0; c < world->cols; c++) {
            putchar(world->cells[r * world->cols + c] ? 'O' : '.');
        }
        putchar('\n');
    }
    return EXIT_SUCCESS;
}

int main(int argc, char **argv) {
    enum { SEED = 1000 };
    static const struct option options[] = {
        {"pattern", required_argument, NULL, 'p'}, {"toroidal", no_argument, NULL, 't'},
        {"headless", required_argument, NULL, 'n'}, {"size", required_argument, NULL, 's'},
        {"density", required_argument, NULL, 'd'},  {"seed", required_argument, NULL, SEED},
        {"help", no_argument, NULL, 'h'},           {NULL, 0, NULL, 0},
    };
    const char *path = NULL;
    bool wrap = false;
    long steps = -1, density = 25, seed = (long)(time(NULL) & INT_MAX);
    int cols = 58, rows = 28;

    int option;
    while ((option = getopt_long(argc, argv, "p:tn:s:d:h", options, NULL)) != -1) {
        bool valid = true;
        switch (option) {
            case 'p': path = optarg; break;
            case 't': wrap = true; break;
            case 'n': valid = parse_number(optarg, 0, 100000000, &steps); break;
            case 's': valid = parse_size(optarg, &cols, &rows); break;
            case 'd': valid = parse_number(optarg, 0, 100, &density); break;
            case SEED: valid = parse_number(optarg, 0, INT_MAX, &seed); break;
            case 'h': usage(stdout); return EXIT_SUCCESS;
            default: usage(stderr); return EXIT_FAILURE;
        }
        if (!valid) {
            fprintf(stderr, "Valeur refusée : « %s »\n", optarg);
            return EXIT_FAILURE;
        }
    }
    if (optind < argc) {
        fprintf(stderr, "Argument en trop : « %s »\n", argv[optind]);
        return EXIT_FAILURE;
    }

    Pattern pattern;
    char error[160];
    if (path != NULL && !pattern_load(path, &pattern, error, sizeof(error))) {
        fprintf(stderr, "Motif illisible : %s\n", error);
        return EXIT_FAILURE;
    }
    const Pattern *start = path != NULL ? &pattern : NULL;

    int status = EXIT_FAILURE;
    if (steps < 0) {
        status = ui_run(start, wrap);
    } else {
        World world;
        if (world_init(&world, rows, cols, wrap)) {
            status = run_headless(start, &world, steps, density, (uint32_t)seed);
            world_free(&world);
        } else {
            fputs("Mémoire insuffisante.\n", stderr);
        }
    }
    if (path != NULL) {
        pattern_free(&pattern);
    }
    return status;
}
