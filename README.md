<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/wordmark-dark.svg">
    <img src="docs/wordmark.svg" width="440" alt="virtuoso">
  </picture>
</p>

<p align="center">A chess engine written in C++.</p>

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
- `src/search.h`, `src/search.cpp`: negamax alpha-beta with PVS, null move pruning, late move
  reductions, killer and history move ordering, quiescence, iterative deepening, bench
- `src/zobrist.h`, `src/zobrist.cpp`: Zobrist keys for hashing positions
- `src/tt.h`, `src/tt.cpp`: transposition table
- `src/uci.h`, `src/uci.cpp`: UCI protocol and time management
- `src/main.cpp`: entry point

## Testing strength

`tests/openings.epd` holds 250 balanced positions (random 6 ply openings
that a depth 7 search scores within 50 cp), so games between two
versions start from different positions. Each opening is played twice
with colors swapped.

```sh
cutechess-cli \
  -engine name=new cmd=./virtuoso \
  -engine name=old cmd=$HOME/engines/virtuoso-old \
  -each proto=uci tc=8+0.08 option.Hash=16 \
  -openings file=tests/openings.epd format=epd order=random \
  -repeat -games 2 -rounds 200 -concurrency 8 \
  -sprt elo0=0 elo1=10 alpha=0.05 beta=0.05 \
  -recover -pgnout match.pgn
```

## Logo

The V is a Roman capital whose opening holds eight strings. The width
of the letter makes their lengths 1, 8/9, 4/5, 3/4, 2/3, 3/5, 8/15 and
1/2 of the first: the string ratios of a just-intoned major scale, one
octave, eight strings like the eight files of a chessboard.

`docs/logo.svg` is the mark, `docs/wordmark.svg` the mark with the name,
each with a `-dark` version for dark backgrounds. The lettering is
Cormorant Garamond (SIL Open Font License), converted to outlines.
