/*
 * zobrist.h
 *
 * Zobrist hashing: a 64 bit key that identifies a position
 *
 * Every (piece, square) pair, the side to move, every castling rights
 * combination and every en passant file gets a random 64 bit number.
 * The key of a position is the XOR of the numbers of everything in it.
 *
 * XOR undoes itself, so a move can update the key incrementally: XOR
 * out the piece from its old square, XOR it in on the new one, and so
 * on. That is much cheaper than recomputing it from scratch.
 *
 * Two different positions can share a key, but with 64 bits it is so
 * rare that engines simply accept the risk.
 *
 * reference: https://chessprogramming.org/Zobrist_Hashing
 */

#pragma once

#include <cstdint>

extern uint64_t piece_keys[12][64];
extern uint64_t side_key;        // XORed in when black is to move
extern uint64_t castle_keys[16]; // one per castling rights bitmask
extern uint64_t ep_keys[8];      // one per en passant file

// fill the tables with random numbers, call once at startup
void init_zobrist();

// compute the key of the current position from scratch
uint64_t compute_hash();
