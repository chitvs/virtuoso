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
#include "zobrist.h"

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
	u.hash     = hash_key;

	// remove the old en passant and castling keys, the new ones are
	// added back at the end, once we know them
	if (ep != NO_SQ)
		hash_key ^= ep_keys[file_of(ep)];
	hash_key ^= castle_keys[castling];

	// remove the captured piece
	if (flags == EP_CAPTURE) {
		int victim = ep_victim_square(to, side);
		u.captured    = board[victim];
		board[victim] = EMPTY;
		hash_key ^= piece_keys[u.captured][victim];
	} else {
		u.captured = board[to];
		if (u.captured != EMPTY)
			hash_key ^= piece_keys[u.captured][to];
	}

	// move the piece, replacing it if it promotes
	int placed  = is_promotion(m) ? make_piece(side, promotion_type(m)) : piece;
	board[to]   = placed;
	board[from] = EMPTY;
	hash_key ^= piece_keys[piece][from] ^ piece_keys[placed][to];

	if (type_of(piece) == KING)
		king_sq[side] = to;

	// castling also moves the rook
	if (flags == KING_CASTLE) {
		int rook = board[to + 1];
		board[to - 1] = rook;
		board[to + 1] = EMPTY;
		hash_key ^= piece_keys[rook][to + 1] ^ piece_keys[rook][to - 1];
	} else if (flags == QUEEN_CASTLE) {
		int rook = board[to - 2];
		board[to + 1] = rook;
		board[to - 2] = EMPTY;
		hash_key ^= piece_keys[rook][to - 2] ^ piece_keys[rook][to + 1];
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

	if (ep != NO_SQ)
		hash_key ^= ep_keys[file_of(ep)];
	hash_key ^= castle_keys[castling];
	hash_key ^= side_key;

	// reject the move if it left our own king in check
	if (in_check(side ^ 1)) {
		unmake_move();
		return false;
	}

	return true;
}

void make_null_move() {
	Undo &u    = history[hist_ply++];
	u.move     = NO_MOVE;
	u.captured = EMPTY;
	u.castling = castling;
	u.ep       = ep;
	u.halfmove = halfmove;
	u.hash     = hash_key;

	if (ep != NO_SQ)
		hash_key ^= ep_keys[file_of(ep)];
	ep = NO_SQ;

	// a null move is not a real move: positions before it must not
	// count as repetitions of positions after it
	halfmove = 0;

	side ^= 1;
	hash_key ^= side_key;
}

void unmake_null_move() {
	Undo &u = history[--hist_ply];

	side ^= 1;
	ep       = u.ep;
	halfmove = u.halfmove;
	hash_key = u.hash;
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
	hash_key = u.hash;
}
