#ifndef GAME_OF_LIFE_H
#define GAME_OF_LIFE_H

#include <stddef.h>

#define GRID_ROWS 28
#define GRID_COLS 58

#define DEFAULT_DELAY_MS 100
#define MIN_DELAY_MS 20
#define MAX_DELAY_MS 1600

typedef enum {
    BOUNDARY_FIXED = 0,
    BOUNDARY_TOROIDAL = 1
} BoundaryMode;

typedef enum {
    PRESET_RANDOM = 0,
    PRESET_GOSPER_GUN = 1,
    PRESET_GLIDER = 2,
    PRESET_PULSAR = 3,
    PRESET_PENTADECATHLON = 4,
    PRESET_R_PENTOMINO = 5
} PatternPreset;

typedef struct {
    int cells[GRID_ROWS][GRID_COLS];
    BoundaryMode boundary;
} Grid;

/* Engine lifecycle & manipulation */
void grid_init(Grid *grid, BoundaryMode boundary);
void grid_clear(Grid *grid);
void grid_copy(Grid *dst, const Grid *src);
int grid_equals(const Grid *a, const Grid *b);
void grid_randomize(Grid *grid, int density_percent);

/* Simulation core */
int grid_count_neighbors(const Grid *grid, int row, int col);
void grid_step(Grid *grid, Grid *scratch);
int grid_population(const Grid *grid);

/* Patterns & file loading */
int grid_load_file(Grid *grid, const char *path);
void grid_load_preset(Grid *grid, PatternPreset preset);
const char *preset_name(PatternPreset preset);

/* CLI / headless ASCII rendering */
void grid_print_ascii(const Grid *grid);

/* Interactive ncurses application */
int ui_run(const char *initial_pattern_path, BoundaryMode initial_boundary);

#endif /* GAME_OF_LIFE_H */
