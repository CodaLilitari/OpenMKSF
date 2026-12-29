/* OpenMKSF's launcher, for Windows and Linux: both editions, their discs, levels and settings in one window.
 *
 * The window and its widgets are psyq-recomp's (tools/linux/ui.h), drawn in software. The look and the artwork are
 * Coda's, from the first launchers (Art.cs). What there is to set is in app/settings.tsv, which app/setup_game.py
 * reads as well: it checks the disc, builds the game and starts it with what settings.txt says.
 *
 * Copyright 2026 Andrei Kiralv. See LICENSE, LICENSE-ADDENDUM.md and NOTICE. C23 and SDL3, built by
 * psyq-recomp's packagers (tools/package_linux.py, tools/package_windows.py).
 */
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#else
#define _GNU_SOURCE
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#endif
#include <stdint.h>

#define GAME_NAME "OpenMKSF"

/* Both editions, each with its colours: the accent, and what the big button fades into. */
static const struct edition { const char *id, *tab, *name, *caption, *need; uint32_t accent, low, top, body; } editions[] = {
    {"us", "US retail   \u00b7   June 2000", "US retail", "US RETAIL    /    JUNE 2000    /    SLUS-00824",
     "Your disc of the finished game, SLUS-00824", 0x57ff45, 0x29a337, 0x383c3a, 0x121f16},
    {"p1999", "Prototype   \u00b7   May 1999", "May 1999 prototype", "PROTOTYPE    /    MAY 11, 1999    /    PSX.EXE",
     "Your image of the build of May 11, 1999", 0xffcd66, 0xbf7f20, 0x3c3a36, 0x1f1e1d},
};
static int edition;

#define GAME_BODY 0x050908u
#define GAME_FIELD 0x050908u
#define GAME_SURFACE 0x2a2f2du
#define GAME_EDGE 0x596e5bu
#define GAME_TEXT 0xf0f2e7u
#define GAME_SOFT 0xc9d0cau
#define GAME_ACCENT (editions[edition].accent)
#define GAME_GOLD (editions[edition].accent)
#define GAME_BUTTON metal
static void metal(float x, float y, float w, float h, bool primary, bool active, bool selected, bool hot, bool down);
#include "ui.h"

static const unsigned char hero_us[] = {
#embed "hero-us.png"
};
static const unsigned char hero_p1999[] = {
#embed "hero-p1999.png"
};
static const unsigned char icon_png[] = {
#embed "icon.png"
};

enum { USAGE = 64, FAILED = 70, NEEDS_DISC = 10, OTHER_EDITION = 11, PATH = 4096 };

/* ---- the look ----------------------------------------------------------------------------------------------- */
static void fade(float x, float y, float w, float h, uint32_t top, uint32_t low) {
    int from = px(y), to = px(y + h);
    for (int row = from; row < to; row++) {
        SDL_Rect line = {px(x), row, px(x + w) - px(x), 1};
        SDL_FillSurfaceRect(canvas, &line, mix(top, low, (float)(row - from) / (float)(to - from)) | 0xff000000u);
    }
}

static void metal(float x, float y, float w, float h, bool primary, bool active, bool selected, bool hot, bool down) {
    uint32_t top = primary ? GAME_ACCENT : 0x404643, low = primary ? editions[edition].low : 0x151817;
    if (hot) top = mix(top, 0xffffff, .25f);
    if (selected) low = mix(low, GAME_ACCENT, .3f);
    fade(x + 1, y + 1, w - 2, h - 2, down ? low : top, down ? top : low);
    outline(x, y, w, h, primary || active ? GAME_ACCENT : 0x707771);
    fill(x + 2, y + 2, w - 4, 1, mix(top, 0xffffff, .38f));
    if (selected) fill(x + 1, y + h - 4, w - 2, 3, GAME_ACCENT);
    if (primary && w > 200) for (int i = 0; i < 3; i++) {       /* three arrows */
        float ax = x + w - 46 + 11 * (float)i, middle = y + h / 2, tall = h / 2 - 15;
        stroke(ax, middle - tall, ax + 8, middle, 4, mix(low, 0, .4f));
        stroke(ax + 8, middle, ax, middle + tall, 4, mix(low, 0, .4f));
    }
}

static uint32_t dice;
static int roll(int sides) {
    dice = dice * 1664525u + 1013904223u;
    return (int)((dice >> 16) % (uint32_t)sides);
}

/* Brushed steel: short lines, darker and lighter. */
static void grain(int count) {
    dice = 1999;
    for (int i = 0; i < count; i++) {
        int x = roll(canvas->w), y = roll(canvas->h), length = px((float)(1 + roll(20)));
        float amount = (float)roll(18) / 255;
        for (int k = 0; k < length; k++) blend(x + k, y, i & 1 ? 0xffffff : 0, amount);
    }
}

/* What every page is drawn on, kept until the edition or the size changes. */
static void backdrop(void) {
    static SDL_Surface *plate, *art[2];
    static int shows = -1;
    if (!plate || plate->w != canvas->w || plate->h != canvas->h || shows != edition) {
        SDL_Surface *page = canvas;
        SDL_DestroySurface(plate);
        plate = SDL_CreateSurface(page->w, page->h, SDL_PIXELFORMAT_XRGB8888);
        if (!plate) return;
        canvas = plate;
        shows = edition;
        fade(0, 0, WIDTH, HEIGHT, editions[edition].top, 0x191c1c);
        fade(14, 207, WIDTH - 28, HEIGHT - 221, editions[edition].body, GAME_BODY);
        grain(11000);
        outline(1, 1, WIDTH - 2, HEIGHT - 2, 0x858c7d);
        outline(13, 13, WIDTH - 26, HEIGHT - 26, 0x858c7d);
        fill(14, 14, WIDTH - 28, 186, 0);
        fill(14, 206, WIDTH - 28, 1, 0x858c7d);
        if (!art[edition])
            art[edition] = SDL_LoadPNG_IO(edition ? SDL_IOFromConstMem(hero_p1999, sizeof hero_p1999) :
                                                    SDL_IOFromConstMem(hero_us, sizeof hero_us), true);
        SDL_Rect place = {px(14), px(14), px(WIDTH - 14) - px(14), px(200) - px(14)};
        if (art[edition]) SDL_BlitSurfaceScaled(art[edition], NULL, canvas, &place, SDL_SCALEMODE_LINEAR);
        const char *caption = editions[edition].caption;
        float width = 0;
        for (const char *p = caption; *p; p++) width += measure(p, 1, 16, 1) + 2;
        float x = (WIDTH - width) / 2;
        for (const char *p = caption; *p; x += measure(p, 1, 16, 1) + 2, p++) write_line(p, 1, x, 164, 0, 16, 1, LEFT, GAME_ACCENT);
        canvas = page;
    }
    SDL_BlitSurface(plate, NULL, canvas, NULL);
}

/* ---- where things are --------------------------------------------------------------------------------------- */
#ifdef _WIN32
#define EXE ".exe"
#define PYTHON "app/python/pythonw.exe"            /* the one that opens no console */
#else
#define EXE ""
#define PYTHON "app/python/bin/python3"
#endif
static bool previewing;                /* drawing a page into a file: leave the user's files alone */
static char base[PATH];                /* the folder of this program, with a slash behind it */
static char home[PATH];                /* the user's files: settings.txt, and a folder for each edition */

static const char *in(const char *folder, const char *name) {
    static char paths[8][PATH + 256];
    static int next;
    char *path = paths[next++ % 8];
    snprintf(path, sizeof paths[0], "%s%s", folder, name);
#ifdef _WIN32
    for (char *p = path; *p; p++) if (*p == '/') *p = '\\';
#endif
    return path;
}

/* A file in the folder of the edition on show. */
static const char *own(const char *name) {
    char path[300];
    snprintf(path, sizeof path, "%s/%s", editions[edition].id, name);
    return in(home, path);
}

static bool exists(const char *path) { return SDL_GetPathInfo(path, NULL); }

static const char *find_places(void) {
    snprintf(base, sizeof base, "%s", SDL_GetBasePath() ? SDL_GetBasePath() : "./");
#ifdef _WIN32
    const char *data = SDL_getenv("LOCALAPPDATA"), *user = NULL;
#else
    const char *data = SDL_getenv("XDG_DATA_HOME"), *user = SDL_getenv("HOME");
    if (data && data[0] != '/') data = NULL;
#endif
    if (data && data[0]) snprintf(home, sizeof home, "%.3900s/" GAME_NAME "/", data);
    else if (user && user[0]) snprintf(home, sizeof home, "%.3900s/.local/share/" GAME_NAME "/", user);
    else return "Could not find the folder for your files.";
    if (!exists(in(base, PYTHON)) || !exists(in(base, "app/setup_game.py")) || !exists(in(base, "app/settings.tsv")))
        return "Extract the complete download first. Keep the app folder next to " GAME_NAME EXE ".";
    for (int i = 0; i < 2 && !previewing; i++) SDL_CreateDirectory(in(home, editions[i].id));
    return NULL;
}

/* One launcher at a time: two could build the same files. It ends with this program, or before it starts another. */
#ifdef _WIN32
/* The one that is open comes to the front. While the game runs, its window is hidden. */
static bool show_other(void) {
    HWND other = FindWindowW(L"SDL_app", L"" GAME_NAME);
    if (!other || !IsWindowVisible(other)) return false;
    ShowWindow(other, IsIconic(other) ? SW_RESTORE : SW_SHOW);
    return SetForegroundWindow(other);
}

static HANDLE lock;
static bool lock_launcher(void) {
    lock = CreateMutexW(NULL, TRUE, L"Local\\" GAME_NAME);
    return GetLastError() != ERROR_ALREADY_EXISTS;
}
static void unlock_launcher(void) { CloseHandle(lock); }
#else
static int lock;
static bool lock_launcher(void) {
    lock = open(in(home, "launcher.lock"), O_RDWR | O_CREAT | O_CLOEXEC, 0644);
    return lock < 0 || !flock(lock, LOCK_EX | LOCK_NB);
}
static void unlock_launcher(void) { close(lock); }
static bool show_other(void) { return false; }
#endif

/* ---- settings and levels ------------------------------------------------------------------------------------ */
typedef struct choice { char value[16], label[40]; } choice;
typedef struct setting {
    char name[16], title[32], page[16], who[8], needs[32], help[200];
    choice choices[6];
    int count, usual, now;
} setting;
static setting settings[24];
static int setting_count;
static struct level { char name[32], title[40]; int who; } levels[64];
static int level_count, level[2] = {-1, -1};       /* where a new game starts in each edition, -1 for the beginning */

/* The next line of a text, cut into its fields at the tabs. */
static bool next_fields(char **text, char *fields[], int most) {
    char *line = *text;
    if (!line || !*line) return false;
    char *end = strchr(line, '\n');
    *text = end ? end + 1 : NULL;
    if (end) *end = 0;
    line[strcspn(line, "\r")] = 0;
    for (int i = 0; i < most; i++) {
        char *tab = line ? strchr(line, '\t') : NULL;
        fields[i] = line ? line : "";
        if (tab) *tab = 0;
        line = tab ? tab + 1 : NULL;
    }
    return true;
}

static setting *find_setting(const char *name) {
    for (int i = 0; i < setting_count; i++) if (!strcmp(settings[i].name, name)) return &settings[i];
    return NULL;
}

static bool set(const char *name, const char *value) {
    setting *s = find_setting(name);
    for (int i = 0; s && i < s->count; i++) if (!strcmp(s->choices[i].value, value)) { s->now = i; return true; }
    return false;
}

static bool is(const char *name, const char *value) {
    const setting *s = find_setting(name);
    return s && !strcmp(s->choices[s->now].value, value);
}

static bool offered(const setting *s) { return !strcmp(s->who, "*") || !strcmp(s->who, editions[edition].id); }

static bool matters(const setting *s) {
    char name[16], value[16];
    return sscanf(s->needs, "%15s %15s", name, value) != 2 || is(name, value);
}

static void read_tables(void) {
    char *fields[6], *whole = SDL_LoadFile(in(base, "app/settings.tsv"), NULL), *text = whole;
    setting *s = NULL;
    while (next_fields(&text, fields, 6)) {
        if (fields[0][0] == '#') continue;
        if (fields[0][0]) {
            if (setting_count == SDL_arraysize(settings)) break;
            s = &settings[setting_count++];
            snprintf(s->name, sizeof s->name, "%s", fields[0]);
            snprintf(s->title, sizeof s->title, "%s", fields[1]);
            snprintf(s->page, sizeof s->page, "%s", fields[2]);
            snprintf(s->who, sizeof s->who, "%s", fields[3]);
            snprintf(s->needs, sizeof s->needs, "%s", fields[4]);
            snprintf(s->help, sizeof s->help, "%s", fields[5]);
        } else if (s && fields[1][0] && s->count < (int)SDL_arraysize(s->choices)) {
            choice *c = &s->choices[s->count++];
            size_t length = strcspn(fields[1], "*");
            if (fields[1][length]) s->usual = s->now = s->count - 1;
            snprintf(c->value, sizeof c->value, "%.*s", (int)length, fields[1]);
            snprintf(c->label, sizeof c->label, "%s", fields[2]);
        }
    }
    SDL_free(whole);
    text = whole = SDL_LoadFile(in(base, "app/levels.tsv"), NULL);
    while (level_count < (int)SDL_arraysize(levels) && next_fields(&text, fields, 3)) {
        struct level *l = &levels[level_count++];
        l->who = !strcmp(fields[0], editions[1].id);
        snprintf(l->name, sizeof l->name, "%s", fields[1]);
        snprintf(l->title, sizeof l->title, "%s", fields[2]);
    }
    SDL_free(whole);
}

static void load_settings(void) {
    char *fields[1], *whole = previewing ? NULL : SDL_LoadFile(in(home, "settings.txt"), NULL), *text = whole;
    while (next_fields(&text, fields, 1)) {
        char name[16] = "", value[16] = "";
        if (sscanf(fields[0], "%15s %15s", name, value) != 2) continue;
        if (!strcmp(name, "edition")) edition = !strcmp(value, editions[1].id);
        else set(name, value);
    }
    SDL_free(whole);
}

static bool save_settings(void) {
    char text[2048];
    size_t used = (size_t)snprintf(text, sizeof text, "edition %s\n", editions[edition].id);
    for (int i = 0; i < setting_count; i++)
        used += (size_t)snprintf(text + used, sizeof text - used, "%s %s\n", settings[i].name, settings[i].choices[settings[i].now].value);
    return previewing || SDL_SaveFile(in(home, "settings.txt"), text, used);
}

/* ---- running the tools in app/ ------------------------------------------------------------------------------ */
enum { SETUP_JOB, CHECK_JOB, INSTALL_JOB };
typedef struct job {
    int kind;
    SDL_Process *process;
    SDL_IOStream *log;
    void (*line)(const struct job *j, const char *text, bool error);
} job;

static void pass_on(job *j, const char *text, bool error) {
    if (j->log) { SDL_IOprintf(j->log, "%s\n", text); SDL_FlushIO(j->log); }
    j->line(j, text, error);
}

/* Start a Python program in app/. The arguments end with NULL. */
static bool launch(job *j, const char *script, const char *const *arguments) {
    const char *command[32] = {in(base, PYTHON), "-I", "-B", "-X", "utf8", "-u", in(base, script)};
    for (int i = 0; arguments[i] && i < 24; i++) command[7 + i] = arguments[i];
    SDL_PropertiesID how = SDL_CreateProperties();
    SDL_SetPointerProperty(how, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, (void *)command);
    SDL_SetStringProperty(how, SDL_PROP_PROCESS_CREATE_WORKING_DIRECTORY_STRING, in(base, "app"));
    SDL_SetNumberProperty(how, SDL_PROP_PROCESS_CREATE_STDIN_NUMBER, SDL_PROCESS_STDIO_NULL);
    SDL_SetNumberProperty(how, SDL_PROP_PROCESS_CREATE_STDOUT_NUMBER, SDL_PROCESS_STDIO_APP);
    SDL_SetNumberProperty(how, SDL_PROP_PROCESS_CREATE_STDERR_NUMBER, SDL_PROCESS_STDIO_APP);
    j->process = SDL_CreateProcessWithProperties(how);
    SDL_DestroyProperties(how);
    if (j->process) return true;
    char text[300];
    snprintf(text, sizeof text, "Could not start the setup tools: %.200s", SDL_GetError());
    pass_on(j, text, true);
    return false;
}

/* Pass what it says on, line by line, until it ends. Returns its exit code. */
static int finish(job *j) {
    SDL_IOStream *ends[2] = {SDL_GetProcessOutput(j->process),
        SDL_GetPointerProperty(SDL_GetProcessProperties(j->process), SDL_PROP_PROCESS_STDERR_POINTER, NULL)};
    char lines[2][4096];
    size_t used[2] = {0, 0};
    while (ends[0] || ends[1]) {
        bool quiet = true;
        for (int k = 0; k < 2; k++) {
            char block[1024];
            size_t got = ends[k] ? SDL_ReadIO(ends[k], block, sizeof block) : 0;
            bool ended = ends[k] && !got && SDL_GetIOStatus(ends[k]) != SDL_IO_STATUS_NOT_READY;
            for (size_t i = 0; i < got + ended; i++) {
                bool end = i == got || block[i] == '\n' || used[k] == sizeof lines[k] - 1;
                if (end) {
                    lines[k][used[k]] = 0;
                    lines[k][strcspn(lines[k], "\r")] = 0;
                    if (lines[k][0]) pass_on(j, lines[k], k == 1);
                    used[k] = 0;
                }
                if (i < got && block[i] != '\n') lines[k][used[k]++] = block[i];
            }
            if (ended) ends[k] = NULL;
            if (got) quiet = false;
        }
        if (quiet && (ends[0] || ends[1])) SDL_Delay(15);
    }
    int code = FAILED;
    SDL_WaitProcess(j->process, true, &code);
    SDL_DestroyProcess(j->process);
    if (j->log) SDL_CloseIO(j->log);
    return code;
}

/* ---- the pages ---------------------------------------------------------------------------------------------- */
typedef enum page { MAIN, SETTINGS, LEVELS, LOG, UPDATE } page;
enum { LINE_EVENT, EXIT_EVENT, FILE_EVENT };
static Uint32 our_event;
static page shown;
static const char *tab;                /* the settings page on show */
static bool quit, busy, playing, checking, installing, changing, manual;
static bool installed[2];
static field disc[2];
static char status[1024], notice[200], offer[32], next_program[PATH];
static bool status_is_error;
static char errors[3][1024];           /* the last error of each kind of job */
static int progress_done, progress_total, result;
static char *session;                  /* what the log page shows */
static size_t session_length;
static int session_of;                 /* and the edition that is from */
static float log_scroll;

static void say(const char *text, bool error) {
    snprintf(status, sizeof status, "%s", text);
    status_is_error = error;
}

/* The line above the buttons: a new version, if there is one, or `text`. */
static void note(const char *text) {
    if (offer[0]) snprintf(notice, sizeof notice, GAME_NAME " %s is out. Updates has it.", offer);
    else snprintf(notice, sizeof notice, "%s", text);
}

static void show(page p) {
    shown = p;
    ui.focus = ui.held = -1;
    log_scroll = 0;
}

static bool choosing(void) { return !installed[edition] || changing; }

static void look(void) {
    for (int i = 0; i < 2 && !previewing; i++) {
        char name[40];
        snprintf(name, sizeof name, "%s/game/installed.json", editions[i].id);
        installed[i] = exists(in(home, name));
    }
}

static void choose_edition(int i) {
    edition = i;
    changing = false;
    say("", false);
    save_settings();
}

static void push(int code, int kind, const char *text, intptr_t value) {
    SDL_Event e = {.user = {.type = our_event, .windowID = (SDL_WindowID)kind, .code = code,
                            .data1 = text ? SDL_strdup(text) : NULL, .data2 = (void *)value}};
    SDL_PushEvent(&e);
}

static void push_line(const job *j, const char *text, bool error) { push(LINE_EVENT, j->kind, text, error); }

static int SDLCALL follow(void *data) {
    job *j = data;
    int kind = j->kind, code = finish(j);
    push(EXIT_EVENT, kind, NULL, code);
    return 0;
}

static void begin(int kind, const char *script, const char *const *arguments) {
    static job jobs[3];                /* an update check may still run when the game starts */
    job *j = &jobs[kind];
    *j = (job){.kind = kind, .line = push_line, .log = kind == SETUP_JOB ? SDL_IOFromFile(own("setup.log"), "wb") : NULL};
    errors[kind][0] = 0;
    SDL_Thread *thread = launch(j, script, arguments) ? SDL_CreateThread(follow, "job", j) : NULL;
    if (thread) SDL_DetachThread(thread);
    else push(EXIT_EVENT, kind, NULL, FAILED);
}

/* What setup_game.py is told: which edition, a new disc, and where to start. */
static void setup_arguments(const char *out[], const char *path, const char *more) {
    int n = 0;
    out[n++] = "--edition"; out[n++] = editions[edition].id;
    if (path) { out[n++] = "--disc"; out[n++] = path; }
    if (level[edition] >= 0) { out[n++] = "--level"; out[n++] = levels[level[edition]].name; }
    if (more) out[n++] = more;
    out[n] = NULL;
}

static void SDLCALL on_file(void *data, const char *const *files, int filter) {
    (void)data; (void)filter;
    if (!files) push(FILE_EVENT, 0, NULL, 1);
    else if (files[0]) push(FILE_EVENT, 0, files[0], 0);
}

static void browse(void) {
    static const SDL_DialogFileFilter filters[] = {{"Disc images", "bin;cue"}, {"All files", "*"}};
    if (!previewing) SDL_ShowOpenFileDialog(on_file, NULL, window, filters, 2, NULL, false);
}

static void play(void) {
    if (busy || installing || previewing) return;
    static char path[sizeof disc[0].text];
    const char *arguments[16];
    snprintf(path, sizeof path, "%s", disc[edition].text + strspn(disc[edition].text, " \"'"));
    for (size_t n = strlen(path); n && strchr(" \"'", path[n - 1]);) path[--n] = 0;
    if (choosing() && !path[0]) { browse(); return; }
    show(MAIN);
    save_settings();
    busy = true;
    progress_total = 0;
    session_length = 0;
    session_of = edition;
    say(choosing() ? "Checking your image\u2026" : "Starting\u2026", false);
    setup_arguments(arguments, choosing() ? path : NULL, NULL);
    begin(SETUP_JOB, "app/setup_game.py", arguments);
}

static void check_updates(bool by_hand) {
    if (previewing || checking || busy || installing || (!by_hand && !is("updates", "daily"))) return;
    checking = true;
    manual = by_hand;
    if (by_hand) note("Asking GitHub\u2026");
    begin(CHECK_JOB, "app/psxupdate.py", (const char *[]){by_hand ? "--check-now" : "--check", NULL});
}

static void install_update(void) {
    if (previewing || !offer[0] || installing || busy) return;
    installing = true;
    next_program[0] = 0;
    begin(INSTALL_JOB, "app/psxupdate.py", (const char *[]){"--install", offer, NULL});
}

static void main_page(void) {
    const struct edition *e = &editions[edition];
    int still = busy ? DISABLED : 0;
    for (int i = 0; i < 2; i++)
        if (button(editions[i].tab, 40 + 388 * (float)i, 222, 380, 42, CHOICE | (i == edition ? SELECTED : still)) && i != edition) choose_edition(i);
    write_text(!installed[edition] ? "One-time setup" : changing ? "Set up again" : "Ready to play", 40, 292, 500, 23, 1, GAME_TEXT);
    if (choosing()) {
        char need[300];
        snprintf(need, sizeof need, "%s, as a BIN or a CUE. It is checked and copied, and the game is built from it here. Nothing is uploaded.", e->need);
        write_paragraph(need, 40, 320, 768, 20, 14, GAME_SOFT);
        named = "Disc image";
        text_field(&disc[edition], "Drop the image here, or paste its path", 40, 356, installed[edition] ? 456 : 610, !busy);
        if (button("Browse\u2026", installed[edition] ? 508 : 662, 356, 146, 46, still)) browse();
        if (installed[edition] && button("Cancel", 662, 356, 146, 46, still)) { changing = false; say("", false); return; }
    } else {
        char start[120];
        write_text("Your save stays, whatever you change.", 40, 320, 768, 14, 0, GAME_SOFT);
        snprintf(start, sizeof start, "New games start:   %s", level[edition] < 0 ? "at the beginning" : levels[level[edition]].title);
        if (button(start, 40, 356, 610, 46, still)) { show(LEVELS); return; }
        if (button("Set up again", 662, 356, 146, 46, still)) { changing = true; say("", false); return; }
    }
    write_paragraph(status, 40, 428, 768, 20, 14, status_is_error ? mix(0xff5a3c, 0xffffff, .25f) : GAME_TEXT);
    if (busy) {
        fill(40, 456, 768, 6, GAME_SURFACE);
        if (progress_total > 0) fill(40, 456, 768 * (float)progress_done / (float)progress_total, 6, GAME_ACCENT);
        else {
            float at = previewing ? .3f : (float)(SDL_GetTicks() % 1800) / 1800, from = SDL_max(0, at * 968 - 200), to = SDL_min(768, at * 968);
            if (to > from) fill(40 + from, 456, to - from, 6, GAME_ACCENT);
        }
    }
    write_text(notice, 40, 488, 768, 13, 0, GAME_ACCENT);
    if (button("Settings", 40, 518, 128, 48, still)) { show(SETTINGS); return; }
    if (button("Log", 176, 518, 88, 48, 0)) { show(LOG); return; }
    if (button("Updates", 272, 518, 118, 48, still | (checking ? DISABLED : 0))) {
        if (offer[0]) { show(UPDATE); return; }
        check_updates(true);
    }
    if (button(busy ? "One moment\u2026" : choosing() ? "Set up and play" : "Play", 500, 514, 308, 56, PRIMARY | still)) play();
}

/* The keys, next to what they do. The player has them in psyq-recomp/runtime/play.c. */
static void keys(float y) {
    static const char *const does[] = {"Move", "Attack", "Look and aim", "Jump, open, use", "Kick, special", "Fight",
                                       "Block", "Run", "Weapon", "Start  /  Select"};
    static const char *const with[3][10] = {
        {"W A S D", "Left button or V", "Right button, wheel to zoom", "Space or E", "F", "C", "R", "Left Shift", "Q or middle button", "Enter  /  Tab"},
        {"W A S D or arrows", "V", "Left Ctrl", "Space or E", "F", "C", "R", "Left Shift", "Q", "Enter  /  Tab"},
        {"Arrow keys", "A", "Q", "Z", "X", "S", "E", "3", "1", "Enter  /  Right Shift"}};
    int way = is("keyboard", "mouse") ? 0 : is("keyboard", "wasd") ? 1 : 2;
    for (int i = 0; i < 10; i++) {
        float x = i < 5 ? 40 : 440, at = y + 19 * (float)(i % 5);
        write_text(does[i], x, at, 130, 13, 0, GAME_SOFT);
        write_text(with[way][i], x + 132, at, 240, 13, 1, GAME_TEXT);
    }
}

static void settings_page(void) {
    static bool unsaved;
    int tabs = 0;
    const char *now = tab ? tab : settings[0].page, *last = NULL, *help = "";
    for (int i = 0; i < setting_count; i++) {
        const char *name = settings[i].page;
        if (last && !strcmp(last, name)) continue;
        last = name;
        if (button(name, 40 + 260 * (float)tabs++, 222, 248, 40, CHOICE | (strcmp(name, now) ? 0 : SELECTED))) { tab = name; ui.focus = -1; }
    }
    float y = 272;
    for (int i = 0; i < setting_count; i++) {
        setting *s = &settings[i];
        if (strcmp(s->page, now) || !offered(s)) continue;
        bool on = matters(s);
        float width = 588 / (float)SDL_max(s->count, 3);
        write_text(s->title, 40, y + 15, 170, 14, 1, on ? GAME_TEXT : 0x707771);
        for (int k = 0; k < s->count; k++) {
            char whole[80];
            snprintf(whole, sizeof whole, "%s: %s", s->title, s->choices[k].label);
            named = whole;
            if (ui.marked && ui.focus == ui.count) help = s->help;
            if (button(s->choices[k].label, 220 + width * (float)k, y, width - 6, 31, CHOICE | (on ? 0 : DISABLED) | (k == s->now ? SELECTED : 0))) {
                s->now = k;
                unsaved = !save_settings();
            }
        }
        if (!ui.marked && ui.y >= y && ui.y < y + 35) help = s->help;
        y += 36;
    }
    if (!strcmp(now, "Controls")) keys(y + 14);
    write_text(unsaved ? "Your settings could not be saved. Is the disk full, or the folder read-only?" : help, 40, 499, 768, 13, 0, GAME_ACCENT);
    if (button("Back", 40, 518, 128, 48, 0)) { show(MAIN); return; }
    if (button("Defaults", 176, 518, 128, 48, 0)) {
        for (int i = 0; i < setting_count; i++) if (!strcmp(settings[i].page, now) && offered(&settings[i])) settings[i].now = settings[i].usual;
        unsaved = !save_settings();
    }
    if (button(choosing() ? "Set up and play" : "Play", 500, 514, 308, 56, PRIMARY)) play();
}

static void levels_page(void) {
    write_text("Where new games start", 40, 236, 768, 23, 1, GAME_TEXT);
    write_text(edition ? "Until you close the launcher. Most were cut, some unfinished. Press Start on the title screen and pick an agent." :
               "Until you close the launcher. Choose start game on the title screen.", 40, 264, 768, 13, 0, GAME_SOFT);
    int cell = 0;
    for (int i = -1; i < level_count; i++) {
        if (i >= 0 && levels[i].who != edition) continue;
        float x = 40 + 260 * (float)(cell % 3), y = 282 + 32 * (float)(cell / 3);
        cell++;
        if (button(i < 0 ? "The beginning" : levels[i].title, x, y, 248, 28, CHOICE | (i == level[edition] ? SELECTED : 0))) { level[edition] = i; show(MAIN); return; }
    }
    if (button("Back", 40, 518, 128, 48, 0)) show(MAIN);
}

static void keep_log(const char *text) {
    size_t length = strlen(text);
    if (session_length + length + 2 > 65536) session_length = 0;
    if (!session) session = SDL_calloc(1, 65536);
    if (!session || length > 60000) return;
    memcpy(session + session_length, text, length);
    session[session_length += length] = '\n';
    session[++session_length] = 0;
}

static void log_page(void) {
    static char *file;
    static int of = -1;
    if (!busy && !playing && (of != edition || !file) && !previewing) {
        SDL_free(file);
        file = SDL_LoadFile(own("setup.log"), NULL);
        of = edition;
    }
    const char *text = session_length && session_of == edition ? session : file ? file : "Nothing yet.";
    write_text("Log", 40, 236, 300, 23, 1, GAME_TEXT);
    write_text(own("setup.log"), 40, 264, 768, 13, 0, GAME_SOFT);
    fill(40, 282, 768, 222, GAME_FIELD);
    outline(40, 282, 768, 222, GAME_EDGE);
    if (drawing) {
        int count = 0, visible = 11;
        for (const char *p = text; *p; count++) { p += line_length(p, 736, 13, 0); if (*p) p++; }
        float furthest = SDL_max(0, (float)(count - visible));
        log_scroll = SDL_clamp(log_scroll, 0, furthest);        /* in lines, up from the end */
        int first = (int)(furthest - log_scroll), i = 0;
        for (const char *p = text; *p && i < first + visible; i++) {
            size_t length = line_length(p, 736, 13, 0);
            float at = 298 + 19 * (float)(i - first);
            if (i >= first) {
                record(IS_TEXT, p, length, 54, at - 9, 736, 18);
                write_line(p, length, 54, at, 0, 13, 0, LEFT, GAME_TEXT);
            }
            p += length;
            if (*p) p++;
        }
        if (furthest > 0) fill(802, 284 + 218 * (float)first / (float)count, 4, 218 * (float)visible / (float)count, GAME_ACCENT);
    }
    if (button("Back", 40, 518, 128, 48, 0)) { show(MAIN); return; }
    if (button("Open the folder", 640, 518, 168, 48, 0) && !previewing) {
        char url[PATH + 40];
        snprintf(url, sizeof url, "file://%s%s%s", home[0] == '/' ? "" : "/", home, editions[edition].id);
        for (char *p = url; *p; p++) if (*p == '\\') *p = '/';
        SDL_OpenURL(url);
    }
}

static void update_page(void) {
    char title[80];
    int still = installing ? DISABLED : 0;
    snprintf(title, sizeof title, GAME_NAME " %s is out", offer);
    write_text(title, 40, 236, 768, 23, 1, GAME_TEXT);
    write_paragraph(installing ? "Downloading and checking it. This may take a few minutes." : errors[INSTALL_JOB][0] ? errors[INSTALL_JOB] :
                    "It goes into a folder of its own next to this one, and this version stays where it is. Both use the same discs, saves and settings.",
                    40, 276, 768, 22, 15, GAME_SOFT);
    if (button("Back", 40, 518, 128, 48, still)) { show(MAIN); return; }
    if (button(installing ? "One moment\u2026" : "Download and open", 500, 514, 308, 56, PRIMARY | still)) install_update();
}

static void run_page(void) {
    static void (*const pages[])(void) = {main_page, settings_page, levels_page, log_page, update_page};
    ui.count = 0;
    ui.typing = false;
    if (drawing) backdrop();
    named = "Minimize";
    bool least = button("\u2212", 764, 20, 28, 26, 0);
    named = "Close";
    bool last = button("\u00d7", 798, 20, 28, 26, installing ? DISABLED : 0);
    if (least && window) SDL_MinimizeWindow(window);
    if (last) { SDL_Event e = {.type = SDL_EVENT_QUIT}; SDL_PushEvent(&e); }
    pages[shown]();
}

/* ---- what happens ------------------------------------------------------------------------------------------- */
static void primary(void) {
    if (shown == MAIN || shown == SETTINGS) play();
    else if (shown == UPDATE) install_update();
    else show(MAIN);
}

static void back(void) {
    if (shown != MAIN && !installing) show(MAIN);
    else if (shown == MAIN && changing && !busy) changing = false;
}

static void on_key(const SDL_KeyboardEvent *k) {
    ui.key = k->key;
    ui.mod = k->mod;
    bool typing = (input(NOTHING), ui.typing);
    int step = k->key == SDLK_PAGEUP || k->key == SDLK_PAGEDOWN ? 10 : 1;
    if (k->key == SDLK_TAB) move_focus(k->mod & SDL_KMOD_SHIFT ? -1 : 1, 0, 0);
    else if (k->key == SDLK_ESCAPE) back();
    else if (shown == LOG && (k->key == SDLK_UP || k->key == SDLK_PAGEUP)) log_scroll += (float)step;
    else if (shown == LOG && (k->key == SDLK_DOWN || k->key == SDLK_PAGEDOWN)) log_scroll -= (float)step;
    else if (k->key == SDLK_UP) move_focus(0, 0, -1);
    else if (k->key == SDLK_DOWN) move_focus(0, 0, 1);
    else if (typing && k->key != SDLK_RETURN && k->key != SDLK_KP_ENTER) input(KEY);
    else if (k->key == SDLK_LEFT) move_focus(0, -1, 0);
    else if (k->key == SDLK_RIGHT) move_focus(0, 1, 0);
    else if (!k->repeat && (k->key == SDLK_RETURN || k->key == SDLK_KP_ENTER || k->key == SDLK_SPACE)) {
        if ((ui.focus < 0 || typing || !ui.marked) && k->key != SDLK_SPACE) primary();
        else input(ACTIVATE);
    }
}

static void on_pad(int pressed) {
    switch (pressed) {
    case SDL_GAMEPAD_BUTTON_DPAD_UP: move_focus(0, 0, -1); break;
    case SDL_GAMEPAD_BUTTON_DPAD_DOWN: move_focus(0, 0, 1); break;
    case SDL_GAMEPAD_BUTTON_DPAD_LEFT: move_focus(0, -1, 0); break;
    case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: move_focus(0, 1, 0); break;
    case SDL_GAMEPAD_BUTTON_SOUTH: if (ui.focus < 0) primary(); else input(ACTIVATE); break;
    case SDL_GAMEPAD_BUTTON_EAST: back(); break;
    case SDL_GAMEPAD_BUTTON_START: primary(); break;
    }
}

static void on_line(int kind, const char *text, bool error) {
    if (error) snprintf(errors[kind], sizeof errors[kind], "%s", text);
    if (kind == CHECK_JOB) {
        if (!error && !strncmp(text, "UPDATE v", 8) && strspn(text + 8, "0123456789.") == strlen(text + 8) && strlen(text) < 30)
            snprintf(offer, sizeof offer, "%s", text + 7);
        return;
    }
    if (kind == INSTALL_JOB) {
        if (!error) snprintf(next_program, sizeof next_program, "%s", text);
        return;
    }
    keep_log(text);
    if (!error && !strcmp(text, "PLAYING")) {
        playing = true;
#ifdef _WIN32
        AllowSetForegroundWindow(ASFW_ANY);                     /* the game's window belongs to a process of a process */
#endif
        SDL_HideWindow(window);
        return;
    }
    say(text, error);
    progress_total = 0;
    int done, total;
    if (sscanf(text, "Compiling %d of %d", &done, &total) == 2 && total > 0 && done <= total) { progress_done = done; progress_total = total; }
}

static void on_end(int kind, int code) {
    if (kind == CHECK_JOB) {
        checking = false;
        note(!manual ? "" : code ? "GitHub did not answer as expected. You can still play." : "This is the current version.");
        return;
    }
    if (kind == INSTALL_JOB) {
        installing = false;
        if (code || !exists(next_program)) {
            if (!errors[kind][0]) snprintf(errors[kind], sizeof errors[kind], "The update could not be installed. This version still works.");
        } else quit = true;
        return;
    }
    busy = false;
    note("");
    result = code;
    look();
    if (playing) { playing = false; SDL_ShowWindow(window); SDL_RaiseWindow(window); }
    if (!code) { changing = false; disc[edition] = (field){0}; say("", false); return; }
    if (code == NEEDS_DISC) changing = installed[edition];
    if (code == OTHER_EDITION && disc[edition].text[0]) {       /* so go there with it */
        disc[!edition] = disc[edition];
        disc[edition] = (field){0};
        choose_edition(!edition);
        changing = installed[edition];
        play();
        return;
    }
    say(errors[kind][0] ? errors[kind] : code == NEEDS_DISC ? "The copy of your disc is gone. Choose the image again." :
        "The game did not start. The log has the details.", true);
}

static void on_event(const SDL_Event *e) {
    if (e->type == our_event) {
        char *text = e->user.data1;
        int value = (int)(intptr_t)e->user.data2, kind = (int)e->user.windowID;
        if (e->user.code == LINE_EVENT) on_line(kind, text, value);
        else if (e->user.code == EXIT_EVENT) on_end(kind, value);
        else if (value) say("No file chooser is installed. Drop the image here, or paste its path.", true);
        else if (!busy) set_field(&disc[edition], text);
        SDL_free(text);
        return;
    }
    switch (e->type) {
    case SDL_EVENT_QUIT:
    case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
        if (busy && !playing) snprintf(notice, sizeof notice, "Wait for setup to finish before you close this.");
        else if (!installing) quit = true;
        break;
    case SDL_EVENT_MOUSE_MOTION: mouse(e->motion.x, e->motion.y); if (e->motion.xrel || e->motion.yrel) ui.marked = false; break;
    case SDL_EVENT_WINDOW_MOUSE_LEAVE: ui.x = ui.y = -1; break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        if (repeated(&e->button)) break;
        mouse(e->button.x, e->button.y);
        ui.marked = false;
        ui.held = -1;
        if (e->button.button == SDL_BUTTON_LEFT) input(PRESS);
        break;
    case SDL_EVENT_MOUSE_BUTTON_UP:
        mouse(e->button.x, e->button.y);
        if (e->button.button == SDL_BUTTON_LEFT) input(RELEASE);
        ui.held = -1;
        break;
    case SDL_EVENT_MOUSE_WHEEL: if (shown == LOG) log_scroll += e->wheel.y * 3; break;
    case SDL_EVENT_KEY_DOWN: on_key(&e->key); break;
    case SDL_EVENT_TEXT_INPUT: ui.text = e->text.text; input(TYPE); break;
    case SDL_EVENT_DROP_FILE:
        if (!busy && e->drop.data) { show(MAIN); changing = installed[edition]; set_field(&disc[edition], e->drop.data); }
        break;
    case SDL_EVENT_GAMEPAD_ADDED: SDL_OpenGamepad(e->gdevice.which); break;
    case SDL_EVENT_GAMEPAD_REMOVED: SDL_CloseGamepad(SDL_GetGamepadFromID(e->gdevice.which)); break;
    case SDL_EVENT_GAMEPAD_BUTTON_DOWN: if (!playing) on_pad(e->gbutton.button); break;
    case SDL_EVENT_GAMEPAD_AXIS_MOTION: if (!playing) on_stick(&e->gaxis); break;
    default: break;
    }
}

/* Draw a page into a PNG, for the guide and for checks without a screen. */
static int preview(const char *file, const char *state, float size) {
    installed[0] = installed[1] = strcmp(state, "setup") && strcmp(state, "working");
    const char *sample = "Checking the disc and your copy\u2026\nTranslating your executable and overlays\u2026\nCompiling 24 of 60 files\u2026";
    for (int i = 0; i < 2; i++) if (!strcmp(state, editions[i].id)) { edition = i; state = "ready"; }
    if (!strcmp(state, "levels")) show(LEVELS);
    else if (!strcmp(state, "log")) { keep_log(sample); show(LOG); }
    else if (!strcmp(state, "update")) { snprintf(offer, sizeof offer, "v9.9.9"); show(UPDATE); }
    else if (!strcmp(state, "working")) { on_line(SETUP_JOB, "Compiling 24 of 60 files\u2026", false); busy = true; set_field(&disc[edition], "C:\\Games\\Special Forces.bin"); }
    else if (!strcmp(state, "wrong")) { changing = true; say("Wrong image size. This is not an unmodified image of this edition.", true); }
    else if (strcmp(state, "ready") && strcmp(state, "setup")) {
        for (int i = 0; i < setting_count; i++) if (!SDL_strcasecmp(settings[i].page, state)) { tab = settings[i].page; show(SETTINGS); }
        if (shown != SETTINGS) { fprintf(stderr, "Unknown page %s\n", state); return USAGE; }
    }
    ui.x = ui.y = -1;
    ui.focus = -1;
    scale = size;
    canvas = SDL_CreateSurface((int)lroundf(WIDTH * scale), (int)lroundf(HEIGHT * scale), SDL_PIXELFORMAT_XRGB8888);
    if (canvas && load_fonts()) { draw(); if (SDL_SavePNG(canvas, file)) return 0; }
    fprintf(stderr, "%s\n", SDL_GetError());
    return FAILED;
}

static int run_window(void) {
    SDL_SetAppMetadata(GAME_NAME, NULL, "io.github.CodaLilitari." GAME_NAME);
    SDL_SetHint(SDL_HINT_VIDEO_ALLOW_SCREENSAVER, "1");
    if (!SDL_Init(SDL_INIT_VIDEO) || !load_fonts() || !open_window(icon_png, sizeof icon_png)) {
        fprintf(stderr, "Could not open a window: %s\n" GAME_NAME " --help has commands that work without one.\n", SDL_GetError());
        return FAILED;
    }
    SDL_InitSubSystem(SDL_INIT_GAMEPAD);
    our_event = SDL_RegisterEvents(1);
    ui.x = ui.y = -1;
    ui.focus = -1;
    look();
    if (disc[edition].text[0]) { changing = installed[edition]; play(); }
    else check_updates(false);
    while (!quit) {
        SDL_Event e;
        if (!playing && !present()) { fprintf(stderr, "Could not draw the window: %s\n", SDL_GetError()); if (!busy) return FAILED; }
        bool moving = busy && !playing && !progress_total && shown == MAIN;       /* the bar without an end */
        bool got = moving ? SDL_WaitEventTimeout(&e, 60) : SDL_WaitEvent(&e);
        if (got) do on_event(&e); while (!quit && SDL_PollEvent(&e));
    }
    if (next_program[0]) {
        unlock_launcher();
        SDL_DestroyProcess(SDL_CreateProcess((const char *[]){next_program, NULL}, false));
    }
    SDL_Quit();
    return result;
}

/* ---- the command line --------------------------------------------------------------------------------------- */
static void print_line(const job *j, const char *text, bool error) {
    (void)j;
    fprintf(error ? stderr : stdout, "%s\n", text);
    fflush(error ? stderr : stdout);
}

static int run(int argc, char **argv) {
    const char *what = NULL, *file = NULL, *state = "ready", *size = "1", *path = NULL, *want = NULL, *start = NULL;
    bool check = false;
    for (int i = 1; i < argc; i++) {
        const struct { const char *name, **value; } values[] = {{"--disc", &path}, {"--edition", &want}, {"--level", &start},
            {"--preview", &file}, {"--preview-state", &state}, {"--preview-scale", &size}};
        size_t k = 0;
        while (k < SDL_arraysize(values) && strcmp(argv[i], values[k].name)) k++;
        if (k < SDL_arraysize(values) && i + 1 < argc) *values[k].value = argv[++i];
        else if (!strcmp(argv[i], "--setup-only") || !strcmp(argv[i], "--smoke-test") || !strcmp(argv[i], "--play")) what = argv[i];
        else if (!strcmp(argv[i], "--check-updates")) check = true;
        else if (strcmp(argv[i], "--setup")) {                  /* the first launchers had it for their window */
            bool help = !strcmp(argv[i], "--help");
            fprintf(help ? stdout : stderr, "%s"
                    GAME_NAME " [--edition us|p1999] [--level NAME] [--disc FILE]\n"
                    "  --play            start the game without the launcher's window\n"
                    "  --setup-only      with --disc: check the image and build the game\n"
                    "  --smoke-test      check the installed game against a recorded run\n"
                    "  --check-updates   ask GitHub for a newer version\n"
                    "Levels are listed in app/levels.tsv. Settings are in settings.txt, next to the editions' folders in\n"
#ifdef _WIN32
                    "%%LOCALAPPDATA%%\\OpenMKSF.\n",
#else
                    "~/.local/share/OpenMKSF.\n",
#endif
                    help ? "" : "Not an option of this launcher, or its value is missing.\n");
            return help ? 0 : USAGE;
        }
    }
    previewing = file != NULL;
    const char *wrong = find_places();
    if (previewing) wrong = NULL;
    if (!wrong && !previewing && !lock_launcher()) {
        if (!what && !check && show_other()) return 0;
        wrong = GAME_NAME " is already running.";
    }
    if (wrong) {
        fprintf(stderr, "%s\n", wrong);
        if (!what && !check) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_WARNING, GAME_NAME, wrong, NULL);
        return FAILED;
    }
    read_tables();
    load_settings();
    if (want) {
        if (strcmp(want, editions[0].id) && strcmp(want, editions[1].id)) { fprintf(stderr, "Choose --edition us or p1999.\n"); return USAGE; }
        edition = !strcmp(want, editions[1].id);
    }
    for (int i = 0; start && i < level_count; i++) if (levels[i].who == edition && !strcmp(levels[i].name, start)) level[edition] = i;
    if (start && level[edition] < 0) { fprintf(stderr, "No level of this edition is called %s. See app/levels.tsv.\n", start); return USAGE; }
    if (previewing) return preview(file, state, SDL_clamp((float)atof(size), .5f, 4));
    if (!what && !check) {
        if (path) set_field(&disc[edition], path);
        return run_window();
    }
    const char *arguments[16];
    job j = {.line = print_line, .log = check ? NULL : SDL_IOFromFile(own("setup.log"), "wb")};
    if (check) return launch(&j, "app/psxupdate.py", (const char *[]){"--check-now", NULL}) ? finish(&j) : FAILED;
    setup_arguments(arguments, path, strcmp(what, "--play") ? what : NULL);
    return launch(&j, "app/setup_game.py", arguments) ? finish(&j) : FAILED;
}

#ifdef _WIN32
/* SDL3.dll is in app\engine. psxpackage.py links it to load at the first call, so by then it has to be there. */
int WINAPI wWinMain(HINSTANCE self, HINSTANCE before, PWSTR line, int how) {
    (void)self; (void)before; (void)line; (void)how;
    static wchar_t path[PATH];
    DWORD length = GetModuleFileNameW(NULL, path, PATH - 40);
    while (length && path[length - 1] != L'\\') length--;
    wcscpy(path + length, L"app\\engine\\SDL3.dll");
    if (!LoadLibraryExW(path, NULL, LOAD_WITH_ALTERED_SEARCH_PATH)) {
        MessageBoxW(NULL, L"Extract the complete download first. Keep the app folder next to OpenMKSF.exe.", L"OpenMKSF", MB_ICONWARNING);
        return FAILED;
    }
    if (!GetStdHandle(STD_OUTPUT_HANDLE) && AttachConsole(ATTACH_PARENT_PROCESS)) {
        freopen("CONOUT$", "w", stdout);
        freopen("CONOUT$", "w", stderr);
    }
    int argc = 0;
    wchar_t **wide = CommandLineToArgvW(GetCommandLineW(), &argc);
    char **argv = calloc((size_t)argc + 1, sizeof *argv);
    for (int i = 0; wide && argv && i < argc; i++) {
        int size = WideCharToMultiByte(CP_UTF8, 0, wide[i], -1, NULL, 0, NULL, NULL);
        argv[i] = malloc((size_t)size);
        WideCharToMultiByte(CP_UTF8, 0, wide[i], -1, argv[i], size, NULL, NULL);
    }
    return run(argc, argv);
}
#else
int main(int argc, char **argv) {
    static char full[PATH];
    for (int i = 1; i + 1 < argc; i++)                          /* the tools run in another folder */
        if (!strcmp(argv[i], "--disc") && realpath(argv[i + 1], full)) argv[i + 1] = full;
    return run(argc, argv);
}
#endif
