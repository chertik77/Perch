CC     = cc
WARNINGS = -Wall -Wextra -Wpedantic -Wshadow -Wmissing-prototypes \
           -Wimplicit-fallthrough -Wformat=2 -Wvla -Wwrite-strings \
           -Wunreachable-code -Wcomma

CFLAGS = -std=c17 $(WARNINGS) -Werror -g

BIN = processik
SRC = $(wildcard src/*.c)

CLANG_FORMAT = clang-format
CLANG_TIDY   = clang-tidy

# Homebrew's llvm doesn't put clang-tidy on the path
ifeq ($(shell command -v clang-tidy),)
  CLANG_TIDY = /opt/homebrew/opt/llvm/bin/clang-tidy
endif

# Lint with the same flags as the build. _FORTIFY_SOURCE=0 stops macOS headers
# from hiding unsafe calls like strcpy behind macros the linter can't see.
TIDY_FLAGS = $(CFLAGS) -D_FORTIFY_SOURCE=0

# clang-tidy needs to be told where the macOS headers live
ifeq ($(shell uname -s),Darwin)
  TIDY_FLAGS += -isysroot $(shell xcrun --show-sdk-path)
endif

$(BIN): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(BIN)

format:
	$(CLANG_FORMAT) -i $(SRC)

lint:
	$(CLANG_TIDY) --quiet $(SRC) -- $(TIDY_FLAGS)

check: lint $(BIN)
	$(CLANG_FORMAT) --dry-run --Werror $(SRC)

clean:
	rm -f $(BIN)

.PHONY: format lint check clean
