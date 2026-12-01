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
make clean    # remove the build output
```

Run it with an optional FEN:

```sh
./virtuoso "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1"
```

## Source layout

- `src/board.h`, `src/board.cpp`: board representation (8x8 array), game state, FEN parsing, printing
- `src/move.h`, `src/move.cpp`: 16 bit move encoding and move list
- `src/main.cpp`: entry point
