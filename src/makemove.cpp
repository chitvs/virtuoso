/*
 * makemove.cpp
 *
 * Make and unmake moves
 *
 * make_move updates the board and the game state, saving in history
 * what cannot be recomputed. unmake_move restores it.
 *
 * reference: https://chessprogramming.org/Make_Move
 *            https://chessprogramming.org/Unmake_Move
 */

#include "makemove.h"
#include "movegen.h"
#include "board.h"

/*
 * Castling rights masks
 *
 * After every move: castling &= castle_mask[from] & castle_mask[to].
 * Moving the king or a rook, or capturing a rook on its starting square,
 * clears the matching rights. Every other square leaves them untouched.
 */
static int castle_mask_of(int sq) {
	switch (sq) {
	case E1: return ~(WKS | WQS);
	case H1: return ~WKS;
	case A1: return ~WQS;
	case E8: return ~(BKS | BQS);
	case H8: return ~BKS;
	case A8: return ~BQS;
	default: return ~0;
	}
}

// square of the pawn captured en passant: behind the destination square
static int ep_victim_square(int to, int mover) {
	return (mover == WHITE) ? to + 8 : to - 8;
}

bool make_move(Move m) {
	int from  = move_from(m);
	int to    = move_to(m);
	int flags = move_flags(m);
	int piece = board[from];

	Undo &u    = history[hist_ply++];
	u.move     = m;
	u.castling = castling;
	u.ep       = ep;
	u.halfmove = halfmove;

	// remove the captured piece
	if (flags == EP_CAPTURE) {
		int victim = ep_victim_square(to, side);
		u.captured    = board[victim];
		board[victim] = EMPTY;
	} else {
		u.captured = board[to];
	}

	// move the piece, replacing it if it promotes
	board[to]   = is_promotion(m) ? make_piece(side, promotion_type(m)) : piece;
	board[from] = EMPTY;

	if (type_of(piece) == KING)
		king_sq[side] = to;

	// castling also moves the rook
	if (flags == KING_CASTLE) {
		board[to - 1] = board[to + 1];
		board[to + 1] = EMPTY;
	} else if (flags == QUEEN_CASTLE) {
		board[to + 1] = board[to - 2];
		board[to - 2] = EMPTY;
	}

	// update the game state
	ep = (flags == DOUBLE_PUSH) ? (from + to) / 2 : NO_SQ;
	castling &= castle_mask_of(from) & castle_mask_of(to);

	if (type_of(piece) == PAWN || u.captured != EMPTY)
		halfmove = 0;
	else
		halfmove++;

	if (side == BLACK)
		fullmove++;

	side ^= 1;

	// reject the move if it left our own king in check
	if (in_check(side ^ 1)) {
		unmake_move();
		return false;
	}

	return true;
}

void unmake_move() {
	Undo &u = history[--hist_ply];

	side ^= 1;
	if (side == BLACK)
		fullmove--;

	Move m    = u.move;
	int from  = move_from(m);
	int to    = move_to(m);
	int flags = move_flags(m);

	// put the piece back, turning a promoted piece back into a pawn
	int piece   = is_promotion(m) ? make_piece(side, PAWN) : board[to];
	board[from] = piece;

	if (flags == EP_CAPTURE) {
		board[to] = EMPTY;
		board[ep_victim_square(to, side)] = u.captured;
	} else {
		board[to] = u.captured;
	}

	if (type_of(piece) == KING)
		king_sq[side] = from;

	// put the rook back
	if (flags == KING_CASTLE) {
		board[to + 1] = board[to - 1];
		board[to - 1] = EMPTY;
	} else if (flags == QUEEN_CASTLE) {
		board[to - 2] = board[to + 1];
		board[to + 1] = EMPTY;
	}

	castling = u.castling;
	ep       = u.ep;
	halfmove = u.halfmove;
}
