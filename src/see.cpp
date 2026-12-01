/*
 * see.cpp
 *
 * Static exchange evaluation with the swap algorithm
 *
 * We play the exchange on one square without touching the board: the
 * pieces that already captured are marked in a 64 bit "removed" mask
 * and treated as empty squares. That also uncovers x-ray attackers, a
 * rook behind a rook or a bishop behind a queen.
 *
 * gain[d] is the material won by the side that makes capture d if the
 * exchange stopped right after it. Walking back from the last capture,
 * each side picks the better of capturing or stopping.
 */

#include "see.h"
#include "board.h"

#include <algorithm>

static const int see_value[6] = { 100, 500, 320, 330, 20000, 900 }; // by PieceType

static bool occupied(int sq, uint64_t removed) {
	return board[sq] != EMPTY && !((removed >> sq) & 1);
}

/*
 * The least valuable piece of color c attacking sq, ignoring the removed
 * pieces. Returns its square, or NO_SQ if there is none.
 */
static int least_valuable_attacker(int sq, int c, uint64_t removed) {
	int f = file_of(sq);
	int r = rank_of(sq);

	// pawns: a white pawn attacks from one rank below, a black one from above
	int pr = (c == WHITE) ? r - 1 : r + 1;
	for (int df = -1; df <= 1; df += 2) {
		int s = square_at(f + df, pr);
		if (s != NO_SQ && occupied(s, removed) && board[s] == make_piece(c, PAWN))
			return s;
	}

	static const int knight[8][2] = { {1,2}, {2,1}, {2,-1}, {1,-2}, {-1,-2}, {-2,-1}, {-2,1}, {-1,2} };
	for (auto &d : knight) {
		int s = square_at(f + d[0], r + d[1]);
		if (s != NO_SQ && occupied(s, removed) && board[s] == make_piece(c, KNIGHT))
			return s;
	}

	// sliders: the first piece on each ray, after the removed ones
	static const int diag[4][2]  = { {1,1}, {1,-1}, {-1,1}, {-1,-1} };
	static const int ortho[4][2] = { {1,0}, {-1,0}, {0,1}, {0,-1} };
	int queen = NO_SQ;

	for (auto &d : diag)
		for (int k = 1;; k++) {
			int s = square_at(f + k * d[0], r + k * d[1]);
			if (s == NO_SQ)
				break;
			if (!occupied(s, removed))
				continue;
			if (board[s] == make_piece(c, BISHOP))
				return s;
			if (board[s] == make_piece(c, QUEEN))
				queen = s;
			break;
		}

	for (auto &d : ortho)
		for (int k = 1;; k++) {
			int s = square_at(f + k * d[0], r + k * d[1]);
			if (s == NO_SQ)
				break;
			if (!occupied(s, removed))
				continue;
			if (board[s] == make_piece(c, ROOK))
				return s;
			if (board[s] == make_piece(c, QUEEN))
				queen = s;
			break;
		}

	if (queen != NO_SQ)
		return queen;

	for (int df = -1; df <= 1; df++)
		for (int dr = -1; dr <= 1; dr++) {
			int s = square_at(f + df, r + dr);
			if ((df || dr) && s != NO_SQ && occupied(s, removed) && board[s] == make_piece(c, KING))
				return s;
		}

	return NO_SQ;
}

int see(Move m) {
	int from = move_from(m);
	int to   = move_to(m);

	int gain[32];
	int d = 0;

	int victim = (move_flags(m) == EP_CAPTURE) ? PAWN : type_of(board[to]);
	gain[0] = (board[to] == EMPTY && move_flags(m) != EP_CAPTURE) ? 0 : see_value[victim];

	// value of the piece now standing on the target square, the next victim
	int on_square = see_value[type_of(board[from])];
	if (is_promotion(m)) {
		int promo = see_value[promotion_type(m)];
		gain[0] += promo - see_value[PAWN];
		on_square = promo;
	}

	uint64_t removed = 1ULL << from;
	if (move_flags(m) == EP_CAPTURE)
		removed |= 1ULL << ((side == WHITE) ? to + 8 : to - 8);

	int c = side ^ 1;
	for (;;) {
		int s = least_valuable_attacker(to, c, removed);
		if (s == NO_SQ || d + 1 >= 32)
			break;

		d++;
		gain[d] = on_square - gain[d - 1];

		// this capture would not be played: neither side gains by going
		// on, so the exchange ends before it
		if (std::max(-gain[d - 1], gain[d]) < 0) {
			d--;
			break;
		}

		removed |= 1ULL << s;
		on_square = see_value[type_of(board[s])];
		c ^= 1;
	}

	// every gain[d] is a capture that can really be played: walk back from
	// the last one, each side choosing between capturing and stopping
	for (; d > 0; d--)
		gain[d - 1] = -std::max(-gain[d - 1], gain[d]);

	return gain[0];
}
