#ifndef PATTERN_H
#define PATTERN_H

#include <stdbool.h>
#include <stddef.h>

#define PATTERN_MAX_SIDE 1024

typedef struct {
    char name[64];
    int rows;
    int cols;
    unsigned char *cells; /* rows x cols, 0 ou 1 */
} Pattern;

/*
 * Lit un motif .cells (plaintext) ou .rle, les deux formats de conwaylife.com.
 * En cas d'échec, rend false et explique pourquoi dans error.
 */
bool pattern_load(const char *path, Pattern *pattern, char *error, size_t error_size);
void pattern_free(Pattern *pattern);

/* Le dossier des motifs : $LIFE_PATTERNS, ./patterns, ou celui livré avec le programme. */
const char *pattern_directory(void);

/* Tous les motifs lisibles d'un dossier, par ordre alphabétique de fichier. À libérer avec pattern_free_all. */
int pattern_load_all(const char *directory, Pattern **patterns);
void pattern_free_all(Pattern *patterns, int count);

#endif
