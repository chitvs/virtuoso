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
./virtuoso bench [depth]            # search a fixed set of positions, prints nodes and nps
```

In UCI mode, besides the standard commands, `d` prints the board,
`go perft <depth>` runs perft divide and `bench [depth]` runs the bench.
The `Hash` option sets the transposition table size in MB (default 64).

## Source layout

- `src/board.h`, `src/board.cpp`: board representation (8x8 array), game state, FEN parsing, printing
- `src/move.h`, `src/move.cpp`: 16 bit move encoding and move list
- `src/movegen.h`, `src/movegen.cpp`: pseudo legal move generation and attack detection
- `src/makemove.h`, `src/makemove.cpp`: make and unmake moves
- `src/perft.h`, `src/perft.cpp`: perft, perft divide and the test suite
- `src/eval.h`, `src/eval.cpp`: material and piece-square tables
- `src/search.h`, `src/search.cpp`: negamax alpha-beta, quiescence, iterative deepening, bench
- `src/zobrist.h`, `src/zobrist.cpp`: Zobrist keys for hashing positions
- `src/tt.h`, `src/tt.cpp`: transposition table
- `src/uci.h`, `src/uci.cpp`: UCI protocol and time management
- `src/main.cpp`: entry point
