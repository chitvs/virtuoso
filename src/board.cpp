/*
 * board.cpp
 *
 * This file is the heart of the board representation
 *
 * We use a square centric representation
 * in particular a 8x8 Board representation
 *
 * references:
 *  https://chessprogramming.org/Board_Representation
 *  https://chessprogramming.org/8x8_Board
 *
 * functions needed
 *
 * - initialize the game state
 * - generate all possible moves
 * - make a move
 * - unmake a move
 * - evaluate
 *
 * the idea is:
 * 1. start the program and init the board
 * 2. verify move generation with perft
 * 3. search:
 *		generate moves at each node
 *		for each move: make->search deeper->unmake
 *		at depth 0 evaluate the position
 */

#include "board.h"
#include "zobrist.h"

#include <cstdio>
#include <cstring>

int board[64];

int side;
int castling;
int ep;
int halfmove;
int fullmove;

uint64_t hash_key;

int king_sq[2];

Undo history[MAX_GAME_PLY];
int  hist_ply;

const char piece_char[] = "PpRrNnBbKkQq.";

void square_name(int sq, char *buf) {
	buf[0] = 'a' + file_of(sq);
	buf[1] = '1' + rank_of(sq);
	buf[2] = '\0';
}

/*
 * Parse a FEN string and set up the board and the game state
 *
 * A FEN string has six space separated fields: the piece placement
 * (from rank 8 to rank 1, file a to file h), the side to move, the
 * castling rights, the en passant square, the halfmove clock and the
 * fullmove number.
 *
 * reference: https://chessprogramming.org/Forsyth-Edwards_Notation
 */
void parse_fen(const char *fen) {
	for (int sq = 0; sq < 64; sq++)
		board[sq] = EMPTY;

	// piece placement: the FEN order matches our square order (a8 = 0)
	int sq = 0;
	while (*fen && *fen != ' ') {
		char c = *fen;
		if (c == '/') {
			// next rank, nothing to do: sq already points to its first square
		} else if (c >= '1' && c <= '8') {
			sq += c - '0'; // skip empty squares
		} else {
			// the index of the letter in piece_char is the Piece value
			const char *found = strchr(piece_char, c);
			if (found && c != '.' && sq < 64)
				board[sq++] = (int)(found - piece_char);
		}
		fen++;
	}
	if (*fen) fen++; // skip the space

	// side to move
	side = (*fen == 'b') ? BLACK : WHITE;
	if (*fen) fen++;
	if (*fen) fen++;

	// castling rights
	castling = 0;
	while (*fen && *fen != ' ') {
		switch (*fen) {
		case 'K': castling |= WKS; break;
		case 'Q': castling |= WQS; break;
		case 'k': castling |= BKS; break;
		case 'q': castling |= BQS; break;
		}
		fen++;
	}
	if (*fen) fen++;

	// en passant square
	ep = NO_SQ;
	if (fen[0] >= 'a' && fen[0] <= 'h' && fen[1] >= '1' && fen[1] <= '8')
		ep = make_square(fen[0] - 'a', fen[1] - '1');
	while (*fen && *fen != ' ') fen++;

	// move counters, optional in many FEN strings
	halfmove = 0;
	fullmove = 1;
	sscanf(fen, "%d %d", &halfmove, &fullmove);

	// find the kings
	king_sq[WHITE] = king_sq[BLACK] = NO_SQ;
	for (int s = 0; s < 64; s++) {
		if (board[s] == WK) king_sq[WHITE] = s;
		if (board[s] == BK) king_sq[BLACK] = s;
	}

	hist_ply = 0;
	hash_key = compute_hash();
}

/*
 * Repetition detection
 *
 * history[i].hash is the key of the position before move i, so the
 * positions with the same side to move as now are at hist_ply - 2,
 * hist_ply - 4 and so on. We stop at the last pawn move or capture
 * (halfmove plies ago), since no position before it can come back.
 *
 * Inside the search a single repetition already counts as a draw: if
 * repeating was the best idea once, it will be the best idea again.
 */
bool is_repetition() {
	int stop = hist_ply - halfmove;
	if (stop < 0)
		stop = 0;

	for (int i = hist_ply - 2; i >= stop; i -= 2)
		if (history[i].hash == hash_key)
			return true;

	return false;
}

/*
 * Set up the starting position
 */
void init_board() {
	parse_fen(START_FEN);
}

/*
 * Print the board and the game state
 */
void print_board() {
	for (int r = 0; r < 8; r++) {
		printf("%d  ", 8 - r);
		for (int f = 0; f < 8; f++)
			printf("%c ", piece_char[board[r * 8 + f]]);
		printf("\n");
	}
	printf("\n   a b c d e f g h\n\n");

	char ep_name[3] = "-";
	if (ep != NO_SQ)
		square_name(ep, ep_name);

	printf("side: %s  castling: %c%c%c%c  ep: %s  halfmove: %d  fullmove: %d\n"
	       "key:  %016llx\n",
		side == WHITE ? "white" : "black",
		castling & WKS ? 'K' : '-', castling & WQS ? 'Q' : '-',
		castling & BKS ? 'k' : '-', castling & BQS ? 'q' : '-',
		ep_name, halfmove, fullmove, (unsigned long long)hash_key);
}
