/*
 * eval.cpp
 *
 * Static evaluation
 *
 * Material and piece-square tables: each piece is worth its material
 * value plus a bonus or penalty for the square it stands on. The tables
 * are written from white's point of view with a8 first, the same order
 * as our board array, so they read like a diagram. For black pieces the
 * square is mirrored vertically with sq ^ 56.
 *
 * Tapered evaluation: the same feature is not worth the same in the
 * middlegame and in the endgame (the king hides in the middlegame and
 * fights in the endgame, a passed pawn becomes decisive when the pieces
 * are gone). So we keep two scores, mg and eg, and blend them by the
 * game phase, measured from the non-pawn material left on the board.
 *
 * On top of that: pawn structure (passed, doubled, isolated pawns),
 * the bishop pair, rooks on open files, the pawn shield of the king.
 *
 * references: https://chessprogramming.org/Simplified_Evaluation_Function
 *             https://chessprogramming.org/Tapered_Eval
 *             https://chessprogramming.org/Pawn_Structure
 *             https://chessprogramming.org/King_Safety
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

// middlegame: the king stays behind its pawns, in a castled corner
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

// endgame: the king walks to the center, where it fights
static const int king_eg_table[64] = {
	-50, -40, -30, -20, -20, -30, -40, -50,
	-30, -20, -10,   0,   0, -10, -20, -30,
	-30, -10,  20,  30,  30,  20, -10, -30,
	-30, -10,  30,  40,  40,  30, -10, -30,
	-30, -10,  30,  40,  40,  30, -10, -30,
	-30, -10,  20,  30,  30,  20, -10, -30,
	-30, -30,   0,   0,   0,   0, -30, -30,
	-50, -30, -30, -30, -30, -30, -30, -50,
};

// indexed by PieceType, same order as piece_value
static const int *const pst_mg[6] = {
	pawn_table, rook_table, knight_table, bishop_table, king_table, queen_table,
};
static const int *const pst_eg[6] = {
	pawn_table, rook_table, knight_table, bishop_table, king_eg_table, queen_table,
};

/*
 * Game phase: 24 with all the pieces on the board, 0 with only kings and
 * pawns. Indexed by PieceType: PAWN, ROOK, KNIGHT, BISHOP, KING, QUEEN.
 */
static const int phase_weight[6] = { 0, 2, 1, 1, 0, 4 };
#define MAX_PHASE 24

// passed pawn bonus by relative rank (0 = own back rank, 7 = promotion)
static const int passed_mg[8] = { 0, 5, 10, 15, 25, 40, 60, 0 };
static const int passed_eg[8] = { 0, 10, 15, 30, 50, 80, 120, 0 };

#define DOUBLED_MG   10
#define DOUBLED_EG   20
#define ISOLATED_MG  10
#define ISOLATED_EG  15
#define BISHOP_PAIR_MG 30
#define BISHOP_PAIR_EG 50
#define ROOK_OPEN_MG     20
#define ROOK_OPEN_EG     10
#define ROOK_SEMIOPEN_MG 10
#define ROOK_SEMIOPEN_EG  5
#define SHIELD_NEAR 10 // own pawn right in front of the king
#define SHIELD_FAR   5 // own pawn two squares in front

// rank counted from the point of view of color c: 0 is its back rank
static int relative_rank(int sq, int c) {
	return (c == WHITE) ? rank_of(sq) : 7 - rank_of(sq);
}

// true if no enemy pawn can stop or capture this pawn on its way
static bool is_passed(int sq, int c) {
	int f = file_of(sq);
	int r = rank_of(sq);
	int dir = (c == WHITE) ? 1 : -1;
	int enemy_pawn = make_piece(c ^ 1, PAWN);

	for (int rr = r + dir; rr >= 0 && rr <= 7; rr += dir)
		for (int df = -1; df <= 1; df++) {
			int s = square_at(f + df, rr);
			if (s != NO_SQ && board[s] == enemy_pawn)
				return false;
		}
	return true;
}

int      eval_noise = 0;
uint64_t eval_noise_seed = 0;

// offset for white in [-eval_noise, eval_noise], from the position key
static int noise_for_white() {
	uint64_t x = (hash_key ^ eval_noise_seed) * 0x9E3779B97F4A7C15ULL;
	x ^= x >> 29;
	return (int)(x % (uint64_t)(2 * eval_noise + 1)) - eval_noise;
}

int evaluate() {
	int mg[2] = { 0, 0 };
	int eg[2] = { 0, 0 };
	int phase = 0;
	int pawns_on_file[2][8] = {};
	int bishops[2] = { 0, 0 };

	// material, piece-square tables, and what the second pass needs
	for (int sq = 0; sq < 64; sq++) {
		int p = board[sq];
		if (p == EMPTY)
			continue;

		int c = color_of(p);
		int t = type_of(p);
		int s = (c == WHITE) ? sq : sq ^ 56;

		mg[c] += piece_value[t] + pst_mg[t][s];
		eg[c] += piece_value[t] + pst_eg[t][s];
		phase += phase_weight[t];

		if (t == PAWN)
			pawns_on_file[c][file_of(sq)]++;
		else if (t == BISHOP)
			bishops[c]++;
	}

	// pawn structure and rooks on files
	for (int sq = 0; sq < 64; sq++) {
		int p = board[sq];
		if (p == EMPTY)
			continue;

		int c = color_of(p);
		int t = type_of(p);
		int f = file_of(sq);

		if (t == PAWN) {
			if (pawns_on_file[c][f] > 1) {
				mg[c] -= DOUBLED_MG;
				eg[c] -= DOUBLED_EG;
			}

			bool left  = f > 0 && pawns_on_file[c][f - 1];
			bool right = f < 7 && pawns_on_file[c][f + 1];
			if (!left && !right) {
				mg[c] -= ISOLATED_MG;
				eg[c] -= ISOLATED_EG;
			}

			if (is_passed(sq, c)) {
				int rr = relative_rank(sq, c);
				mg[c] += passed_mg[rr];
				eg[c] += passed_eg[rr];
			}
		} else if (t == ROOK) {
			if (!pawns_on_file[c][f]) {
				if (!pawns_on_file[c ^ 1][f]) {
					mg[c] += ROOK_OPEN_MG;
					eg[c] += ROOK_OPEN_EG;
				} else {
					mg[c] += ROOK_SEMIOPEN_MG;
					eg[c] += ROOK_SEMIOPEN_EG;
				}
			}
		}
	}

	for (int c = WHITE; c <= BLACK; c++) {
		if (bishops[c] >= 2) {
			mg[c] += BISHOP_PAIR_MG;
			eg[c] += BISHOP_PAIR_EG;
		}

		// pawn shield, middlegame only: once the queens are gone the
		// king leaves its shelter anyway
		int k = king_sq[c];
		if (relative_rank(k, c) <= 1) {
			int dir = (c == WHITE) ? 1 : -1;
			int own_pawn = make_piece(c, PAWN);
			for (int df = -1; df <= 1; df++) {
				int s1 = square_at(file_of(k) + df, rank_of(k) + dir);
				int s2 = square_at(file_of(k) + df, rank_of(k) + 2 * dir);
				if (s1 != NO_SQ && board[s1] == own_pawn)
					mg[c] += SHIELD_NEAR;
				else if (s2 != NO_SQ && board[s2] == own_pawn)
					mg[c] += SHIELD_FAR;
			}
		}
	}

	if (phase > MAX_PHASE)
		phase = MAX_PHASE; // early promotions can push it over

	int mg_score = mg[side] - mg[side ^ 1];
	int eg_score = eg[side] - eg[side ^ 1];
	int score = (mg_score * phase + eg_score * (MAX_PHASE - phase)) / MAX_PHASE;

	if (eval_noise > 0)
		score += (side == WHITE) ? noise_for_white() : -noise_for_white();

	return score;
}
