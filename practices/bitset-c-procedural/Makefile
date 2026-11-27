# Процедурное битовое множество, задача 1 (C11)
CC      ?= gcc
CFLAGS  ?= -std=c11 -Wall -Wextra -Wpedantic -O2
SRC      = src/bitset.c src/main.c
BIN      = build/bitset_demo

all: $(BIN)

$(BIN): $(SRC) src/bitset.h
	mkdir -p build
	$(CC) $(CFLAGS) -o $(BIN) $(SRC)

run: $(BIN)
	./$(BIN)

clean:
	rm -rf build

.PHONY: all run clean
