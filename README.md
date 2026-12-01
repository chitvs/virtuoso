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
./virtuoso                          # UCI mode, for GUIs like Cute Chess
./virtuoso print ["<fen>"]          # print a position
./virtuoso perft <depth> ["<fen>"]  # perft divide on a position
./virtuoso go <depth> ["<fen>"]     # search and print the best move
./virtuoso test                     # perft test suite
```

In UCI mode, besides the standard commands, `d` prints the board and
`go perft <depth>` runs perft divide.

## Source layout

- `src/board.h`, `src/board.cpp`: board representation (8x8 array), game state, FEN parsing, printing
- `src/move.h`, `src/move.cpp`: 16 bit move encoding and move list
- `src/movegen.h`, `src/movegen.cpp`: pseudo legal move generation and attack detection
- `src/makemove.h`, `src/makemove.cpp`: make and unmake moves
- `src/perft.h`, `src/perft.cpp`: perft, perft divide and the test suite
- `src/eval.h`, `src/eval.cpp`: material and piece-square tables
- `src/search.h`, `src/search.cpp`: negamax alpha-beta, quiescence, iterative deepening
- `src/uci.h`, `src/uci.cpp`: UCI protocol and time management
- `src/main.cpp`: entry point
