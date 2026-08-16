/* ==========================================================================
 *  logger.c -- the only real function in the system.
 *
 *  Everything clever happens in logger.h. This file just formats the line.
 *  It is compiled once and linked in; the macros decide whether anything
 *  ever calls it.
 * ========================================================================== */

/* -std=c99 hides POSIX declarations, so fileno() would be implicitly
 * declared. Asking for POSIX.1-2008 makes it visible. This must come
 * before any #include, which is itself a preprocessor ordering lesson. */
#define _POSIX_C_SOURCE 200809L

#include "logger.h"

#include <stdarg.h>
#include <string.h>
#include <time.h>

/* isatty() lives in unistd.h on POSIX. Guard it so the code still builds
 * on a platform that does not have it. Another conditional-compilation use. */
#if defined(__unix__) || defined(__APPLE__) || defined(__linux__)
#  include <unistd.h>
#  define LOG_HAVE_ISATTY 1
#else
#  define LOG_HAVE_ISATTY 0
#endif

/* -------------------------------------------------------------------------
 *  Module state
 * ------------------------------------------------------------------------- */

static FILE *g_stream        = NULL;   /* NULL means "use stderr"           */
static FILE *g_file          = NULL;   /* optional second destination       */
static int   g_runtime_level = LOG_LEVEL_TRACE;  /* pass everything by default */
static int   g_counts[LOG_LEVEL_TRACE + 1];

static const char *const LEVEL_NAME[] = {
    "NONE", "ERROR", "WARN", "INFO", "DEBUG", "TRACE"
};

/* ANSI escapes: red, yellow, green, cyan, dim grey */
static const char *const LEVEL_COLOR[] = {
    "", "\033[31m", "\033[33m", "\033[32m", "\033[36m", "\033[90m"
};

#define COLOR_RESET "\033[0m"
#define COLOR_DIM   "\033[90m"

/* -------------------------------------------------------------------------
 *  Helpers
 * ------------------------------------------------------------------------- */

const char *log_level_name(int level)
{
    if (level < LOG_LEVEL_NONE || level > LOG_LEVEL_TRACE)
        return "?";
    return LEVEL_NAME[level];
}

/* __FILE__ can expand to "src/main.c" or a long absolute path depending on
 * how the compiler was invoked. Show just the final component. */
static const char *base_name(const char *path)
{
    const char *slash;
    if (path == NULL) return "?";
    slash = strrchr(path, '/');
    if (slash != NULL) return slash + 1;
    slash = strrchr(path, '\\');            /* Windows separator */
    return (slash != NULL) ? slash + 1 : path;
}

static FILE *primary_stream(void)
{
    return (g_stream != NULL) ? g_stream : stderr;
}

static int color_allowed(FILE *out)
{
#if LOG_USE_COLOR
#  if LOG_HAVE_ISATTY
    return isatty(fileno(out));   /* no escape codes when piped to a file */
#  else
    (void)out;
    return 1;
#  endif
#else
    (void)out;
    return 0;
#endif
}

/* Writes one fully formatted line to `out`. `color` selects whether the
 * ANSI escapes are included, so the terminal gets colour and the log file
 * gets clean text from the same call. */
static void emit(FILE *out, int color, int level, const char *file, int line,
                 const char *func, const char *fmt, va_list ap)
{
#if LOG_USE_TIME
    {
        char stamp[32];
        time_t now = time(NULL);
        struct tm *lt = localtime(&now);
        if (lt != NULL && strftime(stamp, sizeof stamp, "%Y-%m-%d %H:%M:%S", lt))
            fprintf(out, "%s[%s]%s ", color ? COLOR_DIM : "", stamp,
                    color ? COLOR_RESET : "");
    }
#endif

    fprintf(out, "%s%-5s%s ",
            color ? LEVEL_COLOR[level] : "",
            log_level_name(level),
            color ? COLOR_RESET : "");

    fprintf(out, "%s%s:%d",
            color ? COLOR_DIM : "", base_name(file), line);

#if LOG_SHOW_FUNC
    fprintf(out, " %s()", func != NULL ? func : "?");
#else
    (void)func;
#endif

    fprintf(out, "%s  ", color ? COLOR_RESET : "");

    vfprintf(out, fmt, ap);
    fputc('\n', out);
}

/* -------------------------------------------------------------------------
 *  The function every LOG_* macro expands into
 * ------------------------------------------------------------------------- */

void log_output(int level, const char *file, int line,
                const char *func, const char *fmt, ...)
{
    va_list ap;
    FILE *out;

    if (level < LOG_LEVEL_ERROR || level > LOG_LEVEL_TRACE) return;
    if (level > g_runtime_level) return;      /* optional runtime filter */
    if (fmt == NULL) return;

    g_counts[level]++;

    out = primary_stream();
    va_start(ap, fmt);
    emit(out, color_allowed(out), level, file, line, func, fmt, ap);
    va_end(ap);

    /* A va_list is consumed by one pass. Start a fresh one for the file. */
    if (g_file != NULL) {
        va_start(ap, fmt);
        emit(g_file, 0, level, file, line, func, fmt, ap);
        va_end(ap);
    }

    if (level == LOG_LEVEL_ERROR)
        log_flush();                          /* never lose an error */
}

/* -------------------------------------------------------------------------
 *  Public control API
 * ------------------------------------------------------------------------- */

void log_set_stream(FILE *stream)
{
    g_stream = stream;
}

int log_open_file(const char *path)
{
    if (path == NULL) return 0;
    log_close_file();
    g_file = fopen(path, "a");                /* append, never truncate */
    if (g_file == NULL) {
        fprintf(stderr, "logger: cannot open '%s' for writing\n", path);
        return 0;
    }
    return 1;
}

void log_close_file(void)
{
    if (g_file != NULL) {
        fflush(g_file);
        fclose(g_file);
        g_file = NULL;
    }
}

void log_set_runtime_level(int level)
{
    if (level < LOG_LEVEL_NONE) level = LOG_LEVEL_NONE;
    if (level > LOG_LEVEL_TRACE) level = LOG_LEVEL_TRACE;
    g_runtime_level = level;
}

int log_get_runtime_level(void)
{
    return g_runtime_level;
}

int log_get_count(int level)
{
    if (level < LOG_LEVEL_NONE || level > LOG_LEVEL_TRACE) return 0;
    return g_counts[level];
}

void log_flush(void)
{
    fflush(primary_stream());
    if (g_file != NULL) fflush(g_file);
}

void log_summary(void)
{
    int i, total = 0;
    FILE *out = primary_stream();

    for (i = LOG_LEVEL_ERROR; i <= LOG_LEVEL_TRACE; i++)
        total += g_counts[i];

    fprintf(out, "\n--- log summary ---\n");
    fprintf(out, "compiled level : %d (%s)\n",
            LOG_LEVEL, log_level_name(LOG_LEVEL));
    for (i = LOG_LEVEL_ERROR; i <= LOG_LEVEL_TRACE; i++)
        fprintf(out, "%-6s : %d\n", LEVEL_NAME[i], g_counts[i]);
    fprintf(out, "total  : %d\n", total);
    log_flush();
}
