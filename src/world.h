#ifndef WORLD_H
#define WORLD_H

#include <stdbool.h>
#include <stdint.h>

#include "pattern.h"

/* Une cellule vaut 0 si elle est morte, sinon son âge en générations (255 au plus). */
typedef struct {
    int rows;
    int cols;
    bool wrap; /* Bords reliés : ce qui sort à droite revient à gauche */
    unsigned long generation;
    unsigned char *cells;
    unsigned char *next;
} World;

#define WORLD_MAX_SIDE 4096

bool world_init(World *world, int rows, int cols, bool wrap);
void world_free(World *world);
void world_clear(World *world);

/* Change la taille en gardant le centre au centre. En cas d'échec, le monde reste tel quel. */
bool world_resize(World *world, int rows, int cols);

/* Recopie src dans dst, qui prend sa taille. Les bords de dst ne changent pas. */
bool world_copy(World *dst, const World *src);

unsigned char world_get(const World *world, int row, int col);
void world_set(World *world, int row, int col, bool alive);

/* Pose un motif au centre. Rend false s'il dépasse et se trouve coupé. */
bool world_place(World *world, const Pattern *pattern);

/* Remplit au hasard ; la même graine donne toujours le même monde. */
void world_randomize(World *world, int percent, uint32_t seed);

void world_step(World *world);
long world_population(const World *world);

/* Les dernières générations, pour reconnaître un monde qui se répète. */
#define HISTORY_SIZE 120

typedef struct {
    uint64_t seen[HISTORY_SIZE];
    int count;
} History;

void history_reset(History *history);

/* Note la génération courante. Rend la période si elle a déjà été vue (1 : monde stable), sinon 0. */
int history_record(History *history, const World *world);

#endif
