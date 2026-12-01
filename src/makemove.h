/*
 * makemove.h
 *
 * Make and unmake moves on the board
 */

#pragma once

#include "move.h"

/*
 * Play a pseudo legal move from generate_moves
 *
 * Returns false if the move leaves the own king in check: in that case
 * the move is already taken back and the position is unchanged.
 */
bool make_move(Move m);

// take back the last move played with make_move
void unmake_move();

/*
 * Null move: pass the turn without moving, used by null move pruning
 * in the search. Never call it while in check.
 */
void make_null_move();
void unmake_null_move();
