/*
 * perft.cpp
 *
 * Perft and perft test suite, see perft.h
 */

#include "perft.h"
#include "board.h"
#include "makemove.h"
#include "movegen.h"

#include <chrono>
#include <cinttypes>
#include <cstdio>

uint64_t perft(int depth) {
	if (depth == 0)
		return 1;

	MoveList list;
	generate_moves(list);

	uint64_t nodes = 0;
	for (int i = 0; i < list.count; i++) {
		if (!make_move(list.moves[i]))
			continue;
		nodes += perft(depth - 1);
		unmake_move();
	}
	return nodes;
}

static double seconds_since(std::chrono::steady_clock::time_point start) {
	auto elapsed = std::chrono::steady_clock::now() - start;
	return std::chrono::duration<double>(elapsed).count();
}

void perft_divide(int depth) {
	auto start = std::chrono::steady_clock::now();

	MoveList list;
	generate_moves(list);

	uint64_t total = 0;
	char buf[6];
	for (int i = 0; i < list.count; i++) {
		if (!make_move(list.moves[i]))
			continue;
		uint64_t nodes = (depth > 1) ? perft(depth - 1) : 1;
		unmake_move();

		move_to_string(list.moves[i], buf);
		printf("%s: %" PRIu64 "\n", buf, nodes);
		total += nodes;
	}

	double secs = seconds_since(start);
	printf("\nnodes: %" PRIu64 "\ntime:  %.3f s\nnps:   %.0f\n",
		total, secs, secs > 0 ? total / secs : 0.0);
}

/*
 * Test positions from https://chessprogramming.org/Perft_Results
 *
 * Together they cover castling, en passant, promotions, checks and pins.
 */
struct PerftCase {
	const char *name;
	const char *fen;
	int         depth;
	uint64_t    nodes;
};

static const PerftCase cases[] = {
	{ "start", START_FEN, 5, 4865609 },
	{ "kiwipete",
	  "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
	  4, 4085603 },
	{ "position 3", "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1", 5, 674624 },
	{ "position 4",
	  "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1",
	  4, 422333 },
	{ "position 5", "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8",
	  4, 2103487 },
	{ "position 6",
	  "r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10",
	  4, 3894594 },
};

bool perft_test() {
	bool all_ok = true;
	uint64_t total = 0;
	auto start = std::chrono::steady_clock::now();

	for (const PerftCase &c : cases) {
		parse_fen(c.fen);
		uint64_t nodes = perft(c.depth);
		total += nodes;

		bool ok = (nodes == c.nodes);
		all_ok = all_ok && ok;
		printf("%-12s depth %d  %10" PRIu64 "  %s",
			c.name, c.depth, nodes, ok ? "ok" : "FAIL");
		if (!ok)
			printf(" (expected %" PRIu64 ")", c.nodes);
		printf("\n");
	}

	double secs = seconds_since(start);
	printf("\n%s  %" PRIu64 " nodes in %.2f s (%.1f Mnps)\n",
		all_ok ? "all passed" : "SOME FAILED", total, secs,
		secs > 0 ? total / secs / 1e6 : 0.0);
	return all_ok;
}
