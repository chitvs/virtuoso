/*
 * movegen.cpp
 *
 * Move generation for the 8x8 board
 *
 * Directions are written as (file, rank) steps instead of index offsets:
 * with a plain 64 square array, an index offset like +1 would wrap from
 * the h file to the a file of the next rank. square_at returns NO_SQ
 * when a step leaves the board, which avoids the problem.
 *
 * reference: https://chessprogramming.org/Move_Generation
 */

#include "movegen.h"
#include "board.h"

struct Dir { int df, dr; };

static const Dir knight_dirs[8] = {
	{ 1, 2 }, { 2, 1 }, { 2, -1 }, { 1, -2 },
	{ -1, -2 }, { -2, -1 }, { -2, 1 }, { -1, 2 },
};

static const Dir king_dirs[8] = {
	{ 1, 0 }, { 1, 1 }, { 0, 1 }, { -1, 1 },
	{ -1, 0 }, { -1, -1 }, { 0, -1 }, { 1, -1 },
};

static const Dir rook_dirs[4]   = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
static const Dir bishop_dirs[4] = { { 1, 1 }, { 1, -1 }, { -1, 1 }, { -1, -1 } };

/*
 * Attack detection
 *
 * Instead of generating the moves of every enemy piece, we look outward
 * from the target square: if a knight jump from sq lands on an enemy
 * knight, that knight attacks sq, and the same idea works for every
 * other piece.
 */
bool is_square_attacked(int sq, int by) {
	int f = file_of(sq);
	int r = rank_of(sq);

	// pawns: a white pawn attacks from one rank below, a black one from above
	int pawn_rank = (by == WHITE) ? r - 1 : r + 1;
	int pawn      = make_piece(by, PAWN);
	for (int df = -1; df <= 1; df += 2) {
		int s = square_at(f + df, pawn_rank);
		if (s != NO_SQ && board[s] == pawn)
			return true;
	}

	int knight = make_piece(by, KNIGHT);
	for (const Dir &d : knight_dirs) {
		int s = square_at(f + d.df, r + d.dr);
		if (s != NO_SQ && board[s] == knight)
			return true;
	}

	int king = make_piece(by, KING);
	for (const Dir &d : king_dirs) {
		int s = square_at(f + d.df, r + d.dr);
		if (s != NO_SQ && board[s] == king)
			return true;
	}

	// sliders: walk each ray until the first piece
	int queen  = make_piece(by, QUEEN);
	int rook   = make_piece(by, ROOK);
	int bishop = make_piece(by, BISHOP);

	for (const Dir &d : rook_dirs) {
		for (int s = square_at(f + d.df, r + d.dr), k = 1; s != NO_SQ;
		     k++, s = square_at(f + k * d.df, r + k * d.dr)) {
			if (board[s] == EMPTY)
				continue;
			if (board[s] == rook || board[s] == queen)
				return true;
			break;
		}
	}

	for (const Dir &d : bishop_dirs) {
		for (int s = square_at(f + d.df, r + d.dr), k = 1; s != NO_SQ;
		     k++, s = square_at(f + k * d.df, r + k * d.dr)) {
			if (board[s] == EMPTY)
				continue;
			if (board[s] == bishop || board[s] == queen)
				return true;
			break;
		}
	}

	return false;
}

bool in_check(int c) {
	return is_square_attacked(king_sq[c], c ^ 1);
}

/*
 * Add a quiet move to an empty square or a capture of an enemy piece.
 * Returns true if the square was empty, so sliders know they can keep going.
 */
static bool add_step(MoveList &list, int from, int to) {
	if (board[to] == EMPTY) {
		list.add(encode_move(from, to, QUIET));
		return true;
	}
	if (color_of(board[to]) != side)
		list.add(encode_move(from, to, CAPTURE));
	return false;
}

static void add_promotions(MoveList &list, int from, int to, bool capture) {
	int base = capture ? PROMO_N_CAPTURE : PROMO_N;
	for (int i = 0; i < 4; i++)
		list.add(encode_move(from, to, base + i));
}

static void gen_pawn(MoveList &list, int sq) {
	int f = file_of(sq);
	int r = rank_of(sq);

	int dr         = (side == WHITE) ? 1 : -1;
	int start_rank = (side == WHITE) ? 1 : 6;
	int promo_rank = (side == WHITE) ? 7 : 0;

	// pushes
	int to = square_at(f, r + dr);
	if (to != NO_SQ && board[to] == EMPTY) {
		if (rank_of(to) == promo_rank) {
			add_promotions(list, sq, to, false);
		} else {
			list.add(encode_move(sq, to, QUIET));

			int to2 = square_at(f, r + 2 * dr);
			if (r == start_rank && board[to2] == EMPTY)
				list.add(encode_move(sq, to2, DOUBLE_PUSH));
		}
	}

	// captures, including en passant
	for (int df = -1; df <= 1; df += 2) {
		to = square_at(f + df, r + dr);
		if (to == NO_SQ)
			continue;

		if (board[to] != EMPTY && color_of(board[to]) != side) {
			if (rank_of(to) == promo_rank)
				add_promotions(list, sq, to, true);
			else
				list.add(encode_move(sq, to, CAPTURE));
		} else if (to == ep) {
			list.add(encode_move(sq, to, EP_CAPTURE));
		}
	}
}

static void gen_steps(MoveList &list, int sq, const Dir *dirs) {
	int f = file_of(sq);
	int r = rank_of(sq);
	for (int i = 0; i < 8; i++) {
		int to = square_at(f + dirs[i].df, r + dirs[i].dr);
		if (to != NO_SQ)
			add_step(list, sq, to);
	}
}

static void gen_slides(MoveList &list, int sq, const Dir *dirs) {
	int f = file_of(sq);
	int r = rank_of(sq);
	for (int i = 0; i < 4; i++) {
		for (int k = 1;; k++) {
			int to = square_at(f + k * dirs[i].df, r + k * dirs[i].dr);
			if (to == NO_SQ || !add_step(list, sq, to))
				break;
		}
	}
}

/*
 * Castling
 *
 * The squares between king and rook must be empty, and the king may not
 * be in check or cross an attacked square. The destination square is
 * checked later by make_move, like any other king move.
 */
static void gen_castling(MoveList &list) {
	int enemy = side ^ 1;

	if (side == WHITE) {
		if ((castling & WKS) && board[F1] == EMPTY && board[G1] == EMPTY &&
		    !is_square_attacked(E1, enemy) && !is_square_attacked(F1, enemy))
			list.add(encode_move(E1, G1, KING_CASTLE));

		if ((castling & WQS) && board[D1] == EMPTY && board[C1] == EMPTY &&
		    board[B1] == EMPTY &&
		    !is_square_attacked(E1, enemy) && !is_square_attacked(D1, enemy))
			list.add(encode_move(E1, C1, QUEEN_CASTLE));
	} else {
		if ((castling & BKS) && board[F8] == EMPTY && board[G8] == EMPTY &&
		    !is_square_attacked(E8, enemy) && !is_square_attacked(F8, enemy))
			list.add(encode_move(E8, G8, KING_CASTLE));

		if ((castling & BQS) && board[D8] == EMPTY && board[C8] == EMPTY &&
		    board[B8] == EMPTY &&
		    !is_square_attacked(E8, enemy) && !is_square_attacked(D8, enemy))
			list.add(encode_move(E8, C8, QUEEN_CASTLE));
	}
}

void generate_moves(MoveList &list) {
	list.count = 0;

	for (int sq = 0; sq < 64; sq++) {
		int p = board[sq];
		if (p == EMPTY || color_of(p) != side)
			continue;

		switch (type_of(p)) {
		case PAWN:   gen_pawn(list, sq);                 break;
		case KNIGHT: gen_steps(list, sq, knight_dirs);   break;
		case KING:   gen_steps(list, sq, king_dirs);     break;
		case BISHOP: gen_slides(list, sq, bishop_dirs);  break;
		case ROOK:   gen_slides(list, sq, rook_dirs);    break;
		case QUEEN:
			gen_slides(list, sq, rook_dirs);
			gen_slides(list, sq, bishop_dirs);
			break;
		}
	}

	gen_castling(list);
}
