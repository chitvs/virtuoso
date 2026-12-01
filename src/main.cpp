/*
 * main.cpp
 *
 * Entry point
 *
 * usage:
 *   ./virtuoso                         print the starting position
 *   ./virtuoso "<fen>"                 print a position
 *   ./virtuoso perft <depth> ["<fen>"] perft divide on a position
 *   ./virtuoso go <depth> ["<fen>"]    search a position and print the best move
 *   ./virtuoso test                    run the perft test suite
 */

#include "board.h"
#include "perft.h"
#include "search.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

int main(int argc, char **argv) {
	if (argc > 1 && strcmp(argv[1], "test") == 0)
		return perft_test() ? 0 : 1;

	if (argc > 1 && strcmp(argv[1], "perft") == 0) {
		if (argc < 3) {
			fprintf(stderr, "usage: %s perft <depth> [\"<fen>\"]\n", argv[0]);
			return 1;
		}
		parse_fen(argc > 3 ? argv[3] : START_FEN);
		print_board();
		printf("\n");
		perft_divide(atoi(argv[2]));
		return 0;
	}

	if (argc > 1 && strcmp(argv[1], "go") == 0) {
		if (argc < 3) {
			fprintf(stderr, "usage: %s go <depth> [\"<fen>\"]\n", argv[0]);
			return 1;
		}
		parse_fen(argc > 3 ? argv[3] : START_FEN);
		print_board();
		printf("\n");
		search_position(atoi(argv[2]));
		return 0;
	}

	parse_fen(argc > 1 ? argv[1] : START_FEN);
	print_board();
}
