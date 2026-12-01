/*
 * main.cpp
 *
 * Entry point
 *
 * usage: ./virtuoso ["<fen>"]
 */

#include "board.h"
#include "move.h"

int main(int argc, char **argv) {
	if (argc > 1)
		parse_fen(argv[1]);
	else
		init_board();

	print_board();
}
