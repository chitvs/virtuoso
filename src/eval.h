/*
 * eval.h
 *
 * Static evaluation of a position
 */

#pragma once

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
