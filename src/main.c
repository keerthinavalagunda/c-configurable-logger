/* ==========================================================================
 *  main.c -- demonstration program.
 *
 *  Compile this same file at different levels and watch the output change
 *  without a single character of the source changing:
 *
 *      make demo-off     make demo-error   make demo-info
 *      make demo-debug   make demo-trace
 * ========================================================================== */

#include "logger.h"

#include <string.h>

/* A function that traces its own entry and exit. At LOG_LEVEL < 5 the
 * LOG_ENTER/LOG_EXIT lines vanish and this is an ordinary divide. */
static int safe_divide(int a, int b, int *out)
{
    LOG_ENTER();
    LOG_VAR_INT(a);
    LOG_VAR_INT(b);

    if (b == 0) {
        LOG_ERROR("refusing to divide %d by zero", a);
        LOG_EXIT();
        return 0;
    }

    *out = a / b;
    LOG_DEBUG("%d / %d = %d", a, b, *out);
    LOG_EXIT();
    return 1;
}

/* Called in a loop, but LOG_ONCE only fires on the first pass. */
static void process_item(int index)
{
    LOG_ONCE("processing started (this message appears once)");
    LOG_TRACE("item %d", index);

    if (index == 3)
        LOG_WARN("item %d looks suspicious, continuing anyway", index);
}

int main(void)
{
    int i, result = 0;
    const char *name = "number_analyzer";
    double ratio = 22.0 / 7.0;
    char grade = 'A';

    LOG_BUILD_INFO();

    /* --- one message at every severity ---------------------------------- */
    LOG_ERROR("this is an error message");
    LOG_WARN ("this is a warning message");
    LOG_INFO ("this is an info message");
    LOG_DEBUG("this is a debug message");
    LOG_TRACE("this is a trace message");

    /* --- stringification: the # operator prints the variable's name ------ */
    LOG_VAR_STR(name);
    LOG_VAR_DBL(ratio);
    LOG_VAR_CHR(grade);
    LOG_VAR_INT(result);
    LOG_VAR_PTR(name);

    /* --- token pasting: LOG_ONCE builds a unique static per line --------- */
    for (i = 1; i <= 5; i++)
        process_item(i);

    /* --- real use: the log explains what the code did -------------------- */
    if (safe_divide(100, 5, &result))
        LOG_INFO("quotient is %d", result);

    if (!safe_divide(100, 0, &result))
        LOG_WARN("division skipped, result left at %d", result);

    /* --- the do/while(0) proof ------------------------------------------- */
    /* This compiles only because LOG_WRITE is wrapped in do { } while (0).
     * Note there are no braces around either branch.                      */
    if (result > 10)
        LOG_INFO("result %d is above ten", result);
    else
        LOG_INFO("result %d is ten or below", result);

    /* --- assertion that passes ------------------------------------------- */
    LOG_ASSERT(strlen(name) > 0, "name must not be empty");
    LOG_INFO("assertion passed, name is %zu characters", strlen(name));

    log_summary();
    return 0;
}
