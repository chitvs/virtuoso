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

/*
 * Pieces
 *
 * W = white 
 * B = black
 */
enum Piece {
	WP, BP, // pawn
	WR, BR,	// rook
	WN, BN,	// knight
	WB, BB,	// bishop
	WK, BK, // king
	WQ, BQ, // queen
};

/*
 * Board array
 *
 * Square 0  = a8
 * Square 63 = h1 
 */
int board[64];
