# Design and Implementation of a Configurable Logging and Debugging System Using C Preprocessor Directives

A logging library for C where the logging behaviour is decided **at compile
time, not run time**. Disabled log statements are removed by the preprocessor
before the compiler ever sees them: no branch to skip, no CPU cost, and no
debug strings left inside the shipped binary.

---

## Quick start

Requirements: `gcc` (or `clang`) and `make`. Nothing to install — both ship
with macOS and Linux.

```bash
git clone https://github.com/Sudhaa97/c-configurable-logger.git
cd c-configurable-logger
make run
```

Expected output:

```
[2026-08-16 12:08:42] INFO  main.c:52 main()  built Aug 16 2026 | LOG_LEVEL=3
[2026-08-16 12:08:42] ERROR main.c:55 main()  this is an error message
[2026-08-16 12:08:42] WARN  main.c:56 main()  this is a warning message
[2026-08-16 12:08:42] INFO  main.c:57 main()  this is an info message
...
--- log summary ---
compiled level : 3 (INFO)
ERROR  : 2
WARN   : 3
INFO   : 6
DEBUG  : 0
TRACE  : 0
```

`DEBUG` and `TRACE` show 0 not because nothing happened, but because at
`LOG_LEVEL=3` those statements do not exist in the binary.

---

## Every command

| Command | What it does |
|---|---|
| `make run` | Build and run the demo at the default level (3) |
| `make LOG_LEVEL=5 run` | Same demo, every message enabled |
| `make demo-levels` | Compile one source file 6 times, run each |
| `make expand` | Show raw preprocessor output — the core proof |
| `make sizes` | Count debug strings left inside each binary |
| `make test` | Automated checks at level 0 and level 5 |
| `make demo-assert` | Assertions, function tracing, writes `app.log` |
| `make clean` | Remove `build/` and `app.log` |
| `make help` | List every target |

The three worth running first are `make expand`, `make sizes` and
`make demo-levels`. Together they prove the whole idea.

---

## Using the logger in your own program

Copy two files into your project — that is the entire library:

- `include/logger.h` — the macros
- `src/logger.c` — the runtime function

Everything else in this repository is demonstration and proof.

```c
#include "logger.h"

int is_prime(int n) {
    LOG_DEBUG("checking %d", n);
    if (n < 2) {
        LOG_WARN("%d is below the valid range", n);
        return 0;
    }
    return 1;
}
```

Compile with `logger.c` in the file list and `-I` pointing at the header:

```bash
gcc -Iinclude -DLOG_LEVEL=4 myprogram.c src/logger.c -o myprogram
```

Two things to get right, or it will not link:

- `-Iinclude` tells the compiler where to find `logger.h`
- `src/logger.c` must be in the file list, or you get an undefined
  reference to `log_output`

Change `-DLOG_LEVEL` to control how much is compiled in: `0` silent, `1`
errors only, `3` normal, `5` everything.

---

## The problem it solves

While developing you scatter `printf` calls to see what your program is doing:

```c
printf("DEBUG: checking %d\n", n);
```

Then you delete them before submitting. Then a bug appears and you type them
back in. A runtime flag (`if (debug) printf(...)`) avoids the deleting, but it
still costs a branch on every call and your debug text stays in the binary
where anyone can read it with `strings`.

This project gives you a third option:

```c
LOG_DEBUG("checking %d", n);
```

```
[2026-08-16 06:25:19] DEBUG prime_number.c:14 is_prime()  checking 7
```

The timestamp, severity, filename, line number and function name are filled in
by the preprocessor. You typed none of them.

To ship, you do not delete anything. You recompile:

```bash
gcc -DLOG_LEVEL=5 ...    # everything
gcc -DLOG_LEVEL=1 ...    # errors only
gcc -DLOG_LEVEL=0 ...    # silent, and the log code no longer exists
```

---

## The headline demonstration

`make demo-levels` compiles **one unchanged source file** six times and runs
each binary:

```
===== compiled with -DLOG_LEVEL=0 =====

===== compiled with -DLOG_LEVEL=1 =====
[...] ERROR demo_levels.c:14 main()  error   -- shown when LOG_LEVEL >= 1

===== compiled with -DLOG_LEVEL=2 =====
[...] ERROR demo_levels.c:14 main()  error   -- shown when LOG_LEVEL >= 1
[...] WARN  demo_levels.c:15 main()  warning -- shown when LOG_LEVEL >= 2

===== compiled with -DLOG_LEVEL=3 =====
[...] ERROR demo_levels.c:14 main()  error   -- shown when LOG_LEVEL >= 1
[...] WARN  demo_levels.c:15 main()  warning -- shown when LOG_LEVEL >= 2
[...] INFO  demo_levels.c:16 main()  info    -- shown when LOG_LEVEL >= 3

===== compiled with -DLOG_LEVEL=4 =====
[... plus DEBUG ...]

===== compiled with -DLOG_LEVEL=5 =====
[... plus TRACE ...]
```

At level 0 the program prints nothing at all.

---

## Proof that the code is really gone

Anyone can hide output with an `if`. `make expand` shows the raw preprocessor
result and proves the statement is *deleted*, not skipped:

```c
// source, identical in both cases:
void f(void) { LOG_INFO("x=%d", 42); }
```

```c
// gcc -DLOG_LEVEL=5 -E -P
void f(void){ do { log_output(((3)), "_x.c", 2, __func__, (("x=%d")), 42); } while (0); }

// gcc -DLOG_LEVEL=1 -E -P
void f(void){ ((void)0); }
```

At level 1 there is no call, no format string, and no condition to evaluate.

`make sizes` confirms it from the other direction by searching the compiled
binaries for the debug text:

```
Log format strings found inside each binary
(a shipped build should leak none of your debug text)
  level 0 : 0 string(s)
  level 1 : 1 string(s)
  level 2 : 2 string(s)
  level 3 : 3 string(s)
  level 4 : 4 string(s)
  level 5 : 5 string(s)
```

The binaries differ by only ~40 bytes because this demo has just five short
messages and the runtime support in `logger.c` dominates the file size. The
string count is the meaningful measurement, and it is exact.

---

## Automated tests

`make test` builds `tests/test_logger.c` twice and checks the per-level
message counters:

```
test_logger  (compiled at LOG_LEVEL=0)
  pass  error emitted                got 0
  pass  warn emitted                 got 0
  pass  info emitted                 got 0
  pass  debug emitted                got 0
  pass  trace emitted                got 0
  ALL TESTS PASSED

test_logger  (compiled at LOG_LEVEL=5)
  pass  error emitted                got 1
  ...
  ALL TESTS PASSED
```

---

## Project structure

```
c-configurable-logger/
├── include/
│   └── logger.h          the macro engine -- the core of the project
├── src/
│   ├── logger.c          runtime support: formatting, time, colour, files
│   └── main.c            demo exercising every macro
├── examples/
│   ├── demo_levels.c     minimal five-line level demonstration
│   └── demo_assert.c     assertions, function tracing, file output
├── tests/
│   └── test_logger.c     verifies the gate removes code
├── Makefile
└── README.md
```

---

## Preprocessor features demonstrated

| Feature | Where | What it does here |
|---|---|---|
| `#ifndef` / `#define` / `#endif` | top of `logger.h` | Include guard |
| `#if` / `#elif` / `#else` | level gates | Decides whether each macro expands to a call or to `((void)0)` |
| `#error` | config section | Rejects an out-of-range `-DLOG_LEVEL` at compile time |
| `-D` on the command line | Makefile | Configuration without editing source |
| Variadic macros `...` / `__VA_ARGS__` | every `LOG_*` | Any number of printf arguments |
| `, ##__VA_ARGS__` | `LOG_VA_CALL` | Eats the comma when there are no extra arguments |
| `#` stringification | `LOG_VAR_INT` etc. | Prints a variable's *name* alongside its value |
| `##` token pasting | `LOG_UNIQUE`, `LOG_ONCE` | Builds a collision-proof identifier from `__LINE__` |
| `__FILE__`, `__LINE__`, `__func__` | `LOG_WRITE` | Captures the call site automatically |
| `__DATE__`, `__TIME__` | `LOG_BUILD_INFO` | Stamps when the binary was built |
| String literal concatenation | `LOG_ASSERT` | Merges the fixed prefix and the caller's format into one string |
| `do { } while (0)` | `LOG_WRITE` | Makes a multi-statement macro behave as one statement |
| Compiler detection | `__GNUC__`, `_MSC_VER` | Falls back when the GNU comma extension is unavailable |
| Platform detection | `__APPLE__`, `__unix__` | Only uses `isatty()` where it exists |
| Feature test macro | `_POSIX_C_SOURCE` | Exposes `fileno()` under `-std=c99` |

---

## Macro reference

**Logging** — same arguments as `printf`:

```c
LOG_ERROR(fmt, ...)   // level 1
LOG_WARN (fmt, ...)   // level 2
LOG_INFO (fmt, ...)   // level 3
LOG_DEBUG(fmt, ...)   // level 4
LOG_TRACE(fmt, ...)   // level 5
```

**Variable dumps** — the `#` operator supplies the name:

```c
int count = 7;
LOG_VAR_INT(count);        // count = 7
LOG_VAR_STR(name);         // name = "number_analyzer"
LOG_VAR_DBL(ratio);        // ratio = 3.142857
LOG_VAR_CHR(grade);        // grade = 'A'
LOG_VAR_PTR(name);         // name = 0x1043f2010
```

**Control flow helpers:**

```c
LOG_ENTER();                          // --> enter factorial()
LOG_EXIT();                           // <-- exit  factorial()
LOG_HERE();                           // reached main.c:42
LOG_ONCE("started");                  // fires on the first pass only
LOG_ASSERT(n >= 0, "n was %d", n);    // logs, flushes, aborts
LOG_BUILD_INFO();                     // build date, compiler, level
```

**Runtime API** (in `logger.c`):

```c
log_set_stream(FILE *);        // redirect from stderr
log_open_file("app.log");      // also append to a file
log_close_file();
log_set_runtime_level(int);    // extra filter on top of the compile-time one
log_get_count(LOG_LEVEL_WARN); // how many warnings were emitted
log_summary();                 // per-level tally
```

---

## Configuration options

All settable with `-D`, all have defaults:

| Macro | Default | Effect |
|---|---|---|
| `LOG_LEVEL` | `3` (INFO) | Highest severity compiled in, `0`–`5` |
| `LOG_USE_COLOR` | `1` | ANSI colour, automatically suppressed when piped |
| `LOG_USE_TIME` | `1` | Timestamp prefix |
| `LOG_SHOW_FUNC` | `1` | Print the enclosing function name |
| `LOG_ABORT_ON_ASSERT` | `1` | `LOG_ASSERT` calls `abort()` on failure |

Example:

```bash
gcc -DLOG_LEVEL=4 -DLOG_USE_COLOR=0 -DLOG_USE_TIME=0 ...
```

---

## Two design problems worth explaining

**Why `do { } while (0)`?** A macro expanding to more than one statement
breaks this code, which has no braces:

```c
if (x)
    LOG_ERROR("bad");
else
    recover();
```

A bare `{ ... }` expansion leaves `};` after the `if`, which terminates it and
orphans the `else` — a compile error. `do { } while (0)` is the only wrapper
that swallows the caller's semicolon correctly while still counting as exactly
one statement.

**The unused-variable trap.** If a variable is read only inside a log call,
deleting that call makes it unused and the compiler warns — so every release
build would be noisy. Expanding to `((void)0)` causes this; expanding to
`((void)sizeof(v))` fixes it. `sizeof` never evaluates its operand, so no code
is generated and no string enters the binary, but the compiler still counts the
variable as used. See the `#else` branch of the `LOG_VAR_*` block in
`logger.h`.

---

## Colour and file output

The terminal copy is coloured; the file copy is not. Both come from the same
`log_output()` call — `isatty()` decides per stream, so a piped or redirected
log never gets polluted with escape sequences.

Run `make demo-assert` and compare the terminal against `app.log`.

---

## Requirements

GCC or Clang, C99. Tested on macOS and Linux.

```bash
make clean      # remove all generated files
```
