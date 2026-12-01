/*
 * tt.h
 *
 * Transposition table
 *
 * The same position is often reached through different move orders
 * (1. Nf3 Nf6 2. d4 and 1. d4 Nf6 2. Nf3). The transposition table is a
 * big hash table, indexed by the Zobrist key, that remembers what the
 * search found about each position: when we meet it again we can reuse
 * the result instead of searching it again.
 *
 * Even when the stored result is not deep enough to be reused, its best
 * move is very likely the best move now too, so we search it first.
 * This is often worth more than the cutoffs themselves.
 *
 * reference: https://chessprogramming.org/Transposition_Table
 */

#pragma once

#include "move.h"

#include <cstdint>

/*
 * What the stored score means
 *
 * With alpha-beta we do not always know the exact score of a position:
 * after a beta cutoff we only know it is at least beta, and when no move
 * raised alpha we only know it is at most alpha.
 */
enum TTFlag : uint8_t {
	TT_NONE,
	TT_EXACT, // exact score
	TT_LOWER, // score >= stored score (beta cutoff)
	TT_UPPER, // score <= stored score (no move raised alpha)
};

struct TTEntry {
	uint64_t key;
	Move     move;
	int16_t  score;
	int8_t   depth;
	TTFlag   flag;
};

// allocate a table of about mb megabytes (rounded down to a power of two
// number of entries) and clear it
void tt_resize(int mb);
void tt_clear();

// entry for this key, nullptr if the slot holds a different position
const TTEntry *tt_probe(uint64_t key);

void tt_store(uint64_t key, int depth, int score, TTFlag flag, Move move, int ply);

// mate scores are stored relative to the position instead of the root,
// these convert back and forth
int score_from_tt(int score, int ply);
