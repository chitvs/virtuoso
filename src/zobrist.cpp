/*
 * zobrist.cpp
 *
 * Zobrist keys, see zobrist.h
 */

#include "zobrist.h"
#include "board.h"

uint64_t piece_keys[12][64];
uint64_t side_key;
uint64_t castle_keys[16];
uint64_t ep_keys[8];

/*
 * xorshift64* pseudo random generator
 *
 * A fixed seed gives the same keys on every run, which keeps searches
 * reproducible: the same position always gives the same node count.
 *
 * reference: https://en.wikipedia.org/wiki/Xorshift#xorshift*
 */
static uint64_t rng_state = 0x9E3779B97F4A7C15ULL;

static uint64_t random64() {
	rng_state ^= rng_state >> 12;
	rng_state ^= rng_state << 25;
	rng_state ^= rng_state >> 27;
	return rng_state * 0x2545F4914F6CDD1DULL;
}

void init_zobrist() {
	for (int p = 0; p < 12; p++)
		for (int sq = 0; sq < 64; sq++)
			piece_keys[p][sq] = random64();

	side_key = random64();

	for (int i = 0; i < 16; i++)
		castle_keys[i] = random64();

	for (int f = 0; f < 8; f++)
		ep_keys[f] = random64();
}

uint64_t compute_hash() {
	uint64_t key = 0;

	for (int sq = 0; sq < 64; sq++)
		if (board[sq] != EMPTY)
			key ^= piece_keys[board[sq]][sq];

	if (side == BLACK)
		key ^= side_key;

	key ^= castle_keys[castling];

	if (ep != NO_SQ)
		key ^= ep_keys[file_of(ep)];

	return key;
}
