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

#include <cstdio>

/*
 * Pieces
 *
 * W = white
 * B = black
 *
 * White and black pieces alternate, so:
 *  - the lowest bit is the color   (p & 1)
 *  - the remaining bits are the type (p >> 1)
 * EMPTY marks an empty square.
 */
enum Piece {
	WP, BP, // pawn
	WR, BR,	// rook
	WN, BN,	// knight
	WB, BB,	// bishop
	WK, BK, // king
	WQ, BQ, // queen
	EMPTY,
};

enum Color { WHITE, BLACK };

/*
 * Castling rights, stored as a bitmask
 */
enum Castling {
	WKS = 1, // white king side
	WQS = 2, // white queen side
	BKS = 4, // black king side
	BQS = 8, // black queen side
};

/*
 * Board array
 *
 * Square 0  = a8
 * Square 63 = h1
 */
int board[64];

/*
 * Game state
 */
int side;     // side to move
int castling; // castling rights (bitmask)
int ep;       // en passant square, -1 if none
int halfmove; // 50 move rule counter
int fullmove; // full move number

/*
 * Helpers
 */
inline int  color_of(int p)  { return p & 1; }
inline int  type_of(int p)   { return p >> 1; } // 0=P 1=R 2=N 3=B 4=K 5=Q
inline bool is_empty(int sq) { return board[sq] == EMPTY; }

// characters used to print each piece, indexed by Piece
const char piece_char[] = "PpRrNnBbKkQq.";

/*
 * Set up the starting position
 */
void init_board() {
	const int back[8] = { WR, WN, WB, WQ, WK, WB, WN, WR };

	for (int sq = 0; sq < 64; sq++)
		board[sq] = EMPTY;

	for (int f = 0; f < 8; f++) {
		board[f]      = back[f] + 1; // black piece = white piece + 1
		board[8 + f]  = BP;
		board[48 + f] = WP;
		board[56 + f] = back[f];
	}

	side     = WHITE;
	castling = WKS | WQS | BKS | BQS;
	ep       = -1;
	halfmove = 0;
	fullmove = 1;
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

	printf("side: %s  castling: %c%c%c%c  ep: %d\n",
		side == WHITE ? "white" : "black",
		castling & WKS ? 'K' : '-', castling & WQS ? 'Q' : '-',
		castling & BKS ? 'k' : '-', castling & BQS ? 'q' : '-',
		ep);
}

int main() {
	init_board();
	print_board();
}
