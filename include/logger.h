/* ==========================================================================
 *  logger.h
 *  Configurable Logging and Debugging System Using C Preprocessor Directives
 * --------------------------------------------------------------------------
 *  Everything in this file is resolved BEFORE the compiler runs. If a level
 *  is switched off, its log calls are deleted from the translation unit --
 *  they cost nothing at run time and leave no strings in the binary.
 *
 *  Configure from the command line, never by editing this file:
 *      gcc -DLOG_LEVEL=5 -DLOG_USE_COLOR=1 ...
 * ========================================================================== */

#ifndef LOGGER_H              /* --- include guard: #ifndef / #define / #endif */
#define LOGGER_H

#include <stdio.h>
#include <stdlib.h>

/* ==========================================================================
 *  1. SEVERITY LEVELS
 *     Plain integers so the preprocessor can compare them with #if.
 *     An enum would NOT work here: enums exist for the compiler, not the
 *     preprocessor, so `#if LOG_LEVEL >= LOG_LEVEL_INFO` would see 0.
 * ========================================================================== */

#define LOG_LEVEL_NONE   0
#define LOG_LEVEL_ERROR  1
#define LOG_LEVEL_WARN   2
#define LOG_LEVEL_INFO   3
#define LOG_LEVEL_DEBUG  4
#define LOG_LEVEL_TRACE  5

/* ==========================================================================
 *  2. COMPILE-TIME CONFIGURATION (all overridable with -D)
 * ========================================================================== */

#ifndef LOG_LEVEL
#  define LOG_LEVEL LOG_LEVEL_INFO       /* default when nothing is passed */
#endif

#ifndef LOG_USE_COLOR
#  define LOG_USE_COLOR 1                /* ANSI colour when on a terminal */
#endif

#ifndef LOG_USE_TIME
#  define LOG_USE_TIME 1                 /* prefix each line with the time */
#endif

#ifndef LOG_SHOW_FUNC
#  define LOG_SHOW_FUNC 1                /* print the enclosing function   */
#endif

#ifndef LOG_ABORT_ON_ASSERT
#  define LOG_ABORT_ON_ASSERT 1          /* LOG_ASSERT kills the program   */
#endif

/* Reject a nonsense -DLOG_LEVEL at compile time instead of at 3am. */
#if LOG_LEVEL < LOG_LEVEL_NONE || LOG_LEVEL > LOG_LEVEL_TRACE
#  error "LOG_LEVEL must be between 0 (none) and 5 (trace)"
#endif

/* ==========================================================================
 *  3. COMPILER DETECTION
 *     `, ##__VA_ARGS__` swallows the comma when the variadic part is empty.
 *     It is a GNU extension, so detect the compiler and fall back cleanly.
 * ========================================================================== */

#if defined(__GNUC__) || defined(__clang__)
#  define LOG_COMPILER "gcc/clang"
#  define LOG_VA_CALL(lvl, fmt, ...) \
       log_output((lvl), __FILE__, __LINE__, LOG_FUNC, (fmt), ##__VA_ARGS__)
#else
#  define LOG_COMPILER "unknown"
#  define LOG_VA_CALL(lvl, fmt, ...) \
       log_output((lvl), __FILE__, __LINE__, LOG_FUNC, (fmt), __VA_ARGS__)
#endif

/* __func__ is C99. Older MSVC spells it __FUNCTION__. */
#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 199901L
#  define LOG_FUNC __func__
#elif defined(_MSC_VER)
#  define LOG_FUNC __FUNCTION__
#else
#  define LOG_FUNC "?"
#endif

/* ==========================================================================
 *  4. THE do { ... } while (0) IDIOM
 *
 *  A macro that expands to more than one statement MUST be wrapped, or this
 *  breaks:
 *          if (x)
 *              LOG_ERROR("bad");
 *          else
 *              recover();
 *
 *  Without the wrapper the expansion ends in a stray `;` that terminates the
 *  if, and the `else` becomes an orphan -- a compile error. Braces alone are
 *  not enough either, because `{ ... };` has the same problem. do/while(0)
 *  is the one form that consumes the caller's semicolon correctly and still
 *  behaves as exactly one statement.
 * ========================================================================== */

#define LOG_WRITE(lvl, fmt, ...)              \
    do {                                      \
        LOG_VA_CALL((lvl), (fmt), ##__VA_ARGS__); \
    } while (0)

/* ==========================================================================
 *  5. THE LEVEL GATES
 *     This is the whole point of the project. When the level is off the
 *     macro expands to ((void)0) -- a valid expression statement that the
 *     compiler discards. The format string never reaches the object file.
 * ========================================================================== */

#if LOG_LEVEL >= LOG_LEVEL_ERROR
#  define LOG_ERROR(fmt, ...) LOG_WRITE(LOG_LEVEL_ERROR, fmt, ##__VA_ARGS__)
#else
#  define LOG_ERROR(fmt, ...) ((void)0)
#endif

#if LOG_LEVEL >= LOG_LEVEL_WARN
#  define LOG_WARN(fmt, ...)  LOG_WRITE(LOG_LEVEL_WARN, fmt, ##__VA_ARGS__)
#else
#  define LOG_WARN(fmt, ...)  ((void)0)
#endif

#if LOG_LEVEL >= LOG_LEVEL_INFO
#  define LOG_INFO(fmt, ...)  LOG_WRITE(LOG_LEVEL_INFO, fmt, ##__VA_ARGS__)
#else
#  define LOG_INFO(fmt, ...)  ((void)0)
#endif

#if LOG_LEVEL >= LOG_LEVEL_DEBUG
#  define LOG_DEBUG(fmt, ...) LOG_WRITE(LOG_LEVEL_DEBUG, fmt, ##__VA_ARGS__)
#else
#  define LOG_DEBUG(fmt, ...) ((void)0)
#endif

#if LOG_LEVEL >= LOG_LEVEL_TRACE
#  define LOG_TRACE(fmt, ...) LOG_WRITE(LOG_LEVEL_TRACE, fmt, ##__VA_ARGS__)
#else
#  define LOG_TRACE(fmt, ...) ((void)0)
#endif

/* ==========================================================================
 *  6. STRINGIFICATION  --  the # operator
 *     # turns a macro ARGUMENT into a string literal at expansion time.
 *     LOG_VAR_INT(count)  ->  log "count = 7"
 *     You never have to type the variable's name twice.
 * ========================================================================== */

#define LOG_STRINGIFY_(x) #x
#define LOG_STRINGIFY(x)  LOG_STRINGIFY_(x)   /* two levels: expands x first */

#if LOG_LEVEL >= LOG_LEVEL_DEBUG
#  define LOG_VAR_INT(v)  LOG_DEBUG("%s = %d",     #v, (int)(v))
#  define LOG_VAR_LONG(v) LOG_DEBUG("%s = %ld",    #v, (long)(v))
#  define LOG_VAR_DBL(v)  LOG_DEBUG("%s = %.6f",   #v, (double)(v))
#  define LOG_VAR_CHR(v)  LOG_DEBUG("%s = '%c'",   #v, (char)(v))
#  define LOG_VAR_STR(v)  LOG_DEBUG("%s = \"%s\"", #v, (v) ? (v) : "(null)")
#  define LOG_VAR_PTR(v)  LOG_DEBUG("%s = %p",     #v, (const void *)(v))
#else
/* THE UNUSED-VARIABLE TRAP.
 * If a variable is only ever read inside a log call, deleting that call
 * makes the variable unused and the compiler warns. Expanding to plain
 * ((void)0) would produce warnings in every release build.
 *
 * ((void)sizeof(v)) is the fix. sizeof does NOT evaluate its operand, so
 * no code is generated and no string enters the binary -- but the compiler
 * still counts v as used, so the warning disappears. */
#  define LOG_VAR_INT(v)  ((void)sizeof(v))
#  define LOG_VAR_LONG(v) ((void)sizeof(v))
#  define LOG_VAR_DBL(v)  ((void)sizeof(v))
#  define LOG_VAR_CHR(v)  ((void)sizeof(v))
#  define LOG_VAR_STR(v)  ((void)sizeof(v))
#  define LOG_VAR_PTR(v)  ((void)sizeof(v))
#endif

/* Why LOG_STRINGIFY needs two levels:
 *     #define SIZE 10
 *     LOG_STRINGIFY_(SIZE) -> "SIZE"     (# blocks expansion of its argument)
 *     LOG_STRINGIFY(SIZE)  -> "10"       (inner call receives the expansion)  */

/* ==========================================================================
 *  7. TOKEN PASTING  --  the ## operator
 *     ## glues two tokens into one identifier. Combined with __LINE__ it
 *     manufactures a variable name that cannot collide with anything.
 * ========================================================================== */

#define LOG_CONCAT_(a, b) a##b
#define LOG_CONCAT(a, b)  LOG_CONCAT_(a, b)   /* again two levels, so that   */
#define LOG_UNIQUE(base)  LOG_CONCAT(base, __LINE__)  /* __LINE__ expands   */

/* Logs only the first time this line of code is reached, ever.
 * The static flag is named _log_seen_<line>, built by ##.            */
#define LOG_ONCE(fmt, ...)                                   \
    do {                                                     \
        static int LOG_UNIQUE(_log_seen_) = 0;               \
        if (!LOG_UNIQUE(_log_seen_)) {                       \
            LOG_UNIQUE(_log_seen_) = 1;                      \
            LOG_INFO(fmt, ##__VA_ARGS__);                    \
        }                                                    \
    } while (0)

/* ==========================================================================
 *  8. ASSERTIONS AND FUNCTION TRACING
 *     Note the adjacent string literals: "Assertion failed: %s | " fmt
 *     The preprocessor concatenates them into one format string.
 * ========================================================================== */

#if LOG_LEVEL >= LOG_LEVEL_ERROR
#  define LOG_ASSERT(cond, fmt, ...)                                  \
      do {                                                            \
          if (!(cond)) {                                              \
              LOG_ERROR("assertion failed: %s | " fmt,                \
                        #cond, ##__VA_ARGS__);                        \
              log_flush();                                            \
              if (LOG_ABORT_ON_ASSERT) abort();                       \
          }                                                           \
      } while (0)
#else
#  define LOG_ASSERT(cond, fmt, ...) ((void)0)
#endif

#define LOG_ENTER()   LOG_TRACE("--> enter %s()", LOG_FUNC)
#define LOG_EXIT()    LOG_TRACE("<-- exit  %s()", LOG_FUNC)
#define LOG_HERE()    LOG_TRACE("reached %s:%d", __FILE__, __LINE__)

/* Print where and when this translation unit was compiled. */
#define LOG_BUILD_INFO()                                              \
    LOG_INFO("built " __DATE__ " " __TIME__                           \
             " | compiler " LOG_COMPILER                              \
             " | LOG_LEVEL=" LOG_STRINGIFY(LOG_LEVEL))

/* ==========================================================================
 *  9. RUNTIME SUPPORT  (implemented in src/logger.c)
 * ========================================================================== */

void        log_output(int level, const char *file, int line,
                       const char *func, const char *fmt, ...);
void        log_set_stream(FILE *stream);   /* default: stderr            */
int         log_open_file(const char *path);/* 1 = ok, 0 = failed         */
void        log_close_file(void);
void        log_set_runtime_level(int level);/* extra filter on top of -D */
int         log_get_runtime_level(void);
int         log_get_count(int level);       /* messages emitted per level */
const char *log_level_name(int level);
void        log_flush(void);
void        log_summary(void);

#endif /* LOGGER_H */
