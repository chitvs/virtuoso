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
#include <cstring>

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
	fen++;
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
	ep = -1;
	if (*fen >= 'a' && *fen <= 'h') {
		int file = fen[0] - 'a';
		int rank = fen[1] - '0';
		ep = (8 - rank) * 8 + file;
	}
	while (*fen && *fen != ' ') fen++;

	// move counters, optional in many FEN strings
	halfmove = 0;
	fullmove = 1;
	sscanf(fen, "%d %d", &halfmove, &fullmove);
}

#define START_FEN "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"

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

	printf("side: %s  castling: %c%c%c%c  ep: %d  halfmove: %d  fullmove: %d\n",
		side == WHITE ? "white" : "black",
		castling & WKS ? 'K' : '-', castling & WQS ? 'Q' : '-',
		castling & BKS ? 'k' : '-', castling & BQS ? 'q' : '-',
		ep, halfmove, fullmove);
}

int main(int argc, char **argv) {
	// usage: ./virtuoso ["<fen>"]
	if (argc > 1)
		parse_fen(argv[1]);
	else
		init_board();

	print_board();
}
