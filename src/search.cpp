/*
 * search.cpp
 *
 * Negamax with alpha-beta pruning, quiescence search and iterative
 * deepening.
 *
 * Negamax: the score of a position for the side to move is the negated
 * best score of the positions after each move, seen from the opponent.
 * One function then works for both sides.
 *
 * Alpha-beta: alpha is the score we are already sure to get, beta is
 * the score the opponent will never allow. If a move scores >= beta
 * the opponent would avoid this position, so the remaining moves do
 * not matter and we can stop (a beta cutoff). Good move ordering makes
 * cutoffs happen early, which is where all the speed comes from.
 *
 * Quiescence: at depth 0 we keep searching captures until the position
 * is quiet, otherwise we would evaluate in the middle of an exchange
 * (horizon effect).
 *
 * PVS (principal variation search): with good move ordering the first
 * move is usually the best, so the other moves are searched with a null
 * window (alpha, alpha + 1) that only proves they are not better, which
 * is much cheaper. If one turns out better, it is searched again with
 * the full window.
 *
 * Null move pruning: if we pass the turn and a reduced search still
 * scores >= beta, the position is so good that a real move would cut
 * too, so we cut right away. It fails in zugzwang, which is why we skip
 * it when only pawns are left.
 *
 * Late move reductions: quiet moves late in the ordered list rarely turn
 * out best, so they are searched less deep. If one surprises us, it is
 * searched again at full depth.
 *
 * Pruning near the leaves: when the static evaluation is far above beta
 * (reverse futility) or far below alpha (futility), a shallow search
 * is very unlikely to change the verdict, so we cut or skip quiet moves.
 * Late move pruning skips the last quiet moves of shallow nodes.
 *
 * Aspiration windows: from depth 5 the root is searched with a narrow
 * window around the previous score, which cuts more; if the score falls
 * outside it, the window is widened and the depth searched again.
 *
 * Iterative deepening: search depth 1, then 2, then 3... The best line
 * of each iteration is searched first in the next one, so the total is
 * usually faster than a direct search at the final depth. It also gives
 * us a move ready at any time: when the time runs out we play the best
 * move of the last completed iteration.
 *
 * references: https://chessprogramming.org/Negamax
 *             https://chessprogramming.org/Alpha-Beta
 *             https://chessprogramming.org/Quiescence_Search
 *             https://chessprogramming.org/Iterative_Deepening
 *             https://chessprogramming.org/Triangular_PV-Table
 *             https://chessprogramming.org/Principal_Variation_Search
 *             https://chessprogramming.org/Null_Move_Pruning
 *             https://chessprogramming.org/Late_Move_Reductions
 *             https://chessprogramming.org/Killer_Heuristic
 *             https://chessprogramming.org/History_Heuristic
 *             https://chessprogramming.org/Futility_Pruning
 *             https://chessprogramming.org/Reverse_Futility_Pruning
 *             https://chessprogramming.org/Aspiration_Windows
 */

#include "search.h"
#include "board.h"
#include "eval.h"
#include "makemove.h"
#include "movegen.h"
#include "see.h"
#include "tt.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cinttypes>
#include <cstdio>
#include <cstring>

std::atomic<bool> stop_search(false);

static int      ply;   // distance from the root
static uint64_t nodes;

static std::chrono::steady_clock::time_point start_time;
static int64_t time_limit; // ms, -1 if none

static int64_t elapsed_ms() {
	auto elapsed = std::chrono::steady_clock::now() - start_time;
	return std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count();
}

/*
 * Checking the clock is slow compared to searching a node, so we only
 * do it every 2048 nodes.
 */
static int64_t node_limit; // -1 if none

static void check_time() {
	if ((nodes & 2047) == 0 && time_limit >= 0 && elapsed_ms() >= time_limit)
		stop_search = true;
	if (node_limit >= 0 && (int64_t)nodes >= node_limit)
		stop_search = true;
}

/*
 * Triangular PV table
 *
 * pv_table[ply] holds the best line found from that ply, and
 * pv_length[ply] where it ends. When a move raises alpha, the line
 * becomes that move followed by the child's line.
 */
static Move pv_table[MAX_PLY][MAX_PLY];
static int  pv_length[MAX_PLY];

// best line of the previous iteration, searched first
static Move prev_pv[MAX_PLY];
static int  prev_pv_length;

/*
 * Killer moves: for each ply, the last two quiet moves that caused a
 * beta cutoff. A move that refuted one position often refutes its
 * siblings too.
 *
 * History: for each side, from square and to square, how often (and how
 * deep) that quiet move caused a cutoff anywhere in the tree.
 */
static Move killers[MAX_PLY][2];
static int  quiet_history[2][64][64];

static void update_quiet_stats(Move m, int depth) {
	if (killers[ply][0] != m) {
		killers[ply][1] = killers[ply][0];
		killers[ply][0] = m;
	}

	int &h = quiet_history[side][move_from(m)][move_to(m)];
	h += depth * depth;

	// keep history scores below the killer scores
	if (h > 50000)
		for (auto &a : quiet_history)
			for (auto &b : a)
				for (int &v : b)
					v /= 2;
}

/*
 * True if the capture does not lose material. Taking a piece worth at
 * least as much as the capturer can never lose, so SEE, which is much
 * slower, is only needed for the other captures.
 */
static bool good_capture(Move m) {
	int attacker = type_of(board[move_from(m)]);
	int victim   = (move_flags(m) == EP_CAPTURE) ? PAWN : type_of(board[move_to(m)]);
	if (attacker != KING && piece_value[victim] >= piece_value[attacker])
		return true;
	return see(m) >= 0;
}

/*
 * Move ordering
 *
 * Every move gets a score and the loop always picks the highest one left:
 * the previous best line, the transposition table move, captures that do
 * not lose material by MVV-LVA (most valuable victim, least valuable
 * attacker: pawn takes queen before queen takes pawn), promotions,
 * killer moves, the other quiet moves by their history score, and last
 * the captures that SEE says lose material.
 */
static int score_move(Move m, Move pv_move, Move tt_move) {
	if (m == pv_move)
		return 2000000;
	if (m == tt_move)
		return 1500000;

	if (is_capture(m)) {
		int attacker = type_of(board[move_from(m)]);
		int victim   = (move_flags(m) == EP_CAPTURE) ? PAWN
		                                             : type_of(board[move_to(m)]);
		int mvv_lva = 10 * piece_value[victim] - piece_value[attacker];
		return good_capture(m) ? 1000000 + mvv_lva : -1000000 + mvv_lva;
	}

	if (is_promotion(m))
		return 900000 + piece_value[promotion_type(m)];

	if (m == killers[ply][0])
		return 800000;
	if (m == killers[ply][1])
		return 700000;

	return quiet_history[side][move_from(m)][move_to(m)];
}

static void score_moves(const MoveList &list, int *scores, Move pv_move, Move tt_move) {
	for (int i = 0; i < list.count; i++)
		scores[i] = score_move(list.moves[i], pv_move, tt_move);
}

// move the best scored move left in the list to position i
static void pick_move(MoveList &list, int *scores, int i) {
	int best = i;
	for (int j = i + 1; j < list.count; j++)
		if (scores[j] > scores[best])
			best = j;

	Move m = list.moves[i];
	list.moves[i] = list.moves[best];
	list.moves[best] = m;

	int s = scores[i];
	scores[i] = scores[best];
	scores[best] = s;
}

static int quiescence(int alpha, int beta) {
	nodes++;
	pv_length[ply] = ply;

	check_time();
	if (stop_search)
		return 0;

	int stand_pat = evaluate();
	if (ply >= MAX_PLY - 1)
		return stand_pat;

	// we are not forced to capture: the static score is a lower bound
	if (stand_pat >= beta)
		return beta;
	if (stand_pat > alpha)
		alpha = stand_pat;

	MoveList list;
	generate_moves(list);

	int scores[256];
	score_moves(list, scores, NO_MOVE, NO_MOVE);

	for (int i = 0; i < list.count; i++) {
		pick_move(list, scores, i);
		Move m = list.moves[i];

		if (!is_capture(m))
			continue;
		// a capture that loses material will not raise a quiet position
		if (!good_capture(m))
			continue;
		if (!make_move(m))
			continue;

		ply++;
		int score = -quiescence(-beta, -alpha);
		ply--;
		unmake_move();

		// the result of an interrupted search is meaningless
		if (stop_search)
			return 0;

		if (score >= beta)
			return beta;
		if (score > alpha)
			alpha = score;
	}

	return alpha;
}

/*
 * Late move reduction table: reduce more the deeper we are and the later
 * the move comes in the list. The logarithmic formula is the usual one.
 */
static int lmr_table[64][256];

static void init_lmr() {
	for (int d = 1; d < 64; d++)
		for (int m = 1; m < 256; m++)
			lmr_table[d][m] = (int)(0.75 + std::log(d) * std::log(m) / 2.25);
}

// null move pruning is unsafe without pieces: pawn endgames are full of zugzwang
static bool has_non_pawn_material(int c) {
	for (int sq = 0; sq < 64; sq++) {
		int p = board[sq];
		if (p != EMPTY && color_of(p) == c && type_of(p) != PAWN && type_of(p) != KING)
			return true;
	}
	return false;
}

/*
 * on_pv is true while we are following the previous best line from the
 * root: only then its move at this ply is meaningful for ordering.
 * allow_null is false right after a null move, two in a row would just
 * give the turn back.
 */
static int negamax(int depth, int alpha, int beta, bool on_pv, bool allow_null) {
	pv_length[ply] = ply;

	// draw by 50 move rule or repetition
	if (ply > 0 && (halfmove >= 100 || is_repetition()))
		return 0;

	// check extension: never drop into quiescence while in check
	bool check = in_check(side);
	if (check)
		depth++;

	if (depth <= 0)
		return quiescence(alpha, beta);

	if (ply >= MAX_PLY - 1)
		return evaluate();

	nodes++;

	check_time();
	if (stop_search)
		return 0;

	// a null window means this node only has to prove a bound: it is not
	// on the main line and the pruning techniques below are safe here
	bool pv_node = beta - alpha > 1;

	/*
	 * Transposition table: if this position was already searched at
	 * least as deep, its score may be enough to answer right away.
	 * Not on PV nodes, so the printed PV stays complete.
	 */
	Move tt_move = NO_MOVE;
	const TTEntry *tte = tt_probe(hash_key);
	if (tte) {
		tt_move = tte->move;

		if (ply > 0 && !pv_node && tte->depth >= depth) {
			int s = score_from_tt(tte->score, ply);
			if (tte->flag == TT_EXACT)
				return s;
			if (tte->flag == TT_LOWER && s >= beta)
				return beta;
			if (tte->flag == TT_UPPER && s <= alpha)
				return alpha;
		}
	}

	int static_eval = check ? -INF : evaluate();
	bool mate_bounds = std::abs(alpha) >= MATE - MAX_PLY || std::abs(beta) >= MATE - MAX_PLY;

	// reverse futility: so far above beta that a shallow search will not
	// bring it back down
	if (!pv_node && !check && !mate_bounds && depth <= 6 &&
	    static_eval - 80 * depth >= beta)
		return beta;

	// null move pruning
	if (!pv_node && !check && allow_null && depth >= 3 &&
	    has_non_pawn_material(side) && static_eval >= beta) {
		int r = 3 + depth / 6;

		make_null_move();
		ply++;
		int score = -negamax(depth - 1 - r, -beta, -beta + 1, false, false);
		ply--;
		unmake_null_move();

		if (stop_search)
			return 0;
		if (score >= beta)
			return beta;
	}

	int  orig_alpha = alpha;
	Move best_move  = NO_MOVE;

	MoveList list;
	generate_moves(list);

	Move pv_move = (on_pv && ply < prev_pv_length) ? prev_pv[ply] : NO_MOVE;
	int scores[256];
	score_moves(list, scores, pv_move, tt_move);

	// futility: at the last plies, quiet moves cannot lift a position this
	// far below alpha
	static const int futility_margin[4] = { 0, 120, 220, 320 };
	bool futile = !pv_node && !check && !mate_bounds && depth <= 3 &&
	              static_eval + futility_margin[depth] <= alpha;

	int legal = 0;
	int quiets_searched = 0;
	for (int i = 0; i < list.count; i++) {
		pick_move(list, scores, i);
		Move m = list.moves[i];

		bool quiet_move = !is_capture(m) && !is_promotion(m);
		bool killer     = (m == killers[ply][0] || m == killers[ply][1]);

		if (!make_move(m))
			continue;
		legal++;

		bool gives_check = in_check(side);

		// skip quiet moves that cannot matter: futile ones, and late ones
		// at shallow depth (late move pruning). Moves that give check are
		// always searched.
		if (legal > 1 && quiet_move && !gives_check && !check && !pv_node &&
		    (futile || (depth <= 4 && quiets_searched >= 3 + depth * depth))) {
			unmake_move();
			continue;
		}
		if (quiet_move)
			quiets_searched++;

		ply++;
		int score;
		if (legal == 1) {
			// first move: full window, it is our best guess for the best move
			score = -negamax(depth - 1, -beta, -alpha, m == pv_move, true);
		} else {
			// late move reduction for quiet moves that are unlikely to be best
			int r = 0;
			if (depth >= 3 && legal > 3 && quiet_move && !killer && !check && !gives_check) {
				r = lmr_table[std::min(depth, 63)][std::min(legal, 255)];
				if (pv_node)
					r--;
				r = std::max(0, std::min(r, depth - 2));
			}

			// null window: only prove the move is not better than alpha
			score = -negamax(depth - 1 - r, -alpha - 1, -alpha, false, true);

			// it beat alpha at reduced depth: check again at full depth
			if (score > alpha && r > 0)
				score = -negamax(depth - 1, -alpha - 1, -alpha, false, true);

			// it really is better: get its exact score with the full window
			if (score > alpha && score < beta)
				score = -negamax(depth - 1, -beta, -alpha, false, true);
		}
		ply--;
		unmake_move();

		if (stop_search)
			return 0;

		if (score >= beta) {
			if (quiet_move)
				update_quiet_stats(m, depth);
			tt_store(hash_key, depth, beta, TT_LOWER, m, ply);
			return beta;
		}

		if (score > alpha) {
			alpha     = score;
			best_move = m;

			// new best line: this move followed by the child's line
			pv_table[ply][ply] = m;
			for (int j = ply + 1; j < pv_length[ply + 1]; j++)
				pv_table[ply][j] = pv_table[ply + 1][j];
			pv_length[ply] = pv_length[ply + 1];
		}
	}

	// no legal moves: checkmate or stalemate
	// mates closer to the root score higher, so we prefer the fastest one
	if (legal == 0)
		return check ? -MATE + ply : 0;

	tt_store(hash_key, depth, alpha,
		alpha > orig_alpha ? TT_EXACT : TT_UPPER, best_move, ply);

	return alpha;
}

static bool quiet; // no output, used by bench

static void print_info(int depth, int score) {
	if (quiet)
		return;

	auto elapsed = std::chrono::steady_clock::now() - start_time;
	int64_t us = std::chrono::duration_cast<std::chrono::microseconds>(elapsed).count();

	printf("info depth %d score ", depth);

	if (score > MATE - MAX_PLY)
		printf("mate %d", (MATE - score + 1) / 2);
	else if (score < -MATE + MAX_PLY)
		printf("mate %d", -(MATE + score) / 2);
	else
		printf("cp %d", score);

	printf(" nodes %" PRIu64 " time %" PRId64 " nps %" PRIu64 " pv",
		nodes, us / 1000, us > 0 ? nodes * 1000000 / us : 0);

	char buf[6];
	for (int i = 0; i < pv_length[0]; i++) {
		move_to_string(pv_table[0][i], buf);
		printf(" %s", buf);
	}
	printf("\n");
	fflush(stdout);
}

// first legal move of the position, NO_MOVE if there is none
static Move first_legal_move() {
	MoveList list;
	generate_moves(list);
	for (int i = 0; i < list.count; i++) {
		if (make_move(list.moves[i])) {
			unmake_move();
			return list.moves[i];
		}
	}
	return NO_MOVE;
}

Move search_position(const SearchLimits &limits) {
	start_time = std::chrono::steady_clock::now();
	time_limit = limits.time_ms;
	node_limit = limits.nodes;
	quiet      = limits.quiet;
	stop_search = false;

	nodes = 0;
	ply = 0;
	prev_pv_length = 0;

	static bool lmr_ready = false;
	if (!lmr_ready) {
		init_lmr();
		lmr_ready = true;
	}

	memset(killers, 0, sizeof(killers));
	memset(quiet_history, 0, sizeof(quiet_history));

	// something to play even if we are stopped before depth 1 finishes
	Move best = first_legal_move();

	int depth = limits.depth;
	if (depth < 1)
		depth = 1;
	if (depth > MAX_PLY - 1)
		depth = MAX_PLY - 1;

	int score = 0;
	for (int d = 1; d <= depth && best != NO_MOVE; d++) {
		// aspiration window around the previous score, widened on failure
		int delta = 25;
		int alpha = -INF, beta = INF;
		if (d >= 5) {
			alpha = std::max(score - delta, -INF);
			beta  = std::min(score + delta, INF);
		}
		for (;;) {
			score = negamax(d, alpha, beta, true, false);
			if (stop_search)
				break;
			if (score <= alpha)
				alpha = std::max(alpha - delta, -INF);
			else if (score >= beta)
				beta = std::min(beta + delta, INF);
			else
				break;
			delta *= 2;
			if (delta > 800)
				alpha = -INF, beta = INF;
		}

		// an interrupted iteration is incomplete, keep the previous result
		if (stop_search)
			break;

		// keep this iteration's line to order the next one
		prev_pv_length = pv_length[0];
		for (int i = 0; i < prev_pv_length; i++)
			prev_pv[i] = pv_table[0][i];

		if (pv_length[0] > 0)
			best = pv_table[0][0];

		print_info(d, score);

		// a mate was found, searching deeper cannot improve it
		if (score > MATE - MAX_PLY || score < -MATE + MAX_PLY)
			break;

		// each iteration takes several times longer than the previous one:
		// if half of the time is gone, the next one would not finish
		if (time_limit >= 0 && elapsed_ms() >= time_limit / 2)
			break;
	}

	if (!quiet) {
		char buf[6];
		move_to_string(best, buf);
		printf("bestmove %s\n", best == NO_MOVE ? "0000" : buf);
		fflush(stdout);
	}

	return best;
}

/*
 * Bench
 *
 * Search a fixed set of positions to a fixed depth, with a cleared
 * transposition table, and print the total node count and speed.
 *
 * The node count is a signature of the search: a change that should not
 * alter the search (a speed optimization) must leave it identical, while
 * any change to pruning, ordering or evaluation will change it. The nps
 * tells if a change made the engine faster or slower.
 */
static const char *bench_fens[] = {
	START_FEN,
	"r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
	"8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
	"r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1",
	"rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8",
	"r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10",
	"r1bqkb1r/pppp1ppp/2n2n2/4p3/2B1P3/5N2/PPPP1PPP/RNBQK2R w KQkq - 4 4",
	"rnbqkb1r/pp1p1ppp/4pn2/2p5/2PP4/2N5/PP2PPPP/R1BQKBNR w KQkq - 0 4",
	"r2q1rk1/pp2bppp/2n1pn2/3p4/2PP4/2N1PN2/PP1B1PPP/R2QKB1R w KQ - 0 9",
	"2r3k1/pp3ppp/4p3/3pP3/3P4/P4N2/1P3PPP/2R3K1 w - - 0 25",
	"8/5pk1/6p1/7p/1P5P/6P1/5PK1/8 w - - 0 45",
	"4k3/8/8/8/8/8/4P3/4K3 w - - 0 1",
};

void bench(int depth) {
	uint64_t total = 0;
	auto start = std::chrono::steady_clock::now();

	SearchLimits limits;
	limits.depth = depth;
	limits.quiet = true;

	for (const char *fen : bench_fens) {
		tt_clear();
		parse_fen(fen);
		search_position(limits);
		total += nodes;
	}

	auto elapsed = std::chrono::steady_clock::now() - start;
	int64_t ms = std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count();

	printf("%" PRIu64 " nodes %" PRIu64 " nps (%" PRId64 " ms, depth %d)\n",
		total, ms > 0 ? total * 1000 / ms : 0, ms, depth);
}
