#include <ncurses.h>
#include <stdlib.h>
#include <dirent.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#include <locale.h>
#include <stdbool.h>
#include <stdio.h>
#include <ctype.h>
#include <errno.h>

#define APP_VERSION "1.0"
#define MAX_FILES 2048
#define NAME_LEN 256

#define COLOR_HEADER 1
#define COLOR_DIR    2
#define COLOR_ZIP    3
#define COLOR_7Z     4
#define COLOR_RAR    5
#define COLOR_TAR    6
#define COLOR_GZIP   7
#define COLOR_OTHER  8

typedef enum {
    KIND_OTHER = 0,
    KIND_DIR,
    KIND_ZIP,
    KIND_7Z,
    KIND_RAR,
    KIND_TAR,
    KIND_GZIP
} FileKind;

typedef enum {
    FILTER_ALL = 0,
    FILTER_ARCHIVES,
    FILTER_ZIP,
    FILTER_7Z,
    FILTER_COUNT
} FileFilter;

typedef struct {
    char name[NAME_LEN];
    bool is_dir;
    FileKind kind;
} FileEntry;

static bool hide_dots = true;
static FileFilter current_filter = FILTER_ALL;
static char status_msg[256] = "";

static void set_status(const char *msg) {
    if (msg) {
        snprintf(status_msg, sizeof(status_msg), "%s", msg);
    } else {
        status_msg[0] = '\0';
    }
}

static bool has_suffix_ci(const char *s, const char *suffix) {
    size_t slen = strlen(s);
    size_t xlen = strlen(suffix);
    if (xlen > slen) return false;
    return strcasecmp(s + slen - xlen, suffix) == 0;
}

static FileKind detect_kind(const char *name, bool is_dir) {
    if (is_dir) return KIND_DIR;
    if (has_suffix_ci(name, ".zip")) return KIND_ZIP;
    if (has_suffix_ci(name, ".7z")) return KIND_7Z;
    if (has_suffix_ci(name, ".rar")) return KIND_RAR;
    if (has_suffix_ci(name, ".tar") || has_suffix_ci(name, ".tar.xz") ||
        has_suffix_ci(name, ".tar.gz") || has_suffix_ci(name, ".tar.bz2")) return KIND_TAR;
    if (has_suffix_ci(name, ".gz") || has_suffix_ci(name, ".tgz") ||
        has_suffix_ci(name, ".bz2") || has_suffix_ci(name, ".xz")) return KIND_GZIP;
    return KIND_OTHER;
}

static bool is_archive_kind(FileKind kind) {
    return kind == KIND_ZIP || kind == KIND_7Z || kind == KIND_RAR ||
           kind == KIND_TAR || kind == KIND_GZIP;
}

static bool passes_filter(const FileEntry *entry) {
    if (entry->is_dir) return true;  // Always keep folders visible so navigation still works.

    switch (current_filter) {
        case FILTER_ALL:      return true;
        case FILTER_ARCHIVES: return is_archive_kind(entry->kind);
        case FILTER_ZIP:      return entry->kind == KIND_ZIP;
        case FILTER_7Z:       return entry->kind == KIND_7Z;
        default:              return true;
    }
}

static const char *filter_name(FileFilter filter) {
    switch (filter) {
        case FILTER_ALL:      return "All";
        case FILTER_ARCHIVES: return "Archives";
        case FILTER_ZIP:      return "ZIP";
        case FILTER_7Z:       return "7Z";
        default:              return "All";
    }
}

static int color_for_kind(FileKind kind) {
    switch (kind) {
        case KIND_DIR:  return COLOR_DIR;
        case KIND_ZIP:  return COLOR_ZIP;
        case KIND_7Z:   return COLOR_7Z;
        case KIND_RAR:  return COLOR_RAR;
        case KIND_TAR:  return COLOR_TAR;
        case KIND_GZIP: return COLOR_GZIP;
        default:        return COLOR_OTHER;
    }
}

static int compare_entries(const void *a, const void *b) {
    const FileEntry *fa = (const FileEntry *)a;
    const FileEntry *fb = (const FileEntry *)b;

    if (fa->is_dir != fb->is_dir) return fb->is_dir - fa->is_dir;
    return strcasecmp(fa->name, fb->name);
}

static void draw_header(void) {
    attron(COLOR_PAIR(COLOR_HEADER) | A_BOLD);
    mvprintw(0, 1, "7777777        CCCCC  TTTTTTT UU   UU IIIII");
    mvprintw(1, 1, "    777 zzzzz CC    C   TTT   UU   UU  III ");
    mvprintw(2, 1, "   777    zz  CC        TTT   UU   UU  III ");
    mvprintw(3, 1, "  777    zz   CC    C   TTT   UU   UU  III ");
    mvprintw(4, 1, " 777    zzzzz  CCCCC    TTT    UUUUU  IIIII   v%s", APP_VERSION);
    attroff(COLOR_PAIR(COLOR_HEADER) | A_BOLD);
}

static void init_colors(void) {
    start_color();
    use_default_colors();

    init_pair(COLOR_HEADER, COLOR_CYAN, -1);
    init_pair(COLOR_DIR,    COLOR_CYAN, -1);
    init_pair(COLOR_ZIP,    COLOR_BLUE, -1);
    init_pair(COLOR_7Z,     COLOR_GREEN, -1);
    init_pair(COLOR_RAR,    COLOR_RED, -1);
    init_pair(COLOR_TAR,    COLOR_YELLOW, -1);
    init_pair(COLOR_GZIP,   COLOR_MAGENTA, -1);
    init_pair(COLOR_OTHER,  COLOR_WHITE, -1);
}

static int load_entries(FileEntry entries[], int max_entries) {
    DIR *dp = opendir(".");
    if (!dp) return -1;

    int count = 0;
    struct dirent *ep;

    while ((ep = readdir(dp)) != NULL && count < max_entries) {
        if (strcmp(ep->d_name, ".") == 0) continue;
        if (hide_dots && ep->d_name[0] == '.' && strcmp(ep->d_name, "..") != 0) continue;

        struct stat st;
        if (stat(ep->d_name, &st) != 0 && lstat(ep->d_name, &st) != 0) continue;

        FileEntry temp;
        snprintf(temp.name, sizeof(temp.name), "%s", ep->d_name);
        temp.is_dir = S_ISDIR(st.st_mode);
        temp.kind = detect_kind(temp.name, temp.is_dir);

        if (!passes_filter(&temp)) continue;

        entries[count++] = temp;
    }

    closedir(dp);
    qsort(entries, count, sizeof(FileEntry), compare_entries);
    return count;
}

static void clear_prompt_line(void) {
    move(LINES - 2, 0);
    clrtoeol();
    move(LINES - 1, 0);
    clrtoeol();
}

static bool get_input(const char *prompt, char *output, int max_len, bool mask) {
    clear_prompt_line();
    curs_set(1);
    noecho();

    mvprintw(LINES - 2, 1, "%s", prompt);
    clrtoeol();

    int i = 0;
    int ch;
    bool cancelled = false;

    while (i < max_len - 1) {
        ch = getch();
        if (ch == '\n' || ch == '\r' || ch == KEY_ENTER) break;
        if (ch == 27) {  // ESC cancels input.
            cancelled = true;
            i = 0;
            break;
        }
        if (ch == KEY_BACKSPACE || ch == 127 || ch == 8) {
            if (i > 0) {
                i--;
                int cy, cx;
                getyx(stdscr, cy, cx);
                if (cx > 0) {
                    mvaddch(cy, cx - 1, ' ');
                    move(cy, cx - 1);
                }
            }
        } else if (isprint(ch)) {
            output[i++] = (char)ch;
            addch(mask ? '*' : ch);
        }
    }

    output[i] = '\0';
    curs_set(0);
    return !cancelled;
}

static void print_argv(char *const argv[]) {
    for (int i = 0; argv[i] != NULL; i++) {
        if (strncmp(argv[i], "-p", 2) == 0 && argv[i][2] != '\0') {
            printf("%s-p********", i ? " " : "");
        } else {
            printf("%s%s", i ? " " : "", argv[i]);
        }
    }
    printf("\n\n");
}

static void execute_7z(const char *op, const char *archive, const char *target, const char *pass, const char *type) {
    char p_arg[260];
    char t_arg[64];
    char *argv[9];
    int argc = 0;

    argv[argc++] = "7z";
    argv[argc++] = (char *)op;

    if (archive && archive[0] != '\0') argv[argc++] = (char *)archive;
    if (target && target[0] != '\0') argv[argc++] = (char *)target;

    if (pass && pass[0] != '\0') {
        snprintf(p_arg, sizeof(p_arg), "-p%s", pass);
        argv[argc++] = p_arg;
    }
    if (type && type[0] != '\0') {
        snprintf(t_arg, sizeof(t_arg), "-t%s", type);
        argv[argc++] = t_arg;
    }
    argv[argc] = NULL;

    def_prog_mode();
    endwin();
    printf("\033[H\033[2J");
    fflush(stdout);
    printf("--- 7zCTUI v%s RUNNING ---\n", APP_VERSION);
    print_argv(argv);

    pid_t pid = fork();
    if (pid == 0) {
        execvp("7z", argv);
        perror("execvp 7z");
        _exit(127);
    } else if (pid > 0) {
        int status;
        waitpid(pid, &status, 0);
        if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
            set_status("7z finished successfully.");
        } else if (WIFEXITED(status)) {
            char msg[128];
            snprintf(msg, sizeof(msg), "7z exited with code %d.", WEXITSTATUS(status));
            set_status(msg);
        } else {
            set_status("7z terminated unexpectedly.");
        }
    } else {
        perror("fork");
        set_status("Failed to launch 7z process.");
    }

    printf("\nPress [ENTER] to return...");
    fflush(stdout);

    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {}

    reset_prog_mode();
    refresh();
}

static void draw_screen(FileEntry entries[], int count, int highlight, int start_line, int view_size) {
    char cwd[1024];
    if (!getcwd(cwd, sizeof(cwd))) snprintf(cwd, sizeof(cwd), "?");

    erase();
    draw_header();

    mvprintw(6, 1, "DIR: %s", cwd);
    mvprintw(7, 1, "[BKSP] Back | [M] Home | [H] %s Hidden | [R] Reload", hide_dots ? "Show" : "Hide");
    mvprintw(8, 1, "[F] Filter: %-8s | [ENT] List/Open | [X] Extract | [A] Add | [Q] Quit", filter_name(current_filter));
    mvprintw(9, 0, "------------------------------------------------------------");

    if (count == 0) {
        mvprintw(11, 2, "No files match this view. Press [F] to change filter or [R] to reload.");
    } else {
        for (int i = 0; i < view_size && (start_line + i) < count; i++) {
            int idx = start_line + i;
            int pair = color_for_kind(entries[idx].kind);

            if (idx == highlight) attron(A_REVERSE);
            attron(COLOR_PAIR(pair) | (entries[idx].is_dir ? A_BOLD : 0));
            mvprintw(i + 10, 2, "%-6s %s", entries[idx].is_dir ? "<DIR>" : "     ", entries[idx].name);
            attroff(COLOR_PAIR(pair) | (entries[idx].is_dir ? A_BOLD : 0));
            if (idx == highlight) attroff(A_REVERSE);
        }
    }

    if (status_msg[0] != '\0') {
        attron(COLOR_PAIR(COLOR_HEADER) | A_BOLD);
        mvprintw(LINES - 1, 1, "%s", status_msg);
        attroff(COLOR_PAIR(COLOR_HEADER) | A_BOLD);
    }

    refresh();
}

int main(void) {
    setlocale(LC_ALL, "");

    initscr();
    init_colors();
    noecho();
    cbreak();
    curs_set(0);
    keypad(stdscr, TRUE);
    set_escdelay(25);

    const char *home = getenv("HOME");
    if (home && home[0] != '\0') {
        if (chdir(home) != 0) {
            set_status("Could not enter HOME directory.");
        }
    }

    static FileEntry entries[MAX_FILES];
    int highlight = 0;
    int start_line = 0;

    while (1) {
        int count = load_entries(entries, MAX_FILES);
        if (count < 0) {
            endwin();
            fprintf(stderr, "7zCTUI: could not open current directory.\n");
            return 1;
        }

        if (count == 0) highlight = 0;
        else if (highlight >= count) highlight = count - 1;
        if (start_line > highlight) start_line = highlight;

        bool reload = false;
        while (!reload) {
            int max_y, max_x;
            getmaxyx(stdscr, max_y, max_x);
            (void)max_x;

            int view_size = max_y - 12;
            if (view_size < 1) view_size = 1;

            if (count > 0) {
                if (highlight < start_line) start_line = highlight;
                if (highlight >= start_line + view_size) start_line = highlight - view_size + 1;
            }

            draw_screen(entries, count, highlight, start_line, view_size);

            int c = getch();
            if (c == KEY_RESIZE) {
                continue;
            } else if (c == KEY_UP && highlight > 0) {
                highlight--;
            } else if (c == KEY_DOWN && highlight < count - 1) {
                highlight++;
            } else if (c == KEY_NPAGE && count > 0) {
                highlight += view_size;
                if (highlight >= count) highlight = count - 1;
            } else if (c == KEY_PPAGE && count > 0) {
                highlight -= view_size;
                if (highlight < 0) highlight = 0;
            } else if (c == KEY_BACKSPACE || c == 127 || c == 8) {
                if (chdir("..") == 0) {
                    highlight = 0;
                    start_line = 0;
                    set_status("");
                    reload = true;
                } else {
                    set_status("Cannot open parent directory.");
                }
            } else if (c == 'm' || c == 'M') {
                if (home && home[0] != '\0' && chdir(home) == 0) {
                    highlight = 0;
                    start_line = 0;
                    set_status("");
                    reload = true;
                } else {
                    set_status("Cannot open HOME directory.");
                }
            } else if (c == 'h' || c == 'H') {
                hide_dots = !hide_dots;
                highlight = 0;
                start_line = 0;
                set_status("");
                reload = true;
            } else if (c == 'f' || c == 'F') {
                current_filter = (FileFilter)((current_filter + 1) % FILTER_COUNT);
                highlight = 0;
                start_line = 0;
                set_status("");
                reload = true;
            } else if (c == 'r' || c == 'R') {
                set_status("Reloaded.");
                reload = true;
            } else if (c == 'q' || c == 'Q') {
                endwin();
                return 0;
            } else if ((c == 10 || c == '\r' || c == KEY_ENTER) && count > 0) {
                if (entries[highlight].is_dir) {
                    if (chdir(entries[highlight].name) == 0) {
                        highlight = 0;
                        start_line = 0;
                        set_status("");
                        reload = true;
                    } else {
                        set_status("Permission denied opening folder.");
                    }
                } else {
                    execute_7z("l", entries[highlight].name, NULL, NULL, NULL);
                    reload = true;
                }
            } else if ((c == 'x' || c == 'X') && count > 0) {
                if (entries[highlight].is_dir) {
                    set_status("Select an archive file to extract.");
                } else {
                    char pass[256];
                    if (get_input("Password (blank for none, ESC cancels): ", pass, sizeof(pass), true)) {
                        execute_7z("x", entries[highlight].name, NULL, pass, NULL);
                        reload = true;
                    } else {
                        set_status("Extraction cancelled.");
                    }
                }
            } else if ((c == 'a' || c == 'A') && count > 0) {
                if (strcmp(entries[highlight].name, "..") == 0) {
                    set_status("Cannot archive parent directory '..'.");
                    continue;
                }
                char name[256], pass[256], type[16];
                if (!get_input("Archive Name (no extension, ESC cancels): ", name, sizeof(name), false) || name[0] == '\0') {
                    set_status("Archive creation cancelled.");
                    continue;
                }

                if (!get_input("Password (blank for none, ESC cancels): ", pass, sizeof(pass), true)) {
                    set_status("Archive creation cancelled.");
                    continue;
                }
                if (!get_input("Format (zip/7z, default 7z): ", type, sizeof(type), false)) {
                    set_status("Archive creation cancelled.");
                    continue;
                }
                if (type[0] == '\0') snprintf(type, sizeof(type), "7z");

                char final_name[400];
                if (has_suffix_ci(name, ".zip") || has_suffix_ci(name, ".7z")) {
                    snprintf(final_name, sizeof(final_name), "%s", name);
                } else {
                    snprintf(final_name, sizeof(final_name), "%s.%s", name, type);
                }

                execute_7z("a", final_name, entries[highlight].name, pass, type);
                reload = true;
            }
        }
    }
}
