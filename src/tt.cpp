/*
 * tt.cpp
 *
 * Transposition table, see tt.h
 */

#include "tt.h"
#include "search.h"

#include <algorithm>
#include <vector>

static std::vector<TTEntry> table;
static uint64_t             mask; // number of entries - 1

void tt_resize(int mb) {
	if (mb < 1)
		mb = 1;

	uint64_t bytes   = (uint64_t)mb * 1024 * 1024;
	uint64_t entries = 1;
	while (entries * 2 * sizeof(TTEntry) <= bytes)
		entries *= 2;

	table.assign(entries, TTEntry{});
	mask = entries - 1;
}

void tt_clear() {
	std::fill(table.begin(), table.end(), TTEntry{});
}

// the number of entries is a power of two, so the low bits of the key
// are a fast and uniform index
static TTEntry &slot(uint64_t key) {
	return table[key & mask];
}

const TTEntry *tt_probe(uint64_t key) {
	const TTEntry &e = slot(key);
	if (e.flag == TT_NONE || e.key != key)
		return nullptr;
	return &e;
}

/*
 * Mate scores
 *
 * The search scores a mate as MATE - ply, counted from the root. The
 * same position can be reached at a different ply later, so we store
 * the distance from this position instead, and convert it back when
 * reading.
 */
static int score_to_tt(int score, int ply) {
	if (score > MATE - MAX_PLY)
		return score + ply;
	if (score < -MATE + MAX_PLY)
		return score - ply;
	return score;
}

int score_from_tt(int score, int ply) {
	if (score > MATE - MAX_PLY)
		return score - ply;
	if (score < -MATE + MAX_PLY)
		return score + ply;
	return score;
}

/*
 * Replacement: always overwrite, except that we keep the old best move
 * when the new result has none for the same position. Simple, and good
 * enough for now: smarter schemes keep deeper entries around.
 */
void tt_store(uint64_t key, int depth, int score, TTFlag flag, Move move, int ply) {
	TTEntry &e = slot(key);

	if (move == NO_MOVE && e.key == key)
		move = e.move;

	e.key   = key;
	e.move  = move;
	e.score = (int16_t)score_to_tt(score, ply);
	e.depth = (int8_t)depth;
	e.flag  = flag;
}
