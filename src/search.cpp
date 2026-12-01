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
 */

#include "search.h"
#include "board.h"
#include "eval.h"
#include "makemove.h"
#include "movegen.h"

#include <chrono>
#include <cinttypes>
#include <cstdio>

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
static void check_time() {
	if ((nodes & 2047) == 0 && time_limit >= 0 && elapsed_ms() >= time_limit)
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
 * Move ordering
 *
 * Every move gets a score and the loop always picks the highest one left.
 * The previous best line comes first, then captures ordered by MVV-LVA
 * (most valuable victim, least valuable attacker: pawn takes queen
 * before queen takes pawn), then promotions, then quiet moves.
 */
static int score_move(Move m, Move pv_move) {
	if (m == pv_move)
		return 1000000;

	int score = 0;

	if (is_capture(m)) {
		int attacker = type_of(board[move_from(m)]);
		int victim   = (move_flags(m) == EP_CAPTURE) ? PAWN
		                                             : type_of(board[move_to(m)]);
		score += 100000 + 10 * piece_value[victim] - piece_value[attacker];
	}

	if (is_promotion(m))
		score += 50000 + piece_value[promotion_type(m)];

	return score;
}

static void score_moves(const MoveList &list, int *scores, Move pv_move) {
	for (int i = 0; i < list.count; i++)
		scores[i] = score_move(list.moves[i], pv_move);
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
	score_moves(list, scores, NO_MOVE);

	for (int i = 0; i < list.count; i++) {
		pick_move(list, scores, i);
		Move m = list.moves[i];

		if (!is_capture(m))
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
 * on_pv is true while we are following the previous best line from the
 * root: only then its move at this ply is meaningful for ordering.
 */
static int negamax(int depth, int alpha, int beta, bool on_pv) {
	pv_length[ply] = ply;

	// 50 move rule
	if (ply > 0 && halfmove >= 100)
		return 0;

	if (depth <= 0)
		return quiescence(alpha, beta);

	if (ply >= MAX_PLY - 1)
		return evaluate();

	nodes++;

	check_time();
	if (stop_search)
		return 0;

	// check extension: never stop the search while in check
	bool check = in_check(side);
	if (check)
		depth++;

	MoveList list;
	generate_moves(list);

	Move pv_move = (on_pv && ply < prev_pv_length) ? prev_pv[ply] : NO_MOVE;
	int scores[256];
	score_moves(list, scores, pv_move);

	int legal = 0;
	for (int i = 0; i < list.count; i++) {
		pick_move(list, scores, i);
		Move m = list.moves[i];

		if (!make_move(m))
			continue;
		legal++;

		ply++;
		int score = -negamax(depth - 1, -beta, -alpha, m == pv_move);
		ply--;
		unmake_move();

		if (stop_search)
			return 0;

		if (score >= beta)
			return beta;

		if (score > alpha) {
			alpha = score;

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

	return alpha;
}

static void print_info(int depth, int score) {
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
	stop_search = false;

	nodes = 0;
	ply = 0;
	prev_pv_length = 0;

	// something to play even if we are stopped before depth 1 finishes
	Move best = first_legal_move();

	int depth = limits.depth;
	if (depth < 1)
		depth = 1;
	if (depth > MAX_PLY - 1)
		depth = MAX_PLY - 1;

	for (int d = 1; d <= depth && best != NO_MOVE; d++) {
		int score = negamax(d, -INF, INF, true);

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

	char buf[6];
	move_to_string(best, buf);
	printf("bestmove %s\n", best == NO_MOVE ? "0000" : buf);
	fflush(stdout);

	return best;
}
