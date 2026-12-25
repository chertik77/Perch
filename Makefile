CC     = cc
CFLAGS = -std=c17 -Wall -Wextra -Wpedantic -Werror -g

BIN = procman
SRC = $(wildcard src/*.c)

CLANG_FORMAT = clang-format
CLANG_TIDY   = clang-tidy

# Homebrew's llvm doesn't put clang-tidy on the path
ifeq ($(shell command -v clang-tidy),)
  CLANG_TIDY = /opt/homebrew/opt/llvm/bin/clang-tidy
endif

# clang-tidy needs to be told where the macOS headers live
TIDY_FLAGS = -std=c17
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
