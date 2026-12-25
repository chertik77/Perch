CC     = cc
WARNINGS = -Wall -Wextra -Wpedantic -Wshadow -Wmissing-prototypes \
           -Wimplicit-fallthrough -Wformat=2 -Wvla -Wwrite-strings \
           -Wunreachable-code -Wcomma

CFLAGS = -std=c17 $(WARNINGS) -Werror -g -Isrc

UNAME = $(shell uname -s)

BIN = processik
SRC = $(wildcard src/*.c)
HDR = $(wildcard src/*.h src/platform/*.h)

ifeq ($(UNAME),Darwin)
  SRC += src/platform/darwin.c
endif

CLANG_FORMAT = clang-format
CLANG_TIDY   = clang-tidy

# Homebrew's llvm doesn't put clang-tidy on the path
ifeq ($(shell command -v clang-tidy),)
  CLANG_TIDY = /opt/homebrew/opt/llvm/bin/clang-tidy
endif

TIDY_FLAGS = $(CFLAGS) -D_FORTIFY_SOURCE=0

# clang-tidy needs to be told where the macOS headers live
ifeq ($(UNAME),Darwin)
  TIDY_FLAGS += -isysroot $(shell xcrun --show-sdk-path)
endif

$(BIN): $(SRC) $(HDR)
	$(CC) $(CFLAGS) $(SRC) -o $(BIN)

format:
	$(CLANG_FORMAT) -i $(SRC) $(HDR)

lint:
	$(CLANG_TIDY) --quiet $(SRC) -- $(TIDY_FLAGS)

check: lint $(BIN)
	$(CLANG_FORMAT) --dry-run --Werror $(SRC) $(HDR)

clean:
	rm -f $(BIN)

.PHONY: format lint check clean
