/*
 * move.cpp
 *
 * Helpers for the move representation, see move.h
 */

#include "move.h"
#include "board.h"

int promotion_type(Move m) {
	// the two lowest flag bits select the piece, in this order
	static const int types[4] = { KNIGHT, BISHOP, ROOK, QUEEN };
	return types[move_flags(m) & 3];
}

void move_to_string(Move m, char *buf) {
	square_name(move_from(m), buf);
	square_name(move_to(m), buf + 2);

	if (is_promotion(m)) {
		static const char promo_char[4] = { 'n', 'b', 'r', 'q' };
		buf[4] = promo_char[move_flags(m) & 3];
		buf[5] = '\0';
	}
}
