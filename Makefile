# ==========================================================================
#  Configurable Logging and Debugging System
#
#  The point of this Makefile is to build the SAME source at different
#  LOG_LEVEL values, proving the configuration is compile-time.
#
#      make            build the default demo (LOG_LEVEL=3)
#      make all-levels build the demo at every level, 0..5
#      make run        build and run the default demo
#      make test       run the automated checks
#      make sizes      compare binary size across levels
#      make expand     show the preprocessor output for one log line
#      make clean      delete everything generated
# ==========================================================================

CC       := gcc
CFLAGS   := -Wall -Wextra -std=c99 -Iinclude
BUILD    := build

LOGGER   := src/logger.c
MAIN     := src/main.c
LEVELS   := examples/demo_levels.c
ASSERT   := examples/demo_assert.c
TEST     := tests/test_logger.c

# Default level when the user just types `make`
LOG_LEVEL ?= 3

.PHONY: all run test sizes expand all-levels clean help

all: $(BUILD)/demo

$(BUILD):
	mkdir -p $(BUILD)

# --- default demo ---------------------------------------------------------
$(BUILD)/demo: $(MAIN) $(LOGGER) include/logger.h | $(BUILD)
	$(CC) $(CFLAGS) -DLOG_LEVEL=$(LOG_LEVEL) $(MAIN) $(LOGGER) -o $@

run: $(BUILD)/demo
	./$(BUILD)/demo

# --- one binary per level -------------------------------------------------
all-levels: | $(BUILD)
	@for lvl in 0 1 2 3 4 5; do \
	    $(CC) $(CFLAGS) -DLOG_LEVEL=$$lvl $(LEVELS) $(LOGGER) \
	        -o $(BUILD)/levels_$$lvl || exit 1; \
	done
	@echo "built $(BUILD)/levels_0 .. levels_5"

# --- the headline demonstration -------------------------------------------
demo-levels: all-levels
	@for lvl in 0 1 2 3 4 5; do \
	    echo ""; \
	    echo "===== compiled with -DLOG_LEVEL=$$lvl ====="; \
	    ./$(BUILD)/levels_$$lvl 2>&1 || true; \
	done
	@echo ""

# --- assertions / file logging demo ---------------------------------------
demo-assert: | $(BUILD)
	$(CC) $(CFLAGS) -DLOG_LEVEL=5 $(ASSERT) $(LOGGER) -o $(BUILD)/assert
	./$(BUILD)/assert 5

# --- automated checks ------------------------------------------------------
test: | $(BUILD)
	@$(CC) $(CFLAGS) -DLOG_LEVEL=0 $(TEST) $(LOGGER) -o $(BUILD)/test_off
	@$(CC) $(CFLAGS) -DLOG_LEVEL=5 $(TEST) $(LOGGER) -o $(BUILD)/test_on
	@./$(BUILD)/test_off
	@echo ""
	@./$(BUILD)/test_on

# --- proof that disabled logs leave no trace -------------------------------
sizes: all-levels
	@echo ""
	@echo "Binary size by compiled log level"
	@echo "level   bytes"
	@for lvl in 0 1 2 3 4 5; do \
	    printf "  %s   %8s\n" $$lvl \
	        $$(wc -c < $(BUILD)/levels_$$lvl | tr -d ' '); \
	done
	@echo ""
	@echo "Log format strings found inside each binary"
	@echo "(a shipped build should leak none of your debug text)"
	@for lvl in 0 1 2 3 4 5; do \
	    n=$$(strings $(BUILD)/levels_$$lvl 2>/dev/null \
	         | grep -c "shown when" 2>/dev/null); \
	    printf "  level %s : %s string(s)\n" $$lvl "$${n:-0}"; \
	done
	@echo ""

# --- see what the preprocessor actually produces ---------------------------
expand: | $(BUILD)
	@echo "===== LOG_INFO expanded at LOG_LEVEL=5 ====="
	@printf '#include "logger.h"\nvoid f(void){ LOG_INFO("x=%%d", 42); }\n' \
	    > $(BUILD)/_x.c
	@$(CC) -Iinclude -DLOG_LEVEL=5 -E -P $(BUILD)/_x.c | tail -3
	@echo ""
	@echo "===== LOG_INFO expanded at LOG_LEVEL=1 ====="
	@$(CC) -Iinclude -DLOG_LEVEL=1 -E -P $(BUILD)/_x.c | tail -3
	@rm -f $(BUILD)/_x.c

clean:
	rm -rf $(BUILD) app.log test_output.tmp
	@echo "cleaned"

help:
	@echo "make              build demo at LOG_LEVEL=$(LOG_LEVEL)"
	@echo "make run          build and run it"
	@echo "make LOG_LEVEL=5 run   build at a different level"
	@echo "make demo-levels  run the same program at all six levels"
	@echo "make demo-assert  assertions, tracing, file output"
	@echo "make test         automated checks"
	@echo "make sizes        binary size comparison"
	@echo "make expand       show raw preprocessor output"
	@echo "make clean        remove generated files"
