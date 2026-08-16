/* ==========================================================================
 *  test_logger.c -- verifies the compile-time gate actually removes code.
 *
 *  Built twice by the Makefile:
 *      LOG_LEVEL=0  -> every counter must be 0
 *      LOG_LEVEL=5  -> every counter must be 1
 * ========================================================================== */

#include "logger.h"

#include <stdio.h>

static int failures = 0;

static void check(const char *what, int got, int want)
{
    if (got == want) {
        printf("  pass  %-28s got %d\n", what, got);
    } else {
        printf("  FAIL  %-28s got %d, wanted %d\n", what, got, want);
        failures++;
    }
}

int main(void)
{
    /* Send output to a scratch file so the test report stays readable. */
    FILE *sink = fopen("test_output.tmp", "w");
    if (sink == NULL) {
        fprintf(stderr, "cannot create scratch file\n");
        return 1;
    }
    log_set_stream(sink);

    LOG_ERROR("e");
    LOG_WARN ("w");
    LOG_INFO ("i");
    LOG_DEBUG("d");
    LOG_TRACE("t");

    log_set_stream(NULL);
    fclose(sink);
    remove("test_output.tmp");

    printf("test_logger  (compiled at LOG_LEVEL=%d)\n", LOG_LEVEL);

    check("error emitted", log_get_count(LOG_LEVEL_ERROR),
          LOG_LEVEL >= LOG_LEVEL_ERROR ? 1 : 0);
    check("warn emitted",  log_get_count(LOG_LEVEL_WARN),
          LOG_LEVEL >= LOG_LEVEL_WARN  ? 1 : 0);
    check("info emitted",  log_get_count(LOG_LEVEL_INFO),
          LOG_LEVEL >= LOG_LEVEL_INFO  ? 1 : 0);
    check("debug emitted", log_get_count(LOG_LEVEL_DEBUG),
          LOG_LEVEL >= LOG_LEVEL_DEBUG ? 1 : 0);
    check("trace emitted", log_get_count(LOG_LEVEL_TRACE),
          LOG_LEVEL >= LOG_LEVEL_TRACE ? 1 : 0);

    printf(failures == 0 ? "  ALL TESTS PASSED\n" : "  SOME TESTS FAILED\n");
    return failures == 0 ? 0 : 1;
}
