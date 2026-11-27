# Объектное битовое множество, задача 2 (C++17)
CXX      ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic -O2
SRC       = src/BitSet.cpp src/main.cpp
BIN       = build/bitset_demo

all: $(BIN)

$(BIN): $(SRC) src/BitSet.h
	mkdir -p build
	$(CXX) $(CXXFLAGS) -o $(BIN) $(SRC)

run: $(BIN)
	./$(BIN)

clean:
	rm -rf build

.PHONY: all run clean
