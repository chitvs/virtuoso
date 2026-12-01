/*
 * perft.h
 *
 * Perft: count the leaf nodes of the move tree up to a given depth.
 * Comparing the counts with known results is the standard way to test
 * move generation, make and unmake.
 *
 * reference: https://chessprogramming.org/Perft
 *            https://chessprogramming.org/Perft_Results
 */

#pragma once

#include <cstdint>

uint64_t perft(int depth);

// perft on the current position, printing the count for each root move
// so a wrong count can be traced down to the move that causes it
void perft_divide(int depth);

// run perft on a set of positions with known results, returns true if all pass
bool perft_test();
