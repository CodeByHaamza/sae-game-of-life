/* Tests du moteur et de la lecture des motifs. Chaque échec est affiché, puis compté. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../src/pattern.h"
#include "../src/world.h"

static int failures = 0;
static int checks = 0;

#define CHECK(condition)                                                          \
    do {                                                                          \
        checks++;                                                                 \
        if (!(condition)) {                                                       \
            failures++;                                                           \
            printf("ÉCHEC %s:%d : %s\n", __func__, __LINE__, #condition);          \
        }                                                                         \
    } while (0)

/* Un monde écrit à la main : « .O. » par ligne, lignes séparées par « / ». */
static World world_from(const char *text, bool wrap) {
    int rows = 1, cols = (int)strcspn(text, "/");
    for (const char *c = text; *c != '\0'; c++) {
        rows += *c == '/';
    }
    World world;
    if (!world_init(&world, rows, cols, wrap)) {
        abort();
    }
    for (int r = 0, c = 0; *text != '\0'; text++) {
        if (*text == '/') {
            r++;
            c = 0;
        } else {
            world_set(&world, r, c++, *text == 'O');
        }
    }
    return world;
}

static bool same(const World *world, const char *text) {
    World expected = world_from(text, false);
    bool equal = expected.rows == world->rows && expected.cols == world->cols;
    for (int i = 0; equal && i < world->rows * world->cols; i++) {
        equal = (expected.cells[i] != 0) == (world->cells[i] != 0);
    }
    world_free(&expected);
    return equal;
}

static bool load(const char *file, Pattern *pattern) {
    char path[256], error[160] = "";
    snprintf(path, sizeof(path), "patterns/%s", file);
    const bool loaded = pattern_load(path, pattern, error, sizeof(error));
    if (!loaded) {
        printf("%s : %s\n", path, error);
    }
    return loaded;
}

/* La période d'un motif posé au centre d'un monde, ou 0 s'il ne se répète pas avant limit générations. */
static int period_of(const char *file, int rows, int cols, bool wrap, int limit) {
    Pattern pattern;
    World world;
    History history;
    int period = 0;
    if (!load(file, &pattern) || !world_init(&world, rows, cols, wrap)) {
        return -1;
    }
    world_place(&world, &pattern);
    history_reset(&history);
    history_record(&history, &world);
    for (int i = 0; i < limit && period == 0; i++) {
        world_step(&world);
        period = history_record(&history, &world);
    }
    world_free(&world);
    pattern_free(&pattern);
    return period;
}

static void test_rules(void) {
    World block = world_from("..../.OO./.OO./....", false);
    world_step(&block);
    CHECK(same(&block, "..../.OO./.OO./...."));
    world_free(&block);

    World blinker = world_from("...../..O../..O../..O../.....", false);
    world_step(&blinker);
    CHECK(same(&blinker, "...../...../.OOO./...../....."));
    CHECK(blinker.generation == 1);
    world_free(&blinker);

    World crowded = world_from("OOO/OOO/OOO", false);
    world_step(&crowded);
    CHECK(same(&crowded, "O.O/.../O.O"));
    world_free(&crowded);
}

static void test_edges(void) {
    World open = world_from(".OOO./...../...../.....", false);
    World wrapped = world_from(".OOO./...../...../.....", true);
    world_step(&open);
    world_step(&wrapped);
    CHECK(same(&open, "..O../..O../...../....."));
    CHECK(same(&wrapped, "..O../..O../...../..O.."));
    world_free(&open);
    world_free(&wrapped);
}

static void test_age(void) {
    World world = world_from("..../.OO./.OO./....", false);
    for (int i = 0; i < 300; i++) {
        world_step(&world);
    }
    CHECK(world_get(&world, 1, 1) == 255);
    CHECK(world_population(&world) == 4);
    world_free(&world);
}

static void test_resize_and_copy(void) {
    World world = world_from(".../.O./...", false);
    CHECK(world_resize(&world, 7, 9));
    CHECK(world_get(&world, 3, 4) != 0 && world_population(&world) == 1);
    CHECK(world_resize(&world, 1, 1));
    CHECK(world_population(&world) == 1);
    CHECK(!world_resize(&world, 0, 5));
    CHECK(world.rows == 1 && world.cols == 1);

    World copy = world_from("OO/OO", true);
    CHECK(world_copy(&copy, &world));
    CHECK(copy.rows == 1 && copy.wrap);
    world_free(&copy);
    world_free(&world);
}

static void test_random(void) {
    World a, b;
    if (!world_init(&a, 60, 100, false) || !world_init(&b, 60, 100, false)) {
        abort();
    }
    world_randomize(&a, 25, 42);
    world_randomize(&b, 25, 42);
    CHECK(memcmp(a.cells, b.cells, 6000) == 0);
    CHECK(world_population(&a) > 1200 && world_population(&a) < 1800);
    world_randomize(&b, 0, 0);
    CHECK(world_population(&b) == 0);
    world_randomize(&b, 100, 0);
    CHECK(world_population(&b) == 6000);
    world_free(&a);
    world_free(&b);
}

static void test_periods(void) {
    CHECK(period_of("pulsar.cells", 40, 40, false, 50) == 3);
    CHECK(period_of("pentadecathlon.cells", 40, 40, false, 50) == 15);
    CHECK(period_of("glider.cells", 8, 8, true, 100) == 32); /* Le tour complet d'un tore de 8 */
    CHECK(period_of("glider.cells", 40, 40, false, 300) == 1); /* Il finit en bloc dans un coin */
    CHECK(period_of("irreductible.rle", 80, 80, false, 200) == 1);
}

static void test_known_patterns(void) {
    Pattern gun, ship;
    World world;
    CHECK(load("gosper_glider_gun.cells", &gun));
    CHECK(gun.rows == 9 && gun.cols == 36 && strcmp(gun.name, "Canon à planeurs") == 0);
    CHECK(world_init(&world, 60, 100, false));
    CHECK(world_place(&world, &gun));
    CHECK(world_population(&world) == 36);
    for (int i = 0; i < 60; i++) {
        world_step(&world);
    }
    CHECK(world_population(&world) == 36 + 2 * 5); /* Deux planeurs en deux périodes de 30 */
    world_free(&world);

    CHECK(load("vaisseau_leger.rle", &ship));
    CHECK(ship.rows == 4 && ship.cols == 5 && ship.cells[1] == 1 && ship.cells[0] == 0);
    CHECK(world_init(&world, 5, 5, false));
    CHECK(!world_place(&world, &gun)); /* Trop grand : coupé, et signalé */
    world_free(&world);

    CHECK(world_init(&world, 40, 40, false));
    world_place(&world, &ship);
    for (int i = 0; i < 4; i++) {
        world_step(&world);
    }
    CHECK(world_population(&world) == 9);
    world_free(&world);
    pattern_free(&gun);
    pattern_free(&ship);
}

static bool load_text(const char *content, Pattern *pattern, char *error, size_t size) {
    const char *path = "bin/essai.cells";
    FILE *file = fopen(path, "wb");
    if (file == NULL) {
        abort();
    }
    fputs(content, file);
    fclose(file);
    const bool loaded = pattern_load(path, pattern, error, size);
    remove(path);
    return loaded;
}

static void test_bad_files(void) {
    static const char *const refused[] = {
        "", "! Name: rien\n", "\n\n\n", ".O.\n.?.\n", "x = 3\nbo!", "x = 2, y = 1\n3o!", "x = 2, y = 1\no$o!",
        "x = 99999, y = 99999\no!", "x = 3, y = 1\n99999999999999o!", "x = 3, y = 1\nozo!", "x = -1, y = 2\no!",
    };
    Pattern pattern;
    char error[160];
    for (size_t i = 0; i < sizeof(refused) / sizeof(refused[0]); i++) {
        error[0] = '\0';
        CHECK(!load_text(refused[i], &pattern, error, sizeof(error)));
        CHECK(error[0] != '\0' && pattern.cells == NULL);
    }
    CHECK(!pattern_load("patterns", &pattern, error, sizeof(error)));
    CHECK(!pattern_load("patterns/absent.cells", &pattern, error, sizeof(error)));
    CHECK(load_text("!Name:  Croix \r\n.O.\r\nOOO\r\n.O.\r\n\r\n", &pattern, error, sizeof(error)));
    CHECK(pattern.rows == 3 && pattern.cols == 3 && strcmp(pattern.name, "Croix") == 0);
    pattern_free(&pattern);
    /* 63 octets au plus, sans couper le dernier « é » */
    CHECK(load_text("! Name: aéééééééééééééééééééééééééééééééééééééééé\nO\n", &pattern, error, sizeof(error)));
    CHECK(strlen(pattern.name) == 63);
    pattern_free(&pattern);
    CHECK(load_text("! Name: éééééééééééééééééééééééééééééééééééééééé\nO\n", &pattern, error, sizeof(error)));
    CHECK(strlen(pattern.name) == 62);
    pattern_free(&pattern);
}

static void test_whole_directory(void) {
    Pattern *patterns;
    const int count = pattern_load_all("patterns", &patterns);
    CHECK(count == 9);
    for (int i = 0; i < count; i++) {
        CHECK(patterns[i].name[0] != '\0');
    }
    pattern_free_all(patterns, count);
    CHECK(pattern_load_all("absent", &patterns) == 0);
    pattern_free_all(patterns, 0);
}

int main(void) {
    test_rules();
    test_edges();
    test_age();
    test_resize_and_copy();
    test_random();
    test_periods();
    test_known_patterns();
    test_bad_files();
    test_whole_directory();
    printf("%d vérifications, %d échec(s)\n", checks, failures);
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
