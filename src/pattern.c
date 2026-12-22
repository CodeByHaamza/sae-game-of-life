#include "pattern.h"

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define FILE_MAX_BYTES (4 * 1024 * 1024)

/* ------------------------------------------------------------ lecture */

static char *read_file(const char *path, char *error, size_t error_size) {
    char *text = NULL;
    FILE *file = fopen(path, "rb");
    if (file == NULL) {
        snprintf(error, error_size, "%s : %s", path, strerror(errno));
        return NULL;
    }
    text = malloc(FILE_MAX_BYTES + 1);
    if (text == NULL) {
        snprintf(error, error_size, "mémoire insuffisante");
    } else {
        const size_t length = fread(text, 1, FILE_MAX_BYTES, file);
        if (ferror(file)) { /* Un dossier s'ouvre, mais ne se lit pas */
            snprintf(error, error_size, "%s : %s", path, strerror(errno));
            free(text);
            text = NULL;
        } else {
            text[length] = '\0';
        }
    }
    fclose(file);
    return text;
}

static bool allocate(Pattern *pattern, int rows, int cols, char *error, size_t error_size) {
    if (rows < 1 || cols < 1) {
        snprintf(error, error_size, "motif vide");
        return false;
    }
    if (rows > PATTERN_MAX_SIDE || cols > PATTERN_MAX_SIDE) {
        snprintf(error, error_size, "motif trop grand (%d x %d, %d au plus)", cols, rows, PATTERN_MAX_SIDE);
        return false;
    }
    pattern->rows = rows;
    pattern->cols = cols;
    pattern->cells = calloc((size_t)rows * (size_t)cols, 1);
    if (pattern->cells == NULL) {
        snprintf(error, error_size, "mémoire insuffisante");
        return false;
    }
    return true;
}

static void set_name(Pattern *pattern, const char *text, size_t length) {
    while (length > 0 && isspace((unsigned char)*text)) {
        text++;
        length--;
    }
    if (length == 0) {
        return;
    }
    const size_t longest = sizeof(pattern->name) - 1;
    if (length > longest) {
        length = longest;
        while (length > 0 && ((unsigned char)text[length] & 0xC0) == 0x80) {
            length--; /* Ne pas couper un caractère accentué en deux */
        }
    }
    memcpy(pattern->name, text, length);
    pattern->name[length] = '\0';
}

/* La longueur d'une ligne, sans son retour ni ses blancs de fin. */
static size_t line_length(const char *line) {
    size_t length = strcspn(line, "\n");
    while (length > 0 && isspace((unsigned char)line[length - 1])) {
        length--;
    }
    return length;
}

static const char *next_line(const char *line) {
    line += strcspn(line, "\n");
    return *line == '\n' ? line + 1 : line;
}

/* ------------------------------------------------------ format .cells */

/* « ! » ouvre un commentaire ; ailleurs, O * 0 1 et # sont des cellules vivantes. */
static bool parse_cells(const char *text, Pattern *pattern, char *error, size_t error_size) {
    int rows = 0, last = 0, cols = 0;
    for (const char *line = text; *line != '\0'; line = next_line(line)) {
        const size_t length = line_length(line);
        if (*line == '!') {
            const char *name = line + 1 + strspn(line + 1, " ");
            if (strncmp(name, "Name:", 5) == 0 && line + length > name + 5) {
                set_name(pattern, name + 5, (size_t)(line + length - (name + 5)));
            }
            continue;
        }
        rows++;
        if (length > 0) {
            last = rows; /* Les lignes vides de la fin ne comptent pas */
        }
        if (length > PATTERN_MAX_SIDE) {
            cols = PATTERN_MAX_SIDE + 1;
        } else if ((int)length > cols) {
            cols = (int)length;
        }
    }
    if (!allocate(pattern, last, cols, error, error_size)) {
        return false;
    }
    int row = 0;
    for (const char *line = text; *line != '\0' && row < last; line = next_line(line)) {
        if (*line == '!') {
            continue;
        }
        const size_t length = line_length(line);
        for (size_t c = 0; c < length; c++) {
            if (strchr("Oo0*1#", line[c]) != NULL) {
                pattern->cells[(size_t)row * (size_t)cols + c] = 1;
            } else if (strchr(". -_", line[c]) == NULL) {
                snprintf(error, error_size, "caractère inattendu ligne %d, colonne %zu", row + 1, c + 1);
                return false;
            }
        }
        row++;
    }
    return true;
}

/* -------------------------------------------------------- format .rle */

/* « 3o$b!» : trois vivantes, à la ligne, une morte, fin. */
static bool parse_rle(const char *text, Pattern *pattern, char *error, size_t error_size) {
    const char *line = text;
    while (*line == '#') {
        if (line[1] == 'N') {
            set_name(pattern, line + 2, line_length(line) - 2);
        }
        line = next_line(line);
    }
    int rows = 0, cols = 0;
    if (sscanf(line, " x = %6d , y = %6d", &cols, &rows) != 2) {
        snprintf(error, error_size, "en-tête RLE illisible");
        return false;
    }
    if (!allocate(pattern, rows, cols, error, error_size)) {
        return false;
    }
    int row = 0, col = 0, run = 0;
    for (const char *p = next_line(line); *p != '\0' && *p != '!'; p++) {
        if (isspace((unsigned char)*p)) {
            continue;
        }
        if (isdigit((unsigned char)*p)) {
            run = run * 10 + (*p - '0');
            if (run > PATTERN_MAX_SIDE) {
                snprintf(error, error_size, "répétition trop longue dans le RLE");
                return false;
            }
            continue;
        }
        const int count = run > 0 ? run : 1;
        run = 0;
        if (*p == '$') {
            row += count;
            col = 0;
        } else if (*p == 'b' || *p == 'o') {
            if (row >= rows || col + count > cols) {
                snprintf(error, error_size, "le motif RLE dépasse la taille annoncée (%d x %d)", cols, rows);
                return false;
            }
            memset(pattern->cells + (size_t)row * (size_t)cols + col, *p == 'o', (size_t)count);
            col += count;
        } else {
            snprintf(error, error_size, "caractère inattendu dans le RLE : « %c »", isprint((unsigned char)*p) ? *p : '?');
            return false;
        }
    }
    return true;
}

/* À défaut de nom dans le fichier, « r_pentomino.cells » devient « r pentomino ». */
static void name_from_path(Pattern *pattern, const char *path) {
    const char *slash = strrchr(path, '/');
    const char *file = slash != NULL ? slash + 1 : path;
    set_name(pattern, file, strcspn(file, "."));
    for (char *c = pattern->name; *c != '\0'; c++) {
        if (*c == '_') {
            *c = ' ';
        }
    }
}

bool pattern_load(const char *path, Pattern *pattern, char *error, size_t error_size) {
    *pattern = (Pattern){.rows = 0};
    char *text = read_file(path, error, error_size);
    if (text == NULL) {
        return false;
    }
    name_from_path(pattern, path);
    const char *body = text;
    while (*body == '#' && body[1] != '\0' && isupper((unsigned char)body[1])) {
        body = next_line(body);
    }
    const bool rle = body[strspn(body, " ")] == 'x';
    const bool loaded = rle ? parse_rle(text, pattern, error, error_size) : parse_cells(text, pattern, error, error_size);
    free(text);
    if (!loaded) {
        pattern_free(pattern);
    }
    return loaded;
}

void pattern_free(Pattern *pattern) {
    free(pattern->cells);
    pattern->cells = NULL;
}

/* ----------------------------------------------------------- dossiers */

static bool is_directory(const char *path) {
    struct stat info;
    return stat(path, &info) == 0 && S_ISDIR(info.st_mode);
}

const char *pattern_directory(void) {
    const char *chosen = getenv("LIFE_PATTERNS");
    if (chosen != NULL && *chosen != '\0') {
        return chosen;
    }
    if (is_directory("patterns")) {
        return "patterns";
    }
    char program[4096];
    const ssize_t length = readlink("/proc/self/exe", program, sizeof(program) - 1);
    if (length > 0) {
        static char beside[sizeof(program) + 32];
        program[length] = '\0';
        *strrchr(program, '/') = '\0';
        snprintf(beside, sizeof(beside), "%s/../patterns", program);
        if (is_directory(beside)) {
            return beside;
        }
        snprintf(beside, sizeof(beside), "%s/../share/life/patterns", program);
        if (is_directory(beside)) {
            return beside;
        }
    }
    return "patterns";
}

static int is_pattern_file(const struct dirent *entry) {
    const char *dot = strrchr(entry->d_name, '.');
    return entry->d_name[0] != '.' && dot != NULL && (strcmp(dot, ".cells") == 0 || strcmp(dot, ".rle") == 0);
}

int pattern_load_all(const char *directory, Pattern **patterns) {
    struct dirent **entries = NULL;
    const int found = scandir(directory, &entries, is_pattern_file, alphasort);
    *patterns = found > 0 ? calloc((size_t)found, sizeof(**patterns)) : NULL;
    int count = 0;
    for (int i = 0; i < found; i++) {
        char path[4096 + 256], error[160];
        snprintf(path, sizeof(path), "%s/%s", directory, entries[i]->d_name);
        if (*patterns != NULL && pattern_load(path, &(*patterns)[count], error, sizeof(error))) {
            count++;
        }
        free(entries[i]);
    }
    free(entries);
    return count;
}

void pattern_free_all(Pattern *patterns, int count) {
    for (int i = 0; i < count; i++) {
        pattern_free(&patterns[i]);
    }
    free(patterns);
}
