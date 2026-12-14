#include "game_of_life.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    int r;
    int c;
} CellOffset;

static void set_cells(Grid *grid, const CellOffset *cells, size_t count, int row_off, int col_off) {
    for (size_t i = 0; i < count; i++) {
        int r = row_off + cells[i].r;
        int c = col_off + cells[i].c;
        if (r >= 0 && r < GRID_ROWS && c >= 0 && c < GRID_COLS) {
            grid->cells[r][c] = 1;
        }
    }
}

void grid_init(Grid *grid, BoundaryMode boundary) {
    if (!grid) {
        return;
    }
    grid->boundary = boundary;
    grid_clear(grid);
}

void grid_clear(Grid *grid) {
    if (!grid) {
        return;
    }
    memset(grid->cells, 0, sizeof(grid->cells));
}

void grid_copy(Grid *dst, const Grid *src) {
    if (!dst || !src) {
        return;
    }
    dst->boundary = src->boundary;
    memcpy(dst->cells, src->cells, sizeof(dst->cells));
}

int grid_equals(const Grid *a, const Grid *b) {
    if (!a || !b) {
        return 0;
    }
    return memcmp(a->cells, b->cells, sizeof(a->cells)) == 0;
}

void grid_randomize(Grid *grid, int density_percent) {
    if (!grid) {
        return;
    }
    if (density_percent < 0) {
        density_percent = 0;
    } else if (density_percent > 100) {
        density_percent = 100;
    }

    for (int r = 0; r < GRID_ROWS; r++) {
        for (int c = 0; c < GRID_COLS; c++) {
            grid->cells[r][c] = (rand() % 100) < density_percent ? 1 : 0;
        }
    }
}

int grid_count_neighbors(const Grid *grid, int row, int col) {
    if (!grid || row < 0 || row >= GRID_ROWS || col < 0 || col >= GRID_COLS) {
        return 0;
    }

    int count = 0;
    for (int dr = -1; dr <= 1; dr++) {
        for (int dc = -1; dc <= 1; dc++) {
            if (dr == 0 && dc == 0) {
                continue;
            }
            int nr = row + dr;
            int nc = col + dc;

            if (grid->boundary == BOUNDARY_TOROIDAL) {
                nr = (nr + GRID_ROWS) % GRID_ROWS;
                nc = (nc + GRID_COLS) % GRID_COLS;
                count += grid->cells[nr][nc];
            } else if (nr >= 0 && nr < GRID_ROWS && nc >= 0 && nc < GRID_COLS) {
                count += grid->cells[nr][nc];
            }
        }
    }
    return count;
}

void grid_step(Grid *grid, Grid *scratch) {
    if (!grid || !scratch) {
        return;
    }

    scratch->boundary = grid->boundary;
    for (int r = 0; r < GRID_ROWS; r++) {
        for (int c = 0; c < GRID_COLS; c++) {
            int neighbors = grid_count_neighbors(grid, r, c);
            if (grid->cells[r][c]) {
                scratch->cells[r][c] = (neighbors == 2 || neighbors == 3) ? 1 : 0;
            } else {
                scratch->cells[r][c] = (neighbors == 3) ? 1 : 0;
            }
        }
    }
    memcpy(grid->cells, scratch->cells, sizeof(grid->cells));
}

int grid_population(const Grid *grid) {
    if (!grid) {
        return 0;
    }
    int pop = 0;
    for (int r = 0; r < GRID_ROWS; r++) {
        for (int c = 0; c < GRID_COLS; c++) {
            pop += grid->cells[r][c] ? 1 : 0;
        }
    }
    return pop;
}

static int is_alive_char(int ch) {
    return ch == '0' || ch == 'O' || ch == 'o' || ch == '*' || ch == '#' || ch == '1';
}

int grid_load_file(Grid *grid, const char *path) {
    if (!grid || !path) {
        return -1;
    }

    FILE *fp = fopen(path, "r");
    if (!fp) {
        return -1;
    }

    /* First pass: measure pattern bounding box for clean centering */
    char line[512];
    int pat_rows = 0;
    int pat_cols = 0;
    while (fgets(line, sizeof(line), fp) != NULL) {
        if (line[0] == '!') {
            continue;
        }
        size_t len = strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
            line[--len] = '\0';
        }
        if ((int)len > pat_cols) {
            pat_cols = (int)len;
        }
        pat_rows++;
    }

    rewind(fp);
    grid_clear(grid);

    int row_offset = (pat_rows < GRID_ROWS) ? (GRID_ROWS - pat_rows) / 2 : 0;
    int col_offset = (pat_cols < GRID_COLS) ? (GRID_COLS - pat_cols) / 2 : 0;

    int r = 0;
    while (fgets(line, sizeof(line), fp) != NULL) {
        if (line[0] == '!') {
            continue;
        }
        size_t len = strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
            line[--len] = '\0';
        }
        int target_r = row_offset + r;
        if (target_r >= 0 && target_r < GRID_ROWS) {
            for (size_t c = 0; c < len; c++) {
                int target_c = col_offset + (int)c;
                if (target_c >= 0 && target_c < GRID_COLS && is_alive_char((unsigned char)line[c])) {
                    grid->cells[target_r][target_c] = 1;
                }
            }
        }
        r++;
    }

    fclose(fp);
    return 0;
}

void grid_load_preset(Grid *grid, PatternPreset preset) {
    if (!grid) {
        return;
    }
    grid_clear(grid);

    switch (preset) {
        case PRESET_RANDOM:
            grid_randomize(grid, 25);
            break;

        case PRESET_GOSPER_GUN: {
            static const CellOffset gun[] = {
                {0, 24},
                {1, 22}, {1, 24},
                {2, 12}, {2, 13}, {2, 20}, {2, 21}, {2, 34}, {2, 35},
                {3, 11}, {3, 15}, {3, 20}, {3, 21}, {3, 34}, {3, 35},
                {4, 0},  {4, 1},  {4, 10}, {4, 16}, {4, 20}, {4, 21},
                {5, 0},  {5, 1},  {5, 10}, {5, 14}, {5, 16}, {5, 17}, {5, 22}, {5, 24},
                {6, 10}, {6, 16}, {6, 24},
                {7, 11}, {7, 15},
                {8, 12}, {8, 13}
            };
            set_cells(grid, gun, sizeof(gun) / sizeof(gun[0]), 2, 4);
            break;
        }

        case PRESET_GLIDER: {
            static const CellOffset glider[] = {
                {0, 1}, {1, 2}, {2, 0}, {2, 1}, {2, 2}
            };
            set_cells(grid, glider, sizeof(glider) / sizeof(glider[0]), 2, 2);
            break;
        }

        case PRESET_PULSAR: {
            static const CellOffset pulsar[] = {
                {0, 2}, {0, 3}, {0, 4}, {0, 8}, {0, 9}, {0, 10},
                {2, 0}, {2, 5}, {2, 7}, {2, 12},
                {3, 0}, {3, 5}, {3, 7}, {3, 12},
                {4, 0}, {4, 5}, {4, 7}, {4, 12},
                {5, 2}, {5, 3}, {5, 4}, {5, 8}, {5, 9}, {5, 10},
                {7, 2}, {7, 3}, {7, 4}, {7, 8}, {7, 9}, {7, 10},
                {8, 0}, {8, 5}, {8, 7}, {8, 12},
                {9, 0}, {9, 5}, {9, 7}, {9, 12},
                {10, 0}, {10, 5}, {10, 7}, {10, 12},
                {12, 2}, {12, 3}, {12, 4}, {12, 8}, {12, 9}, {12, 10}
            };
            set_cells(grid, pulsar, sizeof(pulsar) / sizeof(pulsar[0]),
                      (GRID_ROWS - 13) / 2, (GRID_COLS - 13) / 2);
            break;
        }

        case PRESET_PENTADECATHLON: {
            static const CellOffset penta[] = {
                {0, 2}, {0, 7},
                {1, 0}, {1, 1}, {1, 3}, {1, 4}, {1, 5}, {1, 6}, {1, 8}, {1, 9},
                {2, 2}, {2, 7}
            };
            set_cells(grid, penta, sizeof(penta) / sizeof(penta[0]),
                      (GRID_ROWS - 3) / 2, (GRID_COLS - 10) / 2);
            break;
        }

        case PRESET_R_PENTOMINO: {
            static const CellOffset r_pent[] = {
                {0, 1}, {0, 2}, {1, 0}, {1, 1}, {2, 1}
            };
            set_cells(grid, r_pent, sizeof(r_pent) / sizeof(r_pent[0]),
                      (GRID_ROWS - 3) / 2, (GRID_COLS - 3) / 2);
            break;
        }
    }
}

const char *preset_name(PatternPreset preset) {
    switch (preset) {
        case PRESET_RANDOM:         return "Hasard (25%)";
        case PRESET_GOSPER_GUN:     return "Canon de planeurs (Gosper)";
        case PRESET_GLIDER:         return "Planeur (Glider)";
        case PRESET_PULSAR:         return "Pulsar (periode 3)";
        case PRESET_PENTADECATHLON: return "Pentadecathlon (periode 15)";
        case PRESET_R_PENTOMINO:    return "R-Pentomino";
        default:                    return "Personnalise";
    }
}

void grid_print_ascii(const Grid *grid) {
    if (!grid) {
        return;
    }
    for (int r = 0; r < GRID_ROWS; r++) {
        for (int c = 0; c < GRID_COLS; c++) {
            putchar(grid->cells[r][c] ? 'O' : '.');
        }
        putchar('\n');
    }
}
