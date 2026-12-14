#include "game_of_life.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static void test_block_still_life(void) {
    Grid g, s;
    grid_init(&g, BOUNDARY_FIXED);
    grid_init(&s, BOUNDARY_FIXED);

    g.cells[5][5] = 1;
    g.cells[5][6] = 1;
    g.cells[6][5] = 1;
    g.cells[6][6] = 1;

    grid_step(&g, &s);
    assert(grid_population(&g) == 4);
    assert(g.cells[5][5] == 1 && g.cells[5][6] == 1);
    assert(g.cells[6][5] == 1 && g.cells[6][6] == 1);
}

static void test_blinker_oscillator(void) {
    Grid g, s;
    grid_init(&g, BOUNDARY_FIXED);
    grid_init(&s, BOUNDARY_FIXED);

    g.cells[10][9] = 1;
    g.cells[10][10] = 1;
    g.cells[10][11] = 1;

    grid_step(&g, &s);
    assert(grid_population(&g) == 3);
    assert(g.cells[9][10] == 1 && g.cells[10][10] == 1 && g.cells[11][10] == 1);
    assert(g.cells[10][9] == 0 && g.cells[10][11] == 0);

    grid_step(&g, &s);
    assert(grid_population(&g) == 3);
    assert(g.cells[10][9] == 1 && g.cells[10][10] == 1 && g.cells[10][11] == 1);
}

static void test_glider_translation(void) {
    Grid g, s;
    grid_init(&g, BOUNDARY_FIXED);
    grid_init(&s, BOUNDARY_FIXED);

    grid_load_preset(&g, PRESET_GLIDER);
    assert(grid_population(&g) == 5);

    for (int i = 0; i < 4; i++) {
        grid_step(&g, &s);
    }

    assert(grid_population(&g) == 5);
    assert(g.cells[3][4] == 1);
    assert(g.cells[4][5] == 1);
    assert(g.cells[5][3] == 1 && g.cells[5][4] == 1 && g.cells[5][5] == 1);
}

static void test_toroidal_vs_fixed_boundaries(void) {
    Grid fixed, toroidal, scratch;
    grid_init(&fixed, BOUNDARY_FIXED);
    grid_init(&toroidal, BOUNDARY_TOROIDAL);
    grid_init(&scratch, BOUNDARY_FIXED);

    /* Horizontal blinker straddling top/bottom wrap on row 0 */
    fixed.cells[0][1] = 1;
    fixed.cells[0][2] = 1;
    fixed.cells[0][3] = 1;
    grid_copy(&toroidal, &fixed);
    toroidal.boundary = BOUNDARY_TOROIDAL;

    grid_step(&fixed, &scratch);
    grid_step(&toroidal, &scratch);

    /* Fixed misses row -1 so only 2 cells survive; toroidal wraps to GRID_ROWS-1 */
    assert(grid_population(&fixed) == 2);
    assert(grid_population(&toroidal) == 3);
    assert(toroidal.cells[GRID_ROWS - 1][2] == 1);
}

static void test_gosper_glider_gun_emits_glider(void) {
    Grid g, s;
    grid_init(&g, BOUNDARY_FIXED);
    grid_init(&s, BOUNDARY_FIXED);

    grid_load_preset(&g, PRESET_GOSPER_GUN);
    assert(grid_population(&g) == 36);

    for (int i = 0; i < 40; i++) {
        grid_step(&g, &s);
    }
    assert(grid_population(&g) > 36);
}

static void test_load_pattern_file_and_bounds(void) {
    Grid g;
    grid_init(&g, BOUNDARY_FIXED);

    assert(grid_load_file(&g, "patterns/glider.cells") == 0);
    assert(grid_population(&g) == 5);

    assert(grid_load_file(&g, "patterns/does_not_exist.cells") == -1);
}

static void test_grid_equals_and_steady_state(void) {
    Grid a, b, s;
    grid_init(&a, BOUNDARY_FIXED);
    grid_init(&s, BOUNDARY_FIXED);

    /* Tub still life */
    a.cells[4][5] = 1;
    a.cells[5][4] = 1;
    a.cells[5][6] = 1;
    a.cells[6][5] = 1;

    grid_copy(&b, &a);
    assert(grid_equals(&a, &b) == 1);

    grid_step(&a, &s);
    assert(grid_equals(&a, &b) == 1);
}

int main(void) {
    test_block_still_life();
    test_blinker_oscillator();
    test_glider_translation();
    test_toroidal_vs_fixed_boundaries();
    test_gosper_glider_gun_emits_glider();
    test_load_pattern_file_and_bounds();
    test_grid_equals_and_steady_state();

    printf("All 7 unit tests passed.\n");
    return 0;
}
