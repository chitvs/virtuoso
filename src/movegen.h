/*
 * movegen.h
 *
 * Move generation and attack detection
 */

#pragma once

#include "move.h"

/*
 * Generate all pseudo legal moves for the side to move
 *
 * Pseudo legal means the moves follow the piece rules but may leave the
 * own king in check: make_move takes care of rejecting those.
 * Castling is the exception, the generator already checks that the king
 * is not in check and does not pass through an attacked square.
 */
void generate_moves(MoveList &list);

// true if square sq is attacked by any piece of color by
bool is_square_attacked(int sq, int by);

// true if the king of color c is in check
bool in_check(int c);
