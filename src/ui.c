#include "game_of_life.h"

#include <ncurses.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INFO_WIDTH 26
#define MIN_TERM_ROWS (GRID_ROWS + 2)
#define MIN_TERM_COLS (GRID_COLS + 2 + INFO_WIDTH + 1)

typedef enum {
    APP_MENU = 0,
    APP_SIMULATION = 1,
    APP_QUIT = 2
} AppState;

static void draw_animated_banner(int frame) {
    static const char *const banner_lines[4][5] = {
        {
            "   O   OOOO O   O    OO   OOOO    O         O     O       O  O  OOOO",
            "   O   O    O   O    O  O O       O        O O     O     O   O  O   ",
            "   O   OO   O   O    O  O OO      O       OOOOO     O   O    O  OO  ",
            "O  O   O    O   O    O  O O       O      O     O     O O     O  O   ",
            " OO    OOOO  OOO     OOO  OOOO    OOOO  O       O     O      O  OOOO"
        },
        {
            "   O   OOOO OOO O    OOO  OOOO    O         O     O       O  O  OOOO",
            "        O     O      O    O       O        O O     O     O   O  O   ",
            "   O    O   OOO         O OO      O       OOOOO     O   O    O  OO  ",
            "O  O    O    O   O    O           O      O     O     O O     O  O   ",
            "        OOOO   OOO    OOO   OOO    OOOO  O       O     O      O  OOOO"
        },
        {
            "       OOOO O   O     O   OOOO             O     O       O  O  O  O ",
            "   O        O   O    O  O O       O       O O     O     O   O  O    ",
            "   O   OO   O   O       O  O      O       O  OO     O       O  OO   ",
            "O  O            O    O  O O              O             O     O  O   ",
            " O     OOOO  OOO     OOO  OOOO    O OO  O       O     O      O  OOOO"
        },
        {
            "        OOO   O       O    OOO    O         O     O       O  O  OOOO",
            "   O     O    O       O    O       O        O O     O     O   O   O ",
            "   O     O    O       O    OO      O       OOOOO     O   O    O   O ",
            "   O     O    O       O    OO      O       OOOOO     O   O    O   O ",
            "        OOO   OOO     O    OOOO    OOOO    O     O    O O     O  OOOO"
        }
    };

    int f = frame % 4;
    mvprintw(1, 2, "----------------------------------------------------------------------------");
    for (int i = 0; i < 5; i++) {
        if (i == 0 || i == 3 || i == 4) {
            attron(COLOR_PAIR(1));
        }
        mvprintw(2 + i, 5, "%s", banner_lines[f][i]);
        if (i == 0 || i == 3 || i == 4) {
            attroff(COLOR_PAIR(1));
        }
    }
    mvprintw(7, 2, "----------------------------------------------------------------------------");
}

static int load_pattern_selector(Grid *grid, char *active_label, size_t label_size) {
    static const struct {
        const char *label;
        const char *path;
    } candidates[] = {
        { "Planeur (patterns/glider.cells)", "patterns/glider.cells" },
        { "Pulsar (patterns/pulsar.cells)", "patterns/pulsar.cells" },
        { "Pentadecathlon (patterns/pentadecathlon.cells)", "patterns/pentadecathlon.cells" },
        { "R-Pentomino (patterns/r_pentomino.cells)", "patterns/r_pentomino.cells" },
        { "Canon de Gosper (patterns/gosper_glider_gun.cells)", "patterns/gosper_glider_gun.cells" },
        { "Motif historique (Motif.txt)", "Motif.txt" }
    };
    const int n_candidates = (int)(sizeof(candidates) / sizeof(candidates[0]));

    nodelay(stdscr, FALSE);
    clear();
    attron(A_BOLD | COLOR_PAIR(2));
    mvprintw(2, 4, "Charger un motif depuis un fichier :");
    attroff(A_BOLD | COLOR_PAIR(2));

    for (int i = 0; i < n_candidates; i++) {
        mvprintw(4 + i, 6, "%d - %s", i + 1, candidates[i].label);
    }
    mvprintw(4 + n_candidates + 1, 6, "0 - Retour au menu");
    mvprintw(4 + n_candidates + 3, 4, "Votre choix : ");
    refresh();

    while (1) {
        int ch = getch();
        if (ch == '0' || ch == 27) {
            return -1;
        }
        if (ch >= '1' && ch <= '0' + n_candidates) {
            int idx = ch - '1';
            if (grid_load_file(grid, candidates[idx].path) == 0) {
                snprintf(active_label, label_size, "%s", candidates[idx].path);
                return 0;
            }
            attron(COLOR_PAIR(3));
            mvprintw(4 + n_candidates + 5, 4, "Fichier introuvable : %s (verifiez le repertoire courant).", candidates[idx].path);
            attroff(COLOR_PAIR(3));
            refresh();
        }
    }
}

static AppState run_menu(Grid *grid, char *active_label, size_t label_size) {
    nodelay(stdscr, TRUE);
    int frame = 0;

    while (1) {
        erase();
        attron(A_BOLD);
        draw_animated_banner(frame);
        attroff(A_BOLD);

        attron(A_BOLD | COLOR_PAIR(2));
        mvprintw(9, 4, "Menu principal :");
        attroff(A_BOLD | COLOR_PAIR(2));

        mvprintw(11, 6, "1 - Grille aleatoire (25%%)");
        mvprintw(12, 6, "2 - Motif par fichier (.cells / Motif.txt)");
        mvprintw(13, 6, "3 - Canon de planeurs (Gosper)");
        mvprintw(14, 6, "4 - Pulsar (oscillateur periode 3)");
        mvprintw(15, 6, "5 - Pentadecathlon (oscillateur periode 15)");
        mvprintw(16, 6, "6 - R-Pentomino (mathusalem)");
        mvprintw(17, 6, "b - Basculer les bords [Actuel : %s]",
                 grid->boundary == BOUNDARY_TOROIDAL ? "Torique" : "Fixes");
        mvprintw(18, 6, "q - Quitter");
        mvprintw(20, 4, "Appuyez sur une touche (1-6, b ou q)...");
        refresh();

        for (int tick = 0; tick < 5; tick++) {
            int ch = getch();
            if (ch == 'q' || ch == 'Q') {
                return APP_QUIT;
            }
            if (ch == 'b' || ch == 'B') {
                grid->boundary = (grid->boundary == BOUNDARY_TOROIDAL)
                                     ? BOUNDARY_FIXED
                                     : BOUNDARY_TOROIDAL;
                break;
            }
            if (ch == '1') {
                grid_load_preset(grid, PRESET_RANDOM);
                snprintf(active_label, label_size, "%s", preset_name(PRESET_RANDOM));
                return APP_SIMULATION;
            }
            if (ch == '2') {
                if (load_pattern_selector(grid, active_label, label_size) == 0) {
                    return APP_SIMULATION;
                }
                nodelay(stdscr, TRUE);
                break;
            }
            if (ch == '3') {
                grid_load_preset(grid, PRESET_GOSPER_GUN);
                snprintf(active_label, label_size, "%s", preset_name(PRESET_GOSPER_GUN));
                return APP_SIMULATION;
            }
            if (ch == '4') {
                grid_load_preset(grid, PRESET_PULSAR);
                snprintf(active_label, label_size, "%s", preset_name(PRESET_PULSAR));
                return APP_SIMULATION;
            }
            if (ch == '5') {
                grid_load_preset(grid, PRESET_PENTADECATHLON);
                snprintf(active_label, label_size, "%s", preset_name(PRESET_PENTADECATHLON));
                return APP_SIMULATION;
            }
            if (ch == '6') {
                grid_load_preset(grid, PRESET_R_PENTOMINO);
                snprintf(active_label, label_size, "%s", preset_name(PRESET_R_PENTOMINO));
                return APP_SIMULATION;
            }
            napms(80);
        }
        frame++;
    }
}

static void draw_game_grid(WINDOW *win, const Grid *grid, int cursor_r, int cursor_c, int show_cursor) {
    werase(win);
    box(win, 0, 0);
    for (int r = 0; r < GRID_ROWS; r++) {
        for (int c = 0; c < GRID_COLS; c++) {
            int is_cursor = show_cursor && (r == cursor_r && c == cursor_c);
            if (is_cursor) {
                wattron(win, A_REVERSE | COLOR_PAIR(2));
                mvwaddch(win, r + 1, c + 1, grid->cells[r][c] ? 'O' : '+');
                wattroff(win, A_REVERSE | COLOR_PAIR(2));
            } else if (grid->cells[r][c]) {
                wattron(win, COLOR_PAIR(1) | A_BOLD);
                mvwaddch(win, r + 1, c + 1, 'O');
                wattroff(win, COLOR_PAIR(1) | A_BOLD);
            }
        }
    }
    wrefresh(win);
}

static void draw_info_panel(WINDOW *win,
                            const Grid *grid,
                            const char *label,
                            unsigned long generation,
                            int delay_ms,
                            int mode_auto,
                            int steady_state) {
    werase(win);
    box(win, 0, 0);

    wattron(win, COLOR_PAIR(1) | A_BOLD);
    mvwprintw(win, 1, 2, "JEU DE LA VIE (Conway)");
    wattroff(win, COLOR_PAIR(1) | A_BOLD);

    mvwprintw(win, 3, 2, "Motif :");
    wattron(win, COLOR_PAIR(2));
    mvwprintw(win, 4, 2, "%.22s", label);
    wattroff(win, COLOR_PAIR(2));

    int pop = grid_population(grid);
    const char *state_str = (pop == 0) ? "EXTINCT" : (steady_state ? "STABLE " : (mode_auto ? "AUTO   " : "PAUSE  "));
    mvwprintw(win, 6, 2, "Etat  : %s", state_str);
    mvwprintw(win, 7, 2, "Bords : %s", grid->boundary == BOUNDARY_TOROIDAL ? "Torique" : "Fixes  ");
    mvwprintw(win, 8, 2, "Gen.  : %lu", generation);
    mvwprintw(win, 9, 2, "Pop.  : %d", pop);
    mvwprintw(win, 10, 2, "Delai : %d ms", delay_ms);

    wattron(win, COLOR_PAIR(1) | A_BOLD);
    mvwprintw(win, 12, 2, "Controles :");
    wattroff(win, COLOR_PAIR(1) | A_BOLD);

    mvwprintw(win, 13, 2, "a / Espace : auto/pause");
    mvwprintw(win, 14, 2, "s : +1 generation");
    mvwprintw(win, 15, 2, "z : accelerer");
    mvwprintw(win, 16, 2, "e : ralentir");
    mvwprintw(win, 17, 2, "b : bords fixes/tore");
    mvwprintw(win, 18, 2, "r : reinitialiser");
    mvwprintw(win, 19, 2, "c : vider la grille");
    mvwprintw(win, 20, 2, "q : retour au menu");

    wattron(win, COLOR_PAIR(2));
    mvwprintw(win, 22, 2, "Edition (en PAUSE) :");
    wattroff(win, COLOR_PAIR(2));
    mvwprintw(win, 23, 2, "Fleches / Clic souris");
    mvwprintw(win, 24, 2, "Entree  : basculer cel.");

    wrefresh(win);
}

static AppState run_simulation(Grid *grid, const char *label) {
    Grid initial_snapshot;
    Grid prev_grid;
    Grid scratch;
    grid_copy(&initial_snapshot, grid);
    grid_copy(&prev_grid, grid);
    grid_init(&scratch, grid->boundary);

    unsigned long generation = 0;
    int delay_ms = DEFAULT_DELAY_MS;
    int mode_auto = 1;
    int steady_state = 0;
    int cursor_r = GRID_ROWS / 2;
    int cursor_c = GRID_COLS / 2;

    clear();
    refresh();
    curs_set(0);
    nodelay(stdscr, TRUE);

    WINDOW *game_win = newwin(GRID_ROWS + 2, GRID_COLS + 2, 0, 0);
    WINDOW *info_win = newwin(GRID_ROWS + 2, INFO_WIDTH, 0, GRID_COLS + 3);
    if (!game_win || !info_win) {
        if (game_win) delwin(game_win);
        if (info_win) delwin(info_win);
        return APP_MENU;
    }

    while (1) {
        int ch;
        int should_quit = 0;

        /* Drain pending input so fast typing feels responsive */
        while ((ch = getch()) != ERR) {
            switch (ch) {
                case 'q':
                case 'Q':
                    should_quit = 1;
                    break;
                case 'a':
                case 'A':
                case ' ':
                    mode_auto = !mode_auto;
                    break;
                case 'z':
                case 'Z':
                case '+':
                    delay_ms = (delay_ms > MIN_DELAY_MS) ? delay_ms / 2 : MIN_DELAY_MS;
                    if (delay_ms < MIN_DELAY_MS) delay_ms = MIN_DELAY_MS;
                    break;
                case 'e':
                case 'E':
                case '-':
                    delay_ms = (delay_ms < MAX_DELAY_MS) ? delay_ms * 2 : MAX_DELAY_MS;
                    if (delay_ms > MAX_DELAY_MS) delay_ms = MAX_DELAY_MS;
                    break;
                case 's':
                case 'S':
                    grid_copy(&prev_grid, grid);
                    grid_step(grid, &scratch);
                    generation++;
                    steady_state = grid_equals(grid, &prev_grid);
                    break;
                case 'b':
                case 'B':
                    grid->boundary = (grid->boundary == BOUNDARY_TOROIDAL)
                                         ? BOUNDARY_FIXED
                                         : BOUNDARY_TOROIDAL;
                    steady_state = 0;
                    break;
                case 'r':
                case 'R':
                    grid_copy(grid, &initial_snapshot);
                    generation = 0;
                    steady_state = 0;
                    break;
                case 'c':
                case 'C':
                    grid_clear(grid);
                    generation = 0;
                    mode_auto = 0;
                    steady_state = 0;
                    break;
                case KEY_UP:
                    if (!mode_auto) cursor_r = (cursor_r - 1 + GRID_ROWS) % GRID_ROWS;
                    break;
                case KEY_DOWN:
                    if (!mode_auto) cursor_r = (cursor_r + 1) % GRID_ROWS;
                    break;
                case KEY_LEFT:
                    if (!mode_auto) cursor_c = (cursor_c - 1 + GRID_COLS) % GRID_COLS;
                    break;
                case KEY_RIGHT:
                    if (!mode_auto) cursor_c = (cursor_c + 1) % GRID_COLS;
                    break;
                case '\n':
                case '\r':
                case KEY_ENTER:
                    if (!mode_auto) {
                        grid->cells[cursor_r][cursor_c] = !grid->cells[cursor_r][cursor_c];
                        steady_state = 0;
                    }
                    break;
                case KEY_MOUSE: {
                    MEVENT ev;
                    if (!mode_auto && getmouse(&ev) == OK) {
                        int mr = ev.y - 1;
                        int mc = ev.x - 1;
                        if (mr >= 0 && mr < GRID_ROWS && mc >= 0 && mc < GRID_COLS) {
                            cursor_r = mr;
                            cursor_c = mc;
                            grid->cells[mr][mc] = !grid->cells[mr][mc];
                            steady_state = 0;
                        }
                    }
                    break;
                }
                case KEY_RESIZE:
                    clear();
                    refresh();
                    break;
                default:
                    break;
            }
            if (should_quit) {
                break;
            }
        }

        if (should_quit) {
            break;
        }

        draw_game_grid(game_win, grid, cursor_r, cursor_c, !mode_auto);
        draw_info_panel(info_win, grid, label, generation, delay_ms, mode_auto, steady_state);

        if (mode_auto && !steady_state) {
            grid_copy(&prev_grid, grid);
            grid_step(grid, &scratch);
            generation++;
            if (grid_equals(grid, &prev_grid)) {
                steady_state = 1;
                mode_auto = 0;
            }
        }

        napms(delay_ms);
    }

    delwin(game_win);
    delwin(info_win);
    nodelay(stdscr, FALSE);
    curs_set(1);
    return APP_MENU;
}

int ui_run(const char *initial_pattern_path, BoundaryMode initial_boundary) {
    if (initscr() == NULL) {
        fprintf(stderr, "Erreur : impossible d'initialiser ncurses.\n");
        return 1;
    }

    int max_y = 0, max_x = 0;
    getmaxyx(stdscr, max_y, max_x);
    if (max_y < MIN_TERM_ROWS || max_x < MIN_TERM_COLS) {
        endwin();
        fprintf(stderr,
                "Terminal trop petit (%dx%d). Minimum requis : %dx%d.\n",
                max_x, max_y, MIN_TERM_COLS, MIN_TERM_ROWS);
        return 1;
    }

    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    mousemask(BUTTON1_PRESSED | BUTTON1_CLICKED, NULL);

    if (has_colors()) {
        start_color();
        init_pair(1, COLOR_GREEN, COLOR_BLACK);
        init_pair(2, COLOR_CYAN, COLOR_BLACK);
        init_pair(3, COLOR_RED, COLOR_BLACK);
    }

    Grid grid;
    grid_init(&grid, initial_boundary);

    char label[128] = "Aucun";
    AppState state = APP_MENU;

    if (initial_pattern_path != NULL) {
        if (grid_load_file(&grid, initial_pattern_path) != 0) {
            endwin();
            fprintf(stderr, "Erreur : impossible d'ouvrir le fichier '%s'.\n", initial_pattern_path);
            return 1;
        }
        snprintf(label, sizeof(label), "%s", initial_pattern_path);
        state = APP_SIMULATION;
    }

    while (state != APP_QUIT) {
        if (state == APP_MENU) {
            state = run_menu(&grid, label, sizeof(label));
        } else if (state == APP_SIMULATION) {
            state = run_simulation(&grid, label);
        }
    }

    endwin();
    return 0;
}
