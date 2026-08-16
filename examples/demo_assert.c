/* ==========================================================================
 *  demo_assert.c -- assertions, function tracing and file output.
 *
 *  Run it and then inspect app.log: the terminal copy is coloured, the file
 *  copy is plain text, and both come from the same log_output() call.
 * ========================================================================== */

#include "logger.h"

#include <stdlib.h>

static int factorial(int n)
{
    LOG_ENTER();
    LOG_ASSERT(n >= 0, "factorial of a negative number (%d) is undefined", n);

    if (n <= 1) {
        LOG_TRACE("base case reached at n=%d", n);
        LOG_EXIT();
        return 1;
    }

    {
        int r = n * factorial(n - 1);
        LOG_DEBUG("factorial(%d) = %d", n, r);
        LOG_EXIT();
        return r;
    }
}

int main(int argc, char **argv)
{
    int n = (argc > 1) ? atoi(argv[1]) : 5;

    if (!log_open_file("app.log"))
        LOG_WARN("continuing without a log file");

    LOG_BUILD_INFO();
    LOG_INFO("computing factorial(%d)", n);
    LOG_INFO("factorial(%d) = %d", n, factorial(n));

    /* Uncomment to watch LOG_ASSERT abort the program:
     *     factorial(-1);
     */

    log_summary();
    log_close_file();
    return 0;
}
