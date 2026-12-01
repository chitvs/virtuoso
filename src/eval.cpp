/*
 * eval.cpp
 *
 * Material and piece-square tables
 *
 * Each piece is worth its material value plus a bonus or penalty that
 * depends on the square it stands on: knights are better in the center,
 * pawns are better when advanced, the king is safer behind its pawns.
 *
 * The tables are written from white's point of view with a8 first, the
 * same order as our board array, so they read like a diagram. For black
 * pieces the square is mirrored vertically with sq ^ 56.
 *
 * reference: https://chessprogramming.org/Simplified_Evaluation_Function
 *            https://chessprogramming.org/Piece-Square_Tables
 */

#include "eval.h"
#include "board.h"

// indexed by PieceType: PAWN, ROOK, KNIGHT, BISHOP, KING, QUEEN
const int piece_value[6] = { 100, 500, 320, 330, 0, 900 };

static const int pawn_table[64] = {
	  0,   0,   0,   0,   0,   0,   0,   0,
	 50,  50,  50,  50,  50,  50,  50,  50,
	 10,  10,  20,  30,  30,  20,  10,  10,
	  5,   5,  10,  25,  25,  10,   5,   5,
	  0,   0,   0,  20,  20,   0,   0,   0,
	  5,  -5, -10,   0,   0, -10,  -5,   5,
	  5,  10,  10, -20, -20,  10,  10,   5,
	  0,   0,   0,   0,   0,   0,   0,   0,
};

static const int knight_table[64] = {
	-50, -40, -30, -30, -30, -30, -40, -50,
	-40, -20,   0,   0,   0,   0, -20, -40,
	-30,   0,  10,  15,  15,  10,   0, -30,
	-30,   5,  15,  20,  20,  15,   5, -30,
	-30,   0,  15,  20,  20,  15,   0, -30,
	-30,   5,  10,  15,  15,  10,   5, -30,
	-40, -20,   0,   5,   5,   0, -20, -40,
	-50, -40, -30, -30, -30, -30, -40, -50,
};

static const int bishop_table[64] = {
	-20, -10, -10, -10, -10, -10, -10, -20,
	-10,   0,   0,   0,   0,   0,   0, -10,
	-10,   0,   5,  10,  10,   5,   0, -10,
	-10,   5,   5,  10,  10,   5,   5, -10,
	-10,   0,  10,  10,  10,  10,   0, -10,
	-10,  10,  10,  10,  10,  10,  10, -10,
	-10,   5,   0,   0,   0,   0,   5, -10,
	-20, -10, -10, -10, -10, -10, -10, -20,
};

static const int rook_table[64] = {
	  0,   0,   0,   0,   0,   0,   0,   0,
	  5,  10,  10,  10,  10,  10,  10,   5,
	 -5,   0,   0,   0,   0,   0,   0,  -5,
	 -5,   0,   0,   0,   0,   0,   0,  -5,
	 -5,   0,   0,   0,   0,   0,   0,  -5,
	 -5,   0,   0,   0,   0,   0,   0,  -5,
	 -5,   0,   0,   0,   0,   0,   0,  -5,
	  0,   0,   0,   5,   5,   0,   0,   0,
};

static const int queen_table[64] = {
	-20, -10, -10,  -5,  -5, -10, -10, -20,
	-10,   0,   0,   0,   0,   0,   0, -10,
	-10,   0,   5,   5,   5,   5,   0, -10,
	 -5,   0,   5,   5,   5,   5,   0,  -5,
	  0,   0,   5,   5,   5,   5,   0,  -5,
	-10,   5,   5,   5,   5,   5,   0, -10,
	-10,   0,   5,   0,   0,   0,   0, -10,
	-20, -10, -10,  -5,  -5, -10, -10, -20,
};

// middlegame only for now: in the endgame the king should go to the center
static const int king_table[64] = {
	-30, -40, -40, -50, -50, -40, -40, -30,
	-30, -40, -40, -50, -50, -40, -40, -30,
	-30, -40, -40, -50, -50, -40, -40, -30,
	-30, -40, -40, -50, -50, -40, -40, -30,
	-20, -30, -30, -40, -40, -30, -30, -20,
	-10, -20, -20, -20, -20, -20, -20, -10,
	 20,  20,   0,   0,   0,   0,  20,  20,
	 20,  30,  10,   0,   0,  10,  30,  20,
};

// indexed by PieceType, same order as piece_value
static const int *const pst[6] = {
	pawn_table, rook_table, knight_table, bishop_table, king_table, queen_table,
};

int evaluate() {
	int score[2] = { 0, 0 };

	for (int sq = 0; sq < 64; sq++) {
		int p = board[sq];
		if (p == EMPTY)
			continue;

		int c = color_of(p);
		int t = type_of(p);
		int s = (c == WHITE) ? sq : sq ^ 56;

		score[c] += piece_value[t] + pst[t][s];
	}

	return score[side] - score[side ^ 1];
}
