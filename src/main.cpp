/*
 * main.cpp
 *
 * Entry point
 *
 * usage:
 *   ./virtuoso                         UCI mode, this is what GUIs use
 *   ./virtuoso print ["<fen>"]         print a position
 *   ./virtuoso perft <depth> ["<fen>"] perft divide on a position
 *   ./virtuoso go <depth> ["<fen>"]    search a position and print the best move
 *   ./virtuoso test                    run the perft test suite
 *   ./virtuoso bench [depth]           search a fixed set of positions
 *   ./virtuoso version                 print name and version
 */

#include "board.h"
#include "perft.h"
#include "search.h"
#include "uci.h"
#include "version.h"
#include "tt.h"
#include "zobrist.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

int main(int argc, char **argv) {
	init_zobrist();
	tt_resize(64);

	if (argc == 1) {
		uci_loop();
		return 0;
	}

	const char *cmd = argv[1];

	if (strcmp(cmd, "test") == 0)
		return perft_test() ? 0 : 1;

	if (strcmp(cmd, "version") == 0 || strcmp(cmd, "--version") == 0) {
		printf("%s %s\n", ENGINE_NAME, ENGINE_VERSION);
		return 0;
	}

	if (strcmp(cmd, "bench") == 0) {
		bench(argc > 2 ? atoi(argv[2]) : 11);
		return 0;
	}

	if (strcmp(cmd, "print") == 0) {
		parse_fen(argc > 2 ? argv[2] : START_FEN);
		print_board();
		return 0;
	}

	if (strcmp(cmd, "perft") == 0 || strcmp(cmd, "go") == 0) {
		if (argc < 3) {
			fprintf(stderr, "usage: %s %s <depth> [\"<fen>\"]\n", argv[0], cmd);
			return 1;
		}
		parse_fen(argc > 3 ? argv[3] : START_FEN);
		print_board();
		printf("\n");

		if (strcmp(cmd, "perft") == 0) {
			perft_divide(atoi(argv[2]));
		} else {
			SearchLimits limits;
			limits.depth = atoi(argv[2]);
			search_position(limits);
		}
		return 0;
	}

	fprintf(stderr, "unknown command: %s\n", cmd);
	return 1;
}
