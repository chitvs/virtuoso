/*
 * board.h
 *
 * Board representation: pieces, squares, game state and the
 * functions to set up and print a position.
 *
 * See board.cpp for the details.
 */

#pragma once

#include <cstdint>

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

/*
 * Piece types, color independent: type_of(piece) returns one of these
 */
enum PieceType { PAWN, ROOK, KNIGHT, BISHOP, KING, QUEEN };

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
 * Squares
 *
 * Square 0  = a8
 * Square 63 = h1
 */
enum Square {
	A8, B8, C8, D8, E8, F8, G8, H8,
	A7, B7, C7, D7, E7, F7, G7, H7,
	A6, B6, C6, D6, E6, F6, G6, H6,
	A5, B5, C5, D5, E5, F5, G5, H5,
	A4, B4, C4, D4, E4, F4, G4, H4,
	A3, B3, C3, D3, E3, F3, G3, H3,
	A2, B2, C2, D2, E2, F2, G2, H2,
	A1, B1, C1, D1, E1, F1, G1, H1,
	NO_SQ = -1,
};

#define START_FEN "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"

/*
 * Board array and game state, defined in board.cpp
 */
extern int board[64];

extern int side;     // side to move
extern int castling; // castling rights (bitmask)
extern int ep;       // en passant square, NO_SQ if none
extern int halfmove; // 50 move rule counter
extern int fullmove; // full move number

extern uint64_t hash_key; // Zobrist key of the current position

// king position for each color, so we don't search the board for it
// every time we need to know if a king is in check
extern int king_sq[2];

/*
 * Undo information
 *
 * make_move saves here everything that cannot be recomputed from the
 * move itself, so unmake_move can restore the previous position.
 */
struct Undo {
	uint16_t move;
	int      captured; // captured piece, EMPTY if none
	int      castling;
	int      ep;
	int      halfmove;
	uint64_t hash; // key of the position before the move
};

#define MAX_GAME_PLY 1024

extern Undo history[MAX_GAME_PLY];
extern int  hist_ply; // number of moves made since parse_fen

// characters used to print each piece, indexed by Piece
extern const char piece_char[];

/*
 * Helpers
 */
inline int  color_of(int p)  { return p & 1; }
inline int  type_of(int p)   { return p >> 1; }
inline int  make_piece(int color, int type) { return (type << 1) | color; }
inline bool is_empty(int sq) { return board[sq] == EMPTY; }

// file 0 = a, rank 0 = rank 1
inline int file_of(int sq) { return sq & 7; }
inline int rank_of(int sq) { return 7 - (sq >> 3); }
inline int make_square(int file, int rank) { return (7 - rank) * 8 + file; }

// like make_square, but returns NO_SQ when file or rank fall off the board
inline int square_at(int file, int rank) {
	if (file < 0 || file > 7 || rank < 0 || rank > 7)
		return NO_SQ;
	return make_square(file, rank);
}

/*
 * Functions
 */
void parse_fen(const char *fen);
void init_board();
void print_board();

// true if the current position already occurred since the last
// irreversible move (pawn move or capture)
bool is_repetition();

// writes the square name (e.g. "e4") into buf, which needs room for 3 chars
void square_name(int sq, char *buf);
