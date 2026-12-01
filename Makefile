# virtuoso

# the NixOS gcc wrapper drops -march=native unless this is 0
export NIX_ENFORCE_NO_NATIVE = 0

CXX      ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -O2 -march=native -pthread
DEBUGFLAGS = -std=c++17 -Wall -Wextra -O0 -g -pthread -fsanitize=address,undefined

SRC = $(wildcard src/*.cpp)
OBJ = $(SRC:src/%.cpp=build/%.o)
DEP = $(OBJ:.o=.d)

# testing tools such as OpenBench build with `make EXE=<name>`
EXE ?= virtuoso
BIN = $(EXE)

.PHONY: all debug run test clean

all: $(BIN)

$(BIN): $(OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $^

# -MMD -MP generate the header dependencies, so changing a .h rebuilds
# the files that include it
build/%.o: src/%.cpp | build
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

build:
	mkdir -p build

# slow build with sanitizers, useful to catch out of bounds and similar bugs
debug: CXXFLAGS = $(DEBUGFLAGS)
debug: clean $(BIN)

test: $(BIN)
	./$(BIN) test

run: $(BIN)
	./$(BIN)

clean:
	rm -rf build $(BIN)

-include $(DEP)
