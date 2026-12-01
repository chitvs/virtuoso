# virtuoso

A chess engine written in C++.

## Building

On NixOS, enter the development shell first:

```sh
nix-shell
```

Then:

```sh
make          # optimized build
make debug    # debug build with address and undefined behaviour sanitizers
make run      # build and run
make test     # build and run the perft test suite
make clean    # remove the build output
```

Usage:

```sh
./virtuoso                          # print the starting position
./virtuoso "<fen>"                  # print a position
./virtuoso perft <depth> ["<fen>"]  # perft divide on a position
./virtuoso go <depth> ["<fen>"]     # search and print the best move
./virtuoso test                     # perft test suite
```

## Source layout

- `src/board.h`, `src/board.cpp`: board representation (8x8 array), game state, FEN parsing, printing
- `src/move.h`, `src/move.cpp`: 16 bit move encoding and move list
- `src/movegen.h`, `src/movegen.cpp`: pseudo legal move generation and attack detection
- `src/makemove.h`, `src/makemove.cpp`: make and unmake moves
- `src/perft.h`, `src/perft.cpp`: perft, perft divide and the test suite
- `src/eval.h`, `src/eval.cpp`: material and piece-square tables
- `src/search.h`, `src/search.cpp`: negamax alpha-beta, quiescence, iterative deepening
- `src/main.cpp`: entry point
