/*
 * eval.h
 *
 * Static evaluation of a position
 */

#pragma once

#include <cstdint>

// value of each PieceType in centipawns (a pawn is 100)
extern const int piece_value[6];

/*
 * Evaluate the current position
 *
 * The score is in centipawns from the point of view of the side to
 * move: positive means the side to move is better. This is what
 * negamax expects.
 */
int evaluate();

/*
 * Evaluation noise, used to play weaker on purpose (UCI_LimitStrength).
 * Each position gets a pseudo random offset in [-eval_noise, eval_noise]
 * centipawns, derived from its Zobrist key and eval_noise_seed: the same
 * position always gets the same offset within a game, so the search
 * stays consistent, and a new seed gives different games.
 * 0 (the default) disables it.
 */
extern int      eval_noise;
extern uint64_t eval_noise_seed;
