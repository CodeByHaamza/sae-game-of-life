/* L'interface plein écran : un menu avec aperçu, et la simulation. Deux cellules tiennent dans un caractère. */

#include "ui.h"

#include <langinfo.h>
#include <locale.h>
#include <ncurses.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "world.h"

enum { MIN_LINES = 20, MIN_COLS = 64, MENU_WIDTH = 34, MENU_TOP = 6 };
enum { MIN_DELAY = 20, START_DELAY = 80, MAX_DELAY = 1280, PREVIEW_DELAY = 90 };
enum { KEY_ESCAPE = 27, TREND = 24 };

/* -------------------------------------------------------------- couleurs */

/* De la naissance à la vieillesse, puis le curseur. 0 est une cellule morte. */
enum { DEAD, NEWBORN, YOUNG, ADULT, OLD, ANCIENT, CURSOR, SHADES };
enum { TEXT_PAIR = SHADES * SHADES, TITLE_PAIR, SOFT_PAIR, PICK_PAIR, ALERT_PAIR };

static int shade_of(unsigned char age) {
    return age == 0 ? DEAD : age == 1 ? NEWBORN : age < 4 ? YOUNG : age < 12 ? ADULT : age < 60 ? OLD : ANCIENT;
}

static void set_up_colors(void) {
    static const short rich[SHADES] = {-1, 230, 156, 78, 36, 30, 205};
    static const short basic[SHADES] = {-1, COLOR_WHITE, COLOR_YELLOW, COLOR_GREEN, COLOR_CYAN, COLOR_BLUE, COLOR_MAGENTA};
    start_color();
    use_default_colors();
    const bool many = COLORS >= 256;
    const short *shades = many ? rich : basic;
    for (short top = 0; top < SHADES; top++) {
        for (short bottom = 0; bottom < SHADES; bottom++) {
            const short pair = (short)(top * SHADES + bottom);
            if (pair > 0) {
                init_pair(pair, shades[top], shades[bottom]);
            }
        }
    }
    init_pair(TEXT_PAIR, many ? 252 : COLOR_WHITE, -1);
    init_pair(TITLE_PAIR, many ? 156 : COLOR_GREEN, -1);
    init_pair(SOFT_PAIR, many ? 245 : COLOR_CYAN, -1);
    init_pair(PICK_PAIR, many ? 233 : COLOR_BLACK, many ? 156 : COLOR_GREEN);
    init_pair(ALERT_PAIR, many ? 205 : COLOR_MAGENTA, -1);
}

/* -------------------------------------------------------------- dessin */

static void text(int line, int col, int pair, const char *content) {
    attron(COLOR_PAIR(pair));
    mvaddstr(line, col, content);
    attroff(COLOR_PAIR(pair));
}

/* Un caractère, deux cellules : la couleur du trait est celle du haut, le fond celle du bas. */
static void draw_pair(int line, int col, int top, int bottom) {
    if (top == DEAD && bottom == DEAD) {
        mvaddch(line, col, ' ');
    } else if (top == DEAD) {
        text(line, col, bottom * SHADES, "▄");
    } else {
        text(line, col, top * SHADES + bottom, "▀");
    }
}

static void draw_world(const World *world, int line, int col, int cursor_row, int cursor_col) {
    for (int r = 0; r < world->rows; r += 2) {
        for (int c = 0; c < world->cols; c++) {
            int top = shade_of(world->cells[r * world->cols + c]);
            int bottom = r + 1 < world->rows ? shade_of(world->cells[(r + 1) * world->cols + c]) : DEAD;
            if (c == cursor_col && r / 2 == cursor_row / 2) {
                if (cursor_row % 2 == 0) {
                    top = CURSOR;
                } else {
                    bottom = CURSOR;
                }
            }
            draw_pair(line + r / 2, col + c, top, bottom);
        }
    }
}

/* « JEU DE LA VIE », cinq pixels de haut, dessiné comme des cellules. */
static void draw_title(int line, int col) {
    static const char *const pixels[] = {
        "  # ### # #   ##  ###   #    #    # # ### ###",
        "  # #   # #   # # #     #   # #   # #  #  #  ",
        "  # ##  # #   # # ##    #   ###   # #  #  ## ",
        "# # #   # #   # # #     #   # #   # #  #  #  ",
        " #  ### ###   ##  ###   ### # #    #  ### ###",
        "                                             ",
    };
    static const int shades[] = {NEWBORN, YOUNG, YOUNG, ADULT, OLD, DEAD};
    for (int r = 0; r < 6; r += 2) {
        for (int c = 0; pixels[r][c] != '\0'; c++) {
            draw_pair(line + r / 2, col + c, pixels[r][c] == '#' ? shades[r] : DEAD, pixels[r + 1][c] == '#' ? shades[r + 1] : DEAD);
        }
    }
}

static bool window_is_large_enough(void) {
    if (LINES >= MIN_LINES && COLS >= MIN_COLS) {
        return true;
    }
    erase();
    mvprintw(0, 0, "Agrandissez la fenêtre");
    mvprintw(1, 0, "%d x %d au moins (%d x %d)", MIN_COLS, MIN_LINES, COLS, LINES);
    refresh();
    return false;
}

/* -------------------------------------------------------------- horloge */

static volatile sig_atomic_t interrupted = 0;

static void on_signal(int number) {
    (void)number;
    interrupted = 1;
}

static long now_ms(void) {
    struct timespec time;
    clock_gettime(CLOCK_MONOTONIC, &time);
    return time.tv_sec * 1000L + time.tv_nsec / 1000000L;
}

/* Attend une touche, au plus jusqu'à l'échéance. Le monde avance à son rythme, et les touches répondent tout de suite. */
static int wait_key(long deadline) {
    const long left = deadline - now_ms();
    timeout(left > 0 ? (int)left : 0);
    return getch();
}

static bool leaving(int key) {
    return key == 'q' || key == 'Q' || key == KEY_ESCAPE;
}

/* ----------------------------------------------------------- simulation */

typedef struct {
    World world;
    World start; /* Le monde tel qu'il a été ouvert, pour « r » */
    History history;
    long trend[TREND];
    int trend_count;
    int period;
    int delay;
    bool running;
    int row, col;
    const char *name;
} Simulation;

static void observe(Simulation *sim) {
    sim->period = history_record(&sim->history, &sim->world);
    memmove(sim->trend, sim->trend + 1, sizeof(sim->trend) - sizeof(sim->trend[0]));
    sim->trend[TREND - 1] = world_population(&sim->world);
    if (sim->trend_count < TREND) {
        sim->trend_count++;
    }
}

static void restart_observation(Simulation *sim) {
    history_reset(&sim->history);
    sim->trend_count = 0;
    observe(sim);
}

static void advance(Simulation *sim) {
    world_step(&sim->world);
    observe(sim);
}

/* La population des dernières générations, sur autant de colonnes que la ligne en laisse. */
static void draw_trend(const Simulation *sim, int line, int room) {
    static const char *const bars[] = {"▁", "▂", "▃", "▄", "▅", "▆", "▇", "█"};
    const int count = sim->trend_count < room ? sim->trend_count : room;
    long highest = 1;
    for (int i = TREND - count; i < TREND; i++) {
        highest = sim->trend[i] > highest ? sim->trend[i] : highest;
    }
    for (int i = TREND - count; i < TREND; i++) {
        text(line, COLS - 1 - TREND + i, TITLE_PAIR, bars[sim->trend[i] * 7 / highest]);
    }
}

static void clear_line(int line) {
    move(line, 0);
    clrtoeol();
}

static void draw_status(const Simulation *sim) {
    const long population = sim->trend[TREND - 1];
    const bool wide = COLS >= 100;
    const int line = LINES - 2;
    char state[32], content[160];
    if (population == 0) {
        snprintf(state, sizeof(state), "éteint");
    } else if (sim->period == 1) {
        snprintf(state, sizeof(state), "stable");
    } else if (sim->period > 1) {
        snprintf(state, sizeof(state), "période %d", sim->period);
    } else {
        snprintf(state, sizeof(state), "%s", sim->running ? "évolue" : "pause");
    }

    clear_line(line);
    move(line, 1);
    if (wide && strlen(sim->name) < 28) { /* Sur une fenêtre étroite, seuls les chiffres restent */
        text(line, 1, TITLE_PAIR, sim->name);
        addstr("   ");
    }
    snprintf(content, sizeof(content), "génération %-5lu population %-4ld %s   ", sim->world.generation, population, state);
    text(line, getcurx(stdscr), TEXT_PAIR, content);
    if (wide) {
        snprintf(content, sizeof(content), "%d ms, bords %s ", sim->delay, sim->world.wrap ? "reliés" : "ouverts");
        text(line, getcurx(stdscr), SOFT_PAIR, content);
    }
    draw_trend(sim, line, COLS - 1 - getcurx(stdscr));

    static const char *const help[2][2] = {
        {"flèches et entrée : dessiner   s pas   espace lancer   q menu",
         "espace pause   s pas   + - vitesse   r reprendre   q menu"},
        {"flèches curseur   entrée ou clic : cellule   s pas   espace lancer   c vider   q menu",
         "espace pause   s pas   + - vitesse   b bords   r reprendre   g hasard   c vider   q menu"},
    };
    clear_line(line + 1);
    text(line + 1, 1, sim->running ? SOFT_PAIR : ALERT_PAIR, help[wide][sim->running]);
}

static void toggle(Simulation *sim, int row, int col) {
    world_set(&sim->world, row, col, world_get(&sim->world, row, col) == 0);
}

/* Un clic couvre deux cellules : des clics répétés donnent haut, bas, les deux, puis aucune. */
static void click(Simulation *sim) {
    MEVENT event;
    if (getmouse(&event) != OK || !(event.bstate & (BUTTON1_PRESSED | BUTTON1_CLICKED)) || event.y >= sim->world.rows / 2) {
        return;
    }
    const int row = event.y * 2;
    const int state = (world_get(&sim->world, row, event.x) != 0) + 2 * (world_get(&sim->world, row + 1, event.x) != 0);
    const int next = (state + 1) % 4;
    sim->running = false;
    world_set(&sim->world, row, event.x, next & 1);
    world_set(&sim->world, row + 1, event.x, next & 2);
    sim->row = next == 2 ? row + 1 : row;
    sim->col = event.x;
    restart_observation(sim);
}

/* Une touche pendant la simulation. Rend false pour revenir au menu. */
static bool handle_key(Simulation *sim, int key) {
    World *world = &sim->world;
    switch (key) {
        case ' ': case 'a': case 'A':
            sim->running = !sim->running;
            break;
        case 's': case 'S':
            sim->running = false;
            advance(sim);
            break;
        case '+': case '=': case 'z': case 'Z':
            sim->delay = sim->delay / 2 > MIN_DELAY ? sim->delay / 2 : MIN_DELAY;
            break;
        case '-': case 'e': case 'E':
            sim->delay = sim->delay * 2 < MAX_DELAY ? sim->delay * 2 : MAX_DELAY;
            break;
        case 'b': case 'B':
            world->wrap = !world->wrap;
            restart_observation(sim);
            break;
        case 'r': case 'R': {
            const int rows = world->rows, cols = world->cols;
            if (world_copy(world, &sim->start) && world_resize(world, rows, cols)) {
                restart_observation(sim);
            }
            break;
        }
        case 'g': case 'G':
            world_randomize(world, 25, (uint32_t)now_ms());
            world_copy(&sim->start, world);
            sim->name = "Soupe au hasard";
            restart_observation(sim);
            break;
        case 'c': case 'C':
            world_clear(world);
            sim->running = false;
            restart_observation(sim);
            break;
        case KEY_MOUSE:
            click(sim);
            break;
        case '\n': case '\r': case KEY_ENTER:
            if (!sim->running) {
                toggle(sim, sim->row, sim->col);
                restart_observation(sim);
            }
            break;
        case KEY_UP: case KEY_DOWN: case KEY_LEFT: case KEY_RIGHT:
            sim->running = false;
            sim->row = (sim->row + (key == KEY_DOWN) - (key == KEY_UP) + world->rows) % world->rows;
            sim->col = (sim->col + (key == KEY_RIGHT) - (key == KEY_LEFT) + world->cols) % world->cols;
            break;
        case KEY_RESIZE:
            if (LINES >= MIN_LINES && COLS >= MIN_COLS && world_resize(world, 2 * (LINES - 2), COLS)) {
                sim->row = sim->row < world->rows ? sim->row : world->rows - 1;
                sim->col = sim->col < world->cols ? sim->col : world->cols - 1;
                restart_observation(sim);
            }
            erase();
            break;
        default:
            return !leaving(key);
    }
    return true;
}

/* Un monde à la taille de l'écran. Sans motif : une soupe au hasard ou, si blank, une page blanche. */
static void run_simulation(const Pattern *pattern, bool blank, bool *wrap) {
    Simulation sim = {.delay = START_DELAY, .running = !blank, .name = blank ? "Page blanche" : "Soupe au hasard"};
    if (!world_init(&sim.world, 2 * (LINES - 2), COLS, *wrap)) {
        return;
    }
    if (pattern != NULL) {
        world_place(&sim.world, pattern);
        sim.name = pattern->name;
    } else if (!blank) {
        world_randomize(&sim.world, 25, (uint32_t)now_ms());
    }
    if (!world_init(&sim.start, sim.world.rows, sim.world.cols, *wrap) || !world_copy(&sim.start, &sim.world)) {
        world_free(&sim.world);
        return;
    }
    sim.row = sim.world.rows / 2;
    sim.col = sim.world.cols / 2;
    restart_observation(&sim);

    long next = now_ms() + sim.delay;
    bool open = true;
    erase();
    while (open && !interrupted) {
        if (window_is_large_enough()) {
            draw_world(&sim.world, 0, 0, sim.running ? -2 : sim.row, sim.running ? -1 : sim.col);
            draw_status(&sim);
            refresh();
        }
        const int key = wait_key(next);
        const int delay = sim.delay;
        if (key != ERR) {
            open = handle_key(&sim, key);
        }
        if (sim.delay != delay) {
            next = now_ms() + sim.delay;
        } else if (now_ms() >= next) {
            if (sim.running) {
                advance(&sim);
            }
            next = now_ms() + sim.delay;
        }
    }
    *wrap = sim.world.wrap;
    world_free(&sim.start);
    world_free(&sim.world);
}

/* ----------------------------------------------------------------- menu */

typedef struct {
    Pattern *patterns;
    int pattern_count;
    int picked;
    bool wrap;
    World preview;
} Menu;

enum { RANDOM_ENTRY, FIRST_PATTERN };

/* La soupe, les motifs, la page blanche, les bords, quitter. */
static int blank_entry(const Menu *menu) { return FIRST_PATTERN + menu->pattern_count; }
static int wrap_entry(const Menu *menu) { return blank_entry(menu) + 1; }
static int quit_entry(const Menu *menu) { return blank_entry(menu) + 2; }

static const Pattern *picked_pattern(const Menu *menu) {
    const int index = menu->picked - FIRST_PATTERN;
    return index >= 0 && index < menu->pattern_count ? &menu->patterns[index] : NULL;
}

static void reset_preview(Menu *menu) {
    world_free(&menu->preview);
    if (LINES < MIN_LINES || COLS < MIN_COLS) {
        return;
    }
    if (world_init(&menu->preview, 2 * (LINES - MENU_TOP - 4), COLS - MENU_WIDTH - 5, menu->wrap)) {
        const Pattern *pattern = picked_pattern(menu);
        if (pattern != NULL) {
            world_place(&menu->preview, pattern);
        } else if (menu->picked == RANDOM_ENTRY) {
            world_randomize(&menu->preview, 25, 2024);
        }
    }
}

/* Les caractères Unicode plutôt que ACS_* : certains terminaux affichent « lqqk » à la place. */
static void draw_frame(int top, int left, int bottom, int right) {
    for (int c = left + 1; c < right; c++) {
        text(top, c, SOFT_PAIR, "─");
        text(bottom, c, SOFT_PAIR, "─");
    }
    for (int r = top + 1; r < bottom; r++) {
        text(r, left, SOFT_PAIR, "│");
        text(r, right, SOFT_PAIR, "│");
    }
    text(top, left, SOFT_PAIR, "┌");
    text(top, right, SOFT_PAIR, "┐");
    text(bottom, left, SOFT_PAIR, "└");
    text(bottom, right, SOFT_PAIR, "┘");
}

static void draw_menu(const Menu *menu) {
    const int total = quit_entry(menu) + 1;
    const int visible = LINES - MENU_TOP - 3;
    /* Une longue liste défile autour du choix */
    int first = menu->picked - visible / 2;
    first = first > total - visible ? total - visible : first;
    first = first < 0 ? 0 : first;

    erase();
    draw_title(1, 3);
    for (int i = first; i < total && i < first + visible; i++) {
        char label[MENU_WIDTH * 4];
        if (i == RANDOM_ENTRY) {
            snprintf(label, sizeof(label), "Soupe au hasard");
        } else if (i < blank_entry(menu)) {
            snprintf(label, sizeof(label), "%s", menu->patterns[i - FIRST_PATTERN].name);
        } else if (i == blank_entry(menu)) {
            snprintf(label, sizeof(label), "Page blanche, à dessiner");
        } else if (i == wrap_entry(menu)) {
            snprintf(label, sizeof(label), "Bords : %s", menu->wrap ? "reliés" : "ouverts");
        } else {
            snprintf(label, sizeof(label), "Quitter");
        }
        const int line = MENU_TOP + i - first;
        const int pair = i == menu->picked ? PICK_PAIR : i > blank_entry(menu) ? SOFT_PAIR : TEXT_PAIR;
        if (i == menu->picked) {
            attron(COLOR_PAIR(PICK_PAIR));
            mvhline(line, 2, ' ', MENU_WIDTH - 2);
            attroff(COLOR_PAIR(PICK_PAIR));
        }
        text(line, 3, pair, label);
    }
    if (menu->preview.cells != NULL) {
        const int left = MENU_WIDTH + 1;
        draw_frame(MENU_TOP - 1, left, LINES - 3, COLS - 3);
        draw_world(&menu->preview, MENU_TOP, left + 1, -2, -1);
    }
    text(LINES - 1, 3, SOFT_PAIR, "flèches choisir   entrée ouvrir   b bords   q quitter");
    refresh();
}

static void run_menu(Menu *menu) {
    reset_preview(menu);
    long next = now_ms() + PREVIEW_DELAY;
    while (!interrupted) {
        if (window_is_large_enough()) {
            draw_menu(menu);
        }
        const int key = wait_key(next);
        const int total = quit_entry(menu) + 1;
        const int before = menu->picked;
        if (key == KEY_DOWN || key == '\t') {
            menu->picked = (menu->picked + 1) % total;
        } else if (key == KEY_UP) {
            menu->picked = (menu->picked + total - 1) % total;
        } else if (key == KEY_HOME) {
            menu->picked = 0;
        } else if (key == KEY_END) {
            menu->picked = total - 1;
        } else if (leaving(key)) {
            return;
        }
        const bool enter = key == '\n' || key == '\r' || key == KEY_ENTER;
        if (key == 'b' || key == 'B' || (enter && menu->picked == wrap_entry(menu))) {
            menu->wrap = !menu->wrap;
            reset_preview(menu);
        } else if (enter && menu->picked == quit_entry(menu)) {
            return;
        } else if (enter && LINES >= MIN_LINES && COLS >= MIN_COLS) {
            run_simulation(picked_pattern(menu), menu->picked == blank_entry(menu), &menu->wrap);
            reset_preview(menu);
        } else if (key == KEY_RESIZE || menu->picked != before) {
            reset_preview(menu);
        }
        if (now_ms() >= next) {
            if (menu->preview.cells != NULL) {
                world_step(&menu->preview);
            }
            next = now_ms() + PREVIEW_DELAY;
        }
    }
}

/* ---------------------------------------------------------------- entrée */

int ui_run(const Pattern *start, bool wrap) {
    setlocale(LC_ALL, "");
    if (strcmp(nl_langinfo(CODESET), "UTF-8") != 0) {
        setlocale(LC_CTYPE, "C.UTF-8"); /* Sans UTF-8, les demi-blocs et les accents seraient illisibles */
    }
    const struct sigaction action = {.sa_handler = on_signal};
    sigaction(SIGINT, &action, NULL);
    sigaction(SIGTERM, &action, NULL);
    sigaction(SIGHUP, &action, NULL);

    SCREEN *screen = newterm(NULL, stdout, stdin);
    if (screen == NULL) {
        fputs("Ce terminal n'est pas reconnu : essayez TERM=xterm-256color.\n", stderr);
        return EXIT_FAILURE;
    }
    cbreak();
    noecho();
    curs_set(0);
    keypad(stdscr, TRUE);
    set_escdelay(40);
    mouseinterval(0);
    mousemask(BUTTON1_PRESSED | BUTTON1_CLICKED, NULL);
    set_up_colors();

    Menu menu = {.wrap = wrap};
    menu.pattern_count = pattern_load_all(pattern_directory(), &menu.patterns);
    if (start != NULL) {
        run_simulation(start, false, &menu.wrap);
    }
    run_menu(&menu);

    world_free(&menu.preview);
    pattern_free_all(menu.patterns, menu.pattern_count);
    endwin();
    delscreen(screen);
    return EXIT_SUCCESS;
}
