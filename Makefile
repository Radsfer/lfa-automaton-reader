ifeq ($(origin CC),default)
CC := gcc
endif
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Wpedantic -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE
LDFLAGS ?=
SRC = src/main.c src/utilidades.c src/leitorjson.c src/escritorjson.c src/escritortxt.c src/simulador.c src/conversores.c
OBJ = $(SRC:.c=.o)
BIN = src/automatos

all: $(BIN)

$(BIN): $(OBJ)
	$(CC) $(CFLAGS) $(OBJ) -o $@ $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -Isrc -c $< -o $@

test: $(BIN)
	./tests/run_tests.sh

asan:
	$(CC) $(CFLAGS) -fsanitize=address,undefined -g -O1 -Isrc \
		$(SRC) -o src/automatos_asan

clean:
	rm -f $(OBJ) $(BIN) src/automatos_asan tests/testar_leitor
	rm -rf src/automatos_asan.dSYM tests/__pycache__ __pycache__

.PHONY: all test asan clean
