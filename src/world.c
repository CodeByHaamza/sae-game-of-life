#include "world.h"

#include <stdlib.h>
#include <string.h>

static size_t area(const World *world) {
    return (size_t)world->rows * (size_t)world->cols;
}

bool world_init(World *world, int rows, int cols, bool wrap) {
    *world = (World){.rows = rows, .cols = cols, .wrap = wrap};
    if (rows < 1 || cols < 1 || rows > WORLD_MAX_SIDE || cols > WORLD_MAX_SIDE) {
        return false;
    }
    world->cells = calloc(area(world), 1);
    world->next = calloc(area(world), 1);
    if (world->cells == NULL || world->next == NULL) {
        world_free(world);
        return false;
    }
    return true;
}

void world_free(World *world) {
    free(world->cells);
    free(world->next);
    world->cells = NULL;
    world->next = NULL;
}

void world_clear(World *world) {
    memset(world->cells, 0, area(world));
    world->generation = 0;
}

static bool inside(const World *world, int row, int col) {
    return row >= 0 && row < world->rows && col >= 0 && col < world->cols;
}

unsigned char world_get(const World *world, int row, int col) {
    if (world->wrap) {
        row = (row + world->rows) % world->rows;
        col = (col + world->cols) % world->cols;
    }
    return inside(world, row, col) ? world->cells[row * world->cols + col] : 0;
}

void world_set(World *world, int row, int col, bool alive) {
    if (inside(world, row, col)) {
        world->cells[row * world->cols + col] = alive ? 1 : 0;
    }
}

bool world_resize(World *world, int rows, int cols) {
    if (rows == world->rows && cols == world->cols) {
        return true;
    }
    World resized;
    if (!world_init(&resized, rows, cols, world->wrap)) {
        return false;
    }
    resized.generation = world->generation;
    const int down = (rows - world->rows) / 2;
    const int right = (cols - world->cols) / 2;
    for (int r = 0; r < world->rows; r++) {
        for (int c = 0; c < world->cols; c++) {
            if (inside(&resized, r + down, c + right)) {
                resized.cells[(r + down) * cols + c + right] = world->cells[r * world->cols + c];
            }
        }
    }
    world_free(world);
    *world = resized;
    return true;
}

bool world_copy(World *dst, const World *src) {
    if (!world_resize(dst, src->rows, src->cols)) {
        return false;
    }
    memcpy(dst->cells, src->cells, area(src));
    dst->generation = src->generation;
    return true;
}

bool world_place(World *world, const Pattern *pattern) {
    const int top = (world->rows - pattern->rows) / 2;
    const int left = (world->cols - pattern->cols) / 2;
    bool complete = true;
    for (int r = 0; r < pattern->rows; r++) {
        for (int c = 0; c < pattern->cols; c++) {
            if (pattern->cells[r * pattern->cols + c]) {
                world_set(world, top + r, left + c, true);
                complete = complete && inside(world, top + r, left + c);
            }
        }
    }
    return complete;
}

void world_randomize(World *world, int percent, uint32_t seed) {
    world->generation = 0;
    uint32_t x = seed != 0 ? seed : 1; /* xorshift32 : zéro resterait zéro */
    for (size_t i = 0; i < area(world); i++) {
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        world->cells[i] = (int)(x % 100) < percent ? 1 : 0;
    }
}

static int neighbours(const World *world, int row, int col) {
    int count = 0;
    for (int r = row - 1; r <= row + 1; r++) {
        for (int c = col - 1; c <= col + 1; c++) {
            count += world_get(world, r, c) != 0;
        }
    }
    return count - (world_get(world, row, col) != 0);
}

void world_step(World *world) {
    for (int r = 0; r < world->rows; r++) {
        for (int c = 0; c < world->cols; c++) {
            const unsigned char age = world->cells[r * world->cols + c];
            const int count = neighbours(world, r, c);
            const bool alive = count == 3 || (count == 2 && age != 0);
            world->next[r * world->cols + c] = !alive ? 0 : age < 255 ? age + 1 : 255;
        }
    }
    unsigned char *old = world->cells;
    world->cells = world->next;
    world->next = old;
    world->generation++;
}

long world_population(const World *world) {
    long count = 0;
    for (size_t i = 0; i < area(world); i++) {
        count += world->cells[i] != 0;
    }
    return count;
}

/* FNV-1a, sur les cellules vivantes seulement : l'âge ne compte pas. */
static uint64_t fingerprint(const World *world) {
    uint64_t hash = 14695981039346656037ULL;
    for (size_t i = 0; i < area(world); i++) {
        hash = (hash ^ (world->cells[i] != 0)) * 1099511628211ULL;
    }
    return hash;
}

void history_reset(History *history) {
    history->count = 0;
}

int history_record(History *history, const World *world) {
    const uint64_t now = fingerprint(world);
    int period = 0;
    for (int age = 1; age <= history->count && age <= HISTORY_SIZE && period == 0; age++) {
        if (history->seen[(history->count - age) % HISTORY_SIZE] == now) {
            period = age;
        }
    }
    history->seen[history->count % HISTORY_SIZE] = now;
    history->count++;
    if (history->count == 2 * HISTORY_SIZE) {
        history->count = HISTORY_SIZE; /* Même case, et le compteur ne déborde jamais */
    }
    return period;
}
