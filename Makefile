CC = cc

WARNINGS = -Wall -Wextra -Wpedantic -Wshadow -Wmissing-prototypes \
           -Wimplicit-fallthrough -Wformat=2 -Wvla -Wwrite-strings \
           -Wunreachable-code

ifneq ($(findstring clang,$(shell $(CC) --version 2>/dev/null)),)
  WARNINGS += -Wcomma
endif

OPTFLAGS ?= -O2 -g
CFLAGS    = -std=c17 $(WARNINGS) -Werror $(OPTFLAGS)
CPPFLAGS  = -Isrc -isystem vendor/termbox2 -DTB_OPT_ATTR_W=32
DEPFLAGS  = -MMD -MP

UNAME = $(shell uname -s)

VERSION   = 0.1.0
CPPFLAGS += -DPROCESSIK_VERSION=\"$(VERSION)\"

BUILD = build
BIN   = $(BUILD)/processik

SRC = $(wildcard src/*.c src/ui/*.c)
HDR = $(wildcard src/*.h src/platform/*.h src/ui/*.h)
ALL = $(wildcard src/*.c src/platform/*.c src/ui/*.c) $(HDR)

ifeq ($(UNAME),Darwin)
  SRC      += src/platform/darwin.c
  CPPFLAGS += -D_DARWIN_C_SOURCE
endif

ifeq ($(UNAME),Linux)
  SRC      += src/platform/linux.c
  CPPFLAGS += -D_DEFAULT_SOURCE
endif

OBJ  = $(SRC:src/%.c=$(BUILD)/%.o)
LINT = $(filter-out src/ui/termbox.c,$(SRC))
DEP = $(OBJ:.o=.d)

PREFIX ?= /usr/local
BINDIR  = $(DESTDIR)$(PREFIX)/bin

CLANG_FORMAT = clang-format
CLANG_TIDY   = clang-tidy

# Homebrew's llvm doesn't put clang-tidy on the path
ifeq ($(shell command -v clang-tidy),)
  CLANG_TIDY = /opt/homebrew/opt/llvm/bin/clang-tidy
endif

TIDY_FLAGS = -std=c17 $(WARNINGS) $(CPPFLAGS) -D_FORTIFY_SOURCE=0

# clang-tidy needs to be told where the macOS headers live
ifeq ($(UNAME),Darwin)
  TIDY_FLAGS += -isysroot $(shell xcrun --show-sdk-path)
endif

all: $(BIN)

$(BIN): $(OBJ)
	$(CC) $(LDFLAGS) $(OBJ) -o $@

$(BUILD)/%.o: src/%.c
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(DEPFLAGS) -c $< -o $@

-include $(DEP)

run: $(BIN)
	./$(BIN)

debug:
	$(MAKE) BUILD=$(BUILD)/debug \
		OPTFLAGS="-O0 -g -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer" \
		LDFLAGS="-fsanitize=address,undefined"

install: $(BIN)
	install -d $(BINDIR)
	install -m 755 $(BIN) $(BINDIR)/processik

uninstall:
	rm -f $(BINDIR)/processik

format:
	$(CLANG_FORMAT) -i $(ALL)

lint:
	$(CLANG_TIDY) --quiet $(LINT) -- $(TIDY_FLAGS)

check: lint $(BIN)
	$(CLANG_FORMAT) --dry-run --Werror $(ALL)

clean:
	rm -rf $(BUILD)

.PHONY: all run debug install uninstall format lint check clean
