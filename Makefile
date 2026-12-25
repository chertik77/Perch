CC     = cc
CFLAGS = -std=c17 -Wall -Wextra -Wpedantic -Werror -g

BIN = procman

$(BIN): src/main.c
	$(CC) $(CFLAGS) src/main.c -o $(BIN)

clean:
	rm -f $(BIN)

.PHONY: clean
