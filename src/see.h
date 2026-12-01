/*
 * see.h
 *
 * Static exchange evaluation
 */

#pragma once

#include "move.h"

/*
 * Material balance, in centipawns for the side to move, of the capture
 * sequence on the destination square of m, assuming both sides always
 * recapture with their least valuable piece and may stop when going on
 * would lose material. Positive: the capture wins material, negative:
 * it loses material (a queen taking a defended pawn).
 *
 * reference: https://chessprogramming.org/Static_Exchange_Evaluation
 *            https://chessprogramming.org/SEE_-_The_Swap_Algorithm
 */
int see(Move m);
