/* ==========================================================================
 *  demo_levels.c -- the shortest possible proof that the level gate works.
 *
 *      gcc -Iinclude -DLOG_LEVEL=0 examples/demo_levels.c src/logger.c -o d0
 *      gcc -Iinclude -DLOG_LEVEL=5 examples/demo_levels.c src/logger.c -o d5
 *
 *  Same source. ./d0 prints nothing, ./d5 prints five lines.
 * ========================================================================== */

#include "logger.h"

int main(void)
{
    LOG_ERROR("error   -- shown when LOG_LEVEL >= 1");
    LOG_WARN ("warning -- shown when LOG_LEVEL >= 2");
    LOG_INFO ("info    -- shown when LOG_LEVEL >= 3");
    LOG_DEBUG("debug   -- shown when LOG_LEVEL >= 4");
    LOG_TRACE("trace   -- shown when LOG_LEVEL >= 5");
    return 0;
}
