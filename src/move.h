/*
 * move.h
 *
 * Move representation
 *
 * A move fits in 16 bits:
 *
 *  bits  0-5   from square
 *  bits  6-11  to square
 *  bits 12-15  flags
 *
 * The flags tell what kind of move it is. The capture bit (4) and the
 * promotion bit (8) can be tested on their own, and for promotions the
 * two lowest bits select the promoted piece.
 *
 * reference: https://chessprogramming.org/Encoding_Moves
 */

#pragma once

#include <cstdint>

typedef uint16_t Move;

enum MoveFlag {
	QUIET          = 0,
	DOUBLE_PUSH    = 1,
	KING_CASTLE    = 2,
	QUEEN_CASTLE   = 3,
	CAPTURE        = 4,
	EP_CAPTURE     = 5,
	PROMO_N        = 8,
	PROMO_B        = 9,
	PROMO_R        = 10,
	PROMO_Q        = 11,
	PROMO_N_CAPTURE = 12,
	PROMO_B_CAPTURE = 13,
	PROMO_R_CAPTURE = 14,
	PROMO_Q_CAPTURE = 15,
};

const Move NO_MOVE = 0; // a8 to a8, never a real move

inline Move encode_move(int from, int to, int flags) {
	return (Move)(from | (to << 6) | (flags << 12));
}

inline int move_from(Move m)  { return m & 0x3f; }
inline int move_to(Move m)    { return (m >> 6) & 0x3f; }
inline int move_flags(Move m) { return m >> 12; }

inline bool is_capture(Move m)   { return move_flags(m) & CAPTURE; }
inline bool is_promotion(Move m) { return move_flags(m) & PROMO_N; }
inline bool is_castle(Move m) {
	return move_flags(m) == KING_CASTLE || move_flags(m) == QUEEN_CASTLE;
}

// returns the PieceType of the promoted piece, only valid if is_promotion(m)
int promotion_type(Move m);

/*
 * List of moves filled by the move generator
 *
 * 256 is enough: the known maximum of legal moves in a position is 218.
 */
struct MoveList {
	Move moves[256];
	int  count = 0;

	void add(Move m) { moves[count++] = m; }
};

// writes the move in UCI format (e.g. "e2e4", "e7e8q") into buf,
// which needs room for 6 chars
void move_to_string(Move m, char *buf);
