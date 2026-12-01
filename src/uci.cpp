/*
 * uci.cpp
 *
 * UCI command loop
 *
 * The search runs in its own thread, so the main thread can keep
 * reading commands while the engine thinks: this is what makes "stop"
 * and "isready" work during a search. The main thread never touches the
 * board while a search is running, it always stops and joins the search
 * thread first.
 *
 * Supported commands:
 *   uci, isready, ucinewgame, quit
 *   position [startpos | fen <fen>] [moves <move>...]
 *   go [wtime <ms>] [btime <ms>] [winc <ms>] [binc <ms>] [movestogo <n>]
 *      [movetime <ms>] [depth <n>] [nodes <n>] [infinite]
 *   go perft <depth>
 *   stop
 *   setoption name <Hash | Threads | Move Overhead | Clear Hash |
 *                   UCI_LimitStrength | UCI_Elo> [value <v>]
 *   d (not UCI, prints the board)
 *   bench [depth] (not UCI, see search.h)
 */

#include "uci.h"
#include "board.h"
#include "eval.h"
#include "makemove.h"
#include "movegen.h"
#include "perft.h"
#include "search.h"
#include "tt.h"
#include "version.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>

static std::thread search_thread;

/*
 * Move Overhead: milliseconds kept aside on every move for the delay
 * between the engine and the GUI or server. Online play (Lichess) needs
 * more than a local GUI.
 */
static int64_t move_overhead = 50;

/*
 * Playing strength
 *
 * With UCI_LimitStrength on, UCI_Elo sets two handicaps: a node limit per
 * move, so the engine sees less, and noise in the evaluation, so it
 * misjudges positions like a weaker player. The mapping from Elo to the
 * two values is a first guess, to calibrate with matches against an
 * engine of known strength.
 */
static bool limit_strength = false;
static int  uci_elo = 1500;

#define MIN_ELO 800
#define MAX_ELO 2400

static int64_t elo_node_limit() {
	// 200 nodes at 800, doubling every 170 Elo: about 135k nodes at 2400
	return (int64_t)(200.0 * std::pow(2.0, (uci_elo - MIN_ELO) / 170.0));
}

static void apply_strength() {
	eval_noise = limit_strength ? (MAX_ELO - uci_elo) / 7 : 0;
}

static void stop_and_wait() {
	stop_search = true;
	if (search_thread.joinable())
		search_thread.join();
}

/*
 * Find the move written in UCI format (e.g. "e2e4", "e7e8q") among the
 * legal moves of the current position. Matching against the generated
 * moves gives us the right flags (capture, castling, en passant...)
 * for free. Returns NO_MOVE if the move is not legal.
 */
static Move parse_move(const std::string &str) {
	MoveList list;
	generate_moves(list);

	char buf[6];
	for (int i = 0; i < list.count; i++) {
		move_to_string(list.moves[i], buf);
		if (str != buf)
			continue;

		// generated moves are pseudo legal, check this one is legal
		if (!make_move(list.moves[i]))
			return NO_MOVE;
		unmake_move();
		return list.moves[i];
	}
	return NO_MOVE;
}

// position [startpos | fen <fen>] [moves <move>...]
static void uci_position(std::istringstream &in) {
	std::string token;
	in >> token;

	if (token == "startpos") {
		parse_fen(START_FEN);
		in >> token; // "moves", if present
	} else if (token == "fen") {
		std::string fen;
		while (in >> token && token != "moves")
			fen += token + " ";
		parse_fen(fen.c_str());
	} else {
		return;
	}

	if (token != "moves")
		return;

	while (in >> token) {
		Move m = parse_move(token);
		if (m == NO_MOVE) {
			printf("info string illegal move %s\n", token.c_str());
			return;
		}
		make_move(m);
	}
}

/*
 * Time management
 *
 * Without movestogo we assume the game lasts 30 more moves and split
 * the remaining time evenly, plus most of the increment. A small margin
 * covers the delay between the GUI and the engine, so we never lose on
 * time because of it.
 */
static int64_t time_for_move(int64_t time_left, int64_t inc, int movestogo) {
	if (movestogo <= 0)
		movestogo = 30;

	int64_t t = time_left / movestogo + inc * 3 / 4;
	t = std::min(t, time_left - move_overhead);
	return std::max<int64_t>(t, 10);
}

// go [wtime <ms>] [btime <ms>] [winc <ms>] [binc <ms>] [movestogo <n>]
//    [movetime <ms>] [depth <n>] [infinite] | perft <depth>
static void uci_go(std::istringstream &in) {
	SearchLimits limits;
	int64_t wtime = -1, btime = -1, winc = 0, binc = 0, movetime = -1;
	int     movestogo = 0;

	std::string token;
	while (in >> token) {
		if      (token == "wtime")     in >> wtime;
		else if (token == "btime")     in >> btime;
		else if (token == "winc")      in >> winc;
		else if (token == "binc")      in >> binc;
		else if (token == "movestogo") in >> movestogo;
		else if (token == "movetime")  in >> movetime;
		else if (token == "depth")     in >> limits.depth;
		else if (token == "nodes")     in >> limits.nodes;
		else if (token == "perft") {
			int depth = 1;
			in >> depth;
			perft_divide(depth);
			return;
		}
	}

	int64_t time_left = (side == WHITE) ? wtime : btime;
	int64_t inc       = (side == WHITE) ? winc  : binc;

	if (movetime >= 0)
		limits.time_ms = std::max<int64_t>(movetime - move_overhead, 1);
	else if (time_left >= 0)
		limits.time_ms = time_for_move(time_left, inc, movestogo);
	// otherwise: no time limit ("infinite" or depth only)

	if (limit_strength) {
		int64_t cap = elo_node_limit();
		if (limits.nodes < 0 || limits.nodes > cap)
			limits.nodes = cap;
	}

	search_thread = std::thread(search_position, limits);
}

// setoption name <name> value <value>
static void uci_setoption(std::istringstream &in) {
	std::string token, name, value;

	in >> token; // "name"
	while (in >> token && token != "value")
		name += (name.empty() ? "" : " ") + token;
	in >> value;

	if (name == "Hash" && !value.empty())
		tt_resize(std::stoi(value));
	else if (name == "Move Overhead" && !value.empty())
		move_overhead = std::max(0, std::stoi(value));
	else if (name == "Clear Hash")
		tt_clear();
	else if (name == "UCI_LimitStrength" && !value.empty())
		limit_strength = (value == "true");
	else if (name == "UCI_Elo" && !value.empty())
		uci_elo = std::max(MIN_ELO, std::min(MAX_ELO, std::stoi(value)));
	apply_strength();
	// Threads: only 1 for now, the option exists because GUIs and
	// testing tools set it
}

void uci_loop() {
	// line buffering, so the GUI gets every line as soon as it is printed
	// even when stdout is a pipe
	setvbuf(stdout, nullptr, _IOLBF, 0);

	parse_fen(START_FEN);

	std::string line;
	while (std::getline(std::cin, line)) {
		std::istringstream in(line);
		std::string cmd;
		in >> cmd;

		if (cmd == "uci") {
			printf("id name %s %s\n", ENGINE_NAME, ENGINE_VERSION);
			printf("id author %s\n", ENGINE_AUTHOR);
			printf("option name Hash type spin default 64 min 1 max 4096\n");
			printf("option name Threads type spin default 1 min 1 max 1\n");
			printf("option name Move Overhead type spin default 50 min 0 max 5000\n");
			printf("option name Clear Hash type button\n");
			printf("option name UCI_LimitStrength type check default false\n");
			printf("option name UCI_Elo type spin default %d min %d max %d\n",
				1500, MIN_ELO, MAX_ELO);
			printf("uciok\n");
		} else if (cmd == "isready") {
			printf("readyok\n");
		} else if (cmd == "ucinewgame") {
			stop_and_wait();
			tt_clear();
			// a new noise pattern for every game, so games differ
			eval_noise_seed = std::chrono::steady_clock::now().time_since_epoch().count();
			parse_fen(START_FEN);
		} else if (cmd == "setoption") {
			stop_and_wait();
			uci_setoption(in);
		} else if (cmd == "position") {
			stop_and_wait();
			uci_position(in);
		} else if (cmd == "go") {
			stop_and_wait();
			uci_go(in);
		} else if (cmd == "stop") {
			stop_and_wait();
		} else if (cmd == "quit") {
			break;
		} else if (cmd == "d") {
			stop_and_wait();
			print_board();
		} else if (cmd == "bench") {
			stop_and_wait();
			int depth = 11;
			in >> depth;
			bench(depth);
			parse_fen(START_FEN);
		}
	}

	stop_and_wait();
}
